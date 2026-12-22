#include "stdafx.h"
#include "raw_input.hpp"

#include "achievement_overlay.hpp"
#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"
#include "resolution.hpp"

#include <atomic>
#include <hidusage.h>

// The stock look deltas are cursor offsets from the client center, so Windows pointer acceleration shapes them

namespace
{
    constexpr ptrdiff_t kViewportClient      = 0x18;  // UClient*
    constexpr ptrdiff_t kViewportBlitFlags   = 0x194; // BLIT_Fullscreen = 1
    constexpr ptrdiff_t kViewportWindow      = 0x180; // WWindow*, hWnd at +4
    constexpr ptrdiff_t kViewportUseDIMouse  = 0x1A4; // DirectInput mouse reads its own deltas
    constexpr ptrdiff_t kViewportSavedCursor = 0x1B0; // captured cursor X, -1 when not captured
    constexpr ptrdiff_t kClientInMenuLoop    = 0xB0;  // set by WM_ENTERMENULOOP
    constexpr ptrdiff_t kViewportNoAutoCapture = 0x1A0; // the stock key/click handlers only capture while 0
    constexpr ptrdiff_t kWindowHandle        = 0x04;
    constexpr uint32_t  kBlitFullscreen      = 0x1;

    constexpr size_t kUpdateInputSlot     = 0xB8 / sizeof(void*);
    constexpr size_t kCauseInputEventSlot = 0x84 / sizeof(void*);
    constexpr size_t kSetMouseCaptureSlot = 0xC4 / sizeof(void*);

    constexpr int IK_MouseX  = 0xE4;
    constexpr int IK_MouseY  = 0xE5;
    constexpr int IST_Axis   = 4;

    constexpr float kSensitivity = 1.0f;

    using UpdateInputFn     = void(__thiscall*)(void* viewport, int reset);
    using CauseInputEventFn = int(__thiscall*)(void* viewport, int key, int action, float delta);
    using SetMouseCaptureFn = void(__thiscall*)(void* viewport, int capture, int clip, int focusOnly);

    UpdateInputFn g_UpdateInput = nullptr;
    int*          g_IsEditor    = nullptr;

    WNDPROC g_GameWndProc = nullptr;
    HWND    g_Window      = nullptr;
    void*   g_Viewport    = nullptr;
    std::atomic<bool> g_Raw    = false;
    std::atomic<LONG> g_DeltaX = 0;
    std::atomic<LONG> g_DeltaY = 0;
    bool    g_FocusGained = false;

    template <typename T>
    T& At(void* object, ptrdiff_t offset)
    {
        return *reinterpret_cast<T*>(static_cast<uint8_t*>(object) + offset);
    }

    void CauseInputEvent(void* viewport, int key, int action, float delta)
    {
        (*reinterpret_cast<CauseInputEventFn**>(viewport))[kCauseInputEventSlot](viewport, key, action, delta);
    }

    bool WantsRaw(void* viewport, HWND hWnd);

    LRESULT CALLBACK RawInputSinkProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        if (msg == WM_INPUT && g_Raw && GET_RAWINPUT_CODE_WPARAM(wParam) == RIM_INPUT)
        {
            RAWINPUT raw{};
            UINT size = sizeof(raw);
            if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER)) != static_cast<UINT>(-1)
                && raw.header.dwType == RIM_TYPEMOUSE && (raw.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) == 0)
            {
                g_DeltaX += raw.data.mouse.lLastX;
                g_DeltaY += raw.data.mouse.lLastY;
            }
        }
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }

    // Every mouse report is its own WM_INPUT, at 8000 Hz dispatching them on the game thread costs frames
    DWORD WINAPI RawInputThread(LPVOID)
    {
        WNDCLASSEXW wc{ sizeof(wc) };
        wc.lpfnWndProc   = &RawInputSinkProc;
        wc.hInstance     = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"EnhancedSCRawInput";
        HWND hWnd = RegisterClassExW(&wc)
            ? CreateWindowExW(0, wc.lpszClassName, nullptr, 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, wc.hInstance, nullptr)
            : nullptr;
        if (hWnd == nullptr)
        {
            spdlog::error("[RawInput] input window creation failed, GetLastError {}", GetLastError());
            return 0;
        }

        // The target is never the foreground window; g_Raw gates on the game having focus
        RAWINPUTDEVICE rid{};
        rid.usUsagePage = HID_USAGE_PAGE_GENERIC;
        rid.usUsage     = HID_USAGE_GENERIC_MOUSE;
        rid.dwFlags     = RIDEV_INPUTSINK;
        rid.hwndTarget  = hWnd;
        if (!RegisterRawInputDevices(&rid, 1, sizeof(rid)))
        {
            spdlog::error("[RawInput] RegisterRawInputDevices failed, GetLastError {}", GetLastError());
            return 0;
        }
        spdlog::info("[RawInput] input thread running");

        MSG m;
        while (GetMessageW(&m, nullptr, 0, 0) > 0)
            DispatchMessageW(&m);
        return 0;
    }

    LRESULT CALLBACK RawInputWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        // The stock handler would add the cursor's own movement on top. g_Raw is only refreshed once a frame,
        // and on tab-in the first moves arrive before that, with the cursor far from the center after the mode switch.
        if (msg == WM_MOUSEMOVE && (g_Raw || (g_Viewport != nullptr && WantsRaw(g_Viewport, hWnd))))
        {
            if (!g_Raw)
                spdlog::info("[RawInput] stock mouse move dropped before raw mode resumed");
            return 0;
        }
        // The stock viewport only captures on a click or key press, so alt-tabbing back left the cursor free
        else if (msg == WM_SETFOCUS && hWnd == g_Window)
        {
            g_FocusGained = true;
        }
        else if (msg == WM_DESTROY && hWnd == g_Window)
        {
            const WNDPROC next = g_GameWndProc;
            g_Raw         = false;
            g_Window      = nullptr;
            g_Viewport    = nullptr;
            g_GameWndProc = nullptr;
            return CallWindowProcW(next, hWnd, msg, wParam, lParam);
        }

        return CallWindowProcW(g_GameWndProc, hWnd, msg, wParam, lParam);
    }

    void Attach(HWND hWnd)
    {
        g_GameWndProc = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&RawInputWndProc)));
        g_Window = hWnd;
        g_Raw    = false;

        static bool s_threadStarted = false;
        if (!std::exchange(s_threadStarted, true))
        {
            HANDLE thread = CreateThread(nullptr, 0, RawInputThread, nullptr, 0, nullptr);
            if (thread != nullptr)
                CloseHandle(thread);
            else
                spdlog::error("[RawInput] input thread failed to start, GetLastError {}", GetLastError());
        }

        spdlog::info("[RawInput] attached to hwnd 0x{:x}", reinterpret_cast<uintptr_t>(hWnd));
    }

    // The stock WM_MOUSEMOVE test for look input versus a free cursor
    bool WantsRaw(void* viewport, HWND hWnd)
    {
        if (At<int32_t>(viewport, kViewportUseDIMouse) != 0)
            return false;
        void* client = At<void*>(viewport, kViewportClient);
        if (client == nullptr || At<int32_t>(client, kClientInMenuLoop) != 0)
            return false;
        if (GetForegroundWindow() != hWnd || IsIconic(hWnd))
            return false;
        return (At<uint32_t>(viewport, kViewportBlitFlags) & kBlitFullscreen) != 0
            || At<int32_t>(viewport, kViewportSavedCursor) != -1;
    }

    void __fastcall UpdateInput_Hook(void* viewport, void* /*edx*/, int reset)
    {
        void* window = At<void*>(viewport, kViewportWindow);
        HWND hWnd = window != nullptr ? At<HWND>(window, kWindowHandle) : nullptr;
        if (hWnd == nullptr || (g_IsEditor != nullptr && *g_IsEditor != 0))
            return g_UpdateInput(viewport, reset);

        if (hWnd != g_Window)
            Attach(hWnd);
        g_Viewport = viewport;

        // Focus regained, or fullscreen -> windowed/borderless released the mouse: capture it as a click would.
        // Kept up for a short while because the mode switch can release it again after the first input update
        static int s_recaptureFrames = 0;
        if (Resolution::TakeRecaptureRequest() | std::exchange(g_FocusGained, false))
            s_recaptureFrames = 30;
        if (s_recaptureFrames > 0)
        {
            --s_recaptureFrames;
            const bool captured = (At<uint32_t>(viewport, kViewportBlitFlags) & kBlitFullscreen) != 0
                || At<int32_t>(viewport, kViewportSavedCursor) != -1;
            if (!captured && GetForegroundWindow() == hWnd && !IsIconic(hWnd) && At<int32_t>(viewport, kViewportNoAutoCapture) == 0)
            {
                (*reinterpret_cast<SetMouseCaptureFn**>(viewport))[kSetMouseCaptureSlot](viewport, 1, 1, 0);
                spdlog::info("[RawInput] mouse recaptured");
            }
        }

        const bool raw = WantsRaw(viewport, hWnd);
        if (raw != g_Raw)
        {
            g_Raw = raw;
            spdlog::info("[RawInput] {}", raw ? "mouse look from raw input" : "cursor mode, stock mouse path");
        }

        // A fullscreen mode switch drops the window's capture, and without it every mouse move also sends
        // WM_NCHITTEST and WM_SETCURSOR, enough at high polling rates to keep the message loop from emptying
        if (g_Raw && GetCapture() != hWnd)
            SetCapture(hWnd);

        // Sent before UpdateInput, where the stock WM_MOUSEMOVE deltas would have arrived
        const LONG deltaX = g_DeltaX.exchange(0);
        const LONG deltaY = g_DeltaY.exchange(0);
        if (g_Raw && !AchievementOverlay::IsCapturingInput())
        {
            if (!reset)
            {
                if (deltaX != 0)
                    CauseInputEvent(viewport, IK_MouseX, IST_Axis, static_cast<float>(deltaX) * kSensitivity);
                if (deltaY != 0)
                    CauseInputEvent(viewport, IK_MouseY, IST_Axis, static_cast<float>(deltaY) * kSensitivity);
            }

            // Keep the hidden cursor centered, as the stock handler does, so it never leaves the window
            RECT client{};
            GetClientRect(hWnd, &client);
            POINT center{ (client.left + client.right) / 2, (client.top + client.bottom) / 2 };
            ClientToScreen(hWnd, &center);
            POINT cursor{};
            if (!GetCursorPos(&cursor) || cursor.x != center.x || cursor.y != center.y)
                SetCursorPos(center.x, center.y);
        }

        g_UpdateInput(viewport, reset);
    }
}

void RawInput::InitWinDrvHooks()
{
    if (g_GameDLLs.WinDrv == nullptr)
        return;

    auto** vtable = reinterpret_cast<void**>(GetProcAddress(g_GameDLLs.WinDrv, "??_7UWindowsViewport@@6BUObject@@@"));
    void* updateInput = reinterpret_cast<void*>(GetProcAddress(g_GameDLLs.WinDrv, "?UpdateInput@UWindowsViewport@@UAEXH@Z"));
    if (vtable == nullptr || updateInput == nullptr || vtable[kUpdateInputSlot] != updateInput)
    {
        spdlog::error("[RawInput] UWindowsViewport vtable not as expected, not installed");
        return;
    }

    if (HMODULE core = GetModuleHandleW(L"Core.dll"))
        g_IsEditor = reinterpret_cast<int*>(GetProcAddress(core, "?GIsEditor@@3HA"));

    g_UpdateInput = reinterpret_cast<UpdateInputFn>(updateInput);
    Memory::Write<uintptr_t>(reinterpret_cast<uintptr_t>(&vtable[kUpdateInputSlot]), reinterpret_cast<uintptr_t>(&UpdateInput_Hook));
    spdlog::info("[RawInput] Initialized (UpdateInput vtable slot, sensitivity x{})", kSensitivity);
}
