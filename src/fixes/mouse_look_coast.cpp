#include "stdafx.h"
#include "mouse_look_coast.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    constexpr unsigned kCamController = 0x12B4; // AEPlayerCam -> EPlayerController
    constexpr unsigned kCamTurnRate   = 0x131C; // stick ramp state, also read by EWeapon for turn spread
    constexpr unsigned kCamLookRate   = 0x1320;
    constexpr unsigned kMouseX        = 0x3CC;  // PlayerController::aMouseX
    constexpr unsigned kMouseY        = 0x3D0;

    void* g_MouseCam = nullptr;

    float& At(char* object, unsigned offset)
    {
        return *reinterpret_cast<float*>(object + offset);
    }

    // Mouse input stores raw aTurn/aLookUp values, way beyond a controller thumbstick's [-1,1].
    // The next frame damps from there toward zero, so the camera keeps spinning after a flick.
    void BeforeLookInput(SafetyHookContext& ctx)
    {
        char* cam = reinterpret_cast<char*>(ctx.esi);
        char* controller = *reinterpret_cast<char**>(cam + kCamController);
        const bool mouse = At(controller, kMouseX) != 0.0f || At(controller, kMouseY) != 0.0f;
        if (!mouse && g_MouseCam == cam)
        {
            At(cam, kCamTurnRate) = 0.0f;
            At(cam, kCamLookRate) = 0.0f;
        }
        g_MouseCam = mouse ? cam : nullptr;
    }
}

void MouseLookCoast::InitEchelonHooks()
{
    static SafetyHookMid hook{};
    if (g_GameDLLs.Echelon != nullptr)
    {
        if (uint8_t* result = Memory::PatternScan(g_GameDLLs.Echelon,
                "8B 8E B4 12 00 00 D9 81 CC 03 00 00 D8 1D ?? ?? ?? ?? 8D 91 E0 00 00 00", "AEPlayerCam look input"))
            hook = safetyhook::create_mid(result, &BeforeLookInput);
    }

    spdlog::log(hook ? spdlog::level::info : spdlog::level::warn,
                "[MouseLookCoast] Initialized (hook={})", hook ? "installed" : "FAILED");
}
