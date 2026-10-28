#include "stdafx.h"
#include "script_bool_reader.hpp"

#include "common.hpp"
#include "helper.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"

namespace
{
    constexpr unsigned kAActorLevelOffset    = 0x6c;
    constexpr unsigned kALevelInfoGameOffset = 0x4a8;

    constexpr unsigned kUObjectNameOffset         = 0x20;
    constexpr unsigned kUObjectClassOffset        = 0x24;

    constexpr unsigned kUStructChildrenOffset     = 0x38;
    constexpr unsigned kUFieldNextOffset          = 0x30;

    // SC1 packs UProperty::Offset as a uint16
    constexpr unsigned kUPropertyOffsetField      = 0x44;
    constexpr unsigned kUBoolPropertyBitMaskField = 0x54;

    static bool IsValidPtr(const void* p)
    {
        const uintptr_t v = reinterpret_cast<uintptr_t>(p);
        return v >= 0x00010000u && v < 0x80000000u;
    }

    static bool IsReadable(const void* p, size_t n)
    {
        MEMORY_BASIC_INFORMATION mbi;
        if (VirtualQuery(p, &mbi, sizeof(mbi)) == 0)
            return false;
        if (mbi.State != MEM_COMMIT)
            return false;
        if (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))
            return false;
        const DWORD readOK = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY |
                             PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
        if (!(mbi.Protect & readOK))
            return false;
        const uintptr_t start     = reinterpret_cast<uintptr_t>(p);
        const uintptr_t regionEnd = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
        return (start + n) <= regionEnd;
    }

    // The cached GameInfo can be freed while OnTick is frozen and UGameEngine::Tick readers still run
    static bool SafeReadBytes(const void* base, unsigned offset, void* out, size_t n)
    {
        const void* src = reinterpret_cast<const char*>(base) + offset;
        if (!IsReadable(src, n))
            return false;
        __try
        {
            memcpy(out, src, n);
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return false;
        }
    }

    void(__fastcall* g_FName_ctor)(int* /*FName out*/, void* /*edx*/,
                                   const wchar_t* Name, int FindType) = nullptr;

    struct PropEntry
    {
        std::wstring name;
        int          fnameIdx     = 0;
        bool         isFloat      = false;
        bool         isByte       = false;
        bool         isInt        = false;
        bool         defaultValue = false;
        float        defaultFloat = 0.0f;
        uint8_t      defaultByte  = 0;
        int          defaultInt   = 0;
        bool         resolved     = false;
        uint16_t     offset       = 0;
        uint32_t     bitmask      = 0;
    };

    std::vector<PropEntry>                       g_entries;
    std::vector<ScriptBoolReader::PerFrameCallback> g_perFrameCallbacks;
    std::vector<ScriptBoolReader::PerFrameCallback> g_postTickCallbacks;

    void* g_cachedGameInfo = nullptr;
    bool  g_anyUnresolved  = true;

    uint64_t g_onTickCount        = 0;
    uint64_t g_levelNullCount     = 0;
    uint64_t g_classNullCount     = 0;
    int g_unresolvedComplaintCounter = 0;

    uint32_t g_lastPCField6c = 0;
    uint32_t g_lastPCField70 = 0;
    uint32_t g_lastPCField74 = 0;

    void* g_lastTriedClass = nullptr;

    std::string WToU8(const std::wstring& w) { return Util::WideToUTF8(w); }
    std::string WToU8(const wchar_t* w)
    {
        if (w == nullptr) return "<null>";
        return Util::WideToUTF8(w);
    }

    void EnsureFNameCtor()
    {
        if (g_FName_ctor != nullptr || g_GameDLLs.Core == nullptr)
            return;
        // SC1 uses the older PBG mangling for const wchar_t*
        g_FName_ctor = reinterpret_cast<decltype(g_FName_ctor)>(GetProcAddress(
            g_GameDLLs.Core, "??0FName@@QAE@PBGW4EFindName@@@Z"));
    }

    void TryResolvePropsAgainstClass(void* uclass)
    {
        if (uclass == nullptr || !g_anyUnresolved)
            return;

        EnsureFNameCtor();
        if (g_FName_ctor == nullptr)
        {
            if ((++g_unresolvedComplaintCounter % 600) == 0)
                spdlog::warn("[SBR] FName_ctor still null after {} attempts "
                             "(Core.dll loaded? handle=0x{:08x})",
                             g_unresolvedComplaintCounter,
                             reinterpret_cast<uintptr_t>(g_GameDLLs.Core));
            return;
        }

        for (auto& e : g_entries)
        {
            if (e.resolved)
                continue;
            if (e.fnameIdx == 0)
                g_FName_ctor(&e.fnameIdx, nullptr, e.name.c_str(), 1 /* FNAME_Add */);
        }

        void* child = *reinterpret_cast<void**>(
            reinterpret_cast<char*>(uclass) + kUStructChildrenOffset);

        spdlog::info("[SBR] TryResolve: walking class=0x{:08x} children=0x{:08x}",
                     reinterpret_cast<uintptr_t>(uclass),
                     reinterpret_cast<uintptr_t>(child));
        for (const auto& e : g_entries)
        {
            if (!e.resolved)
                spdlog::info("[SBR]   looking for '{}' (fname idx={})",
                             WToU8(e.name), e.fnameIdx);
        }

        int walked = 0;
        int matchedThisPass = 0;
        while (child != nullptr && walked < 4096)
        {
            const int childNameIdx = *reinterpret_cast<int*>(
                reinterpret_cast<char*>(child) + kUObjectNameOffset);

            for (auto& e : g_entries)
            {
                if (e.resolved || e.fnameIdx == 0 || childNameIdx != e.fnameIdx)
                    continue;

                e.offset  = *reinterpret_cast<uint16_t*>(
                    reinterpret_cast<char*>(child) + kUPropertyOffsetField);
                e.bitmask = *reinterpret_cast<uint32_t*>(
                    reinterpret_cast<char*>(child) + kUBoolPropertyBitMaskField);
                e.resolved = true;

                spdlog::info("[SBR] Resolved '{}': offset=0x{:x} bitmask=0x{:08x}",
                             WToU8(e.name), e.offset, e.bitmask);
                ++matchedThisPass;
            }

            child = *reinterpret_cast<void**>(
                reinterpret_cast<char*>(child) + kUFieldNextOffset);
            ++walked;
        }

        spdlog::info("[SBR] TryResolve done: walked {} children, "
                     "matched {} this pass", walked, matchedThisPass);

        g_anyUnresolved = false;
        for (const auto& e : g_entries)
            if (!e.resolved) { g_anyUnresolved = true; break; }
    }
}

void ScriptBoolReader::RegisterBool(const wchar_t* propertyName, bool defaultValue)
{
    if (propertyName == nullptr) return;

    for (const auto& e : g_entries)
        if (e.name == propertyName)
            return;

    PropEntry e;
    e.name         = propertyName;
    e.defaultValue = defaultValue;
    g_entries.push_back(std::move(e));
    g_anyUnresolved = true;

    spdlog::info("[SBR] Registered '{}' (default={})",
                 WToU8(propertyName), defaultValue);
}

void ScriptBoolReader::RegisterFloat(const wchar_t* propertyName, float defaultValue)
{
    if (propertyName == nullptr) return;

    for (const auto& e : g_entries)
        if (e.name == propertyName)
            return;

    PropEntry e;
    e.name         = propertyName;
    e.isFloat      = true;
    e.defaultFloat = defaultValue;
    g_entries.push_back(std::move(e));
    g_anyUnresolved = true;

    spdlog::info("[SBR] Registered float '{}' (default={})",
                 WToU8(propertyName), defaultValue);
}

void ScriptBoolReader::RegisterInt(const wchar_t* propertyName, int defaultValue)
{
    if (propertyName == nullptr) return;

    for (const auto& e : g_entries)
        if (e.name == propertyName)
            return;

    PropEntry e;
    e.name       = propertyName;
    e.isInt      = true;
    e.defaultInt = defaultValue;
    g_entries.push_back(std::move(e));
    g_anyUnresolved = true;

    spdlog::info("[SBR] Registered int '{}' (default={})",
                 WToU8(propertyName), defaultValue);
}

void ScriptBoolReader::RegisterByte(const wchar_t* propertyName, uint8_t defaultValue)
{
    if (propertyName == nullptr) return;

    for (const auto& e : g_entries)
        if (e.name == propertyName)
            return;

    PropEntry e;
    e.name        = propertyName;
    e.isByte      = true;
    e.defaultByte = defaultValue;
    g_entries.push_back(std::move(e));
    g_anyUnresolved = true;

    spdlog::info("[SBR] Registered byte '{}' (default={})",
                 WToU8(propertyName), static_cast<int>(defaultValue));
}

bool ScriptBoolReader::Read(const wchar_t* propertyName)
{
    if (propertyName == nullptr) return false;

    for (const auto& e : g_entries)
    {
        if (e.name != propertyName)
            continue;

        if (!e.resolved || g_cachedGameInfo == nullptr)
            return e.defaultValue;

        uint32_t dword = 0;
        if (!SafeReadBytes(g_cachedGameInfo, e.offset, &dword, sizeof(dword)))
        {
            g_cachedGameInfo = nullptr;
            return e.defaultValue;
        }
        return (dword & e.bitmask) != 0;
    }

    return false;
}

float ScriptBoolReader::ReadFloat(const wchar_t* propertyName)
{
    if (propertyName == nullptr) return 0.0f;

    for (const auto& e : g_entries)
    {
        if (e.name != propertyName)
            continue;

        if (!e.resolved || g_cachedGameInfo == nullptr)
            return e.defaultFloat;

        float f = e.defaultFloat;
        if (!SafeReadBytes(g_cachedGameInfo, e.offset, &f, sizeof(f)))
        {
            g_cachedGameInfo = nullptr;
            return e.defaultFloat;
        }
        return f;
    }

    return 0.0f;
}

int ScriptBoolReader::ReadInt(const wchar_t* propertyName)
{
    if (propertyName == nullptr) return 0;

    for (const auto& e : g_entries)
    {
        if (e.name != propertyName)
            continue;

        if (!e.resolved || g_cachedGameInfo == nullptr)
            return e.defaultInt;

        int v = e.defaultInt;
        if (!SafeReadBytes(g_cachedGameInfo, e.offset, &v, sizeof(v)))
        {
            g_cachedGameInfo = nullptr;
            return e.defaultInt;
        }
        return v;
    }

    return 0;
}

uint8_t ScriptBoolReader::ReadByte(const wchar_t* propertyName)
{
    if (propertyName == nullptr) return 0;

    for (const auto& e : g_entries)
    {
        if (e.name != propertyName)
            continue;

        if (!e.resolved || g_cachedGameInfo == nullptr)
            return e.defaultByte;

        uint8_t b = e.defaultByte;
        if (!SafeReadBytes(g_cachedGameInfo, e.offset, &b, sizeof(b)))
        {
            g_cachedGameInfo = nullptr;
            return e.defaultByte;
        }
        return b;
    }

    return 0;
}

bool ScriptBoolReader::IsResolved(const wchar_t* propertyName)
{
    if (propertyName == nullptr) return false;

    for (const auto& e : g_entries)
        if (e.name == propertyName)
            return e.resolved && g_cachedGameInfo != nullptr;

    return false;
}

void* ScriptBoolReader::GetAddress(const wchar_t* propertyName, uint32_t* outBitmask)
{
    if (outBitmask != nullptr) *outBitmask = 0;
    if (propertyName == nullptr) return nullptr;

    for (const auto& e : g_entries)
    {
        if (e.name != propertyName)
            continue;
        if (!e.resolved || g_cachedGameInfo == nullptr)
            return nullptr;
        if (outBitmask != nullptr) *outBitmask = e.bitmask;
        return reinterpret_cast<char*>(g_cachedGameInfo) + e.offset;
    }
    return nullptr;
}

void ScriptBoolReader::Invalidate()
{
    g_cachedGameInfo = nullptr;
}

void ScriptBoolReader::RegisterPerFrameCallback(PerFrameCallback cb)
{
    if (cb == nullptr) return;
    g_perFrameCallbacks.push_back(cb);
}

void ScriptBoolReader::RegisterPostTickCallback(PerFrameCallback cb)
{
    if (cb == nullptr) return;
    g_postTickCallbacks.push_back(cb);
}

void ScriptBoolReader::OnPostTick(void* playerController)
{
    if (playerController == nullptr)
        return;
    for (auto cb : g_postTickCallbacks)
        cb(playerController);
}

void ScriptBoolReader::OnTick(void* playerController)
{
    ++g_onTickCount;

    if (playerController == nullptr)
        return;

    // PC+0x6c is Level; any change in these slots marks a level transition
    const uint32_t cur6c = *reinterpret_cast<const uint32_t*>(
        static_cast<const char*>(playerController) + 0x6c);
    const uint32_t cur70 = *reinterpret_cast<const uint32_t*>(
        static_cast<const char*>(playerController) + 0x70);
    const uint32_t cur74 = *reinterpret_cast<const uint32_t*>(
        static_cast<const char*>(playerController) + 0x74);

    const bool ptrFieldsChanged = (cur6c != g_lastPCField6c ||
                                   cur70 != g_lastPCField70 ||
                                   cur74 != g_lastPCField74);

    if (g_onTickCount == 1 || ptrFieldsChanged)
    {
        if (g_onTickCount == 1)
            spdlog::info("[SBR] OnTick first invocation - PC=0x{:08x}",
                         reinterpret_cast<uintptr_t>(playerController));
        else
            spdlog::info("[SBR] PC Level ptr changed at tick #{} - "
                         "PC=0x{:08x} Level(+0x6c)=0x{:08x}",
                         g_onTickCount,
                         reinterpret_cast<uintptr_t>(playerController),
                         cur6c);

        g_lastPCField6c = cur6c;
        g_lastPCField70 = cur70;
        g_lastPCField74 = cur74;

        g_cachedGameInfo  = nullptr;
        g_anyUnresolved   = true;
        g_lastTriedClass  = nullptr;
    }

    void* level = *reinterpret_cast<void* const*>(
        static_cast<const char*>(playerController) + kAActorLevelOffset);

    if (!IsValidPtr(level))
    {
        if ((++g_levelNullCount % 600) == 1)
            spdlog::warn("[SBR] Level (PC+0x{:x}) = 0x{:08x} is invalid "
                         "(tick #{}, null #{})",
                         kAActorLevelOffset,
                         reinterpret_cast<uintptr_t>(level),
                         g_onTickCount, g_levelNullCount);
        return;
    }

    void* gameInfo = *reinterpret_cast<void* const*>(
        static_cast<const char*>(level) + kALevelInfoGameOffset);

    if (!IsValidPtr(gameInfo))
    {
        if ((++g_levelNullCount % 600) == 1)
            spdlog::warn("[SBR] GameInfo (Level+0x{:x}) = 0x{:08x} is invalid "
                         "(tick #{}, null #{})",
                         kALevelInfoGameOffset,
                         reinterpret_cast<uintptr_t>(gameInfo),
                         g_onTickCount, g_levelNullCount);
        return;
    }

    if (gameInfo != g_cachedGameInfo)
    {
        spdlog::info("[SBR] GameInfo: 0x{:08x} -> 0x{:08x}  "
                     "(Level=0x{:08x} PC=0x{:08x})",
                     reinterpret_cast<uintptr_t>(g_cachedGameInfo),
                     reinterpret_cast<uintptr_t>(gameInfo),
                     reinterpret_cast<uintptr_t>(level),
                     reinterpret_cast<uintptr_t>(playerController));
        g_cachedGameInfo = gameInfo;
        g_anyUnresolved  = true;
        g_lastTriedClass = nullptr;
    }

    if (g_anyUnresolved)
    {
        void* uclass = *reinterpret_cast<void* const*>(
            static_cast<const char*>(g_cachedGameInfo) + kUObjectClassOffset);

        if (!IsValidPtr(uclass))
        {
            if ((++g_classNullCount % 600) == 1)
                spdlog::warn("[SBR] GameInfo.Class (+0x{:x}) = 0x{:08x} invalid "
                             "(persistent #{})",
                             kUObjectClassOffset,
                             reinterpret_cast<uintptr_t>(uclass),
                             g_classNullCount);
        }
        else if (uclass != g_lastTriedClass)
        {
            g_lastTriedClass = uclass;
            TryResolvePropsAgainstClass(uclass);
        }
    }

    for (auto cb : g_perFrameCallbacks)
        cb(playerController);
}
