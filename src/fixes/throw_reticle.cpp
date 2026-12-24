#include "stdafx.h"
#include "throw_reticle.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    constexpr unsigned kFinalBlendFlags = 0x5C; // bit 1: TwoSided

    // The grenade reticle draws after the actors without setting a cull mode, so a mirrored actor drawn last
    // leaves its reversed culling behind and the reticle is culled.
    void OnReticleMaterial(SafetyHookContext& ctx)
    {
        *reinterpret_cast<uint32_t*>(ctx.eax + kFinalBlendFlags) |= 2;
    }
}

void ThrowReticle::InitEchelonHooks()
{
    static SafetyHookMid hook{};
    if (g_GameDLLs.Echelon != nullptr)
    {
        if (uint8_t* result = Memory::PatternScan(g_GameDLLs.Echelon,
                "89 50 4C 8B 0D ? ? ? ? C6 41 50 02", "AEPlayerController throw reticle material"))
            hook = safetyhook::create_mid(result, &OnReticleMaterial);
    }

    spdlog::log(hook ? spdlog::level::info : spdlog::level::warn,
                "[ThrowReticle] Initialized (hook={})", hook ? "installed" : "FAILED");
}
