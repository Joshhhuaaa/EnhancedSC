#include "stdafx.h"
#include "max_fps.hpp"

#include "script_bool_reader.hpp"
#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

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
    }

    spdlog::log(g_patched ? spdlog::level::info : spdlog::level::warn,
        "[MaxFPS] Initialized (limiter {})", g_patched ? "patched" : "PATTERN NOT FOUND");
}
