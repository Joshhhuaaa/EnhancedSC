#include "stdafx.h"
#include "ledge_grab_tick.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    constexpr unsigned kActorLevel     = 0x6C;  // AActor::Level
    constexpr unsigned kLevelDeltaTime = 0x55C; // ALevelInfo frame delta
    constexpr float    kStep           = 1.0f / 30.0f;

    // Tuned for a 30 Hz delta: at high FPS the check misses ledges while falling
    safetyhook::InlineHook g_CheckHook{};
    int __fastcall CheckLedgeGrabArms_Hook(char* controller, void* /*edx*/, void* p1, void* p2, void* p3, void* p4, float p5)
    {
        char* level = *reinterpret_cast<char**>(controller + kActorLevel);
        if (level == nullptr)
            return g_CheckHook.thiscall<int>(controller, p1, p2, p3, p4, p5);

        float& deltaTime = *reinterpret_cast<float*>(level + kLevelDeltaTime);
        const float realDelta = deltaTime;
        if (!(realDelta > 0.0f) || realDelta >= kStep)
            return g_CheckHook.thiscall<int>(controller, p1, p2, p3, p4, p5);

        deltaTime = kStep;
        const int result = g_CheckHook.thiscall<int>(controller, p1, p2, p3, p4, p5);
        deltaTime = realDelta;
        return result;
    }
}

void LedgeGrabTick::InitEchelonHooks()
{
    if (g_GameDLLs.Echelon != nullptr)
    {
        if (void* fn = reinterpret_cast<void*>(GetProcAddress(g_GameDLLs.Echelon,
                "?CheckLedgeGrabArms@AEPlayerController@@QAEHPBVGEObject@@0AAVFVector@@1M@Z")))
            g_CheckHook = safetyhook::create_inline(fn, &CheckLedgeGrabArms_Hook);
    }

    spdlog::log(g_CheckHook ? spdlog::level::info : spdlog::level::warn,
                "[LedgeGrabTick] Initialized (hook={})", g_CheckHook ? "installed" : "FAILED");
}
