#include "stdafx.h"
#include "cut_map_entries.hpp"

#include "helper.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"

#include <cwchar>
#include <iterator>

namespace
{
    constexpr uintptr_t kEngineGhidraBase = 0x10300000u;

    struct FStringRaw
    {
        wchar_t* Data;
        int      Num;
        int      Max;
    };

    struct FGameFlowMapDesc
    {
        FStringRaw Level;
        FStringRaw Map;
        FStringRaw SamMesh;
        int        LevelNumber;        // set on a level's last map only
        uint8_t    bFirstMapOfLevel;
        uint8_t    Pad[3];
        int        bHasOwnSoundFolder;
    };
    static_assert(sizeof(FGameFlowMapDesc) == 0x30, "GGameMaps entry is 0x30 bytes");

    struct CutMap
    {
        const wchar_t* map;
        const char*    sclPath;
        int            levelNumber;
    };

    struct CutLevel
    {
        const wchar_t* level;
        CutMap         maps[2];
    };

    // Same shape as the DLC entries FUN_103d32c0 registers
    const CutLevel kCutLevels[] =
    {
        { L"014_PowerPlant",   { { L"3_2_1_PowerPlant",  "..\\maps\\3_2_1_PowerPlant.scl",  0  },
                                 { L"3_2_2_PowerPlant",  "..\\maps\\3_2_2_PowerPlant.scl",  14 } } },
        { L"015_Severonickel", { { L"3_4_2Severonickel", "..\\maps\\3_4_2Severonickel.scl", 0  },
                                 { L"3_4_3Severonickel", "..\\maps\\3_4_3Severonickel.scl", 15 } } },
    };

    using FArrayAddFn   = int(__fastcall*)(void* array, void* edx, int count, int elementSize);
    using FStringCtorFn = void*(__fastcall*)(void* str, void* edx, const wchar_t* src);

    uint8_t*      g_pGGameMaps    = nullptr; // FArray {Data, Num, Max}
    FArrayAddFn   g_FArrayAdd     = nullptr;
    FStringCtorFn g_FStringCtor   = nullptr;
    int           g_originalCount = 0;
    bool          g_appended      = false;

    int MapCount()
    {
        return *reinterpret_cast<int*>(g_pGGameMaps + 4);
    }

    FGameFlowMapDesc* Entries()
    {
        return *reinterpret_cast<FGameFlowMapDesc**>(g_pGGameMaps);
    }

    bool HasMap(const wchar_t* name)
    {
        FGameFlowMapDesc* entries = Entries();
        for (int i = 0, n = MapCount(); i < n; ++i)
            if (entries[i].Map.Data && entries[i].Map.Num > 0 && _wcsicmp(entries[i].Map.Data, name) == 0)
                return true;
        return false;
    }

    bool FileExists(const char* path)
    {
        const DWORD attr = GetFileAttributesA(path);
        return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) == 0;
    }

    void AddEntry(const wchar_t* level, const CutMap& map, bool firstOfLevel)
    {
        const int index = g_FArrayAdd(g_pGGameMaps, nullptr, 1, sizeof(FGameFlowMapDesc));
        FGameFlowMapDesc* entry = Entries() + index;
        g_FStringCtor(&entry->Level, nullptr, level);
        g_FStringCtor(&entry->Map, nullptr, map.map);
        g_FStringCtor(&entry->SamMesh, nullptr, L"ESam.SamAMesh");
        entry->LevelNumber        = map.levelNumber;
        entry->bFirstMapOfLevel   = firstOfLevel ? 1 : 0;
        entry->Pad[0] = entry->Pad[1] = entry->Pad[2] = 0;
        entry->bHasOwnSoundFolder = 1;

        spdlog::info("CutMapEntries: GGameMaps[{}] = {} / {} (level {})",
                     index, Util::WideToUTF8(level), Util::WideToUTF8(map.map), map.levelNumber);
    }

    void AppendCutMaps()
    {
        if (g_appended || !g_FArrayAdd || !g_FStringCtor || MapCount() <= 0)
            return;
        g_appended = true;

        const int countBefore = MapCount();
        for (const CutLevel& level : kCutLevels)
        {
            // All or nothing per level, so a level's first map never chains into a missing one
            bool complete = true;
            for (const CutMap& map : level.maps)
                complete = complete && FileExists(map.sclPath) && !HasMap(map.map);
            if (!complete)
            {
                spdlog::info("CutMapEntries: {} not installed or already listed; skipped", Util::WideToUTF8(level.level));
                continue;
            }

            for (size_t i = 0; i < std::size(level.maps); ++i)
                AddEntry(level.level, level.maps[i], i == 0);
        }

        if (MapCount() > countBefore)
            g_originalCount = countBefore;
    }

    SafetyHookInline g_hookAppendDLC{};

    void __cdecl AppendDLC_Hook()
    {
        g_hookAppendDLC.unsafe_ccall<void>();
        AppendCutMaps();
    }

    // The profile loader copies GGameMaps[25..] into the fixed UnlockedMap[14] and assumes at most 28 entries
    int ClampToOriginal(uintptr_t count)
    {
        const int n = static_cast<int>(count);
        return (g_originalCount > 0 && n > g_originalCount) ? g_originalCount : n;
    }

    SafetyHookMid g_hookFillBound{};
    SafetyHookMid g_hookBlankCount{};
}

void CutMapEntries::Initialize()
{
    if (g_GameDLLs.Engine == nullptr || g_GameDLLs.Core == nullptr)
    {
        spdlog::warn("CutMapEntries: Engine.dll or Core.dll handle is null; skipping.");
        return;
    }

    const uintptr_t base = reinterpret_cast<uintptr_t>(g_GameDLLs.Engine);
    g_pGGameMaps = reinterpret_cast<uint8_t*>(base + (0x105b7e6cu - kEngineGhidraBase));

    g_FArrayAdd = reinterpret_cast<FArrayAddFn>(
        GetProcAddress(g_GameDLLs.Core, "?Add@FArray@@QAEHHH@Z"));
    g_FStringCtor = reinterpret_cast<FStringCtorFn>(
        GetProcAddress(g_GameDLLs.Core, "??0FString@@QAE@PBG@Z"));
    if (!g_FArrayAdd || !g_FStringCtor)
    {
        spdlog::error("CutMapEntries: FArray::Add / FString ctor not exported by Core.dll; skipping.");
        return;
    }

    // FUN_103d32c0, registers the DLC maps after the base campaign
    if (uint8_t* p = Memory::PatternScan(g_GameDLLs.Engine,
            "83 EC 38 8D 4C 24 08 53 55 56 57 E8 ?? ?? ?? ?? 8D 4C 24 24 FF 15",
            "CutMapEntries: DLC map registration"))
    {
        g_hookAppendDLC = safetyhook::create_inline(p, AppendDLC_Hook);
        LOG_HOOK(g_hookAppendDLC, "CutMapEntries: DLC map registration");
    }

    // Table already built (ASI loaded late): append now
    AppendCutMaps();

    // FUN_103e4530 profile loader: UnlockedMap fill loop bound, then the trailing-slot blanking, each just after the count load
    if (uint8_t* p = Memory::PatternScan(g_GameDLLs.Engine,
            "8B 15 ?? ?? ?? ?? B8 19 00 00 00 3B D0 B9 0A 00 00 00",
            "CutMapEntries: UnlockedMap fill bound"))
    {
        g_hookFillBound = safetyhook::create_mid(p + 6, [](SafetyHookContext& ctx) { ctx.edx = static_cast<uintptr_t>(ClampToOriginal(ctx.edx)); });
        LOG_HOOK(g_hookFillBound, "CutMapEntries: UnlockedMap fill bound");
    }
    if (uint8_t* p = Memory::PatternScan(g_GameDLLs.Engine,
            "8B 35 ?? ?? ?? ?? 8B 5C 24 1C B8 1C 00 00 00 2B C6",
            "CutMapEntries: UnlockedMap blank count"))
    {
        g_hookBlankCount = safetyhook::create_mid(p + 6, [](SafetyHookContext& ctx) { ctx.esi = static_cast<uintptr_t>(ClampToOriginal(ctx.esi)); });
        LOG_HOOK(g_hookBlankCount, "CutMapEntries: UnlockedMap blank count");
    }
}

int CutMapEntries::OriginalMapCount()
{
    return g_originalCount;
}
