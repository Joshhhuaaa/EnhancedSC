#include "stdafx.h"
#include "display_mode.hpp"

#include "script_bool_reader.hpp"
#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"
#include "max_fps.hpp"
#include "focus_loss.hpp"
#include "steam_deck_features.hpp"
#include "softbody_tick.hpp"

namespace
{
    constexpr const wchar_t* kPropMode   = L"DisplayMode";

    enum { DM_Fullscreen = 0, DM_Windowed = 1, DM_Borderless = 2 };

    constexpr unsigned kEngineClient      = 0x48;  // UGameEngine::Client
    constexpr unsigned kClientViewports   = 0x30;  // UClient::Viewports, Num at +0x34
    constexpr unsigned kViewportBlitFlags = 0x194; // bit 0 = BLIT_Fullscreen
    // Viewport size == D3D backbuffer size
    constexpr unsigned kViewportWidth  = 0x7C;
    constexpr unsigned kViewportHeight = 0x80;

    using ToggleFullscreenFn = void(__thiscall*)(void* self);
    ToggleFullscreenFn g_ToggleFullscreen = nullptr;
    bool g_resolveLogged = false;

    int  g_lastMode     = -1;
    int  g_bootMode     = DM_Fullscreen; // Enhanced.ini value, used until the property resolves
    int  g_forcedMode   = -1; // -fullscreen / -windowed / -borderless: replaces the property for this launch, never saved
    char g_bootIni[MAX_PATH] = "SplinterCell.ini"; // INI= names the ini the engine boots from instead
    int  g_pendingMode  = -1;
    bool g_pendingCenter = false;
    int  g_pendingDelay = 0; // frames for the mode-switch device rebuild to settle
    HWND g_gameWindow   = nullptr;
    void* g_engine      = nullptr;

    // Not Controller.Player, the reader's cached PlayerController is freed memory for a while after a level change
    void* LocalViewport()
    {
        if (g_engine == nullptr)
            return nullptr;
        char* client = *reinterpret_cast<char**>(static_cast<char*>(g_engine) + kEngineClient);
        if (client == nullptr || *reinterpret_cast<int*>(client + kClientViewports + 4) <= 0)
            return nullptr;
        return (*reinterpret_cast<void***>(client + kClientViewports))[0];
    }

    // Lets styling apply during the intro videos, before the property resolves
    int ReadIniBootMode()
    {
        char path[MAX_PATH] = {};
        const DWORD n = GetModuleFileNameA(nullptr, path, MAX_PATH);
        if (n == 0 || n >= MAX_PATH)
            return DM_Fullscreen;
        char* slash = strrchr(path, '\\');
        if (slash == nullptr)
            return DM_Fullscreen;
        lstrcpynA(slash + 1, "Enhanced.ini", static_cast<int>(MAX_PATH - (slash + 1 - path)));

        char buf[64] = {};
        GetPrivateProfileStringA("Echelon.EchelonGameInfo", "DisplayMode", "DM_Fullscreen",
                                 buf, sizeof(buf), path);
        if (buf[0] >= '0' && buf[0] <= '9')
        {
            const int v = atoi(buf);
            return (v >= DM_Fullscreen && v <= DM_Borderless) ? v : DM_Fullscreen;
        }
        if (_stricmp(buf, "DM_Windowed")   == 0) return DM_Windowed;
        if (_stricmp(buf, "DM_Borderless") == 0) return DM_Borderless;
        return DM_Fullscreen;
    }

    // SC-UnrealEd's Play Map passes these, with a copy of SplinterCell.ini as INI=
    void ReadCommandLine()
    {
        int argc = 0;
        LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
        if (argv == nullptr)
            return;
        bool ini = false;
        for (int i = 1; i < argc; ++i)
        {
            if (_wcsicmp(argv[i], L"-fullscreen") == 0)      g_forcedMode = DM_Fullscreen;
            else if (_wcsicmp(argv[i], L"-windowed") == 0)   g_forcedMode = DM_Windowed;
            else if (_wcsicmp(argv[i], L"-borderless") == 0) g_forcedMode = DM_Borderless;
            else if (_wcsnicmp(argv[i], L"INI=", 4) == 0 && argv[i][4] != L'\0')
                ini = WideCharToMultiByte(CP_ACP, 0, argv[i] + 4, -1, g_bootIni, MAX_PATH, nullptr, nullptr) != 0;
        }
        LocalFree(argv);

        if (ini)
            spdlog::info("[Display] StartupFullscreen goes to {} (INI= on the command line)", g_bootIni);
        // Without INI= the one-launch mode would land in SplinterCell.ini
        else if (g_forcedMode >= 0)
            g_bootIni[0] = '\0';
    }

    // Fallback if the export lookup fails
    constexpr uintptr_t kToggleFullscreenRVA = 0x105f;

    // Pass the address, not the value: a menu-forced SetRes can run the same frame the mode changes
    using SetDisplayModeSourceFn = void(WINAPI*)(const void*);
    SetDisplayModeSourceFn g_SetDisplayModeSource = nullptr;
    void* g_lastDMAddr = reinterpret_cast<void*>(~static_cast<uintptr_t>(0)); // force first push

    void PushDisplayModeSource()
    {
        if (g_SetDisplayModeSource == nullptr)
        {
            if (HMODULE h = GetModuleHandleA("d3d8.dll"))
                g_SetDisplayModeSource = reinterpret_cast<SetDisplayModeSourceFn>(
                    GetProcAddress(h, "SC_SetDisplayModeSource"));
            if (g_SetDisplayModeSource == nullptr)
                return;
        }
        uint32_t mask = 0;
        void* addr = ScriptBoolReader::GetAddress(kPropMode, &mask);
        if (addr == g_lastDMAddr)
            return;
        g_lastDMAddr = addr;
        g_SetDisplayModeSource(addr);
    }

    bool ResolveToggle()
    {
        if (g_ToggleFullscreen != nullptr)
            return true;
        if (g_GameDLLs.WinDrv == nullptr)
            return false;
        g_ToggleFullscreen = reinterpret_cast<ToggleFullscreenFn>(GetProcAddress(
            g_GameDLLs.WinDrv, "?ToggleFullscreen@UWindowsViewport@@QAEXXZ"));
        if (g_ToggleFullscreen == nullptr)
            g_ToggleFullscreen = reinterpret_cast<ToggleFullscreenFn>(
                reinterpret_cast<uintptr_t>(g_GameDLLs.WinDrv) + kToggleFullscreenRVA);
        if (g_ToggleFullscreen == nullptr)
            return false;
        if (!g_resolveLogged)
        {
            g_resolveLogged = true;
            spdlog::info("[Display] UWindowsViewport::ToggleFullscreen resolved at 0x{:08x}",
                         reinterpret_cast<uintptr_t>(g_ToggleFullscreen));
        }
        return true;
    }

    bool ViewportIsFullscreen(void* viewport)
    {
        return (*reinterpret_cast<uint32_t*>(reinterpret_cast<char*>(viewport) + kViewportBlitFlags) & 1u) != 0;
    }

    BOOL CALLBACK EnumProc(HWND hwnd, LPARAM lp)
    {
        DWORD pid = 0;
        GetWindowThreadProcessId(hwnd, &pid);
        if (pid == GetCurrentProcessId() && GetWindow(hwnd, GW_OWNER) == nullptr && IsWindowVisible(hwnd))
        {
            *reinterpret_cast<HWND*>(lp) = hwnd;
            return FALSE;
        }
        return TRUE;
    }

    HWND GameWindow()
    {
        if (g_gameWindow == nullptr || !IsWindow(g_gameWindow))
        {
            g_gameWindow = nullptr;
            EnumWindows(EnumProc, reinterpret_cast<LPARAM>(&g_gameWindow));
        }
        return g_gameWindow;
    }

    WNDPROC g_origFrameProc = nullptr;
    HWND    g_subclassedWnd = nullptr;
    bool    g_frameUnicode  = true;
    bool    g_frameActive   = false;

    LRESULT CALLBACK FrameProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        if (!g_frameActive)
            return g_frameUnicode ? CallWindowProcW(g_origFrameProc, hwnd, msg, wParam, lParam)
                                  : CallWindowProcA(g_origFrameProc, hwnd, msg, wParam, lParam);

        // The game grabs the mouse whenever it's active, so a caption click must not activate
        if (msg == WM_MOUSEACTIVATE && LOWORD(lParam) == HTCAPTION)
            return MA_NOACTIVATE;

        // Minimizing collapses the client to 0x0 and strands the device
        if (msg == WM_SYSCOMMAND && (wParam & 0xFFF0) == SC_MINIMIZE)
            return 0;

        if (msg == WM_NCLBUTTONDOWN && wParam == HTCAPTION)
        {
            // Manual move instead of SC_MOVE so the window never activates
            POINT anchor; GetCursorPos(&anchor);
            RECT wr;      GetWindowRect(hwnd, &wr);
            const int offX = anchor.x - wr.left;
            const int offY = anchor.y - wr.top;
            SetCapture(hwnd);
            for (;;)
            {
                MSG m;
                if (!GetMessageW(&m, nullptr, 0, 0))
                {
                    PostQuitMessage(static_cast<int>(m.wParam));
                    break;
                }
                if (m.message == WM_MOUSEMOVE)
                {
                    POINT cur; GetCursorPos(&cur);
                    SetWindowPos(hwnd, nullptr, cur.x - offX, cur.y - offY, 0, 0,
                                 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
                }
                else if (m.message == WM_LBUTTONUP || m.message == WM_NCLBUTTONUP ||
                         m.message == WM_CAPTURECHANGED)
                {
                    break;
                }
                else if (m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE)
                {
                    break;
                }
                else
                {
                    TranslateMessage(&m);
                    DispatchMessageW(&m);
                }
            }
            ReleaseCapture();
            return 0;
        }
        return g_frameUnicode ? CallWindowProcW(g_origFrameProc, hwnd, msg, wParam, lParam)
                              : CallWindowProcA(g_origFrameProc, hwnd, msg, wParam, lParam);
    }

    void UnsubclassFrame()
    {
        g_frameActive = false;
        if (g_subclassedWnd == nullptr)
            return;
        if (IsWindow(g_subclassedWnd))
        {
            // Restoring under a later subclass (D3D9's exclusive-mode hook, raw input) would cut it out of the chain
            const LONG_PTR current = g_frameUnicode ? GetWindowLongPtrW(g_subclassedWnd, GWLP_WNDPROC)
                                                    : GetWindowLongPtrA(g_subclassedWnd, GWLP_WNDPROC);
            if (current != reinterpret_cast<LONG_PTR>(&FrameProc))
            {
                spdlog::info("[Display] frame subclass left in place, inactive (another window proc above it)");
                return;
            }
            if (g_frameUnicode)
                SetWindowLongPtrW(g_subclassedWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(g_origFrameProc));
            else
                SetWindowLongPtrA(g_subclassedWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(g_origFrameProc));
        }
        g_subclassedWnd = nullptr;
        g_origFrameProc = nullptr;
    }

    void SubclassFrame(HWND hwnd)
    {
        if (g_subclassedWnd == hwnd)
        {
            g_frameActive = true;
            return;
        }
        if (g_subclassedWnd != nullptr)
            UnsubclassFrame();
        g_frameUnicode = (IsWindowUnicode(hwnd) != FALSE);
        g_origFrameProc = reinterpret_cast<WNDPROC>(
            g_frameUnicode
                ? SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&FrameProc))
                : SetWindowLongPtrA(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&FrameProc)));
        g_subclassedWnd = hwnd;
        g_frameActive   = true;
    }

    void ApplyWindowStyle(int mode, bool center)
    {
        if (mode == DM_Fullscreen)
        {
            UnsubclassFrame();
            return; // exclusive fullscreen: D3D owns the window
        }

        const HWND hwnd = GameWindow();
        if (hwnd == nullptr)
            return;

        const int deskW = GetSystemMetrics(SM_CXSCREEN);
        const int deskH = GetSystemMetrics(SM_CYSCREEN);

        if (mode == DM_Borderless)
        {
            UnsubclassFrame();
            // Window == backbuffer: a larger window leaves stale draws in the uncovered area.
            // The client rect is still short of the backbuffer right after leaving fullscreen.
            int cw = 0, ch = 0;
            void* vp = LocalViewport();
            if (vp != nullptr)
            {
                cw = *reinterpret_cast<int*>(reinterpret_cast<char*>(vp) + kViewportWidth);
                ch = *reinterpret_cast<int*>(reinterpret_cast<char*>(vp) + kViewportHeight);
            }
            if (cw <= 0 || ch <= 0)
            {
                RECT client = {};
                GetClientRect(hwnd, &client);
                cw = client.right;
                ch = client.bottom;
            }
            LONG style = GetWindowLong(hwnd, GWL_STYLE);
            style &= ~WS_OVERLAPPEDWINDOW;
            style |=  WS_POPUP;
            SetWindowLong(hwnd, GWL_STYLE, style);
            // Activates: the taskbar only hides for the foreground window, lost when leaving fullscreen
            SetWindowPos(hwnd, HWND_TOP, 0, 0, cw, ch, SWP_FRAMECHANGED);

            // SetForegroundWindow is demoted to a taskbar flash unless attached to the foreground input queue
            const HWND  fg       = GetForegroundWindow();
            const DWORD fgThread = (fg != nullptr) ? GetWindowThreadProcessId(fg, nullptr) : 0;
            const DWORD myThread = GetCurrentThreadId();
            const bool  attach   = (fgThread != 0 && fgThread != myThread);
            if (attach)
                AttachThreadInput(fgThread, myThread, TRUE);
            BringWindowToTop(hwnd);
            SetForegroundWindow(hwnd);
            SetActiveWindow(hwnd);
            SetFocus(hwnd);
            if (attach)
                AttachThreadInput(fgThread, myThread, FALSE);

            // The engine missed WM_ACTIVATE across the toggle and left input dormant.
            // Posted so the engine isn't re-entered from the tick hook.
            PostMessageW(hwnd, WM_ACTIVATEAPP, TRUE, 0);
            PostMessageW(hwnd, WM_NCACTIVATE,  TRUE, 0);
            PostMessageW(hwnd, WM_ACTIVATE, MAKEWPARAM(WA_ACTIVE, 0), 0);
            PostMessageW(hwnd, WM_SETFOCUS, 0, 0);

            RECT wrAfter = {};
            GetWindowRect(hwnd, &wrAfter);
            MONITORINFO mi = { sizeof(mi) };
            GetMonitorInfo(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi);
            spdlog::info("[Display] Borderless: client={}x{} desk={}x{} "
                         "win=({},{})-({},{}) [{}x{}] mon=({},{})-({},{}) [{}x{}] "
                         "attach={} fgIsGame={} style=0x{:08x}",
                         cw, ch, deskW, deskH,
                         wrAfter.left, wrAfter.top, wrAfter.right, wrAfter.bottom,
                         wrAfter.right - wrAfter.left, wrAfter.bottom - wrAfter.top,
                         mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right, mi.rcMonitor.bottom,
                         mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top,
                         attach ? 1 : 0,
                         (GetForegroundWindow() == hwnd) ? 1 : 0,
                         static_cast<unsigned long>(GetWindowLong(hwnd, GWL_STYLE)));
        }
        else
        {
            // Fixed size: resizing would desync the backbuffer
            LONG style = GetWindowLong(hwnd, GWL_STYLE);
            style &= ~(WS_POPUP | WS_THICKFRAME | WS_MAXIMIZEBOX | WS_MINIMIZEBOX);
            style |=  (WS_CAPTION | WS_SYSMENU);
            RECT client = {};
            GetClientRect(hwnd, &client);
            RECT wr = { 0, 0, client.right, client.bottom };
            SetWindowLong(hwnd, GWL_STYLE, style);
            AdjustWindowRect(&wr, style, FALSE);
            const int ww = wr.right - wr.left;
            const int wh = wr.bottom - wr.top;
            SetWindowPos(hwnd, nullptr, (deskW - ww) / 2, (deskH - wh) / 2, ww, wh,
                         SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOACTIVATE | (center ? 0 : SWP_NOMOVE));
            SubclassFrame(hwnd);
        }
    }

    // Next launch's intro videos play before the menu-time switch
    void WriteBootMode(bool fullscreen)
    {
        if (g_bootIni[0] == '\0')
            return;
        char path[MAX_PATH] = {};
        const DWORD n = GetModuleFileNameA(nullptr, path, MAX_PATH);
        if (n == 0 || n >= MAX_PATH)
            return;
        char* slash = strrchr(path, '\\');
        if (slash == nullptr)
            return;
        lstrcpynA(slash + 1, g_bootIni,
                  static_cast<int>(MAX_PATH - (slash + 1 - path)));
        WritePrivateProfileStringA("WinDrv.WindowsClient", "StartupFullscreen",
                                   fullscreen ? "True" : "False", path);
    }

    void OnFrame(void* /*playerController*/)
    {
        void* viewport = LocalViewport();
        const bool resolved = ScriptBoolReader::IsResolved(kPropMode);
        const int mode = (resolved && g_forcedMode < 0) ? ScriptBoolReader::ReadByte(kPropMode) : g_bootMode;

        PushDisplayModeSource();

        if (mode != g_lastMode)
        {
            // Not the boot application, moving the window then leaves the engine's cursor clip on the old spot
            g_pendingCenter = g_lastMode != -1;
            g_lastMode = mode;

            // Before the property resolves the device already booted in the right mode via StartupFullscreen
            if (resolved && viewport != nullptr && ResolveToggle())
            {
                if (ViewportIsFullscreen(viewport) != (mode == DM_Fullscreen))
                    g_ToggleFullscreen(viewport);
            }

            spdlog::info("[Display] DisplayMode -> {}", mode);

            g_pendingMode  = mode;
            g_pendingDelay = 5;

            // Only for a real menu change, not the boot fallback
            if (resolved)
                WriteBootMode(mode == DM_Fullscreen);
        }

        if (g_pendingDelay > 0 && --g_pendingDelay == 0)
        {
            ApplyWindowStyle(g_pendingMode, g_pendingCenter);
            g_pendingMode = -1;
        }
    }

    // UGameEngine::Tick also runs in menus, where the AEPlayerController tick is frozen
    safetyhook::InlineHook g_TickHook{};
    void __fastcall UGameEngineTick_Hook(void* self, void* /*edx*/, float deltaTime)
    {
        g_engine = self;
        OnFrame(nullptr);
        MaxFPS::Tick();
        FocusLoss::Tick();
        SteamDeckFeatures::Tick();

        // Nothing simulates or renders until focus returns. The message pump is in the exe's main loop,
        // so the window stays responsive.
        if (FocusLoss::Frozen())
        {
            Sleep(10);
            return;
        }

        deltaTime = FocusLoss::CapResumeDelta(deltaTime);
        SoftbodyTick::Advance(deltaTime);
        g_TickHook.thiscall<void>(self, deltaTime);
    }
}

int DisplayMode::Current()
{
    return (ScriptBoolReader::IsResolved(kPropMode) && g_forcedMode < 0) ? ScriptBoolReader::ReadByte(kPropMode) : g_bootMode;
}

void DisplayMode::Initialize()
{
    ScriptBoolReader::RegisterByte(kPropMode, DM_Fullscreen);

    g_bootMode = ReadIniBootMode();
    ReadCommandLine();
    if (g_forcedMode >= 0)
    {
        spdlog::info("[Display] DisplayMode {} from the command line for this launch (Enhanced.ini has {})", g_forcedMode, g_bootMode);
        g_bootMode = g_forcedMode;
    }
    // OnFrame never toggles while the resolved mode equals the boot mode, so the device must boot in it
    WriteBootMode(g_bootMode == DM_Fullscreen);

    if (g_GameDLLs.Engine != nullptr)
    {
        if (void* tick = reinterpret_cast<void*>(
                GetProcAddress(g_GameDLLs.Engine, "?Tick@UGameEngine@@UAEXM@Z")))
            g_TickHook = safetyhook::create_inline(tick, &UGameEngineTick_Hook);
    }

    spdlog::info("[Display] Initialized (display mode; driven by UGameEngine::Tick, hook={})",
                 g_TickHook ? "installed" : "FAILED");
}
