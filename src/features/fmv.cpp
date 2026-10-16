#include "stdafx.h"
#include "fmv.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

#include <d3d8.h>

namespace
{
    constexpr unsigned kDevice              = 0x4684; // UD3DRenderDevice, IDirect3DDevice8*
    constexpr unsigned kCanvasViewport      = 0x90;   // UCanvas::Viewport
    constexpr unsigned kCanvasBink          = 0x98;   // HBINK, Width at +0x00, Height at +0x04
    constexpr unsigned kCanvasVideoOnScreen = 0xC8;   // set by StartVideo for the back-buffer path
    constexpr unsigned kCanvasVideoTexture  = 0xB0;   // texture path playback texture, 256x256 from StartVideo
    constexpr unsigned kViewportSizeX       = 0x7C;
    constexpr unsigned kViewportSizeY       = 0x80;
    constexpr unsigned kFullScreenVideo     = 0x5D58; // UD3DRenderDevice, FullScreenVideo ini flag
    constexpr unsigned kLastVideoFrame      = 0x5D54;
    constexpr int      kStockVideoWidth     = 640;
    constexpr int      kStockTextureSize    = 256;

    // BinkCopyToBuffer(bink, dest, pitch, destheight, destx, desty, flags), hooked on the call
    constexpr unsigned kArgDestX = 0x10;
    constexpr unsigned kArgDestY = 0x14;

    bool FrameRect(char* canvas, RECT& rect)
    {
        char* viewport = *reinterpret_cast<char**>(canvas + kCanvasViewport);
        const int* bink = *reinterpret_cast<int**>(canvas + kCanvasBink);
        if (viewport == nullptr || bink == nullptr || bink[0] <= 0 || bink[1] <= 0)
            return false;
        const int width  = *reinterpret_cast<int*>(viewport + kViewportSizeX);
        const int height = *reinterpret_cast<int*>(viewport + kViewportSizeY);
        rect.left   = (std::max)(0, (width - bink[0]) / 2);
        rect.top    = (std::max)(0, (height - bink[1]) / 2);
        rect.right  = rect.left + (std::min)(bink[0], width);
        rect.bottom = rect.top + (std::min)(bink[1], height);
        return true;
    }

    // StartVideo centers in pixels for a 640x480 mode, then DisplayVideo scales that by SizeX/640 and SizeY/480.
    // Without the mode switch the copy lands outside the render target.
    void CentreBackBufferVideo(SafetyHookContext& ctx)
    {
        RECT rect;
        if (!FrameRect(reinterpret_cast<char*>(ctx.esi), rect))
            return;
        *reinterpret_cast<int*>(ctx.esp + kArgDestX) = rect.left;
        *reinterpret_cast<int*>(ctx.esp + kArgDestY) = rect.top;
    }

    struct Vertex
    {
        float x, y, z, rhw, u, v;
    };

    void SetDrawState(IDirect3DDevice8* device, UINT width, UINT height)
    {
        const D3DVIEWPORT8 viewport = { 0, 0, width, height, 0.0f, 1.0f };
        device->SetViewport(&viewport);
        device->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
        device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        device->SetRenderState(D3DRS_STENCILENABLE, FALSE);
        device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        device->SetRenderState(D3DRS_LIGHTING, FALSE);
        device->SetRenderState(D3DRS_FOGENABLE, FALSE);
        device->SetRenderState(D3DRS_COLORWRITEENABLE, 0xF);
        device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        device->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
        device->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
        device->SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
        device->SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
        device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
        device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
        device->SetTextureStageState(0, D3DTSS_MIPFILTER, D3DTEXF_NONE);
        device->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
        device->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        device->SetPixelShader(0);
        device->SetVertexShader(D3DFVF_XYZRHW | D3DFVF_TEX1);
    }

    // The frame texture is created per frame: a DEFAULT-pool object alive across the game's Reset makes it fail
    void StretchFrame(IDirect3DDevice8* device, char* canvas)
    {
        RECT source;
        if (!FrameRect(canvas, source) || device->TestCooperativeLevel() != D3D_OK)
            return;

        IDirect3DSurface8* target = nullptr;
        IDirect3DTexture8* frame = nullptr;
        IDirect3DSurface8* frameSurface = nullptr;
        D3DSURFACE_DESC desc = {};
        const UINT frameW = source.right - source.left;
        const UINT frameH = source.bottom - source.top;
        const POINT origin = { 0, 0 };

        // Windowed, the back buffer is desktop sized and only the viewport's corner of it is presented
        const char* viewport = *reinterpret_cast<char**>(canvas + kCanvasViewport);
        const UINT areaW = static_cast<UINT>(*reinterpret_cast<const int*>(viewport + kViewportSizeX));
        const UINT areaH = static_cast<UINT>(*reinterpret_cast<const int*>(viewport + kViewportSizeY));

        if (SUCCEEDED(device->GetRenderTarget(&target)) && SUCCEEDED(target->GetDesc(&desc)) &&
            SUCCEEDED(device->CreateTexture(frameW, frameH, 1, D3DUSAGE_RENDERTARGET, desc.Format, D3DPOOL_DEFAULT, &frame)) &&
            SUCCEEDED(frame->GetSurfaceLevel(0, &frameSurface)) &&
            SUCCEEDED(device->CopyRects(target, &source, 1, frameSurface, &origin)))
        {
            const UINT width  = (std::min)(areaW, desc.Width);
            const UINT height = (std::min)(areaH, desc.Height);
            float drawW = static_cast<float>(height) * frameW / frameH;
            float drawH = static_cast<float>(height);
            if (drawW > width)
            {
                drawW = static_cast<float>(width);
                drawH = drawW * frameH / frameW;
            }
            const float x0 = (width - drawW) * 0.5f - 0.5f;
            const float y0 = (height - drawH) * 0.5f - 0.5f;
            const Vertex quad[4] =
            {
                { x0,         y0,         0.0f, 1.0f, 0.0f, 0.0f },
                { x0 + drawW, y0,         0.0f, 1.0f, 1.0f, 0.0f },
                { x0,         y0 + drawH, 0.0f, 1.0f, 0.0f, 1.0f },
                { x0 + drawW, y0 + drawH, 0.0f, 1.0f, 1.0f, 1.0f },
            };

            DWORD stateBlock = 0;
            if (FAILED(device->CreateStateBlock(D3DSBT_ALL, &stateBlock)))
                stateBlock = 0;

            SetDrawState(device, width, height);
            device->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_XRGB(0, 0, 0), 1.0f, 0);
            device->SetTexture(0, frame);
            device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(Vertex));
            device->SetTexture(0, nullptr);

            if (stateBlock != 0)
            {
                device->ApplyStateBlock(stateBlock);
                device->DeleteStateBlock(stateBlock);
            }
        }

        if (frameSurface) frameSurface->Release();
        if (frame) frame->Release();
        if (target) target->Release();
    }

    // Videos that are not 640 wide (gadget screens, replacement hi-res cutscenes) take the texture path
    using PrepareTextureFn = void*(__thiscall*)(void* renderDevice, int width, int height);
    using BinkCopyToBufferFn = int(__stdcall*)(void* bink, void* dest, int pitch, unsigned height, unsigned x,
                                               unsigned y, unsigned flags);
    PrepareTextureFn   g_PrepareTexture   = nullptr;
    BinkCopyToBufferFn g_BinkCopyToBuffer = nullptr;

    char*              g_LargeVideoCanvas = nullptr; // canvas whose playback texture was replaced
    bool               g_FullscreenTextureVideo = false;
    IDirect3DTexture8* g_Frame       = nullptr;
    IDirect3DDevice8*  g_FrameDevice = nullptr;
    int                g_FrameW      = 0;
    int                g_FrameH      = 0;

    int NextPow2(int v)
    {
        int r = 1;
        while (r < v)
            r <<= 1;
        return r;
    }

    void ReleaseFrame()
    {
        if (g_Frame != nullptr)
            g_Frame->Release();
        g_Frame = nullptr;
        g_FrameDevice = nullptr;
        g_FrameW = g_FrameH = 0;
    }

    // Decodes the current frame again into a frame-sized texture and draws it aspect-fit over the viewport
    void DrawTextureVideo(IDirect3DDevice8* device, char* canvas)
    {
        void* bink = *reinterpret_cast<void**>(canvas + kCanvasBink);
        char* viewport = *reinterpret_cast<char**>(canvas + kCanvasViewport);
        if (bink == nullptr || viewport == nullptr || g_BinkCopyToBuffer == nullptr || device->TestCooperativeLevel() != D3D_OK)
            return;
        const int frameW = static_cast<const int*>(bink)[0];
        const int frameH = static_cast<const int*>(bink)[1];
        const int areaW = *reinterpret_cast<int*>(viewport + kViewportSizeX);
        const int areaH = *reinterpret_cast<int*>(viewport + kViewportSizeY);
        if (frameW <= 0 || frameH <= 0 || areaW <= 0 || areaH <= 0)
            return;

        if (g_Frame == nullptr || g_FrameDevice != device || g_FrameW != frameW || g_FrameH != frameH)
        {
            ReleaseFrame();
            if (FAILED(device->CreateTexture(frameW, frameH, 1, 0, D3DFMT_X8R8G8B8, D3DPOOL_MANAGED, &g_Frame)))
            {
                g_Frame = nullptr;
                return;
            }
            g_FrameDevice = device;
            g_FrameW = frameW;
            g_FrameH = frameH;
        }

        D3DLOCKED_RECT locked;
        if (FAILED(g_Frame->LockRect(0, &locked, nullptr, 0)))
            return;
        g_BinkCopyToBuffer(bink, locked.pBits, locked.Pitch, static_cast<unsigned>(frameH), 0, 0, 0x80000005u);
        g_Frame->UnlockRect(0);

        float drawW = static_cast<float>(areaH) * frameW / frameH;
        float drawH = static_cast<float>(areaH);
        if (drawW > areaW)
        {
            drawW = static_cast<float>(areaW);
            drawH = drawW * frameH / frameW;
        }
        const float x0 = (areaW - drawW) * 0.5f - 0.5f;
        const float y0 = (areaH - drawH) * 0.5f - 0.5f;
        const Vertex quad[4] =
        {
            { x0,         y0,         0.0f, 1.0f, 0.0f, 0.0f },
            { x0 + drawW, y0,         0.0f, 1.0f, 1.0f, 0.0f },
            { x0,         y0 + drawH, 0.0f, 1.0f, 0.0f, 1.0f },
            { x0 + drawW, y0 + drawH, 0.0f, 1.0f, 1.0f, 1.0f },
        };

        DWORD stateBlock = 0;
        if (FAILED(device->CreateStateBlock(D3DSBT_ALL, &stateBlock)))
            stateBlock = 0;
        SetDrawState(device, areaW, areaH);
        device->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_XRGB(0, 0, 0), 1.0f, 0);
        device->SetTexture(0, g_Frame);
        device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(Vertex));
        device->SetTexture(0, nullptr);
        if (stateBlock != 0)
        {
            device->ApplyStateBlock(stateBlock);
            device->DeleteStateBlock(stateBlock);
        }
    }

    // The stock 256x256 playback texture is reused for every texture-path video and a larger frame overruns it
    safetyhook::InlineHook g_StartVideoHook{};
    void __fastcall StartVideo_Hook(char* renderDevice, void* /*edx*/, char* canvas, int posX, int posY, int centred)
    {
        g_FullscreenTextureVideo = false;
        const int* bink = *reinterpret_cast<int**>(canvas + kCanvasBink);
        if (bink != nullptr && bink[0] > 0 && bink[1] > 0 && bink[0] != kStockVideoWidth
            && *reinterpret_cast<int*>(renderDevice + kFullScreenVideo) == 0)
        {
            // Gadget screens play at their HUD position, cutscenes at 0,0
            g_FullscreenTextureVideo = posX == 0 && posY == 0;

            if ((bink[0] > kStockTextureSize || bink[1] > kStockTextureSize) && g_PrepareTexture != nullptr
                && g_LargeVideoCanvas == nullptr)
            {
                if (void* texture = g_PrepareTexture(renderDevice, NextPow2(bink[0]), NextPow2(bink[1])))
                {
                    g_LargeVideoCanvas = canvas;
                    *reinterpret_cast<void**>(canvas + kCanvasVideoTexture) = texture;
                    *reinterpret_cast<int*>(renderDevice + kLastVideoFrame) = 0;
                }
            }
        }
        g_StartVideoHook.thiscall<void>(renderDevice, canvas, posX, posY, centred);
    }

    safetyhook::InlineHook g_CloseVideoHook{};
    void __fastcall CloseVideo_Hook(char* renderDevice, void* /*edx*/, char* canvas)
    {
        g_CloseVideoHook.thiscall<void>(renderDevice, canvas);
        // Null rather than the old one, which nothing referenced while swapped out: the next StartVideo makes a stock one
        if (canvas == g_LargeVideoCanvas)
        {
            *reinterpret_cast<void**>(canvas + kCanvasVideoTexture) = nullptr;
            g_LargeVideoCanvas = nullptr;
        }
        g_FullscreenTextureVideo = false;
        ReleaseFrame();
    }

    safetyhook::InlineHook g_DisplayVideoHook{};
    void __fastcall DisplayVideo_Hook(char* renderDevice, void* /*edx*/, char* canvas, void* param)
    {
        g_DisplayVideoHook.thiscall<void>(renderDevice, canvas, param);

        auto* device = *reinterpret_cast<IDirect3DDevice8**>(renderDevice + kDevice);
        if (device == nullptr)
            return;
        if (*reinterpret_cast<int*>(canvas + kCanvasVideoOnScreen) != 0)
            StretchFrame(device, canvas);
        else if (g_FullscreenTextureVideo)
            DrawTextureVideo(device, canvas);
    }
}

// Each video mode switch is a full device rebuild (a white flash in borderless/windowed), so they are removed
void FMV::Initialize()
{
    struct Site { const char* pattern; const char* name; };
    constexpr Site sites[] =
    {
        { "3B F7 0F 84 ? ? ? ? 66 39 3D ? ? ? ? 74 ? 68",          "Intro videos SETRES restore" },
        { "85 F6 0F 84 ? ? ? ? 8B 0D ? ? ? ? 8B 41 30 8D 71 30",   "Ending video SETRES 640x480" },
        { "85 F6 0F 84 ? ? ? ? 66 83 3D ? ? ? ? 00 74 ? 68",       "Credits SETRES restore" },
    };

    int patched = 0;
    for (const Site& site : sites)
    {
        // JZ rel32 -> NOP + JMP rel32, same target
        if (uint8_t* result = Memory::PatternScan(g_GameDLLs.Engine, site.pattern, site.name))
        {
            Memory::PatchBytes(reinterpret_cast<uintptr_t>(result + 2), "\x90\xE9", 2);
            ++patched;
        }
    }
    spdlog::log(patched == 3 ? spdlog::level::info : spdlog::level::warn, "[FMV] Engine video SETRES removed ({}/3)", patched);
}

void FMV::InitD3DDrvHooks()
{
    if (g_GameDLLs.D3DDrv == nullptr)
        return;

    // StartVideo: never switch to 640x480, so RestoreResAfterVideo has nothing to restore either
    if (uint8_t* result = Memory::PatternScan(g_GameDLLs.D3DDrv, "75 0C 81 B9 80 00 00 00 E0 01 00 00 74 ? 89 87 48 5D 00 00", "StartVideo SetRes 640x480"))
    {
        Memory::PatchBytes(reinterpret_cast<uintptr_t>(result), "\x90\x90", 2);
        Memory::PatchBytes(reinterpret_cast<uintptr_t>(result + 12), "\xEB", 1);
    }

    int hooks = 0;
    if (uint8_t* result = Memory::PatternScan(g_GameDLLs.D3DDrv, "FF 15 ? ? ? ? 85 C0 74 ? 8B 96 98 00 00 00 52", "Back buffer video copy"))
    {
        static SafetyHookMid VideoCopyMidHook{};
        VideoCopyMidHook = safetyhook::create_mid(result, &CentreBackBufferVideo);
        hooks += VideoCopyMidHook ? 1 : 0;
    }
    if (uint8_t* result = Memory::PatternScan(g_GameDLLs.D3DDrv, "FF 15 ? ? ? ? 85 C0 75 ? 8B 44 24 ? 50 8B 08 FF 51 28", "Back buffer video copy loop"))
    {
        static SafetyHookMid VideoCopyLoopMidHook{};
        VideoCopyLoopMidHook = safetyhook::create_mid(result, &CentreBackBufferVideo);
        hooks += VideoCopyLoopMidHook ? 1 : 0;
    }
    if (void* fn = reinterpret_cast<void*>(
            GetProcAddress(g_GameDLLs.D3DDrv, "?DisplayVideo@UD3DRenderDevice@@UAEXPAVUCanvas@@PAX@Z")))
    {
        g_DisplayVideoHook = safetyhook::create_inline(fn, &DisplayVideo_Hook);
        hooks += g_DisplayVideoHook ? 1 : 0;
    }

    g_PrepareTexture = reinterpret_cast<PrepareTextureFn>(
        GetProcAddress(g_GameDLLs.D3DDrv, "?PrepareTexture@UD3DRenderDevice@@QAEPAVUTexture@@HH@Z"));
    if (HMODULE bink = GetModuleHandleW(L"binkw32.dll"))
        g_BinkCopyToBuffer = reinterpret_cast<BinkCopyToBufferFn>(GetProcAddress(bink, "_BinkCopyToBuffer@28"));
    if (void* fn = reinterpret_cast<void*>(
            GetProcAddress(g_GameDLLs.D3DDrv, "?StartVideo@UD3DRenderDevice@@UAEXPAVUCanvas@@HHH@Z")))
    {
        g_StartVideoHook = safetyhook::create_inline(fn, &StartVideo_Hook);
        hooks += g_StartVideoHook ? 1 : 0;
    }
    if (void* fn = reinterpret_cast<void*>(
            GetProcAddress(g_GameDLLs.D3DDrv, "?CloseVideo@UD3DRenderDevice@@UAEXPAVUCanvas@@@Z")))
    {
        g_CloseVideoHook = safetyhook::create_inline(fn, &CloseVideo_Hook);
        hooks += g_CloseVideoHook ? 1 : 0;
    }

    const bool ok = hooks == 5 && g_PrepareTexture != nullptr && g_BinkCopyToBuffer != nullptr;
    spdlog::log(ok ? spdlog::level::info : spdlog::level::warn, "[FMV] Initialized ({}/5 hooks, PrepareTexture={}, BinkCopyToBuffer={})",
                hooks, g_PrepareTexture != nullptr, g_BinkCopyToBuffer != nullptr);
}
