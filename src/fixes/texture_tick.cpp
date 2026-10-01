#include "stdafx.h"
#include "texture_tick.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    constexpr unsigned kMaxFrameRate = 0xA8; // UTexture::MaxFrameRate
    constexpr unsigned kAccumulator  = 0xAC; // only used by the MaxFrameRate != 0 path
    constexpr float    kStep         = 1.0f / 30.0f;

    // MaxFrameRate 0 advances one animation frame per Tick, i.e. per rendered frame
    safetyhook::InlineHook g_TickHook{};
    void __fastcall Tick_Hook(char* texture, void* /*edx*/, float deltaSeconds)
    {
        if (*reinterpret_cast<float*>(texture + kMaxFrameRate) != 0.0f || !(deltaSeconds > 0.0f))
            return g_TickHook.thiscall<void>(texture, deltaSeconds);

        float& accumulator = *reinterpret_cast<float*>(texture + kAccumulator);
        accumulator += deltaSeconds;
        if (accumulator < kStep)
            return;
        accumulator = (std::min)(accumulator - kStep, kStep);
        g_TickHook.thiscall<void>(texture, deltaSeconds);
    }
}

void TextureTick::Initialize()
{
    if (g_GameDLLs.Engine != nullptr)
    {
        if (void* fn = reinterpret_cast<void*>(GetProcAddress(g_GameDLLs.Engine, "?Tick@UTexture@@UAEXM@Z")))
            g_TickHook = safetyhook::create_inline(fn, &Tick_Hook);
    }

    spdlog::log(g_TickHook ? spdlog::level::info : spdlog::level::warn,
                "[TextureTick] Initialized (hook={})", g_TickHook ? "installed" : "FAILED");
}
