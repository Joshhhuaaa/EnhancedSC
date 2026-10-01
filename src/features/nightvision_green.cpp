#include "stdafx.h"
#include "nightvision_green.hpp"

#include "wrapper_link.hpp"
#include "script_bool_reader.hpp"
#include "logging.hpp"

namespace
{
    void(WINAPI* g_SetNightVisionGreen)(int) = nullptr;
    int  g_lastSent      = -1;
    bool g_missingLogged = false;

    void OnFrame(void* /*playerController*/)
    {
        if (g_SetNightVisionGreen == nullptr)
        {
            // d3d8.dll is only loaded once the renderer is up
            if (!WrapperLink::Verify() || !WrapperLink::HasFeature(SC_FEAT_NVGREEN))
                return;

            g_SetNightVisionGreen = reinterpret_cast<void(WINAPI*)(int)>(
                WrapperLink::GetProc("SC_SetNightVisionGreen"));
            if (g_SetNightVisionGreen == nullptr)
            {
                if (!g_missingLogged)
                {
                    g_missingLogged = true;
                    spdlog::warn("[NVGreen] wrapper advertises SC_FEAT_NVGREEN but "
                                 "SC_SetNightVisionGreen did not resolve; night vision stays stock");
                }
                return;
            }
            spdlog::info("[NVGreen] SC_SetNightVisionGreen resolved (wrapper '{}'); driving from "
                         "EchelonGameInfo.bEssentialsNightVision", WrapperLink::Name());
        }

        const int active = ScriptBoolReader::Read(L"bEssentialsNightVision") ? 1 : 0;
        if (active != g_lastSent)
        {
            g_SetNightVisionGreen(active);
            g_lastSent = active;
            spdlog::info("[NVGreen] bEssentialsNightVision -> {}", active != 0);
        }
    }
}

void NightVisionGreen::Initialize()
{
    // Default on so a script build without the property still gets the Essentials green
    ScriptBoolReader::RegisterBool(L"bEssentialsNightVision", /*default*/ true);
    ScriptBoolReader::RegisterPerFrameCallback(&OnFrame);
    spdlog::info("[NVGreen] Initialized (EchelonGameInfo.bEssentialsNightVision -> wrapper night-vision green)");
}
