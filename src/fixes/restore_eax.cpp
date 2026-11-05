#include "stdafx.h"
#include "restore_eax.hpp"
#include "common.hpp"
#include "logging.hpp"


void RestoreEAX::Initialize()
{
    if (uint8_t* SkeletalLODResult = Memory::PatternScan(baseModule, "FF 92 ? ? ? ? 89 85", "Restore EAX"))
    {
        Memory::PatchBytes(reinterpret_cast<uintptr_t>(SkeletalLODResult), "\xFF\x92\x20", 3);
        spdlog::info("Restore EAX: Patched instruction.");
    }

    // Fixes the startup audio volume update calling the wrong vtable function
    if (uint8_t* MenuSoundUpdateResult = Memory::PatternScan(baseModule, "FF 92 A8 00 00 00 8B 85", "Startup MenuSoundUpdate"))
    {
        Memory::PatchBytes(reinterpret_cast<uintptr_t>(MenuSoundUpdateResult) + 2, "\xAC", 1);
        spdlog::info("Startup MenuSoundUpdate: Patched instruction.");
    }
}
