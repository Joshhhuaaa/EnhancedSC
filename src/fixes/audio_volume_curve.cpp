#include "stdafx.h"
#include "audio_volume_curve.hpp"
#include "common.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"

#include <safetyhook.hpp>
#include <cmath>

namespace
{
    // DARE's MenuSoundUpdate curve is dB(V) = C3 * 10^(C2 * V), V = 0..255
    constexpr double kC3      = -96.0;
    constexpr double kC2      = -0.01;
    constexpr double kRangeDb = 24.0;

    constexpr uintptr_t kC3Rva              = 0x9390;
    constexpr uintptr_t kMenuSoundUpdateRva = 0x34e0;
    constexpr double    kVanillaC3          = -40.0;

    SafetyHookInline g_hookMenuSoundUpdate{};

    // Pre-distorts the linear slider value so the native curve outputs RangeDb * (x - 1) dB
    float VolumeCurve(float linear)
    {
        if (linear <= 0.0f)   return 0.0f;
        if (linear >= 255.0f) return 255.0f;

        const double x  = static_cast<double>(linear) / 255.0;
        const double dB = kRangeDb * (x - 1.0);

        double Vp = std::log10(dB / kC3) / kC2;
        if (Vp < 0.0)   Vp = 0.0;
        if (Vp > 255.0) Vp = 255.0;
        return static_cast<float>(Vp);
    }

    // v1-v4 are the SFX, Music, Ambient and Voices sliders
    void __fastcall MenuSoundUpdate_Detour(void* thisptr, void* edx,
                                           float v1, float v2, float v3, float v4,
                                           int audioVirt, int eax, int sound3d)
    {
        g_hookMenuSoundUpdate.unsafe_fastcall<void>(
            thisptr, edx,
            VolumeCurve(v1), VolumeCurve(v2), VolumeCurve(v3), VolumeCurve(v4),
            audioVirt, eax, sound3d);
    }
}

void AudioVolumeCurve::Initialize()
{
    const HMODULE dareAudio = g_GameDLLs.DareAudio;
    if (dareAudio == nullptr)
    {
        spdlog::warn("Audio Volume Curve: DareAudio.dll handle is null; skipping.");
        return;
    }
    const uintptr_t base = reinterpret_cast<uintptr_t>(dareAudio);

    // The vanilla -40 dB floor never reaches silence
    const uintptr_t c3Addr  = base + kC3Rva;
    const double    current = *reinterpret_cast<const double*>(c3Addr);
    if (std::abs(current - kVanillaC3) <= 0.001)
    {
        Memory::Write<double>(c3Addr, kC3);
        spdlog::info("Audio Volume Curve: C3 {} dB -> {} dB.", kVanillaC3, kC3);
    }
    else if (std::abs(current - kC3) <= 0.001)
    {
        spdlog::info("Audio Volume Curve: C3 already {} dB.", current);
    }
    else
    {
        spdlog::warn("Audio Volume Curve: unexpected C3 ({} dB, expected {} dB); leaving as-is.",
                     current, kVanillaC3);
    }

    g_hookMenuSoundUpdate = safetyhook::create_inline(
        reinterpret_cast<void*>(base + kMenuSoundUpdateRva), MenuSoundUpdate_Detour);

    if (g_hookMenuSoundUpdate)
        spdlog::info("Audio Volume Curve: MenuSoundUpdate hooked (linear-dB fader, range {} dB).", kRangeDb);
    else
        spdlog::error("Audio Volume Curve: failed to hook MenuSoundUpdate (+0x34e0).");
}
