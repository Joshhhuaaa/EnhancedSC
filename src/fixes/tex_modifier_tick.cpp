#include "stdafx.h"
#include "tex_modifier_tick.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

#include <unordered_map>

namespace
{
    constexpr unsigned kRotatorRotation = 0x98; // Pitch, Yaw, Roll
    constexpr unsigned kRotatorFlags    = 0xA4; // bit 0 ConstantRotation
    constexpr unsigned kOscillatorRateU = 0x58;
    constexpr unsigned kOscillatorRateV = 0x5C;
    constexpr unsigned kPannerRate      = 0x64;

    // Above these, a 30 Hz sample can land at a noticeably different point each frame, and the
    // modifier only looks as intended at 30 Hz. Slower modifiers have smooth motion.
    constexpr int   kFastRotation = 4096 * 30; // 1/16 turn per step
    constexpr float kFastRate     = 15.0f;     // half a cycle / half a UV per step

    constexpr double kStepsPerSecond = 30.0;

    struct Held
    {
        int64_t step;
        float   m[16];
    };
    std::unordered_map<const void*, Held> g_Held;

    int64_t Step()
    {
        static const double frequency = []
        {
            LARGE_INTEGER f;
            QueryPerformanceFrequency(&f);
            return static_cast<double>(f.QuadPart);
        }();
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        return static_cast<int64_t>(static_cast<double>(now.QuadPart) / frequency * kStepsPerSecond);
    }

    bool IsFastRotator(const char* modifier)
    {
        if (!(modifier[kRotatorFlags] & 1))
            return false;
        const int* rotation = reinterpret_cast<const int*>(modifier + kRotatorRotation);
        return (std::max)({ std::abs(rotation[0]), std::abs(rotation[1]), std::abs(rotation[2]) }) >= kFastRotation;
    }

    bool IsFastOscillator(const char* modifier)
    {
        return (std::max)(std::fabs(*reinterpret_cast<const float*>(modifier + kOscillatorRateU)),
                          std::fabs(*reinterpret_cast<const float*>(modifier + kOscillatorRateV))) >= kFastRate;
    }

    bool IsFastPanner(const char* modifier)
    {
        return std::fabs(*reinterpret_cast<const float*>(modifier + kPannerRate)) >= kFastRate;
    }

    template <bool (*IsFast)(const char*)>
    struct Hook
    {
        static inline safetyhook::InlineHook hook{};

        // These read the clock straight from rdtsc, so hold the matrix per object for each 30 Hz step instead
        static float* __fastcall GetMatrix(char* modifier)
        {
            float* m = hook.thiscall<float*>(modifier);
            if (m == nullptr || !IsFast(modifier))
                return m;

            const int64_t step = Step();
            auto [it, inserted] = g_Held.try_emplace(modifier);
            Held& held = it->second;
            if (inserted || held.step != step)
            {
                held.step = step;
                memcpy(held.m, m, sizeof(held.m));
            }
            else
                memcpy(m, held.m, sizeof(held.m));
            return m;
        }

        static bool Install(const char* name)
        {
            if (void* fn = reinterpret_cast<void*>(GetProcAddress(g_GameDLLs.Engine, name)))
                hook = safetyhook::create_inline(fn, &GetMatrix);
            return static_cast<bool>(hook);
        }
    };
}

void TexModifierTick::Initialize()
{
    if (g_GameDLLs.Engine == nullptr)
        return;

    const bool rotator    = Hook<IsFastRotator>::Install("?GetMatrix@UTexRotator@@UAEPAVFMatrix@@XZ");
    const bool oscillator = Hook<IsFastOscillator>::Install("?GetMatrix@UTexOscillator@@UAEPAVFMatrix@@XZ");
    const bool panner     = Hook<IsFastPanner>::Install("?GetMatrix@UTexPanner@@UAEPAVFMatrix@@XZ");

    spdlog::log(rotator && oscillator && panner ? spdlog::level::info : spdlog::level::warn,
                "[TexModifierTick] Initialized (rotator={}, oscillator={}, panner={})",
                rotator ? "installed" : "FAILED", oscillator ? "installed" : "FAILED", panner ? "installed" : "FAILED");
}
