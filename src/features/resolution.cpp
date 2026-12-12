#include "stdafx.h"
#include "resolution.hpp"

#include "display_mode.hpp"
#include "hud.hpp"
#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"
#include "common.hpp"
#include "version.h"

namespace
{
    enum { DM_Borderless = 2 };

    constexpr unsigned kViewportWindow    = 0x180; // UWindowsViewport::Window
    constexpr unsigned kWindowHandle      = 0x04;  // WWindow::hWnd
    constexpr unsigned kOptionsResolution = 0x30;  // UEPCGameOptions::Resolution
    constexpr unsigned kViewportExec      = 0x30;  // FExec base inside UWindowsViewport, Exec's this points here

    void** g_GameOptions = nullptr; // &GGameOptions

    // The first SetRes runs before SplinterCellUser.ini is applied, while GGameOptions still holds 640x480
    wchar_t g_BootResolution[32] = {};
    bool    g_OptionsLoaded      = false;

    // -res=WxH from SC-UnrealEd's Play Map, this launch only
    int g_CommandLineW = 0;
    int g_CommandLineH = 0;

    void ReadCommandLineResolution()
    {
        int argc = 0;
        LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
        if (argv == nullptr)
            return;
        for (int i = 1; i < argc; ++i)
        {
            if (_wcsnicmp(argv[i], L"-res=", 5) != 0)
                continue;
            int w = 0, h = 0;
            if (swscanf_s(argv[i] + 5, L"%dx%d", &w, &h) == 2 && w >= 640 && h >= 480)
            {
                g_CommandLineW = w;
                g_CommandLineH = h;
                spdlog::info("[Resolution] {}x{} from the command line for this launch", w, h);
            }
            else
                spdlog::warn("[Resolution] {} is not -res=WIDTHxHEIGHT (640x480 or larger), ignored", Util::WideToUTF8(argv[i]));
        }
        LocalFree(argv);
    }

    void ReadBootResolution()
    {
        wchar_t path[MAX_PATH] = {};
        const DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
        wchar_t* slash = (n != 0 && n < MAX_PATH) ? wcsrchr(path, L'\\') : nullptr;
        if (slash == nullptr)
            return;
        lstrcpynW(slash + 1, L"SplinterCellUser.ini", static_cast<int>(MAX_PATH - (slash + 1 - path)));
        GetPrivateProfileStringW(L"Engine.EPCGameOptions", L"Resolution", L"", g_BootResolution, 32, path);
    }

    // UEPCGameOptions::UpdateEngineSettings only knows the five stock modes and sends anything else as 800x600
    bool SelectedResolution(int& width, int& height)
    {
        if (g_CommandLineW > 0)
        {
            width = g_CommandLineW;
            height = g_CommandLineH;
            return true;
        }
        if (g_GameOptions == nullptr || *g_GameOptions == nullptr)
            return false;
        const wchar_t* res = *reinterpret_cast<wchar_t**>(static_cast<char*>(*g_GameOptions) + kOptionsResolution);
        if (!g_OptionsLoaded && g_BootResolution[0] != L'\0')
            res = g_BootResolution;
        int w = 0, h = 0;
        if (res == nullptr || swscanf_s(res, L"%dx%d", &w, &h) != 2 || w < 640 || h < 480)
            return false;
        width = w;
        height = h;
        return true;
    }

    HMONITOR ViewportMonitor(void* viewport)
    {
        HWND hwnd = nullptr;
        if (viewport != nullptr)
            if (void* window = *reinterpret_cast<void**>(static_cast<char*>(viewport) + kViewportWindow))
                hwnd = *reinterpret_cast<HWND*>(static_cast<char*>(window) + kWindowHandle);
        return MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY);
    }

    // Borderless is always placed on the primary, the window may still be on another monitor when it's sized
    bool MonitorResolution(int& width, int& height)
    {
        MONITORINFOEXW mi = {};
        mi.cbSize = sizeof(mi);
        if (!GetMonitorInfoW(MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY), &mi))
            return false;
        // Leaving exclusive fullscreen, the monitor is still in the game's mode, the registry mode is the desktop's
        DEVMODEW dm = {};
        dm.dmSize = sizeof(dm);
        if (EnumDisplaySettingsW(mi.szDevice, ENUM_REGISTRY_SETTINGS, &dm))
        {
            width = dm.dmPelsWidth;
            height = dm.dmPelsHeight;
        }
        else
        {
            width = mi.rcMonitor.right - mi.rcMonitor.left;
            height = mi.rcMonitor.bottom - mi.rcMonitor.top;
        }
        return width > 0 && height > 0;
    }

    HWND ViewportWindow(void* viewport)
    {
        void* window = viewport != nullptr ? *reinterpret_cast<void**>(static_cast<char*>(viewport) + kViewportWindow) : nullptr;
        return window != nullptr ? *reinterpret_cast<HWND*>(static_cast<char*>(window) + kWindowHandle) : nullptr;
    }

    bool OwnsForeground()
    {
        HWND fg = GetForegroundWindow();
        DWORD pid = 0;
        if (fg != nullptr)
            GetWindowThreadProcessId(fg, &pid);
        return fg == nullptr || pid == GetCurrentProcessId();
    }

    // A windowed device never activates the window (exclusive fullscreen did), and WinDrv only activates a
    // window it has just created. The first time (boot) the window is pulled in front of whatever launched it.
    void BringToFront(HWND hwnd, bool force)
    {
        if (hwnd == nullptr || GetForegroundWindow() == hwnd)
            return;

        HWND fg = GetForegroundWindow();
        const DWORD fgThread = fg != nullptr ? GetWindowThreadProcessId(fg, nullptr) : 0;
        const DWORD thisThread = GetCurrentThreadId();
        const bool attach = force && fgThread != 0 && fgThread != thisThread && AttachThreadInput(thisThread, fgThread, TRUE);

        BringWindowToTop(hwnd);
        const BOOL ok = SetForegroundWindow(hwnd);
        SetFocus(hwnd);

        if (attach)
            AttachThreadInput(thisThread, fgThread, FALSE);

        spdlog::info("[Resolution] window brought to front ({}{})", ok ? "ok" : "refused", force ? ", boot" : "");
    }

    bool g_BroughtToFrontOnce = false;

    // Leaving fullscreen releases the mouse after this SetRes returns (EndFullscreen), and the window only
    // captures it again on a click or key press; the next input update takes the request
    bool g_RecapturePending = false;

    safetyhook::InlineHook g_SetResHook{};
    int g_SetResDepth = 0;
    int __fastcall SetRes_Hook(void* device, void* /*edx*/, void* viewport, int width, int height, int fullscreen)
    {
        // Restyling the window while the device is being created sends WM_SIZE, and the viewport's resize
        // handler calls SetRes again in the middle of this one: it would present and reset the half-replaced
        // device. The outer call already sizes for the monitor.
        if (g_SetResDepth > 0)
        {
            spdlog::info("[Resolution] nested SetRes {}x{} fullscreen={} ignored", width, height, fullscreen);
            return 1;
        }

        const int requestedW = width;
        const int requestedH = height;
        const char* source = "requested";

        if (!fullscreen && DisplayMode::Current() == DM_Borderless && MonitorResolution(width, height))
            source = "monitor";
        else if (SelectedResolution(width, height))
            source = "selected";
        g_OptionsLoaded = true;

        spdlog::info("[Resolution] SetRes {}x{} fullscreen={} -> {}x{} ({})",
                     requestedW, requestedH, fullscreen, width, height, source);

        const bool ownedForeground = OwnsForeground();

        MONITORINFO before = { sizeof(before) };
        GetMonitorInfo(ViewportMonitor(viewport), &before);

        ++g_SetResDepth;
        int result = g_SetResHook.thiscall<int>(device, viewport, width, height, fullscreen);

        // A windowed back buffer is sized from the adapter's current mode, read while the old fullscreen
        // device still holds its mode; the desktop mode is only back once that device is released
        MONITORINFO after = { sizeof(after) };
        if (result && !fullscreen && GetMonitorInfo(ViewportMonitor(viewport), &after) && !EqualRect(&before.rcMonitor, &after.rcMonitor))
        {
            spdlog::info("[Resolution] display mode changed to {}x{} during SetRes, rebuilding the device",
                         after.rcMonitor.right - after.rcMonitor.left, after.rcMonitor.bottom - after.rcMonitor.top);
            result = g_SetResHook.thiscall<int>(device, viewport, width, height, fullscreen);
        }
        --g_SetResDepth;
        if (result)
            Hud::OnSetRes(width, height);

        // Boot is the first SetRes of the process; exclusive fullscreen activates the window itself
        const bool boot = !g_BroughtToFrontOnce;
        g_BroughtToFrontOnce = true;
        if (!fullscreen && (ownedForeground || boot))
        {
            BringToFront(ViewportWindow(viewport), boot);
            g_RecapturePending = true;
        }
        return result;
    }

    // "WxH WxH ..." for the menu list, smallest first
    std::wstring DisplayModes(void* viewport)
    {
        MONITORINFOEXW mi = {};
        mi.cbSize = sizeof(mi);
        if (!GetMonitorInfoW(ViewportMonitor(viewport), &mi))
            return {};

        std::vector<std::pair<DWORD, DWORD>> modes;
        DEVMODEW dm = {};
        dm.dmSize = sizeof(dm);
        for (DWORD i = 0; EnumDisplaySettingsW(mi.szDevice, i, &dm); ++i)
        {
            if (dm.dmPelsWidth >= 640 && dm.dmPelsHeight >= 480)
                modes.emplace_back(dm.dmPelsWidth, dm.dmPelsHeight);
        }
        std::sort(modes.begin(), modes.end());
        modes.erase(std::unique(modes.begin(), modes.end()), modes.end());

        std::wstring list;
        for (const auto& [w, h] : modes)
        {
            if (!list.empty())
                list += L' ';
            list += std::to_wstring(w) + L'x' + std::to_wstring(h);
        }
        return list;
    }

    using LogFn = void(__thiscall*)(void* ar, const wchar_t* text);
    LogFn g_ArLog = nullptr; // FOutputDevice::Log

    safetyhook::InlineHook g_ExecHook{};
    int __fastcall Exec_Hook(void* exec, void* /*edx*/, const wchar_t* cmd, void* ar)
    {
        const wchar_t* p = cmd;
        while (p != nullptr && (*p == L' ' || *p == L'\t'))
            ++p;
        if (p != nullptr && g_ArLog != nullptr && _wcsnicmp(p, L"GETRES", 6) == 0 && (p[6] == L'\0' || p[6] == L' '))
        {
            g_ArLog(ar, DisplayModes(static_cast<char*>(exec) - kViewportExec).c_str());
            return 1;
        }
        return g_ExecHook.thiscall<int>(exec, cmd, ar);
    }

    constexpr unsigned kViewportBlitFlags     = 0x194; // BLIT_Fullscreen = 1
    constexpr unsigned kViewportFrameStripped = 0x198; // set on entering fullscreen, re-adds the frame on leaving
    constexpr unsigned kViewportInResize      = 0x190; // the window proc passes messages to DefWindowProc while set
    constexpr size_t   kResizeViewportSlot    = 0xA0 / sizeof(void*);
    constexpr uint32_t kBlitFullscreen        = 0x1;
    constexpr LONG     kFrameStyles           = WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;

    using ResizeViewportFn = int(__thiscall*)(void* viewport, uint32_t blitFlags, int width, int height);
    ResizeViewportFn g_ResizeViewport = nullptr;

    // Leaving fullscreen, ResizeViewport puts the caption and frame back and sizes the window around the
    // requested client size; the wrapper then strips the frame for borderless, and each of those resizes
    // comes back as another SetRes and device rebuild. In borderless the window is made final here.
    int __fastcall ResizeViewport_Hook(char* viewport, void* /*edx*/, uint32_t blitFlags, int width, int height)
    {
        HWND hwnd = nullptr;
        if ((blitFlags & kBlitFullscreen) == 0 && DisplayMode::Current() == DM_Borderless)
        {
            *reinterpret_cast<int*>(viewport + kViewportFrameStripped) = 0;

            if (void* window = *reinterpret_cast<void**>(viewport + kViewportWindow))
            {
                if ((hwnd = *reinterpret_cast<HWND*>(static_cast<char*>(window) + kWindowHandle)) != nullptr)
                {
                    const LONG style = GetWindowLongW(hwnd, GWL_STYLE);
                    if ((style & kFrameStyles) != 0)
                    {
                        ++*reinterpret_cast<int*>(viewport + kViewportInResize);
                        SetWindowLongW(hwnd, GWL_STYLE, style & ~kFrameStyles);
                        --*reinterpret_cast<int*>(viewport + kViewportInResize);
                    }
                }
            }

            int monitorW = 0, monitorH = 0;
            if (MonitorResolution(monitorW, monitorH))
            {
                width = monitorW;
                height = monitorH;
            }
        }
        const int result = g_ResizeViewport(viewport, blitFlags, width, height);
        // The boot videos play before the first tick places the window, so it would stay where WinDrv created it,
        // possibly on another monitor
        if (hwnd != nullptr)
            SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        return result;
    }
}

bool Resolution::InSetRes()
{
    return g_SetResDepth > 0;
}

bool Resolution::TakeRecaptureRequest()
{
    const bool pending = g_RecapturePending;
    g_RecapturePending = false;
    return pending;
}

void Resolution::Initialize()
{
    const std::filesystem::path marker = sExePath / sFixPath / (APP_NAME "_first_boot.bin");
    const std::filesystem::path userIni = sExePath / "SplinterCellUser.ini";
    if (std::filesystem::exists(marker) || !std::filesystem::exists(userIni))
        return;

    DEVMODEW dm = {};
    dm.dmSize = sizeof(dm);
    if (!EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &dm) || dm.dmPelsWidth < 640 || dm.dmPelsHeight < 480)
        return;

    // Runs before appInit loads the ini, so the game starts on this value
    const std::wstring res = std::to_wstring(dm.dmPelsWidth) + L'x' + std::to_wstring(dm.dmPelsHeight);
    if (!WritePrivateProfileStringW(L"Engine.EPCGameOptions", L"Resolution", res.c_str(), userIni.c_str()))
    {
        spdlog::warn("[Resolution] first boot: SplinterCellUser.ini not writable (error {})", GetLastError());
        return;
    }

    if (!(std::ofstream(marker, std::ios::binary) << APP_STRING)) // DefaultBinds reads this as the last booted release
        spdlog::warn("[Resolution] first boot: could not create {}", marker);
    spdlog::info("[Resolution] first boot: Resolution set to desktop {}x{}", dm.dmPelsWidth, dm.dmPelsHeight);
}

void Resolution::InitD3DDrvHooks()
{
    ReadBootResolution();
    ReadCommandLineResolution();

    if (g_GameDLLs.Engine != nullptr)
        g_GameOptions = reinterpret_cast<void**>(GetProcAddress(g_GameDLLs.Engine, "?GGameOptions@@3PAVUEPCGameOptions@@A"));

    if (g_GameDLLs.D3DDrv != nullptr)
    {
        if (void* setRes = reinterpret_cast<void*>(
                GetProcAddress(g_GameDLLs.D3DDrv, "?SetRes@UD3DRenderDevice@@UAEHPAVUViewport@@HHH@Z")))
            g_SetResHook = safetyhook::create_inline(setRes, &SetRes_Hook);
    }

    spdlog::log((g_SetResHook && g_GameOptions) ? spdlog::level::info : spdlog::level::warn,
                "[Resolution] Initialized (SetRes hook={}, GGameOptions={})",
                g_SetResHook ? "installed" : "FAILED", g_GameOptions ? "found" : "MISSING");
}

void Resolution::InitWinDrvHooks()
{
    if (g_GameDLLs.Core != nullptr)
        g_ArLog = reinterpret_cast<LogFn>(GetProcAddress(g_GameDLLs.Core, "?Log@FOutputDevice@@QAEXPBG@Z"));

    if (g_GameDLLs.WinDrv != nullptr)
    {
        if (void* exec = reinterpret_cast<void*>(
                GetProcAddress(g_GameDLLs.WinDrv, "?Exec@UWindowsViewport@@UAEHPBGAAVFOutputDevice@@@Z")))
            g_ExecHook = safetyhook::create_inline(exec, &Exec_Hook);
    }

    spdlog::log((g_ExecHook && g_ArLog) ? spdlog::level::info : spdlog::level::warn,
                "[Resolution] GETRES command {}", (g_ExecHook && g_ArLog) ? "installed" : "FAILED");

    if (g_GameDLLs.WinDrv != nullptr)
    {
        auto** vtable = reinterpret_cast<void**>(GetProcAddress(g_GameDLLs.WinDrv, "??_7UWindowsViewport@@6BUObject@@@"));
        void* resize = reinterpret_cast<void*>(GetProcAddress(g_GameDLLs.WinDrv, "?ResizeViewport@UWindowsViewport@@UAEHKHH@Z"));
        if (vtable != nullptr && resize != nullptr && vtable[kResizeViewportSlot] == resize)
        {
            g_ResizeViewport = reinterpret_cast<ResizeViewportFn>(resize);
            Memory::Write<uintptr_t>(reinterpret_cast<uintptr_t>(&vtable[kResizeViewportSlot]), reinterpret_cast<uintptr_t>(&ResizeViewport_Hook));
        }
        spdlog::log(g_ResizeViewport ? spdlog::level::info : spdlog::level::warn,
                    "[Resolution] borderless ResizeViewport {}", g_ResizeViewport ? "installed" : "FAILED (vtable not as expected)");
    }
}
