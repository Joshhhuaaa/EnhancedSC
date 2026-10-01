#include "stdafx.h"
#include "script_enum_reader.hpp"

#include "common.hpp"
#include "helper.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"

namespace
{
    constexpr unsigned kUObjectNameOffset     = 0x20;
    constexpr unsigned kUObjectClassOffset    = 0x24;

    constexpr unsigned kUStructChildrenOffset = 0x38;
    constexpr unsigned kUFieldNextOffset      = 0x30;
    // UField::SuperField, just before Next; inherited properties are not in a class's own Children
    constexpr unsigned kUFieldSuperFieldOffset = 0x2c;

    // SC1 packs UProperty::Offset as a uint16
    constexpr unsigned kUPropertyOffsetField  = 0x44;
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

    // g_cachedPC can be freed while OnTick is frozen and UGameEngine::Tick readers still run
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

    void(__fastcall* g_FName_ctor)(int* /*out*/, void* /*edx*/,
                                   const wchar_t* Name, int FindType) = nullptr;

    enum class PropKind : uint8_t { Byte, Bool, Float, Ptr, Int };

    struct EnumEntry
    {
        std::wstring name;
        int          fnameIdx     = 0;
        uint8_t      defaultValue = 0;
        float        defaultFloat = 0.0f;
        int32_t      defaultInt   = 0;
        bool         resolved     = false;
        uint16_t     offset       = 0;
        PropKind     kind         = PropKind::Byte;
        uint32_t     bitmask      = 0;
    };

    std::vector<EnumEntry> g_entries;
    bool  g_anyUnresolved  = true;
    void* g_cachedPC       = nullptr;
    void* g_lastTriedClass = nullptr;

    std::string WToU8(const std::wstring& w) { return Util::WideToUTF8(w); }

    void EnsureFNameCtor()
    {
        if (g_FName_ctor != nullptr || g_GameDLLs.Core == nullptr)
            return;
        g_FName_ctor = reinterpret_cast<decltype(g_FName_ctor)>(GetProcAddress(
            g_GameDLLs.Core, "??0FName@@QAE@PBGW4EFindName@@@Z"));
    }

    void TryResolvePropsAgainstClass(void* uclass)
    {
        if (uclass == nullptr || !g_anyUnresolved)
            return;

        EnsureFNameCtor();
        if (g_FName_ctor == nullptr)
            return;

        for (auto& e : g_entries)
        {
            if (e.resolved) continue;
            if (e.fnameIdx == 0)
                g_FName_ctor(&e.fnameIdx, nullptr, e.name.c_str(), 1 /* FNAME_Add */);
        }

        int walked = 0;
        int levels = 0;
        for (void* klass = uclass;
             klass != nullptr && levels < 24;
             ++levels)
        {
            void* child = *reinterpret_cast<void**>(
                reinterpret_cast<char*>(klass) + kUStructChildrenOffset);

            spdlog::info("[SER] TryResolve: walking class=0x{:08x} (level {}) children=0x{:08x}",
                         reinterpret_cast<uintptr_t>(klass), levels,
                         reinterpret_cast<uintptr_t>(child));

            while (child != nullptr && walked < 4096)
            {
                const int childNameIdx = *reinterpret_cast<int*>(
                    reinterpret_cast<char*>(child) + kUObjectNameOffset);

                for (auto& e : g_entries)
                {
                    if (e.resolved || e.fnameIdx == 0 || childNameIdx != e.fnameIdx)
                        continue;

                    e.offset   = *reinterpret_cast<uint16_t*>(
                        reinterpret_cast<char*>(child) + kUPropertyOffsetField);
                    if (e.kind == PropKind::Bool)
                        e.bitmask = *reinterpret_cast<uint32_t*>(
                            reinterpret_cast<char*>(child) + kUBoolPropertyBitMaskField);
                    e.resolved = true;

                    if (e.kind == PropKind::Bool)
                        spdlog::info("[SER] Resolved bool '{}': offset=0x{:x} bitmask=0x{:08x} (class level {})",
                                     WToU8(e.name), e.offset, e.bitmask, levels);
                    else
                        spdlog::info("[SER] Resolved '{}': offset=0x{:x} (class level {})",
                                     WToU8(e.name), e.offset, levels);
                }

                child = *reinterpret_cast<void**>(
                    reinterpret_cast<char*>(child) + kUFieldNextOffset);
                ++walked;
            }

            bool anyLeft = false;
            for (const auto& e : g_entries)
                if (!e.resolved) { anyLeft = true; break; }
            if (!anyLeft)
                break;

            void* super = *reinterpret_cast<void**>(
                reinterpret_cast<char*>(klass) + kUFieldSuperFieldOffset);
            klass = IsValidPtr(super) ? super : nullptr;
        }

        spdlog::info("[SER] TryResolve done: walked {} children over {} class levels",
                     walked, levels + 1);

        g_anyUnresolved = false;
        for (const auto& e : g_entries)
            if (!e.resolved) { g_anyUnresolved = true; break; }
    }
}

void ScriptEnumReader::RegisterEnum(const wchar_t* propertyName, uint8_t defaultValue)
{
    if (propertyName == nullptr) return;

    for (const auto& e : g_entries)
        if (e.name == propertyName) return;

    EnumEntry e;
    e.name         = propertyName;
    e.defaultValue = defaultValue;
    g_entries.push_back(std::move(e));
    g_anyUnresolved = true;

    spdlog::info("[SER] Registered '{}' (default={})",
                 WToU8(propertyName), static_cast<int>(defaultValue));
}

void ScriptEnumReader::RegisterBool(const wchar_t* propertyName, bool defaultValue)
{
    if (propertyName == nullptr) return;

    for (const auto& e : g_entries)
        if (e.name == propertyName) return;

    EnumEntry e;
    e.name         = propertyName;
    e.kind         = PropKind::Bool;
    e.defaultValue = defaultValue ? 1 : 0;
    g_entries.push_back(std::move(e));
    g_anyUnresolved = true;

    spdlog::info("[SER] Registered bool '{}' (default={})",
                 WToU8(propertyName), defaultValue);
}

void ScriptEnumReader::RegisterFloat(const wchar_t* propertyName, float defaultValue)
{
    if (propertyName == nullptr) return;

    for (const auto& e : g_entries)
        if (e.name == propertyName) return;

    EnumEntry e;
    e.name         = propertyName;
    e.kind         = PropKind::Float;
    e.defaultFloat = defaultValue;
    g_entries.push_back(std::move(e));
    g_anyUnresolved = true;

    spdlog::info("[SER] Registered float '{}' (default={})",
                 WToU8(propertyName), defaultValue);
}

void ScriptEnumReader::RegisterPtr(const wchar_t* propertyName)
{
    if (propertyName == nullptr) return;

    for (const auto& e : g_entries)
        if (e.name == propertyName) return;

    EnumEntry e;
    e.name = propertyName;
    e.kind = PropKind::Ptr;
    g_entries.push_back(std::move(e));
    g_anyUnresolved = true;

    spdlog::info("[SER] Registered ptr '{}'", WToU8(propertyName));
}

void ScriptEnumReader::RegisterInt(const wchar_t* propertyName, int32_t defaultValue)
{
    if (propertyName == nullptr) return;

    for (const auto& e : g_entries)
        if (e.name == propertyName) return;

    EnumEntry e;
    e.name       = propertyName;
    e.kind       = PropKind::Int;
    e.defaultInt = defaultValue;
    g_entries.push_back(std::move(e));
    g_anyUnresolved = true;

    spdlog::info("[SER] Registered int '{}' (default={})",
                 WToU8(propertyName), defaultValue);
}

bool ScriptEnumReader::ObjectIsA(void* obj, const wchar_t* className)
{
    if (obj == nullptr || className == nullptr || !IsValidPtr(obj))
        return false;

    EnsureFNameCtor();
    if (g_FName_ctor == nullptr)
        return false;

    static std::vector<std::pair<std::wstring, int>> s_classNames;
    int nameIdx = 0;
    for (const auto& kv : s_classNames)
        if (kv.first == className) { nameIdx = kv.second; break; }
    if (nameIdx == 0)
    {
        g_FName_ctor(&nameIdx, nullptr, className, 1 /* FNAME_Add */);
        if (nameIdx == 0)
            return false;
        s_classNames.emplace_back(className, nameIdx);
    }

    void* klass = *reinterpret_cast<void**>(
        reinterpret_cast<char*>(obj) + kUObjectClassOffset);
    for (int level = 0; IsValidPtr(klass) && level < 24; ++level)
    {
        const int classNameIdx = *reinterpret_cast<int*>(
            reinterpret_cast<char*>(klass) + kUObjectNameOffset);
        if (classNameIdx == nameIdx)
            return true;
        klass = *reinterpret_cast<void**>(
            reinterpret_cast<char*>(klass) + kUFieldSuperFieldOffset);
    }
    return false;
}

void ScriptEnumReader::RegisterVector(const wchar_t* propertyName)
{
    if (propertyName == nullptr) return;

    for (const auto& e : g_entries)
        if (e.name == propertyName) return;

    EnumEntry e;
    e.name = propertyName;
    // Resolution ignores kind; only the offset is used
    e.kind = PropKind::Ptr;
    g_entries.push_back(std::move(e));
    g_anyUnresolved = true;

    spdlog::info("[SER] Registered vector '{}'", WToU8(propertyName));
}

bool ScriptEnumReader::ReadVector(const wchar_t* propertyName, float out[3])
{
    if (propertyName == nullptr || out == nullptr) return false;

    for (const auto& e : g_entries)
    {
        if (e.name != propertyName) continue;

        if (!e.resolved || g_cachedPC == nullptr)
            return false;

        if (!SafeReadBytes(g_cachedPC, e.offset, out, sizeof(float) * 3))
        {
            g_cachedPC = nullptr;
            return false;
        }
        return true;
    }
    return false;
}

int32_t ScriptEnumReader::ReadInt(const wchar_t* propertyName)
{
    if (propertyName == nullptr) return 0;

    for (const auto& e : g_entries)
    {
        if (e.name != propertyName) continue;

        if (!e.resolved || g_cachedPC == nullptr)
            return e.defaultInt;

        int32_t v = e.defaultInt;
        if (!SafeReadBytes(g_cachedPC, e.offset, &v, sizeof(v)))
        {
            g_cachedPC = nullptr;
            return e.defaultInt;
        }
        return v;
    }
    return 0;
}

uint8_t ScriptEnumReader::Read(const wchar_t* propertyName)
{
    if (propertyName == nullptr) return 0;

    for (const auto& e : g_entries)
    {
        if (e.name != propertyName) continue;

        if (!e.resolved || g_cachedPC == nullptr)
            return e.defaultValue;

        uint8_t b = e.defaultValue;
        if (!SafeReadBytes(g_cachedPC, e.offset, &b, sizeof(b)))
        {
            g_cachedPC = nullptr;
            return e.defaultValue;
        }
        return b;
    }
    return 0;
}

bool ScriptEnumReader::ReadBool(const wchar_t* propertyName)
{
    if (propertyName == nullptr) return false;

    for (const auto& e : g_entries)
    {
        if (e.name != propertyName) continue;

        if (!e.resolved || g_cachedPC == nullptr)
            return e.defaultValue != 0;

        uint32_t dword = 0;
        if (!SafeReadBytes(g_cachedPC, e.offset, &dword, sizeof(dword)))
        {
            g_cachedPC = nullptr;
            return e.defaultValue != 0;
        }
        return (dword & e.bitmask) != 0;
    }
    return false;
}

float ScriptEnumReader::ReadFloat(const wchar_t* propertyName)
{
    if (propertyName == nullptr) return 0.0f;

    for (const auto& e : g_entries)
    {
        if (e.name != propertyName) continue;

        if (!e.resolved || g_cachedPC == nullptr)
            return e.defaultFloat;

        float f = e.defaultFloat;
        if (!SafeReadBytes(g_cachedPC, e.offset, &f, sizeof(f)))
        {
            g_cachedPC = nullptr;
            return e.defaultFloat;
        }
        return f;
    }
    return 0.0f;
}

void* ScriptEnumReader::ReadPtr(const wchar_t* propertyName)
{
    if (propertyName == nullptr) return nullptr;

    for (const auto& e : g_entries)
    {
        if (e.name != propertyName) continue;

        if (!e.resolved || g_cachedPC == nullptr)
            return nullptr;

        void* p = nullptr;
        if (!SafeReadBytes(g_cachedPC, e.offset, &p, sizeof(p)))
        {
            g_cachedPC = nullptr;
            return nullptr;
        }
        return IsValidPtr(p) ? p : nullptr;
    }
    return nullptr;
}

void ScriptEnumReader::OnTick(void* playerController)
{
    if (playerController == nullptr) return;

    if (playerController != g_cachedPC)
    {
        g_cachedPC       = playerController;
        g_anyUnresolved  = true;
        g_lastTriedClass = nullptr;
    }

    if (!g_anyUnresolved) return;

    void* uclass = *reinterpret_cast<void* const*>(
        static_cast<const char*>(g_cachedPC) + kUObjectClassOffset);

    if (!IsValidPtr(uclass))
        return;

    if (uclass != g_lastTriedClass)
    {
        g_lastTriedClass = uclass;
        TryResolvePropsAgainstClass(uclass);
    }
}
