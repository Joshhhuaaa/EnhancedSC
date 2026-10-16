#include "stdafx.h"
#include "controller_rumble.hpp"

#include "config.hpp"
#include "helper.hpp"
#include "logging.hpp"
#include "hook_dlls.hpp"
#include "sdl_controller.hpp"


namespace
{
    Config::Value bEnableRumble{ "Echelon.EchelonGameInfo", "bEnableRumble", true };

    void UpdateRumble(const float vibrateStrength, const float shakeStrength)
    {
        SDLController_Rumble(vibrateStrength, shakeStrength); // low-freq (light), high-freq (heavy)
    }
}



void ControllerRumble::Fix()
{
    if (!bEnableRumble)
    {
        return;
    }
    
    MAKE_HOOK_MID(g_GameDLLs.Engine, "5F 89 4C 24", "Intercept APlayerController::UpdateRumble(float strength)", {
        UpdateRumble(std::bit_cast<float>(ctx.ecx), std::bit_cast<float>(ctx.edx));
        });

}
