#include "stdafx.h"
#include "shadow_zbias.hpp"

#include "wrapper_link.hpp"
#include "script_bool_reader.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"

namespace
{
    constexpr unsigned kUObjNameOffset    = 0x20;
    constexpr unsigned kUObjClassOffset   = 0x24;
    constexpr unsigned kUStructSuperOff   = 0x2c;
    constexpr unsigned kUStructChildren   = 0x38;
    constexpr unsigned kUFieldNextOff     = 0x30;
    constexpr unsigned kUPropOffsetField  = 0x44;

    // *(DareAudio+0xccd0) = viewport, *(viewport+0x34)+0x70 = XLevel, XLevel+0x2c = TArray<AActor*>
    constexpr unsigned kViewportGlobalRVA = 0xccd0;
    constexpr unsigned kViewportField34   = 0x34;
    constexpr unsigned kViewportField70   = 0x70;
    constexpr unsigned kLevelActorsData   = 0x2c;
    constexpr unsigned kLevelActorsCount  = 0x30;

    bool IsValidPtr(const void* p)
    {
        const uintptr_t v = reinterpret_cast<uintptr_t>(p);
        return v >= 0x00010000u && v < 0x80000000u;
    }

    void(__fastcall* g_FNameCtor)(int*, void*, const wchar_t*, int) = nullptr;
    int      g_zbiasFNameIdx = 0;

    void*    g_offsetClass   = nullptr;
    bool     g_haveOffset    = false;
    uint16_t g_zbiasOffset   = 0;

    bool g_resolvedLogged = false;

    void EnsureFNameCtor()
    {
        if (g_FNameCtor != nullptr || g_GameDLLs.Core == nullptr)
            return;
        g_FNameCtor = reinterpret_cast<decltype(g_FNameCtor)>(
            GetProcAddress(g_GameDLLs.Core, "??0FName@@QAE@PBGW4EFindName@@@Z"));
    }

    bool ResolveZbiasOffset(void* actorClass)
    {
        if (g_haveOffset && actorClass == g_offsetClass)
            return true;

        EnsureFNameCtor();
        if (g_FNameCtor == nullptr)
            return false;

        if (g_zbiasFNameIdx == 0)
            g_FNameCtor(&g_zbiasFNameIdx, nullptr, L"Zbias", 1 /* FNAME_Add */);

        for (void* cls = actorClass; IsValidPtr(cls);
             cls = *reinterpret_cast<void**>(reinterpret_cast<char*>(cls) + kUStructSuperOff))
        {
            for (void* child = *reinterpret_cast<void**>(reinterpret_cast<char*>(cls) + kUStructChildren);
                 IsValidPtr(child);
                 child = *reinterpret_cast<void**>(reinterpret_cast<char*>(child) + kUFieldNextOff))
            {
                const int nameIdx = *reinterpret_cast<int*>(
                    reinterpret_cast<char*>(child) + kUObjNameOffset);
                if (nameIdx == g_zbiasFNameIdx)
                {
                    g_zbiasOffset = *reinterpret_cast<uint16_t*>(
                        reinterpret_cast<char*>(child) + kUPropOffsetField);
                    g_offsetClass = actorClass;
                    g_haveOffset  = true;
                    return true;
                }
            }
        }
        return false;
    }

    void* GetXLevel()
    {
        if (g_GameDLLs.DareAudio == nullptr)
            return nullptr;
        const uintptr_t da = reinterpret_cast<uintptr_t>(g_GameDLLs.DareAudio);
        void* viewport = *reinterpret_cast<void**>(da + kViewportGlobalRVA);
        if (!IsValidPtr(viewport)) return nullptr;
        void* a = *reinterpret_cast<void**>(reinterpret_cast<char*>(viewport) + kViewportField34);
        if (!IsValidPtr(a)) return nullptr;
        void* level = *reinterpret_cast<void**>(reinterpret_cast<char*>(a) + kViewportField70);
        return IsValidPtr(level) ? level : nullptr;
    }

    void OnFrame(void* /*playerController*/)
    {
        // The wrapper biases shadows itself; without it the game's own bias prevents z-fighting
        if (!WrapperLink::IsPresent())
            return;

        void* level = GetXLevel();
        if (level == nullptr)
            return;

        const int count = *reinterpret_cast<int*>(reinterpret_cast<char*>(level) + kLevelActorsCount);
        void** actors = *reinterpret_cast<void***>(reinterpret_cast<char*>(level) + kLevelActorsData);
        if (count < 1 || !IsValidPtr(actors))
            return;

        if (!g_haveOffset)
        {
            void* a0 = actors[0]; // LevelInfo
            if (!IsValidPtr(a0))
                return;
            void* cls = *reinterpret_cast<void**>(reinterpret_cast<char*>(a0) + kUObjClassOffset);
            if (!ResolveZbiasOffset(cls))
                return;
            if (!g_resolvedLogged)
            {
                g_resolvedLogged = true;
                spdlog::info("[Zbias] resolved Actor.Zbias offset=0x{:x}; forcing 0.0 on all "
                             "actors (d3d9 wrapper active)", g_zbiasOffset);
            }
        }

        for (int i = 0; i < count; ++i)
        {
            void* act = actors[i];
            if (!IsValidPtr(act))
                continue;
            float* z = reinterpret_cast<float*>(reinterpret_cast<char*>(act) + g_zbiasOffset);
            if (*z != 0.0f)
                *z = 0.0f;
        }
    }
}

void ShadowZbias::Initialize()
{
    ScriptBoolReader::RegisterPerFrameCallback(&OnFrame);
    spdlog::info("[Zbias] Initialized (force Actor.Zbias=0 while d3d9 wrapper present)");
}
