#include "stdafx.h"
#include "mission_complete_timer.hpp"

#include "helper.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"
#include "script_bool_reader.hpp"
#include "script_enum_reader.hpp"
#include "enhanced_profile.hpp"

namespace
{
    constexpr unsigned kMissionTimerOffset = 0x474;

    // 13.0f auto-advance threshold, shared by both screens and a third consumer (+0x2F13E) so never patched
    constexpr unsigned kThresholdRva = 0x3D96C;

    constexpr uint8_t kSM_Disabled = 0;

    constexpr uint8_t kPlayerStatsModeDefault        = 1;    // SM_Ghost
    constexpr bool    kMissionFailedQuickMenuDefault = true;
    constexpr bool    kPermadeathDefault             = false;

    float    g_threshold     = 13.0f;
    uint32_t g_thresholdBits = 0x41500000;
    float    g_holdPoint     = 12.9f;
    bool     g_captured      = false;

    bool MissionCompleteConditionMet()
    {
        return ScriptEnumReader::Read(L"PlayerStatsMode") != kSM_Disabled;
    }

    bool MissionFailedConditionMet()
    {
        return ScriptEnumReader::ReadBool(L"bMissionFailedQuickMenu")
            && !EnhancedProfile::IsPermadeath();
    }

    void HoldTimer(void* self)
    {
        if (self == nullptr || !g_captured)
            return;

        float* timer = reinterpret_cast<float*>(
            reinterpret_cast<char*>(self) + kMissionTimerOffset);

        // A key press writes exactly the threshold value to advance manually
        if (*reinterpret_cast<uint32_t*>(timer) == g_thresholdBits)
            return;
        if (*timer >= g_holdPoint)
            *timer = g_holdPoint;
    }
}

void MissionCompleteTimer::Initialize()
{
    spdlog::info("MissionCompleteTimer: Initializing...");

    if (g_GameDLLs.EchelonHUD == nullptr)
    {
        spdlog::warn("MissionCompleteTimer: EchelonHUD handle null; skipping.");
        return;
    }

    const uintptr_t base = reinterpret_cast<uintptr_t>(g_GameDLLs.EchelonHUD);
    const float* thr = reinterpret_cast<const float*>(base + kThresholdRva);
    g_threshold     = *thr;
    g_thresholdBits = *reinterpret_cast<const uint32_t*>(thr);
    g_holdPoint     = g_threshold - 0.1f;
    g_captured      = true;
    spdlog::info("MissionCompleteTimer: threshold={:g}, holdPoint={:g}",
                 g_threshold, g_holdPoint);

    // Both readers are ticked by checkpoint_quickload's AEPlayerController::Tick hook
    ScriptEnumReader::RegisterEnum(L"PlayerStatsMode", kPlayerStatsModeDefault);
    ScriptEnumReader::RegisterBool(L"bMissionFailedQuickMenu", kMissionFailedQuickMenuDefault);

    // s_MissionComplete Tick stub entry (EchelonHUD.dll+0x115C0), ECX = HUD object
    MAKE_HOOK_MID(g_GameDLLs.EchelonHUD,
        "83 EC 24 53 55 56 8B 74 24 34 33 D2 C7 44 24 0C 00 00 00 00",
        "MissionComplete Tick timer-hold",
        {
            if (MissionCompleteConditionMet())
                HoldTimer(reinterpret_cast<void*>(ctx.ecx));
        });

    // s_MissionFailed Tick stub entry (EchelonHUD.dll+0x104C0), ECX = HUD object
    MAKE_HOOK_MID(g_GameDLLs.EchelonHUD,
        "51 53 56 57 8B 7C 24 14 33 D2 C7 44 24 0C 00 00 00 00",
        "MissionFailed Tick timer-hold",
        {
            if (MissionFailedConditionMet())
                HoldTimer(reinterpret_cast<void*>(ctx.ecx));
        });
}
