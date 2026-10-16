#include "stdafx.h"
#include "shadow_resolution.hpp"

#include "resolution.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"

#include <d3d8.h>
#include <safetyhook.hpp>

// Video menu Shadow Resolution level 3 (Very High) makes the shadow buffer 4096 square; higher saved levels count as 3.
// The stock getters know 0-2 and give 1024x512 for anything higher. SetRes creates the buffer from them and
// the scene render reads them every frame for its half-texel offset, so the size is fixed when SetRes asks and every
// other call gets the size that was actually created.
namespace
{
    constexpr unsigned kShadowResolution = 0x2D;   // UEPCGameOptions::ShadowResolution
    constexpr unsigned kDirect3DDevice   = 0x4684; // UD3DRenderDevice, IDirect3DDevice8*
    constexpr unsigned kShadowDepth      = 0x5D78; // UD3DRenderDevice, IDirect3DTexture8*
    constexpr int      kFirstLevel       = 3;
    constexpr int      kLastLevel        = 3;
    constexpr int      kFirstSize        = 4096;
    constexpr int      kMinFallback      = 2048;

    void**           g_GameOptions = nullptr;
    SafetyHookInline g_GetWidth{};
    SafetyHookInline g_GetHeight{};
    SafetyHookInline g_CreateTexture{};

    int g_Width         = 0;  // as created, 0 until the first SetRes
    int g_Height        = 0;
    int g_Fallback      = 0;  // largest size creatable at g_FallbackLevel
    int g_FallbackLevel = -1;

    int Level()
    {
        if (g_GameOptions == nullptr || *g_GameOptions == nullptr)
            return 0;
        return *(static_cast<uint8_t*>(*g_GameOptions) + kShadowResolution);
    }

    int MaxTextureSize(uint8_t* renderDevice)
    {
        auto device = *reinterpret_cast<IDirect3DDevice8**>(renderDevice + kDirect3DDevice);
        D3DCAPS8 caps{};
        if (device == nullptr || FAILED(device->GetDeviceCaps(&caps)))
            return kFirstSize;
        return static_cast<int>(std::min(caps.MaxTextureWidth, caps.MaxTextureHeight));
    }

    void Update(uint8_t* renderDevice)
    {
        const int level = Level();
        int width, height;
        if (level >= kFirstLevel)
        {
            int size = kFirstSize << (std::min(level, kLastLevel) - kFirstLevel);
            size = std::min(size, MaxTextureSize(renderDevice));
            if (g_FallbackLevel == level && g_Fallback != 0)
                size = std::min(size, g_Fallback);
            width = height = size;
        }
        else
        {
            width = g_GetWidth.thiscall<int>(renderDevice);
            height = g_GetHeight.thiscall<int>(renderDevice);
        }

        if (width != g_Width || height != g_Height)
            spdlog::info("[ShadowResolution] level {}: shadow buffer {}x{}", level, width, height);
        g_Width = width;
        g_Height = height;
    }

    int __fastcall GetWidth_Hook(uint8_t* renderDevice, void*)
    {
        if (Resolution::InSetRes() || g_Width == 0)
            Update(renderDevice);
        return g_Width;
    }

    int __fastcall GetHeight_Hook(uint8_t* renderDevice, void*)
    {
        if (Resolution::InSetRes() || g_Height == 0)
            Update(renderDevice);
        return g_Height;
    }

    // SetRes does not check the result: a missing buffer is dereferenced. Halve and recreate the pair instead.
    int __fastcall CreateTexture_Hook(uint8_t* renderDevice, void*, int width, int height, int levels, DWORD usage,
                                      D3DFORMAT format, IDirect3DTexture8** texture)
    {
        int ok = g_CreateTexture.thiscall<int>(renderDevice, width, height, levels, usage, format, texture);
        if (ok || !Resolution::InSetRes() || Level() < kFirstLevel || width != g_Width || height != g_Height)
            return ok;

        auto depth = reinterpret_cast<IDirect3DTexture8**>(renderDevice + kShadowDepth);
        while (!ok && g_Width / 2 >= kMinFallback)
        {
            g_Fallback = g_Width / 2;
            g_FallbackLevel = Level();
            spdlog::warn("[ShadowResolution] {}x{} could not be created, trying {}", g_Width, g_Height, g_Fallback);
            g_Width = g_Height = g_Fallback;

            // The color target is created after the depth, which then has to shrink with it
            if (texture != depth)
            {
                if (*depth != nullptr)
                    (*depth)->Release();
                *depth = nullptr;
                if (!g_CreateTexture.thiscall<int>(renderDevice, g_Width, g_Height, 1, D3DUSAGE_DEPTHSTENCIL, D3DFMT_D24S8, depth))
                    continue;
            }
            ok = g_CreateTexture.thiscall<int>(renderDevice, g_Width, g_Height, levels, usage, format, texture);
        }
        return ok;
    }
}

void ShadowResolution::InitD3DDrvHooks()
{
    if (g_GameDLLs.D3DDrv == nullptr || g_GameDLLs.Engine == nullptr)
        return;

    g_GameOptions = reinterpret_cast<void**>(GetProcAddress(g_GameDLLs.Engine, "?GGameOptions@@3PAVUEPCGameOptions@@A"));
    void* getWidth = reinterpret_cast<void*>(GetProcAddress(g_GameDLLs.D3DDrv, "?GetShadowBufferResolutionWidth@UD3DRenderDevice@@UAEHXZ"));
    void* getHeight = reinterpret_cast<void*>(GetProcAddress(g_GameDLLs.D3DDrv, "?GetShadowBufferResolutionHeight@UD3DRenderDevice@@UAEHXZ"));
    void* create = reinterpret_cast<void*>(GetProcAddress(g_GameDLLs.D3DDrv,
        "?CreateTextureDefaultPoolHelper@UD3DRenderDevice@@QAEHHHHKW4_D3DFORMAT@@PAPAUIDirect3DTexture8@@@Z"));
    if (g_GameOptions == nullptr || getWidth == nullptr || getHeight == nullptr || create == nullptr)
    {
        spdlog::warn("[ShadowResolution] exports not found, Very High stays 1024x512");
        return;
    }

    g_GetWidth = safetyhook::create_inline(getWidth, &GetWidth_Hook);
    g_GetHeight = safetyhook::create_inline(getHeight, &GetHeight_Hook);
    if (!g_GetWidth || !g_GetHeight)
    {
        g_GetWidth = {};
        g_GetHeight = {};
        spdlog::warn("[ShadowResolution] getter hooks FAILED, Very High stays 1024x512");
        return;
    }
    g_CreateTexture = safetyhook::create_inline(create, &CreateTexture_Hook);
    spdlog::log(g_CreateTexture ? spdlog::level::info : spdlog::level::warn,
        "[ShadowResolution] Very High = 4096 (creation fallback {})", g_CreateTexture ? "installed" : "FAILED");
}
