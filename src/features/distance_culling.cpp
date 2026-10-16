#include "stdafx.h"
#include "distance_culling.hpp"
#include "common.hpp"
#include "config.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"
#include "script_bool_reader.hpp"

namespace
{
    Config::Value bLODDistance{ "Echelon.EchelonGameInfo", "bLODDistance", true };
}

void DistanceCulling::Initialize() const
{
    // Always hooked so the menu toggle applies live; the ini value is only the initial default
    ScriptBoolReader::RegisterBool(L"bLODDistance", bLODDistance != 0);

    if (uint8_t* SkeletalLODResult = Memory::PatternScan(g_GameDLLs.Engine, "A8 ? 0F 84 ? ? ? ? A8 ? 0F 85 ? ? ? ? 83 F9", "Skeletal LOD"))
    {
        static SafetyHookMid SkeletalLODMidHook {};
        SkeletalLODMidHook = safetyhook::create_mid(SkeletalLODResult,
            [](SafetyHookContext& ctx)
            {
                if (ScriptBoolReader::Read(L"bLODDistance"))
                    ctx.ecx = 0xA;
            });
        LOG_HOOK(SkeletalLODMidHook, "Skeletal LOD")
    }

}
