#include "stdafx.h"
#include "bsp_wireframe.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    constexpr int REN_Wire = 1;

    using StaticClassFn           = void*(__cdecl*)();
    using StaticConstructObjectFn = void*(__cdecl*)(void* cls, void* outer, int name, uint32_t flags,
                                                    void* objTemplate, void* error, int unknown);
    using AddToRootFn             = void(__thiscall*)(void* object);

    StaticClassFn           g_ShaderClass           = nullptr;
    StaticClassFn           g_TransientPackage      = nullptr;
    StaticConstructObjectFn g_StaticConstructObject = nullptr;
    AddToRootFn             g_AddToRoot             = nullptr;
    void**                  g_GError                = nullptr;
    void*                   g_WireShader            = nullptr;

    // BSP surface draw (ebx = FLevelSceneNode), at RI->SetMaterial: retail dropped the stock
    // IsWire branch here, so rmode 1 drew BSP solid and textured.
    void UseWireShader(SafetyHookContext& ctx)
    {
        const auto sceneNode = reinterpret_cast<char*>(ctx.ebx);
        const auto viewport = *reinterpret_cast<char**>(sceneNode + 0x04);
        const auto actor = viewport != nullptr ? *reinterpret_cast<char**>(viewport + 0x34) : nullptr;
        if (actor == nullptr || *reinterpret_cast<int*>(actor + 0x404) != REN_Wire) // AActor::RendMap
            return;

        if (g_WireShader == nullptr)
        {
            g_WireShader = g_StaticConstructObject(g_ShaderClass(), g_TransientPackage(), 0, 0, nullptr, *g_GError, 0);
            if (g_WireShader == nullptr)
                return;
            g_AddToRoot(g_WireShader);
            *reinterpret_cast<uint32_t*>(static_cast<char*>(g_WireShader) + 0x6C) |= 2; // UShader::Wireframe
        }
        *reinterpret_cast<void**>(ctx.esp) = g_WireShader;
    }
}

void BspWireframe::Initialize()
{
    static SafetyHookMid hook{};
    if (g_GameDLLs.Engine != nullptr && g_GameDLLs.Core != nullptr)
    {
        g_ShaderClass           = reinterpret_cast<StaticClassFn>(GetProcAddress(g_GameDLLs.Engine, "?StaticClass@UShader@@SAPAVUClass@@XZ"));
        g_TransientPackage      = reinterpret_cast<StaticClassFn>(GetProcAddress(g_GameDLLs.Core, "?GetTransientPackage@UObject@@SAPAVUPackage@@XZ"));
        g_StaticConstructObject = reinterpret_cast<StaticConstructObjectFn>(GetProcAddress(g_GameDLLs.Core,
                                      "?StaticConstructObject@UObject@@SAPAV1@PAVUClass@@PAV1@VFName@@K1PAVFOutputDevice@@H@Z"));
        g_AddToRoot             = reinterpret_cast<AddToRootFn>(GetProcAddress(g_GameDLLs.Core, "?AddToRoot@UObject@@QAEXXZ"));
        g_GError                = reinterpret_cast<void**>(GetProcAddress(g_GameDLLs.Core, "?GError@@3PAVFOutputDeviceError@@A"));

        if (g_ShaderClass != nullptr && g_TransientPackage != nullptr && g_StaticConstructObject != nullptr
            && g_AddToRoot != nullptr && g_GError != nullptr)
        {
            if (uint8_t* p = Memory::PatternScan(g_GameDLLs.Engine,
                    "FF 52 3C 8B 16 6A 00 6A 00 6A 00 8B CE 55 FF 52 54", "BSP surface SetMaterial"))
                hook = safetyhook::create_mid(p + 0xE, &UseWireShader);
        }
    }

    spdlog::log(hook ? spdlog::level::info : spdlog::level::warn,
                "[BspWireframe] Initialized (hook={})", hook ? "installed" : "FAILED");
}
