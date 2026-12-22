#include "stdafx.h"
#include "rain_volume_tick.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    constexpr unsigned kActorLevel     = 0x6C;
    constexpr unsigned kLevelTime      = 0x3C4; // ALevelInfo::TimeSeconds
    constexpr unsigned kRainMatScale   = 0x2B0; // AERainVolume::m_RainMatScale
    constexpr unsigned kStackIndex     = 0x14;  // sheet index, U = index * 0.7 + position / m_RainMatScale
    constexpr unsigned kStackToVolume  = 0x1E4; // FMatrix, world to volume space
    constexpr unsigned kStackSceneNode = 0x328; // FSceneNode argument
    constexpr unsigned kNodeViewport   = 0x04;  // FSceneNode::Viewport
    constexpr unsigned kViewportActor  = 0x34;  // UPlayer::Actor
    constexpr unsigned kControllerPawn = 0x2A8; // AController::Pawn
    constexpr unsigned kActorLocation  = 0xD4;
    constexpr float    kUPerIndex      = 0.7f;
    constexpr float    kStepsPerSecond = 30.0f;

    int   g_Step = -1;
    float g_HeldPawn[3];

    // The sheets follow the camera but their texture is anchored to the volume, so running slides it.
    // The slide only looks like rain in 30 Hz jumps. Holding against the camera would also catch its orbit on mouse turns.
    template <int Axis>
    void HoldSlide(SafetyHookContext& ctx)
    {
        const char* volume = reinterpret_cast<const char*>(ctx.ebp);
        const char* node = *reinterpret_cast<const char* const*>(ctx.esp + kStackSceneNode);
        const char* viewport = *reinterpret_cast<const char* const*>(node + kNodeViewport);
        const char* controller = viewport ? *reinterpret_cast<const char* const*>(viewport + kViewportActor) : nullptr;
        const char* pawn = controller ? *reinterpret_cast<const char* const*>(controller + kControllerPawn) : nullptr;
        if (pawn == nullptr)
            return;

        const float* location = reinterpret_cast<const float*>(pawn + kActorLocation);
        const float time = *reinterpret_cast<const float*>(*reinterpret_cast<char* const*>(volume + kActorLevel) + kLevelTime);
        const int step = static_cast<int>(time * kStepsPerSecond);
        if (step != g_Step)
        {
            g_Step = step;
            std::copy_n(location, 3, g_HeldPawn);
        }

        const float* toVolume = reinterpret_cast<const float*>(ctx.esp + kStackToVolume);
        float slide = 0.0f;
        for (int i = 0; i < 3; ++i)
            slide += (g_HeldPawn[i] - location[i]) * toVolume[i * 4 + Axis];

        *reinterpret_cast<float*>(ctx.esp + kStackIndex) =
            slide / (kUPerIndex * *reinterpret_cast<const float*>(volume + kRainMatScale));
    }
}

void RainVolumeTick::Initialize()
{
    if (g_GameDLLs.Engine == nullptr)
        return;

    static SafetyHookMid sheetsX{};
    static SafetyHookMid sheetsY{};
    uint8_t* x = Memory::PatternScan(g_GameDLLs.Engine,
        "C7 44 24 14 00 00 00 00 C6 44 24 1B FF D9 5C 24 3C", "Rain sheets X");
    uint8_t* y = Memory::PatternScan(g_GameDLLs.Engine,
        "C7 44 24 14 00 00 00 00 C6 44 24 13 FF D9 5C 24 3C", "Rain sheets Y");
    if (x != nullptr && y != nullptr)
    {
        sheetsX = safetyhook::create_mid(x + 8, &HoldSlide<1>);
        sheetsY = safetyhook::create_mid(y + 8, &HoldSlide<0>);
    }

    spdlog::log(sheetsX && sheetsY ? spdlog::level::info : spdlog::level::warn,
                "[RainVolumeTick] Initialized (sheetsX={}, sheetsY={})",
                sheetsX ? "installed" : "FAILED", sheetsY ? "installed" : "FAILED");
}
