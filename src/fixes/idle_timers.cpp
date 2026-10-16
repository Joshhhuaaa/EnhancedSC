#include "stdafx.h"
#include "idle_timers.hpp"

#include <limits>

#include "config.hpp"
#include "helper.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"
#include "script_bool_reader.hpp"

namespace
{
    Config::Value bDisableMenuIdleTimer{ "Echelon.EchelonGameInfo", "bDisableMenuIdleTimer", false };

    // Threshold EchelonHUD's demo/inactivity idle timer compares against
    float*  g_DemoTimerTarget   = nullptr;
    float   g_OriginalTimer     = 0.0f;
    bool    g_TimerOriginalSaved = false;
    bool    g_TimerCurrentlyPatched = false;

    void WriteTimerFloat(float v)
    {
        if (g_DemoTimerTarget == nullptr) return;
        DWORD oldProtect;
        VirtualProtect(g_DemoTimerTarget, sizeof(float),
                       PAGE_EXECUTE_READWRITE, &oldProtect);
        *g_DemoTimerTarget = v;
        VirtualProtect(g_DemoTimerTarget, sizeof(float),
                       oldProtect, &oldProtect);
    }

    void OnPerFrame(void* /*pc*/)
    {
        if (g_DemoTimerTarget == nullptr || !g_TimerOriginalSaved)
            return;

        const bool wantPatched = ScriptBoolReader::Read(L"bDisableMenuIdleTimer");
        if (wantPatched == g_TimerCurrentlyPatched)
            return;

        if (wantPatched)
        {
            WriteTimerFloat(std::numeric_limits<float>::max());
            spdlog::info("IdleTimers: live toggle -> ON (demo timer = FLT_MAX)");
        }
        else
        {
            WriteTimerFloat(g_OriginalTimer);
            spdlog::info("IdleTimers: live toggle -> OFF (demo timer = {:g})",
                         g_OriginalTimer);
        }
        g_TimerCurrentlyPatched = wantPatched;
    }
}

void IdleTimers::Initialize()
{
    spdlog::info("IdleTimers: Initializing...");

    // Demo timer float compare; only a layout check, the threshold is read at a fixed offset
    if (uint8_t* IdleTimerResult = Memory::PatternScan(g_GameDLLs.EchelonHUD,
            "D8 1D ? ? ? ? DF E0 25 ? ? ? ? 75 ? A1", "Demo Timer"))
    {
        uintptr_t baseAddress = reinterpret_cast<uintptr_t>(g_GameDLLs.EchelonHUD);
        g_DemoTimerTarget = reinterpret_cast<float*>(baseAddress + 0x3D8A4);

        g_OriginalTimer       = *g_DemoTimerTarget;
        g_TimerOriginalSaved  = true;
        g_TimerCurrentlyPatched = false;

        spdlog::info("IdleTimers: captured original threshold = {:g}",
                     g_OriginalTimer);
    }
    else
    {
        return;
    }

    ScriptBoolReader::RegisterBool(L"bDisableMenuIdleTimer", bDisableMenuIdleTimer != 0);

    ScriptBoolReader::RegisterPerFrameCallback(&OnPerFrame);
}
