#include "stdafx.h"
#include "player_cam_tick.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    constexpr unsigned kActorLevel     = 0x6C;  // AActor::Level
    constexpr unsigned kLevelDeltaTime = 0x55C; // ALevelInfo frame delta
    constexpr float    kStep           = 1.0f / 30.0f;
    constexpr int      kMaxSteps       = 8;

    // Hit roll, shake and tilt state, AEPlayerCam +0x1324..+0x1348
    constexpr unsigned kHitRoll = 0x1324, kHitFadeOut = 0x1328, kShakeRoll = 0x132C, kShakeTarget = 0x1330,
                       kShakeSpeed = 0x1334, kShakeFadeOut = 0x1338, kTiltPitch = 0x133C, kTiltTarget = 0x1340,
                       kTiltSpeed = 0x1344, kTiltFadeOut = 0x1348;

    float g_Accumulator = 0.0f;

    int& At(char* cam, unsigned offset)
    {
        return *reinterpret_cast<int*>(cam + offset);
    }

    // The roll/shake/tilt dampers step by ftol(speed * DeltaTime), which rounds to 0 above 30 FPS so they never
    // settle. Between 30 Hz steps the view still updates, with those effects frozen.
    safetyhook::InlineHook g_UpdateViewHook{};
    void __fastcall UpdateView_Hook(char* cam, void* /*edx*/, int pitch, int yaw, int roll, int flag) // FRotator, int
    {
        char* level = *reinterpret_cast<char**>(cam + kActorLevel);
        if (level == nullptr)
            return g_UpdateViewHook.thiscall<void>(cam, pitch, yaw, roll, flag);

        float& deltaTime = *reinterpret_cast<float*>(level + kLevelDeltaTime);
        const float realDelta = deltaTime;
        if (!(realDelta > 0.0f))
            return g_UpdateViewHook.thiscall<void>(cam, pitch, yaw, roll, flag);

        g_Accumulator += realDelta;
        if (g_Accumulator < kStep)
        {
            const unsigned saved[] = { kHitRoll, kHitFadeOut, kShakeRoll, kShakeTarget, kShakeSpeed,
                                       kShakeFadeOut, kTiltPitch, kTiltTarget, kTiltSpeed, kTiltFadeOut };
            int values[std::size(saved)];
            for (size_t i = 0; i < std::size(saved); ++i)
                values[i] = At(cam, saved[i]);

            At(cam, kHitFadeOut)   = 0;
            At(cam, kShakeSpeed)   = 0;
            At(cam, kShakeFadeOut) = 0;
            At(cam, kTiltSpeed)    = 0;
            At(cam, kTiltFadeOut)  = 0;
            g_UpdateViewHook.thiscall<void>(cam, pitch, yaw, roll, flag);

            for (size_t i = 0; i < std::size(saved); ++i)
                At(cam, saved[i]) = values[i];
            return;
        }

        int steps = 0;
        while (g_Accumulator >= kStep)
        {
            g_Accumulator -= kStep;
            if (++steps >= kMaxSteps)
            {
                g_Accumulator = 0.0f;
                break;
            }
        }

        deltaTime = kStep;
        for (int i = 0; i < steps; ++i)
            g_UpdateViewHook.thiscall<void>(cam, pitch, yaw, roll, flag);
        deltaTime = realDelta;
    }
}

void PlayerCamTick::InitEchelonHooks()
{
    if (g_GameDLLs.Echelon != nullptr)
    {
        if (void* fn = reinterpret_cast<void*>(GetProcAddress(g_GameDLLs.Echelon, "?UpdateView@AEPlayerCam@@QAEXVFRotator@@H@Z")))
            g_UpdateViewHook = safetyhook::create_inline(fn, &UpdateView_Hook);
    }

    spdlog::log(g_UpdateViewHook ? spdlog::level::info : spdlog::level::warn,
                "[PlayerCamTick] Initialized (hook={})", g_UpdateViewHook ? "installed" : "FAILED");
}
