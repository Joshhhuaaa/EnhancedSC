#include "stdafx.h"
#include "fog_echelon_lights.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    constexpr bool bKeepFoggedEchelonLights = true;
}

// DrawWorld sets LE_None on any Echelon light whose zone has bDistanceFog,
// causing the light to fall back to a standard UE2 light for the remainder
// of the level.
void FogEchelonLights::Initialize()
{
    if (!bKeepFoggedEchelonLights || g_GameDLLs.Engine == nullptr)
        return;

    uint8_t* p = Memory::PatternScan(g_GameDLLs.Engine, "F6 80 B0 02 00 00 04 74 0B C6 87 C4 01 00 00 00",
                                     "Fogged Echelon light demotion");
    if (p)
        Memory::PatchBytes(reinterpret_cast<uintptr_t>(p + 7), "\xEB", 1);

    spdlog::log(p ? spdlog::level::info : spdlog::level::warn,
                "[FogEchelonLights] Initialized (patch={})", p ? "applied" : "FAILED");
}
