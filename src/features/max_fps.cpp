#include "stdafx.h"
#include "max_fps.hpp"

#include "script_bool_reader.hpp"
#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

#include <timeapi.h>

namespace
{
    constexpr const wchar_t* kPropMaxFPS = L"MaxFPS";

    // The patched limiter instruction reads this address directly
    volatile float g_frameTimeLimit = 0.0f;

    // Leaves headroom for present jitter, so the cap never blocks on vsync or leaves the VRR range
    constexpr int kRefreshMargin = 3;

    int       g_lastMaxFPS  = 0;
    int       g_lastCap     = 0;
    int       g_refresh     = 0;
    ULONGLONG g_nextRefresh = 0;
    bool      g_haveApplied = false;
    bool      g_patched     = false;

    SafetyHookMid g_frameWait{};
    HANDLE        g_timer  = nullptr;
    double        g_margin = 0.001;

    // mov edx,[seconds per frame]
    constexpr const char* kLimiterSig =
        "8B 15 ? ? ? ? 89 55 D4 A1 ? ? ? ? 89 45 F8";

    void ApplyLimit(int fps)
    {
        g_frameTimeLimit = (fps > 0) ? (1.0f / static_cast<float>(fps)) : 0.0f;
    }

    // A null window means the primary monitor
    int RefreshRate(HWND window)
    {
        MONITORINFOEXW monitor = {};
        DEVMODEW mode = {};
        monitor.cbSize = sizeof(monitor);
        mode.dmSize = sizeof(mode);

        if (!GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTOPRIMARY), &monitor) ||
            !EnumDisplaySettingsW(monitor.szDevice, ENUM_CURRENT_SETTINGS, &mode) ||
            mode.dmDisplayFrequency <= 1)
            return 0;

        return static_cast<int>(mode.dmDisplayFrequency);
    }

    // The stock wait rereads the clock in a tight loop until the frame is long enough, which holds a core for
    // the whole wait. Sleeping all but the margin leaves that loop only the end of the frame, still timed by its clock.
    void FrameWait_Hook(SafetyHookContext& ctx)
    {
        const float deltaTime = *reinterpret_cast<const float*>(ctx.ebp - 0x34);
        const float minDelta  = *reinterpret_cast<const float*>(ctx.ebp - 0x2C);
        const double remaining = static_cast<double>(minDelta) - deltaTime - g_margin;
        if (remaining <= 0.0)
            return;

        LARGE_INTEGER due;
        due.QuadPart = -static_cast<int64_t>(remaining * 1e7);
        if (SetWaitableTimer(g_timer, &due, 0, nullptr, nullptr, FALSE))
            WaitForSingleObject(g_timer, INFINITE);
    }

    void InstallFrameWait(uint8_t* limiter)
    {
        // Before Windows 10 1803 there is no high resolution timer, a regular one needs the 1 ms period and a wider margin
        g_timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
        if (g_timer == nullptr)
        {
            timeBeginPeriod(1);
            g_timer = CreateWaitableTimerExW(nullptr, nullptr, 0, TIMER_ALL_ACCESS);
            g_margin = 0.002;
        }

        // Wine accepts the high resolution flag, but its timers may wake on whole milliseconds
        if (GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "wine_get_version") != nullptr)
            g_margin = 0.002;

        constexpr uint8_t kWaitBytes[] = { 0xD9, 0x45, 0xCC, 0xD8, 0x5D, 0xD4, 0xDF, 0xE0, 0xF6, 0xC4, 0x05, 0x7A, 0x10, 0xE8 };
        uint8_t* wait = limiter + 0x3D;
        if (g_timer == nullptr || memcmp(wait, kWaitBytes, sizeof(kWaitBytes)) != 0)
        {
            spdlog::warn("[MaxFPS] frame wait not found, the cap keeps the stock busy wait");
            return;
        }

        g_frameWait = safetyhook::create_mid(wait + 0xD, FrameWait_Hook);
        if (!g_frameWait)
            spdlog::warn("[MaxFPS] frame wait hook failed, the cap keeps the stock busy wait");
        else
            spdlog::info("[MaxFPS] frame wait sleeps until {:.1f} ms before the frame ends", g_margin * 1000.0);
    }
}

void MaxFPS::Tick()
{
    const int fps = ScriptBoolReader::ReadInt(kPropMaxFPS);

    // Negative follows the monitor, checked once a second for a fullscreen mode change or a move to another
    // monitor. Without focus there is no window to ask, so the last rate stands.
    if (fps < 0 && GetTickCount64() >= g_nextRefresh)
    {
        g_nextRefresh = GetTickCount64() + 1000;
        HWND window = GetActiveWindow();
        if (window || g_refresh <= 0)
            g_refresh = RefreshRate(window);
    }

    const int cap = (fps < 0) ? std::max(g_refresh - kRefreshMargin, 0) : fps;
    if (g_haveApplied && fps == g_lastMaxFPS && cap == g_lastCap)
        return;
    g_haveApplied = true;
    g_lastMaxFPS = fps;
    g_lastCap = cap;
    ApplyLimit(cap);
    spdlog::info("[MaxFPS] cap -> {}{}{}", (cap > 0) ? std::to_string(cap) : std::string("uncapped"),
                 (fps < 0) ? " (refresh rate " + std::to_string(g_refresh) + " Hz)" : std::string(),
                 g_patched ? "" : " (limiter NOT patched)");
}

void MaxFPS::Initialize()
{
    ScriptBoolReader::RegisterInt(kPropMaxFPS, 60);

    // Engine.dll fallback in case a build keeps the limiter there
    uint8_t* p = Memory::PatternScan(GetModuleHandleA(nullptr), kLimiterSig, "MaxFPS limiter");
    if (p == nullptr && g_GameDLLs.Engine != nullptr)
        p = Memory::PatternScan(g_GameDLLs.Engine, kLimiterSig, "MaxFPS limiter (Engine)");

    if (p != nullptr)
    {
        Memory::Write<uintptr_t>(reinterpret_cast<uintptr_t>(p + 2),
                                 reinterpret_cast<uintptr_t>(&g_frameTimeLimit));
        g_patched = true;
        InstallFrameWait(p);
    }

    // The GOG release's Engine.dll returns 60 here instead of 0, a second cap that ignores MaxFPS
    FARPROC tickRate = GetProcAddress(g_GameDLLs.Engine, "?GetMaxTickRate@UGameEngine@@UAEMXZ");
    if (tickRate)
        Memory::PatchBytes(reinterpret_cast<uintptr_t>(tickRate), "\xD9\xEE\xC3", 3); // fldz; ret

    spdlog::log(g_patched && tickRate ? spdlog::level::info : spdlog::level::warn,
        "[MaxFPS] Initialized (limiter {}, engine cap {})", g_patched ? "patched" : "PATTERN NOT FOUND",
        tickRate ? "removed" : "NOT FOUND");
}
