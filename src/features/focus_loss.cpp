#include "stdafx.h"
#include "focus_loss.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <intrin.h>
#pragma intrinsic(_ReturnAddress)

namespace
{
    constexpr DWORD kPollMs = 100;

    bool          g_muted        = false;
    HWND volatile g_viewportWnd   = nullptr; // WinDrv's window, learned from its first hooked call
    volatile bool g_wasForeground = false;   // set once that window has been foreground

    bool GameIsForeground()
    {
        HWND fg = GetForegroundWindow();
        if (fg == nullptr)
            return false;
        DWORD pid = 0;
        GetWindowThreadProcessId(fg, &pid);
        return pid == GetCurrentProcessId();
    }

    // The process session covers DARE, Bink and EAX. Opened per call to follow default-device changes.
    bool ApplyMute(bool mute)
    {
        IMMDeviceEnumerator* enumerator = nullptr;
        IMMDevice*           device     = nullptr;
        IAudioSessionManager* manager   = nullptr;
        ISimpleAudioVolume*  volume     = nullptr;

        HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                      __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&enumerator));
        if (SUCCEEDED(hr))
            hr = enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &device);
        if (SUCCEEDED(hr))
            hr = device->Activate(__uuidof(IAudioSessionManager), CLSCTX_ALL, nullptr,
                                  reinterpret_cast<void**>(&manager));
        if (SUCCEEDED(hr))
            hr = manager->GetSimpleAudioVolume(nullptr, FALSE, &volume);
        if (SUCCEEDED(hr))
            hr = volume->SetMute(mute ? TRUE : FALSE, nullptr);

        if (volume)     volume->Release();
        if (manager)    manager->Release();
        if (device)     device->Release();
        if (enumerator) enumerator->Release();

        if (FAILED(hr))
            spdlog::warn("[FocusLoss] SetMute({}) failed: 0x{:08x}", mute, static_cast<unsigned long>(hr));
        return SUCCEEDED(hr);
    }

    DWORD WINAPI PollThread(void*)
    {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        for (;;)
        {
            const bool focused = GameIsForeground();
            if (focused && g_viewportWnd != nullptr && GetForegroundWindow() == g_viewportWnd)
                g_wasForeground = true;
            if (focused == g_muted)
            {
                spdlog::info("[FocusLoss] {}", focused ? "focus gained - unmuting" : "focus lost - muting");
                if (ApplyMute(!focused))
                    g_muted = !focused;
            }
            Sleep(kPollMs);
        }
    }

    // WinDrv's SetMouseCapture and ResizeViewport run on every SetRes and pull an alt-tabbed game to the front.
    // Pass-through until the viewport window has been foreground once; the splash is a different window.
    using SetForegroundWindowFn = BOOL(WINAPI*)(HWND);
    using SetWindowPosFn        = BOOL(WINAPI*)(HWND, HWND, int, int, int, int, UINT);
    SetForegroundWindowFn g_origSetForegroundWindow = nullptr;
    SetWindowPosFn        g_origSetWindowPos        = nullptr;

    uintptr_t WinDrvRva(void* ret)
    {
        return reinterpret_cast<uintptr_t>(ret) - reinterpret_cast<uintptr_t>(g_GameDLLs.WinDrv);
    }

    BOOL WINAPI SetForegroundWindow_Hook(HWND hwnd)
    {
        if (g_viewportWnd == nullptr)
            g_viewportWnd = hwnd;
        if (g_wasForeground && !GameIsForeground())
        {
            spdlog::info("[FocusLoss] blocked SetForegroundWindow from WinDrv+0x{:x}", WinDrvRva(_ReturnAddress()));
            return FALSE;
        }
        return g_origSetForegroundWindow(hwnd);
    }

    BOOL WINAPI SetWindowPos_Hook(HWND hwnd, HWND after, int x, int y, int cx, int cy, UINT flags)
    {
        if (g_viewportWnd == nullptr)
            g_viewportWnd = hwnd;
        if (g_wasForeground && !GameIsForeground() && (flags & SWP_NOACTIVATE) == 0)
        {
            spdlog::info("[FocusLoss] SetWindowPos from WinDrv+0x{:x} made non-activating (flags 0x{:x})",
                         WinDrvRva(_ReturnAddress()), flags);
            flags |= SWP_NOACTIVATE | SWP_NOZORDER;
        }
        return g_origSetWindowPos(hwnd, after, x, y, cx, cy, flags);
    }
}

void FocusLoss::Initialize()
{
    HANDLE thread = CreateThread(nullptr, 0, PollThread, nullptr, 0, nullptr);
    if (thread != nullptr)
        CloseHandle(thread);
    spdlog::log(thread ? spdlog::level::info : spdlog::level::warn,
        "[FocusLoss] Initialized (mute on focus loss, poll thread {})", thread ? "started" : "FAILED");
}

void FocusLoss::InitWinDrvHooks()
{
    g_origSetForegroundWindow = reinterpret_cast<SetForegroundWindowFn>(
        Memory::ReadIAT(g_GameDLLs.WinDrv, "USER32.dll", "SetForegroundWindow"));
    g_origSetWindowPos = reinterpret_cast<SetWindowPosFn>(
        Memory::ReadIAT(g_GameDLLs.WinDrv, "USER32.dll", "SetWindowPos"));

    const bool fg  = g_origSetForegroundWindow != nullptr &&
                     Memory::WriteIAT(g_GameDLLs.WinDrv, "USER32.dll", "SetForegroundWindow", &SetForegroundWindow_Hook);
    const bool pos = g_origSetWindowPos != nullptr &&
                     Memory::WriteIAT(g_GameDLLs.WinDrv, "USER32.dll", "SetWindowPos", &SetWindowPos_Hook);

    spdlog::info("[FocusLoss] WinDrv foreground guard: SetForegroundWindow={} SetWindowPos={}",
                 fg ? "hooked" : "FAILED", pos ? "hooked" : "FAILED");
}
