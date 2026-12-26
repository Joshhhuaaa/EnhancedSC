#include "stdafx.h"
#include "shadow_buffers.hpp"

#include "common.hpp"
#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    constexpr bool bForceShadowBuffers = true; // false = ForceShadowMode and EmulateGF2Mode work as in the stock game
}

// ForceShadowMode=0 and EmulateGF2Mode=1 select the projector fallback in two places: SetRes in D3DDrv,
// and the exe's startup, which also lowers GraphicsCaps so the shadow buffer lights are switched off.
// EmulateGF2Mode turns the pixel shader effects off there as well.
void ShadowBuffers::InitD3DDrvHooks()
{
    if (!bForceShadowBuffers || g_GameDLLs.D3DDrv == nullptr)
        return;

    // The mode is always 1 (buffer) instead of the ini, -SHADOWMODE= or auto-detected one
    uint8_t* mode = Memory::PatternScan(g_GameDLLs.D3DDrv, "39 7C 24 14 74 06 89 7C 24 10 EB 08 8B 44 24 10 3B C7 75 34",
                                        "Shadow mode");
    if (mode)
    {
        Memory::PatchBytes(reinterpret_cast<uintptr_t>(mode + 4), "\xEB", 1);
        Memory::PatchBytes(reinterpret_cast<uintptr_t>(mode + 12), "\x8B\xC3\x90\x90", 4); // mov eax, ebx
    }

    uint8_t* caps = Memory::PatternScan(baseModule, "FF 52 04 83 BD ? ? ? ? 00 75 1C A1 ? ? ? ? 8B 08 33 D2 8A 51 40 83 FA 02 75 0B",
                                        "Projector GraphicsCaps");
    if (caps)
        Memory::PatchBytes(reinterpret_cast<uintptr_t>(caps + 10), "\xEB", 1);

    uint8_t* gf2 = Memory::PatternScan(baseModule, "FF 52 04 83 BD ? ? ? ? 00 74 17 A1 ? ? ? ? 8B 08 C6 41 40 00",
                                       "EmulateGF2Mode");
    if (gf2)
        Memory::PatchBytes(reinterpret_cast<uintptr_t>(gf2 + 10), "\xEB", 1);

    spdlog::log(mode && caps && gf2 ? spdlog::level::info : spdlog::level::warn,
                "[ShadowBuffers] Initialized (mode={}, caps={}, gf2={})", mode ? "patched" : "FAILED",
                caps ? "patched" : "FAILED", gf2 ? "patched" : "FAILED");
}
