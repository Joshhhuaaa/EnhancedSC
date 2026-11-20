#include "stdafx.h"
#include "clean_exit.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    using RequestExitFn = void(__cdecl*)(int force);
    RequestExitFn g_RequestExit = nullptr;
    bool g_ExitRequested = false;

    void RequestExit()
    {
        if (!g_ExitRequested)
            spdlog::info("[CleanExit] exit requested");
        g_ExitRequested = true;
        g_RequestExit(0);
    }

    // The blocking video loop (intro and map-load videos) only polls GetAsyncKeyState between frames, so
    // nothing is pumped and a close waits for the video to end. Returning nonzero takes the stock skip path.
    safetyhook::InlineHook g_VideoSkipHook{};
    int __cdecl VideoSkip_Hook(void* viewport)
    {
        MSG msg;
        while (!g_ExitRequested && PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
            {
                g_ExitRequested = true;
                PostQuitMessage(static_cast<int>(msg.wParam));
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        return g_ExitRequested ? 1 : g_VideoSkipHook.ccall<int>(viewport);
    }
}

// Stock ViewportWndProc eats WM_SYSKEYDOWN as input, so Alt+F4 never becomes SC_CLOSE, and WM_CLOSE goes to
// DefWindowProc, which destroys the window while the device and viewport are still in use
//
// SC_CLOSE is sent directly to the minimized fullscreen window, where DefWindowProc drops it (when using Close window from the taskbar)
bool CleanExit::OnViewportMessage(UINT msg, WPARAM wParam)
{
    if (g_RequestExit == nullptr || !((msg == WM_SYSKEYDOWN && wParam == VK_F4) || msg == WM_CLOSE
                                      || (msg == WM_SYSCOMMAND && (wParam & 0xFFF0) == SC_CLOSE)))
        return false;
    RequestExit();
    return true;
}

void CleanExit::Initialize()
{
    if (g_GameDLLs.Core != nullptr)
        g_RequestExit = reinterpret_cast<RequestExitFn>(GetProcAddress(g_GameDLLs.Core, "?appRequestExit@@YAXH@Z"));

    if (g_GameDLLs.Engine != nullptr)
    {
        if (uint8_t* fn = Memory::PatternScan(g_GameDLLs.Engine,
                "56 8B 74 24 08 8B 46 60 85 C0 0F 84 ? ? ? ? A1 ? ? ? ? 57 85 C0 BF 01 00 00 00", "Video skip check"))
            g_VideoSkipHook = safetyhook::create_inline(fn, &VideoSkip_Hook);
    }

    spdlog::log(g_RequestExit && g_VideoSkipHook ? spdlog::level::info : spdlog::level::warn,
                "[CleanExit] Initialized (appRequestExit={}, video skip hook={})",
                g_RequestExit ? "found" : "MISSING", g_VideoSkipHook ? "installed" : "FAILED");
}
