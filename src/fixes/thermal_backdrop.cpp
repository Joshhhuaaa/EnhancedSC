#include "stdafx.h"
#include "thermal_backdrop.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    constexpr int      REN_ThermalVision = 10;
    constexpr uint32_t PF_FakeBackdrop   = 0x80;

    // BSP surface draw (ebx = FSceneNode, edi = FBspSurf): thermal vision drew fake backdrop surfaces
    void SkipFakeBackdrop(SafetyHookContext& ctx)
    {
        const auto sceneNode = reinterpret_cast<char*>(ctx.ebx);
        const auto surf = reinterpret_cast<char*>(ctx.edi);
        if (sceneNode == nullptr || surf == nullptr)
            return;
        const auto viewport = *reinterpret_cast<char**>(sceneNode + 0x04);
        const auto actor = viewport != nullptr ? *reinterpret_cast<char**>(viewport + 0x34) : nullptr;
        if (actor == nullptr)
            return;
        if (*reinterpret_cast<int*>(actor + 0x404) == REN_ThermalVision         // AActor::RendMap
            && (*reinterpret_cast<uint32_t*>(surf + 0x04) & PF_FakeBackdrop) != 0) // FBspSurf::PolyFlags
            *reinterpret_cast<int*>(ctx.esp + 0x2C) = 0;                          // <= 0 skips the draw
    }
}

void ThermalBackdrop::Initialize()
{
    static SafetyHookMid hook{};
    if (g_GameDLLs.Engine != nullptr)
    {
        if (uint8_t* p = Memory::PatternScan(g_GameDLLs.Engine,
                "8B 44 24 2C 85 C0 0F 8E ?? ?? ?? ?? 8B 43 04 8B 48 34 8B 81 04 04 00 00 83 F8 05", "Thermal fake backdrop"))
            hook = safetyhook::create_mid(p, &SkipFakeBackdrop);
    }

    spdlog::log(hook ? spdlog::level::info : spdlog::level::warn,
                "[ThermalBackdrop] Initialized (hook={})", hook ? "installed" : "FAILED");
}
