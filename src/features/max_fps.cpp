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

    int  g_lastMaxFPS  = 0;
    bool g_haveApplied = false;
    bool g_patched     = false;

    // mov edx,[seconds per frame], the same instruction WidescreenFix's FPSLimit patches
    constexpr const char* kLimiterSig =
        "8B 15 ?? ?? ?? ?? 89 55 D4 A1 ?? ?? ?? ?? 89 45 F8";

    void ApplyLimit(int fps)
    {
        g_frameTimeLimit = (fps > 0) ? (1.0f / static_cast<float>(fps)) : 0.0f;
    }

}

void MaxFPS::Tick()
{
    const int fps = ScriptBoolReader::ReadInt(kPropMaxFPS);
    if (g_haveApplied && fps == g_lastMaxFPS)
        return;
    g_haveApplied = true;
    g_lastMaxFPS = fps;
    ApplyLimit(fps);
    spdlog::info("[MaxFPS] cap -> {}{}", (fps > 0) ? std::to_string(fps) : std::string("uncapped"),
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
