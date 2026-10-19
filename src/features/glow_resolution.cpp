#include "stdafx.h"
#include "glow_resolution.hpp"

#include "wrapper_link.hpp"
#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

#include <d3d8.h>

// The wrapper rebuilds the EGlow chain on a grid that follows the screen width. Each GlowPostProcessing and
// NightVisionPostProcessing hands it the target to blur and the stock sum to stand in for when the game composites it.
namespace
{
    constexpr bool bGlowResolution = true;

    constexpr unsigned kRenderDevice  = 0x04; // FD3DRenderInterface, UD3DRenderDevice*
    constexpr unsigned kCachedTexture = 0x2C; // FD3DTexture, IDirect3DTexture8*
    constexpr unsigned kGetGlowRenderTarget         = 0xE0 / 4; // FRenderInterface vtable
    constexpr unsigned kGetNightVisionRenderTarget  = 0xE4 / 4;
    constexpr unsigned kGetIntermediateRenderTarget = 0xEC / 4;
    constexpr int      kSumTarget = 3;            // the 256 intermediate target receives the stock sum

    using GetCachedResourceFn = uint8_t*(__thiscall*)(uint8_t* renderDevice, uint32_t idLow, uint32_t idHigh);
    using GetCacheIdFn        = uint64_t(__thiscall*)(void* resource);
    using SetGlowChainFn      = void(WINAPI*)(IDirect3DTexture8* source, IDirect3DTexture8* sum);

    SafetyHookInline    g_GlowPostProcessing{};
    SafetyHookInline    g_NightVisionPostProcessing{};
    GetCachedResourceFn g_GetCachedResource = nullptr;
    SetGlowChainFn      g_SetGlowChain      = nullptr;
    SetGlowChainFn      g_SetNightVisionChain = nullptr;
    bool                g_WrapperChecked    = false;

    // Null until the target has been drawn to once
    IDirect3DTexture8* TextureOf(uint8_t* renderDevice, void* target)
    {
        if (target == nullptr)
            return nullptr;
        const auto getCacheId = reinterpret_cast<GetCacheIdFn>((*reinterpret_cast<void***>(target))[0]);
        const uint64_t id = getCacheId(target);
        uint8_t* cached = g_GetCachedResource(renderDevice, static_cast<uint32_t>(id), static_cast<uint32_t>(id >> 32));
        return cached != nullptr ? *reinterpret_cast<IDirect3DTexture8**>(cached + kCachedTexture) : nullptr;
    }

    void ResolveWrapper()
    {
        if (g_WrapperChecked || GetModuleHandleA("d3d8.dll") == nullptr)
            return;

        g_WrapperChecked = true;
        if (WrapperLink::HasFeature(SC_FEAT_GLOW))
        {
            g_SetGlowChain = reinterpret_cast<SetGlowChainFn>(WrapperLink::GetProc("SC_SetGlowChain"));
            g_SetNightVisionChain = reinterpret_cast<SetGlowChainFn>(WrapperLink::GetProc("SC_SetNightVisionChain"));
        }
        spdlog::log(g_SetGlowChain ? spdlog::level::info : spdlog::level::warn, "[GlowResolution] {}",
            g_SetGlowChain ? "the glow chain follows the screen width" : "wrapper has no SC_SetGlowChain, the glow chain stays 256");
        spdlog::log(g_SetNightVisionChain ? spdlog::level::info : spdlog::level::warn, "[GlowResolution] {}",
            g_SetNightVisionChain ? "the night vision glow chain follows the screen width" : "wrapper has no SC_SetNightVisionChain, the night vision glow chain stays 256");
    }

    bool ArmChain(SetGlowChainFn setChain, uint8_t* renderInterface, unsigned getSource)
    {
        ResolveWrapper();
        if (setChain == nullptr)
            return false;

        uint8_t* renderDevice = *reinterpret_cast<uint8_t**>(renderInterface + kRenderDevice);
        void** vtable = *reinterpret_cast<void***>(renderInterface);
        void* target = reinterpret_cast<void*(__thiscall*)(uint8_t*)>(vtable[getSource])(renderInterface);
        void* intermediate = reinterpret_cast<void*(__thiscall*)(uint8_t*, int)>(vtable[kGetIntermediateRenderTarget])(renderInterface, kSumTarget);
        IDirect3DTexture8* source = TextureOf(renderDevice, target);
        IDirect3DTexture8* sum = TextureOf(renderDevice, intermediate);
        if (source == nullptr || sum == nullptr)
            return false;
        setChain(source, sum);
        return true;
    }

    void __fastcall GlowPostProcessing_Hook(uint8_t* renderInterface, void*, int width, int height)
    {
        const bool armed = ArmChain(g_SetGlowChain, renderInterface, kGetGlowRenderTarget);
        g_GlowPostProcessing.thiscall<void>(renderInterface, width, height);
        if (armed)
            g_SetGlowChain(nullptr, nullptr);
    }

    void __fastcall NightVisionPostProcessing_Hook(uint8_t* renderInterface, void*, int width, int height)
    {
        const bool armed = ArmChain(g_SetNightVisionChain, renderInterface, kGetNightVisionRenderTarget);
        g_NightVisionPostProcessing.thiscall<void>(renderInterface, width, height);
        if (armed)
            g_SetNightVisionChain(nullptr, nullptr);
    }
}

void GlowResolution::InitD3DDrvHooks()
{
    if (!bGlowResolution || g_GameDLLs.D3DDrv == nullptr)
        return;

    uint8_t* glowPost = Memory::PatternScan(g_GameDLLs.D3DDrv,
        "81 EC 58 0C 00 00 53 55 56 57 8B E9 C7 44 24 10 00 00 00 00 BF ? ? ? ? 83 3F 00 75 78 6A 00 8D 4C 24 18",
        "GlowPostProcessing");
    uint8_t* getCached = Memory::PatternScan(g_GameDLLs.D3DDrv,
        "53 8B 5C 24 08 56 57 8B 7C 24 14 8B F1 57 53 E8 ? ? ? ? 8B 84 86 C4 00 00 00 83 C4 08",
        "GetCachedResource");
    if (glowPost == nullptr || getCached == nullptr)
    {
        spdlog::warn("[GlowResolution] D3DDrv patterns not found, the glow chain stays 256");
        return;
    }

    g_GetCachedResource = reinterpret_cast<GetCachedResourceFn>(getCached);
    g_GlowPostProcessing = safetyhook::create_inline(glowPost, &GlowPostProcessing_Hook);
    spdlog::log(g_GlowPostProcessing ? spdlog::level::info : spdlog::level::warn,
        "[GlowResolution] GlowPostProcessing hook {}", g_GlowPostProcessing ? "installed" : "FAILED");

    uint8_t* nightPost = Memory::PatternScan(g_GameDLLs.D3DDrv,
        "81 EC B8 0C 00 00 53 55 56 BE ? ? ? ? 57 8B E9 C7 44 24 10 00 00 00 00 89 74 24 14 BB 01 00 00 00",
        "NightVisionPostProcessing");
    if (nightPost == nullptr)
    {
        spdlog::warn("[GlowResolution] NightVisionPostProcessing pattern not found, the night vision glow chain stays 256");
        return;
    }
    g_NightVisionPostProcessing = safetyhook::create_inline(nightPost, &NightVisionPostProcessing_Hook);
    spdlog::log(g_NightVisionPostProcessing ? spdlog::level::info : spdlog::level::warn,
        "[GlowResolution] NightVisionPostProcessing hook {}", g_NightVisionPostProcessing ? "installed" : "FAILED");
}
