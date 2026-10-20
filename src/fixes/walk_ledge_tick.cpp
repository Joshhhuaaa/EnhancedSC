#include "stdafx.h"
#include "walk_ledge_tick.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    constexpr unsigned kZone           = 0xD0;
    constexpr unsigned kZoneFriction   = 0x334; // GroundFriction, what physWalking passes to calcVelocity
    constexpr unsigned kVelocity       = 0xEC;
    constexpr unsigned kLedgeFlags     = 0x48C;
    constexpr uint32_t kLedgePushed    = 0x2;   // set by the ledge push; the next physWalking zeroes Acceleration
    constexpr float    kPushSpeed      = 60.0f;
    constexpr float    kStepsPerSecond = 30.0f;

    // calcVelocity's zero-Acceleration brake as a factor on speed, including its 0.03 s chunking
    float BrakeFactor(float dt, float friction)
    {
        float v = 1.0f, sum = 0.0f, remaining = dt;
        for (; remaining > 0.03f; remaining -= 0.03f)
        {
            v -= 2.0f * v * 0.03f * friction;
            sum += v * 0.03f / dt;
        }
        v -= 2.0f * v * remaining * friction;
        sum += v * remaining / dt;
        return v > 0.0f ? sum : 0.0f;
    }

    // While a pawn overhangs an edge, push and braking alternate each frame. The brake depends on
    // frame time but acts on speed already boosted above GroundSpeed, so above ~128 FPS the clamp
    // hides the brake and the pawn runs off at full speed. Pre-scale speed to follow the 30 Hz curve,
    // with the decay adjusted for frame time.
    safetyhook::InlineHook g_Hook{};
    void __fastcall PhysWalking_Hook(char* pawn, void* /*edx*/, float deltaTime, int iterations)
    {
        float* vel = reinterpret_cast<float*>(pawn + kVelocity);
        const float speed = std::sqrt(vel[0] * vel[0] + vel[1] * vel[1]);
        const bool pushed = (*reinterpret_cast<uint32_t*>(pawn + kLedgeFlags) & kLedgePushed) != 0;

        if (pushed && speed > 1.0f && deltaTime > 0.0f)
        {
            const float friction = *reinterpret_cast<float*>(*reinterpret_cast<char**>(pawn + kZone) + kZoneFriction);
            const float step = BrakeFactor(1.0f / kStepsPerSecond, friction);
            const float now = BrakeFactor(deltaTime, friction);
            if (step > 0.0f && step < 1.0f && now > 0.0f)
            {
                const float edgeSpeed = kPushSpeed / (1.0f - step);
                const float target = edgeSpeed + (speed - edgeSpeed) * std::pow(step, deltaTime * kStepsPerSecond);
                const float scale = (std::max)(target - kPushSpeed, 0.0f) / now / speed;
                vel[0] *= scale;
                vel[1] *= scale;
            }
        }

        g_Hook.thiscall<void>(pawn, deltaTime, iterations);
    }
}

void WalkLedgeTick::Initialize()
{
    if (g_GameDLLs.Engine != nullptr)
    {
        if (void* fn = reinterpret_cast<void*>(GetProcAddress(g_GameDLLs.Engine, "?physWalking@APawn@@QAEXMH@Z")))
            g_Hook = safetyhook::create_inline(fn, &PhysWalking_Hook);
    }

    spdlog::log(g_Hook ? spdlog::level::info : spdlog::level::warn,
                "[WalkLedgeTick] Initialized (hook={})", g_Hook ? "installed" : "FAILED");
}
