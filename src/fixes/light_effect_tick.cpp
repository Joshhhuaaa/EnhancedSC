#include "stdafx.h"
#include "light_effect_tick.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

#include <unordered_map>

namespace
{
    constexpr unsigned kActorLevel     = 0x6C;
    constexpr unsigned kActorLightType = 0x1BC;
    constexpr unsigned kLevelTime      = 0x3C4; // ALevelInfo::TimeSeconds
    constexpr unsigned kLightColor     = 0x04;  // FDynamicLight::Color
    constexpr unsigned kRenderColor    = 0x4C;  // FRenderLightInfo color, copied from Color
    constexpr float    kStepsPerSecond = 30.0f;

    enum : uint8_t { LT_Blink = 3, LT_Flicker = 4, LT_Strobe = 5 };

    float*    g_StrobeTime   = nullptr;
    uint32_t* g_StrobeToggle = nullptr;

    struct Held
    {
        int   step;
        float color[4];
    };
    std::unordered_map<const void*, Held> g_Held;

    // The light is rebuilt every frame. Blink and Flicker vary per frame, while Strobe
    // toggles based on TimeSeconds.
    safetyhook::InlineHook g_CtorHook{};
    void* __fastcall Ctor_Hook(char* light, void* /*edx*/, char* actor)
    {
        const uint8_t type = static_cast<uint8_t>(actor[kActorLightType]);
        if (type < LT_Blink || type > LT_Strobe)
            return g_CtorHook.thiscall<void*>(light, actor);

        const float time = *reinterpret_cast<float*>(*reinterpret_cast<char**>(actor + kActorLevel) + kLevelTime);
        const int step = static_cast<int>(time * kStepsPerSecond);
        if (type == LT_Strobe)
        {
            *g_StrobeTime = time;
            *g_StrobeToggle = step & 1;
            return g_CtorHook.thiscall<void*>(light, actor);
        }

        g_CtorHook.thiscall<void*>(light, actor);
        float* color = reinterpret_cast<float*>(light + kLightColor);
        auto [it, inserted] = g_Held.try_emplace(actor);
        Held& held = it->second;
        if (inserted || held.step != step)
        {
            held.step = step;
            memcpy(held.color, color, sizeof(held.color));
        }
        else
        {
            memcpy(color, held.color, sizeof(held.color));
            memcpy(light + kRenderColor, held.color, 3 * sizeof(float));
        }
        return light;
    }
}

void LightEffectTick::Initialize()
{
    if (g_GameDLLs.Engine == nullptr)
        return;

    void* ctor = reinterpret_cast<void*>(GetProcAddress(g_GameDLLs.Engine, "??0FDynamicLight@@QAE@PAVAActor@@@Z"));
    uint8_t* strobe = Memory::PatternScan(g_GameDLLs.Engine,
        "D9 05 ? ? ? ? D8 99 C4 03 00 00 DF E0 F6 C4 44 7B 18 8B 81 C4 03 00 00 A3 ? ? ? ? A1", "Light strobe toggle");

    if (ctor != nullptr && strobe != nullptr)
    {
        g_StrobeTime = *reinterpret_cast<float**>(strobe + 2);
        g_StrobeToggle = *reinterpret_cast<uint32_t**>(strobe + 31);
        g_CtorHook = safetyhook::create_inline(ctor, &Ctor_Hook);
    }

    spdlog::log(g_CtorHook ? spdlog::level::info : spdlog::level::warn,
                "[LightEffectTick] Initialized (hook={})", g_CtorHook ? "installed" : "FAILED");
}
