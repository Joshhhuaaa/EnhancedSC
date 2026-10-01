#include "stdafx.h"
#include "checkpoint_quickload.hpp"

#include "common.hpp"
#include "custom_saves.hpp"
#include "helper.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"
#include "script_bool_reader.hpp"
#include "script_enum_reader.hpp"
#include "enhanced_profile.hpp"

namespace
{
    constexpr unsigned kAPCFlagsOffset           = 0x3C4; // APlayerController::Flags
    constexpr uint32_t kAPCFlagBLoadingTraining  = 0x02u;

    constexpr unsigned kEngineClientOffset       = 0x1C; // UGameEngine::Client
    constexpr unsigned kClientViewportsArrOffset = 0x30; // UClient::Viewports (TArray)
    constexpr unsigned kViewportActorOffset      = 0x34; // UViewport::Actor

    // Lets the HUD draw the QUICKLOADING box before the blocking load
    constexpr int kLoadDeferFrames = 2;

    // Core.dll exports; SC1 mangles const wchar_t* as PBG
    const wchar_t* (__cdecl* g_Localize)(const wchar_t* Section, const wchar_t* Key,
                                         const wchar_t* Package, const wchar_t* LangExt,
                                         int Optional) = nullptr;
    void** g_GNullSlot = nullptr;

    SafetyHookInline g_hkUGameEngineExec = {};

    SafetyHookInline g_hkAEPlayerControllerTick = {};

    void* g_LastSeenPC = nullptr;

    int          g_LoadDeferRemaining = 0;
    void*        g_PendingLoadEngine  = nullptr;
    void*        g_PendingLoadPC      = nullptr;
    std::wstring g_PendingLoadCmd;

    std::string WToU8(const wchar_t* w)
    {
        if (w == nullptr)
            return "<null>";
        return Util::WideToUTF8(w);
    }
    std::string WToU8(const std::wstring& w) { return Util::WideToUTF8(w); }

    bool ReadBEnableCheckpointsLive()
    {
        const bool v = ScriptBoolReader::Read(L"bEnableCheckpoints");
        spdlog::info("[F8] ReadBEnableCheckpointsLive -> {}", v);
        return v;
    }

    std::filesystem::path FindActiveProfileFolder()
    {
        try
        {
            const auto saveRoot = sExePath / L".." / L"Save";
            if (!std::filesystem::is_directory(saveRoot))
                return {};

            std::filesystem::path best;
            std::filesystem::file_time_type bestTime{};
            bool haveBest = false;

            for (const auto& entry : std::filesystem::directory_iterator(saveRoot))
            {
                if (!entry.is_directory())
                    continue;
                const auto t = entry.last_write_time();
                if (!haveBest || t > bestTime)
                {
                    best     = entry.path();
                    bestTime = t;
                    haveBest = true;
                }
            }

            return haveBest ? best : std::filesystem::path();
        }
        catch (const std::exception&)
        {
            return {};
        }
        catch (...)
        {
            return {};
        }
    }

    std::wstring GetLocalizedCheckpointName()
    {
        if (g_Localize != nullptr)
        {
            const wchar_t* localized = g_Localize(
                L"Common", L"CheckpointName", L"Localization\\Enhanced", nullptr, 0);
            if (localized != nullptr && localized[0] != L'\0'
                && wcscmp(localized, L"CheckpointName") != 0)
            {
                return localized;
            }
        }
        return L"CHECKPOINT";
    }

    std::wstring FindMostRecentQuickloadTarget()
    {
        const auto folder = FindActiveProfileFolder();
        if (folder.empty())
            return {};

        const std::wstring base = GetLocalizedCheckpointName();
        const std::wstring ext  = CustomSaves::kSaveExtension;

        std::wstring bestName;
        FILETIME     bestTime{};
        bool         haveBest = false;

        const auto tryName = [&](const std::wstring& name)
        {
            const auto full = folder / (name + ext);
            WIN32_FILE_ATTRIBUTE_DATA fad{};
            if (GetFileAttributesExW(full.c_str(), GetFileExInfoStandard, &fad)
                && !(fad.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                if (!haveBest || CompareFileTime(&fad.ftLastWriteTime, &bestTime) > 0)
                {
                    bestName = name;
                    bestTime = fad.ftLastWriteTime;
                    haveBest = true;
                }
            }
        };

        tryName(L"QUICKSAVE");
        tryName(base + L"1");
        tryName(base + L"2");
        tryName(base + L"3");

        return bestName;
    }

    bool IsBareLoadGameCommand(const wchar_t* cmd)
    {
        if (cmd == nullptr)
            return false;

        while (*cmd == L' ' || *cmd == L'\t')
            ++cmd;

        auto matchVerb = [&](const wchar_t* verb, int len) -> bool
        {
            for (int i = 0; i < len; ++i)
            {
                if (cmd[i] == 0 || towupper(cmd[i]) != verb[i])
                    return false;
            }
            const wchar_t after = cmd[len];
            return after == 0 || after == L' ' || after == L'\t';
        };

        bool isQuickload = matchVerb(L"QUICKLOAD", 9);
        bool isLoadgame  = !isQuickload && matchVerb(L"LOADGAME", 8);
        if (!isQuickload && !isLoadgame)
            return false;

        // LOADGAME with FILENAME= is user's explicit choice
        if (isLoadgame)
        {
            for (const wchar_t* p = cmd + 8; *p; ++p)
            {
                if (towupper(p[0]) == L'F' && towupper(p[1]) == L'I'
                    && towupper(p[2]) == L'L' && towupper(p[3]) == L'E'
                    && towupper(p[4]) == L'N' && towupper(p[5]) == L'A'
                    && towupper(p[6]) == L'M' && towupper(p[7]) == L'E'
                    && p[8] == L'=')
                {
                    return false;
                }
            }
        }

        return true;
    }

    void* GetActivePlayerController(void* engine)
    {
        if (engine == nullptr)
            return nullptr;
        void* client = *reinterpret_cast<void**>(
            reinterpret_cast<char*>(engine) + kEngineClientOffset);
        if (client == nullptr)
            return nullptr;
        void** viewportsData = *reinterpret_cast<void***>(
            reinterpret_cast<char*>(client) + kClientViewportsArrOffset);
        if (viewportsData == nullptr)
            return nullptr;
        void* viewport = viewportsData[0];
        if (viewport == nullptr)
            return nullptr;
        return *reinterpret_cast<void**>(
            reinterpret_cast<char*>(viewport) + kViewportActorOffset);
    }

    void RunDeferredLoad()
    {
        if (g_PendingLoadEngine == nullptr || g_PendingLoadCmd.empty())
            return;

        void* out = (g_GNullSlot != nullptr) ? *g_GNullSlot : nullptr;

        // Execute through trampoline to avoid re-entry; level transition tears down current PC
        g_hkUGameEngineExec.unsafe_fastcall<int>(
            g_PendingLoadEngine, nullptr,
            g_PendingLoadCmd.c_str(), out);

        g_PendingLoadEngine = nullptr;
        g_PendingLoadPC     = nullptr;
        g_PendingLoadCmd.clear();
    }

    int __fastcall AEPlayerControllerTickHook(void* self, void* edx, int a2, int a3)
    {
        g_LastSeenPC = self;

        // Before ScriptBoolReader: its callbacks read through the enum reader's cached PC, which would
        // otherwise still be the destroyed previous PC for one tick after a level transition
        ScriptEnumReader::OnTick(self);

        ScriptBoolReader::OnTick(self);

        // Re-assert the active profile's Elite/Permadeath onto playerInfo, which
        // the native map-load path resets (those vars aren't native-serialized).
        EnhancedProfile::OnTick(self);

        if (g_LoadDeferRemaining > 0 && g_PendingLoadPC == self)
        {
            if (--g_LoadDeferRemaining == 0)
                RunDeferredLoad();
        }
        const int ret = g_hkAEPlayerControllerTick.unsafe_fastcall<int>(self, edx, a2, a3);

        // After the tick body so mirrored state matches the frame about to render; pre-tick reads are
        // one frame stale across transitions such as the night-vision toggle
        ScriptBoolReader::OnPostTick(self);
        return ret;
    }

    int __fastcall UGameEngineExecHook(void* self, void* edx, const wchar_t* cmd, void* out)
    {
        if (!IsBareLoadGameCommand(cmd))
            return g_hkUGameEngineExec.unsafe_fastcall<int>(self, edx, cmd, out);

        if (!ReadBEnableCheckpointsLive())
            return g_hkUGameEngineExec.unsafe_fastcall<int>(self, edx, cmd, out);

        const std::wstring target = FindMostRecentQuickloadTarget();

        if (target.empty())
            return g_hkUGameEngineExec.unsafe_fastcall<int>(self, edx, cmd, out);

        if (target == L"QUICKSAVE")
            return g_hkUGameEngineExec.unsafe_fastcall<int>(self, edx, cmd, out);

        void* pc = GetActivePlayerController(self);
        if (pc == nullptr && g_LastSeenPC != nullptr)
            pc = g_LastSeenPC;

        // Same format as the menu's load command
        wchar_t modified[200];
        swprintf_s(modified, L"Loadgame FILENAME=%s%s",
                   target.c_str(), CustomSaves::kSaveExtension);

        if (pc != nullptr)
        {
            // bLoadingTraining makes the HUD draw the "QUICKLOADING..." box
            uint32_t* flags = reinterpret_cast<uint32_t*>(
                reinterpret_cast<char*>(pc) + kAPCFlagsOffset);
            *flags |= kAPCFlagBLoadingTraining;

            g_PendingLoadEngine  = self;
            g_PendingLoadPC      = pc;
            g_PendingLoadCmd     = modified;
            g_LoadDeferRemaining = kLoadDeferFrames;
            return 1;
        }

        return g_hkUGameEngineExec.unsafe_fastcall<int>(
            self, edx, modified, out);
    }
}

void CheckpointQuickload::Initialize()
{
    g_Localize = reinterpret_cast<decltype(g_Localize)>(GetProcAddress(
        g_GameDLLs.Core, "?Localize@@YAPBGPBG000H@Z"));
    g_GNullSlot = reinterpret_cast<void**>(GetProcAddress(
        g_GameDLLs.Core, "?GNull@@3PAVFOutputDevice@@A"));

    // Default true matches the script defaultproperties, so an F8 before the first Tick still overrides
    ScriptBoolReader::RegisterBool(L"bEnableCheckpoints", /*default*/ true);

    uint8_t* pExec = reinterpret_cast<uint8_t*>(GetProcAddress(
        g_GameDLLs.Engine, "?Exec@UGameEngine@@UAEHPBGAAVFOutputDevice@@@Z"));
    if (pExec != nullptr)
    {
        g_hkUGameEngineExec = safetyhook::create_inline(
            pExec, &UGameEngineExecHook);
    }
}

void CheckpointQuickload::InitEchelonHooks()
{
    if (g_GameDLLs.Echelon == nullptr)
    {
        spdlog::error("[F8] InitEchelonHooks: Echelon.dll handle null - "
                      "Tick hook NOT installed");
        return;
    }

    uint8_t* pAPCTick = reinterpret_cast<uint8_t*>(GetProcAddress(
        g_GameDLLs.Echelon, "?Tick@AEPlayerController@@UAEHMW4ELevelTick@@@Z"));
    spdlog::info("[F8] InitEchelonHooks: AEPlayerController::Tick export = 0x{:08x}",
                 reinterpret_cast<uintptr_t>(pAPCTick));
    if (pAPCTick != nullptr)
    {
        g_hkAEPlayerControllerTick = safetyhook::create_inline(
            pAPCTick, &AEPlayerControllerTickHook);
        spdlog::info("[F8] AEPlayerController::Tick hook installed");
    }
}
