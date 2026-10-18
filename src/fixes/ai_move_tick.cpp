#include "stdafx.h"
#include "ai_move_tick.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

#include <cmath>
#include <unordered_map>

namespace
{
    constexpr unsigned kActorLevel        = 0x6C;  // AActor::Level
    constexpr unsigned kActorVelocity     = 0xEC;
    constexpr unsigned kActorAcceleration = 0xF8;
    constexpr unsigned kPawnAccelRate     = 0x2E0;
    constexpr unsigned kControllerFlags   = 0x3AC;
    constexpr uint32_t kHittingWall       = 0x10;  // AEAIController::bHittingWall
    constexpr unsigned kLevelTime         = 0x3C4; // ALevelInfo::TimeSeconds
    constexpr unsigned kLevelDeltaTime    = 0x55C; // ALevelInfo frame delta
    constexpr float    kStep              = 1.0f / 30.0f;

    struct Vector
    {
        float X, Y, Z;
    };

    template <typename T>
    T& At(void* object, unsigned offset)
    {
        return *reinterpret_cast<T*>(static_cast<char*>(object) + offset);
    }

    using IsHumanControlledFn = int(__thiscall*)(void* pawn);
    IsHumanControlledFn g_IsHumanControlled = nullptr;

    bool IsHighFps(float deltaTime)
    {
        return deltaTime > 0.0f && deltaTime < kStep;
    }

    float LevelValue(void* actor, unsigned offset)
    {
        void* level = At<void*>(actor, kActorLevel);
        return level != nullptr ? At<float>(level, offset) : 0.0f;
    }

    // Velocity a 30 fps calcVelocity step would give, for processHitWall's MinHitWall test later in the same physics call
    struct HitProbe
    {
        void* pawn = nullptr;
        float time = 0.0f;
        Vector velocity{};
    };
    HitProbe g_HitProbe{};

    void CaptureHitProbe(void* pawn, const Vector& accelDir, float friction, int bFluid)
    {
        const Vector v = At<Vector>(pawn, kActorVelocity);
        Vector a = At<Vector>(pawn, kActorAcceleration);
        const float accelRate = At<float>(pawn, kPawnAccelRate);
        if (std::sqrt(a.X * a.X + a.Y * a.Y + a.Z * a.Z) > accelRate)
            a = { accelDir.X * accelRate, accelDir.Y * accelRate, accelDir.Z * accelRate };

        const float speed = std::sqrt(v.X * v.X + v.Y * v.Y + v.Z * v.Z);
        const float align = friction * kStep;
        const float damp = 1.0f - static_cast<float>(bFluid) * align;
        g_HitProbe.pawn = pawn;
        g_HitProbe.time = LevelValue(pawn, kLevelTime);
        g_HitProbe.velocity = {
            (v.X - (v.X - accelDir.X * speed) * align) * damp + a.X * kStep,
            (v.Y - (v.Y - accelDir.Y * speed) * align) * damp + a.Y * kStep,
            (v.Z - (v.Z - accelDir.Z * speed) * align) * damp + a.Z * kStep };
    }

    safetyhook::InlineHook g_CalcVelocityHook{};
    void __fastcall CalcVelocity_Hook(void* pawn, void* /*edx*/, Vector accelDir, float deltaTime, float maxSpeed,
                                      float friction, int bFluid, int bBrake, int bBuoyant)
    {
        const Vector& accel = At<Vector>(pawn, kActorAcceleration);
        const bool accelerating = !bBrake || accel.X != 0.0f || accel.Y != 0.0f || accel.Z != 0.0f;
        if (accelerating && IsHighFps(deltaTime) && !g_IsHumanControlled(pawn))
            CaptureHitProbe(pawn, accelDir, friction, bFluid);
        else if (g_HitProbe.pawn == pawn)
            g_HitProbe.pawn = nullptr;
        g_CalcVelocityHook.thiscall<void>(pawn, accelDir, deltaTime, maxSpeed, friction, bFluid, bBrake, bBuoyant);
    }

    // NotifyHitWall needs the velocity at least 30 deg into the wall, but one calcVelocity step only turns the
    // wall-flattened velocity by dt*Friction of the way, so above 30 fps an AI pushing into a wall never reports it
    safetyhook::InlineHook g_ProcessHitWallHook{};
    void __fastcall ProcessHitWall_Hook(void* pawn, void* /*edx*/, Vector hitNormal, void* hitActor)
    {
        if (g_HitProbe.pawn != pawn || g_HitProbe.time != LevelValue(pawn, kLevelTime))
            return g_ProcessHitWallHook.thiscall<void>(pawn, hitNormal, hitActor);

        Vector& velocity = At<Vector>(pawn, kActorVelocity);
        const Vector real = velocity;
        velocity = g_HitProbe.velocity;
        g_ProcessHitWallHook.thiscall<void>(pawn, hitNormal, hitActor);
        if (velocity.X == g_HitProbe.velocity.X && velocity.Y == g_HitProbe.velocity.Y && velocity.Z == g_HitProbe.velocity.Z)
            velocity = real;
    }

    // bHittingWall lasts one controller tick, and its push along the wall is AccelRate * dt. Hold it for 1/30 s.
    std::unordered_map<void*, float> g_WallHitTime;
    void HoldHittingWall(SafetyHookContext& ctx)
    {
        void* controller = reinterpret_cast<void*>(ctx.ecx); // AEAIController
        const float deltaTime = LevelValue(controller, kLevelDeltaTime);
        if (!IsHighFps(deltaTime))
            return;

        const float now = LevelValue(controller, kLevelTime);
        uint32_t& flags = At<uint32_t>(controller, kControllerFlags);
        if (flags & kHittingWall)
        {
            g_WallHitTime[controller] = now;
            return;
        }

        const auto it = g_WallHitTime.find(controller);
        if (it == g_WallHitTime.end())
            return;
        if (now >= it->second && now - it->second < kStep - 0.5f * deltaTime)
            flags |= kHittingWall;
        else
            g_WallHitTime.erase(it);
    }

    // TurnSmooth leads the velocity heading by |V|*K*dt+100 and calcVelocity closes a dt*F share of that lead,
    // so the turn rate scales with dt. Keep the 30 fps lead.
    float g_TurnStepDelta = kStep;
    void SetTurnStepDelta(SafetyHookContext& ctx)
    {
        const float deltaTime = LevelValue(reinterpret_cast<void*>(ctx.ebx), kLevelDeltaTime);
        g_TurnStepDelta = IsHighFps(deltaTime) ? kStep : deltaTime;
    }
}

void AIMoveTick::Initialize()
{
    if (g_GameDLLs.Engine == nullptr)
        return;

    g_IsHumanControlled = reinterpret_cast<IsHumanControlledFn>(
        GetProcAddress(g_GameDLLs.Engine, "?IsHumanControlled@APawn@@QAEHXZ"));
    void* calcVelocity = reinterpret_cast<void*>(GetProcAddress(g_GameDLLs.Engine,
        "?calcVelocity@APawn@@AAEXVFVector@@MMMHHH@Z"));
    void* processHitWall = reinterpret_cast<void*>(GetProcAddress(g_GameDLLs.Engine,
        "?processHitWall@APawn@@UAEXVFVector@@PAVAActor@@@Z"));

    if (g_IsHumanControlled != nullptr && calcVelocity != nullptr && processHitWall != nullptr)
    {
        g_CalcVelocityHook = safetyhook::create_inline(calcVelocity, &CalcVelocity_Hook);
        if (g_CalcVelocityHook)
            g_ProcessHitWallHook = safetyhook::create_inline(processHitWall, &ProcessHitWall_Hook);
    }

    spdlog::log(g_ProcessHitWallHook ? spdlog::level::info : spdlog::level::warn,
                "[AIMoveTick] Initialized (hitWall={})", g_ProcessHitWallHook ? "installed" : "FAILED");
}

void AIMoveTick::InitEchelonHooks()
{
    if (g_GameDLLs.Echelon == nullptr)
        return;

    static SafetyHookMid wallHook{};
    if (g_ProcessHitWallHook)
    {
        if (void* fn = reinterpret_cast<void*>(GetProcAddress(g_GameDLLs.Echelon,
                "?EMoveToward@AEAIController@@QAE?AW4GoalStatus@@PAVAActor@@W4MoveFlags@@HH@Z")))
            wallHook = safetyhook::create_mid(fn, &HoldHittingWall);
    }

    static SafetyHookMid stepHook{};
    if (uint8_t* site = Memory::PatternScan(g_GameDLLs.Echelon,
            "8B 43 6C 8B 4C 24 2C 8B 54 24 54 83 C4 08 D8 88 5C 05 00 00 51 52 51 8B CB D8 05 ? ? ? ? D9 1C 24",
            "TurnSmooth step"))
    {
        stepHook = safetyhook::create_mid(site, &SetTurnStepDelta);
        if (stepHook)
        {
            Memory::PatchBytes(reinterpret_cast<uintptr_t>(site + 14), "\xD8\x0D", 2);
            Memory::Write<float*>(reinterpret_cast<uintptr_t>(site + 16), &g_TurnStepDelta);
        }
    }

    spdlog::log(wallHook && stepHook ? spdlog::level::info : spdlog::level::warn,
                "[AIMoveTick] Echelon hooks (bHittingWall={}, TurnSmooth={})",
                wallHook ? "installed" : "FAILED", stepHook ? "installed" : "FAILED");
}
