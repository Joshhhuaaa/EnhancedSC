#include "stdafx.h"
#include "dof_feedback.hpp"

#include <cmath>

#include <safetyhook.hpp>

#include "hook_dlls.hpp"
#include "script_bool_reader.hpp"
#include "script_enum_reader.hpp"
#include "logging.hpp"

namespace
{
    // Xbox default.xbe constants; the Xbox decays per frame at a locked 30 fps
    constexpr float kUICoef      = 0.95f;
    constexpr float kDecayStep   = 0.01f;
    constexpr int   kDecayHz     = 30;

    constexpr int   kRenThermalVision    = 10;
    constexpr int   kRenNightVision      = 11;
    constexpr float kDepthByteScale      = 0.00778f;

    void(WINAPI* g_SetDOFParams)(float, int, float) = nullptr;
    void(WINAPI* g_SetDOFFocusWorld)(float, float, float) = nullptr;
    bool g_exportMissingLogged = false;
    bool g_exportFoundLogged   = false;

    bool ResolveExport()
    {
        if (g_SetDOFParams != nullptr)
            return true;

        const HMODULE d3d8 = GetModuleHandleA("d3d8.dll");
        if (d3d8 == nullptr)
            return false;

        g_SetDOFParams = reinterpret_cast<decltype(g_SetDOFParams)>(
            GetProcAddress(d3d8, "SC_SetDOFParams"));
        g_SetDOFFocusWorld = reinterpret_cast<decltype(g_SetDOFFocusWorld)>(
            GetProcAddress(d3d8, "SC_SetDOFFocusWorld"));

        if (g_SetDOFParams == nullptr)
        {
            if (!g_exportMissingLogged)
            {
                g_exportMissingLogged = true;
                spdlog::warn("[DOF] d3d8.dll does not export SC_SetDOFParams "
                             "(stock/old wrapper?) - Xbox screen blur disabled");
            }
            return false;
        }

        if (!g_exportFoundLogged)
        {
            g_exportFoundLogged = true;
            spdlog::info("[DOF] SC_SetDOFParams resolved at 0x{:08x}; "
                         "SC_SetDOFFocusWorld {} (camera-space sniper focus {})",
                         reinterpret_cast<uintptr_t>(g_SetDOFParams),
                         g_SetDOFFocusWorld != nullptr ? "resolved" : "MISSING (old wrapper)",
                         g_SetDOFFocusWorld != nullptr ? "active" : "-> euclidean fallback");
        }
        return true;
    }

    float     g_uiCoef       = 0.0f;
    long long g_qpcFreq      = 0;
    long long g_lastDecayQpc = 0;
    void*     g_lastPC       = nullptr;
    bool      g_loggedFirstBlur = false;

    bool      g_lastStopRender = false;
    bool      g_lastHudValid   = false;
    bool      g_lastZoomActive = false;
    bool      g_lastNightVision = false;
    bool      g_lastPopObject   = false;
    bool      g_lastSniperScope = false;
    uint64_t  g_frameCount     = 0;
    long long g_lastHeartbeatQpc = 0;

    void OnFrame(void* playerController)
    {
        if (!ResolveExport())
            return;

        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        if (g_qpcFreq == 0)
        {
            LARGE_INTEGER freq;
            QueryPerformanceFrequency(&freq);
            g_qpcFreq = freq.QuadPart;
            g_lastDecayQpc = now.QuadPart;
        }

        // A new controller means level travel; the old level's frame must not smear into the new one
        if (playerController != g_lastPC)
        {
            g_lastPC = playerController;
            g_uiCoef = 0.0f;
        }

        const bool enabled = ScriptBoolReader::Read(L"bEnableDOF");
        if (!enabled)
        {
            g_uiCoef = 0.0f;
            g_lastDecayQpc = now.QuadPart;
            g_SetDOFParams(0.0f, 0, -1.0f);
            return;
        }

        const int  rendMap     = ScriptEnumReader::ReadInt(L"RendMap");
        const bool nightVision = (rendMap == kRenNightVision) &&
            ScriptBoolReader::Read(L"bEnableVisionDOF");
        void* const interaction = ScriptEnumReader::ReadPtr(L"Interaction");
        const bool popObject   = interaction != nullptr &&
            ScriptEnumReader::ObjectIsA(interaction, L"EPopObjectInteraction") &&
            ScriptBoolReader::Read(L"bEnableObjectDOF");
        // iRenderMask 1 = SniperMode, 5 = Binoculars
        // A cinematic keeps the scope's mask so sniping resumes after it
        const int  renderMask  = ScriptEnumReader::ReadInt(L"iRenderMask");
        // Binoculars have no DOF of their own, they only refocus the night vision one
        const bool sniperScope = ((renderMask == 1 && ScriptBoolReader::Read(L"bEnableSniperDOF")) ||
                                  (renderMask == 5 && nightVision)) &&
            !ScriptEnumReader::ReadBool(L"bInCinematic");

        const bool stopRender = ScriptEnumReader::ReadBool(L"bStopRenderWorld");
        const bool hudValid   = ScriptEnumReader::ReadPtr(L"myHUD") != nullptr;

        ++g_frameCount;
        if (g_lastHeartbeatQpc == 0)
            g_lastHeartbeatQpc = now.QuadPart;
        if (now.QuadPart - g_lastHeartbeatQpc >= 10 * g_qpcFreq)
        {
            g_lastHeartbeatQpc = now.QuadPart;
            spdlog::info("[DOF] heartbeat: ticks={} stop={} hud={} zoom={:.3f} uiCoef={:.2f} rendMap={}",
                         g_frameCount, stopRender, hudValid,
                         ScriptEnumReader::ReadFloat(L"ZoomLevel"), g_uiCoef,
                         ScriptEnumReader::ReadInt(L"RendMap"));
        }

        if (stopRender && hudValid)
        {
            g_uiCoef = kUICoef;
            g_lastDecayQpc = now.QuadPart;

            if (!g_loggedFirstBlur)
            {
                g_loggedFirstBlur = true;
                spdlog::info("[DOF] UI feedback blur engaged (bStopRenderWorld set, coef={})", kUICoef);
            }
        }
        else if (g_uiCoef > 0.0f)
        {
            const long long tickLen = g_qpcFreq / kDecayHz;
            long long steps = (now.QuadPart - g_lastDecayQpc) / tickLen;
            if (steps > 0)
            {
                g_lastDecayQpc += steps * tickLen;
                if (steps > 100)
                    steps = 100; // a full 0.95 ramp is 95 steps
                g_uiCoef -= kDecayStep * static_cast<float>(steps);
                if (g_uiCoef < 0.0f)
                    g_uiCoef = 0.0f;
            }
        }
        else
        {
            g_lastDecayQpc = now.QuadPart;
        }

        // Scripts still set ZoomLevel from pan speed while sniping; the Xbox scope blurs by it
        float zoom = ScriptEnumReader::ReadFloat(L"ZoomLevel");
        zoom = (zoom >= 0.0f) ? ((zoom <= 1.0f) ? zoom : 1.0f) : 0.0f;

        const bool zoomActive = zoom > 0.0f;
        if (stopRender != g_lastStopRender || hudValid != g_lastHudValid ||
            zoomActive != g_lastZoomActive)
        {
            spdlog::info("[DOF] state: stop={} hud={} zoom={:.3f} uiCoef={:.2f} (tick {})",
                         stopRender, hudValid, zoom, g_uiCoef, g_frameCount);
            g_lastStopRender = stopRender;
            g_lastHudValid   = hudValid;
            g_lastZoomActive = zoomActive;
        }

        const float coef = (zoom > g_uiCoef) ? zoom : g_uiCoef;

        // Thermal vision uses its own pipeline. Menus freeze the world so its depth is stale,
        // and a lockpick Interaction stays set through a pause
        const bool  dofActive = (nightVision || popObject || sniperScope) &&
                                rendMap != kRenThermalVision &&
                                !stopRender;
        // bit0 = active, bit1 = night vision, bit2 = world-space focus sent this tick
        const int dofFlags = (dofActive ? 1 : 0) | (nightVision ? 2 : 0);
        float focusByte = -1.0f;
        int   focusFlags = dofFlags;
        if (popObject)
        {
            // Xbox pop-object shots blur all visible depth; the popped panel is sharp by render order
            focusByte = 255.0f;
        }
        else if (sniperScope)
        {
            float target[3], loc[3];
            if (ScriptEnumReader::ReadVector(L"m_targetLocation", target) &&
                ScriptEnumReader::ReadVector(L"Location", loc))
            {
                // Euclidean distance reads short of camera depth at range; the wrapper uses the real view transform
                if (g_SetDOFFocusWorld != nullptr)
                {
                    g_SetDOFFocusWorld(target[0], target[1], target[2]);
                    focusFlags |= 4;
                }
                // Still needed for older wrappers and the first frame after a load
                const float dx = target[0] - loc[0];
                const float dy = target[1] - loc[1];
                const float dz = target[2] - loc[2];
                focusByte = std::sqrt(dx * dx + dy * dy + dz * dz) * kDepthByteScale;
                if (focusByte > 255.0f)
                    focusByte = 255.0f;
            }
        }
        g_SetDOFParams(coef, focusFlags, focusByte);

        if (nightVision != g_lastNightVision || popObject != g_lastPopObject ||
            sniperScope != g_lastSniperScope)
        {
            g_lastNightVision = nightVision;
            g_lastPopObject   = popObject;
            g_lastSniperScope = sniperScope;
            spdlog::info("[DOF] trigger: nightVision={} (RendMap={}) popObject={} sniper={} stop={} -> dofActive={} focus={}",
                         nightVision, rendMap, popObject, sniperScope, stopRender, dofActive, focusByte);
        }
    }

    // The goggles' actor tick flips RendMap after the PlayerController tick, so only Draw-time
    // sends match the frame about to render (Draw also keeps running while paused)
    SafetyHookInline g_hkEngineDraw = {};

    void __fastcall EngineDrawHook(void* self, void* edx,
                                   void* viewport, int blit, uint8_t* hitData, int* hitSize)
    {
        if (g_lastPC != nullptr)
            OnFrame(g_lastPC);
        g_hkEngineDraw.unsafe_fastcall<void>(self, edx, viewport, blit, hitData, hitSize);
    }
}

void DOFFeedback::Initialize()
{
    ScriptEnumReader::RegisterBool(L"bStopRenderWorld", false);
    ScriptEnumReader::RegisterFloat(L"ZoomLevel", 0.0f);
    ScriptEnumReader::RegisterPtr(L"myHUD");
    ScriptEnumReader::RegisterInt(L"RendMap", 0);
    ScriptEnumReader::RegisterPtr(L"Interaction");
    ScriptEnumReader::RegisterVector(L"m_targetLocation");
    ScriptEnumReader::RegisterVector(L"Location");
    ScriptEnumReader::RegisterInt(L"iRenderMask", 0);
    ScriptEnumReader::RegisterBool(L"bInCinematic", false);

    ScriptBoolReader::RegisterBool(L"bEnableDOF", true);
    ScriptBoolReader::RegisterBool(L"bEnableVisionDOF", true);
    ScriptBoolReader::RegisterBool(L"bEnableObjectDOF", true);
    ScriptBoolReader::RegisterBool(L"bEnableSniperDOF", true);

    // Maintains g_lastPC and is the fallback sender if the Draw hook fails to install
    ScriptBoolReader::RegisterPostTickCallback(&OnFrame);

    if (g_GameDLLs.Engine != nullptr)
    {
        void* const drawFn = reinterpret_cast<void*>(GetProcAddress(
            g_GameDLLs.Engine, "?Draw@UGameEngine@@UAEXPAVUViewport@@HPAEPAH@Z"));
        if (drawFn != nullptr)
        {
            g_hkEngineDraw = safetyhook::create_inline(drawFn,
                reinterpret_cast<void*>(&EngineDrawHook));
            if (g_hkEngineDraw)
                spdlog::info("[DOF] UGameEngine::Draw hook installed "
                             "(frame-accurate trigger send; fixes the NV-off 1-frame glow flash)");
            else
                spdlog::error("[DOF] UGameEngine::Draw hook FAILED - falling back to "
                              "post-tick sends (NV-off may flash glow for one frame)");
        }
        else
        {
            spdlog::error("[DOF] UGameEngine::Draw export not found - falling back to "
                          "post-tick sends (NV-off may flash glow for one frame)");
        }
    }
    else
    {
        spdlog::warn("[DOF] Engine.dll not loaded at Initialize - Draw hook skipped, "
                     "post-tick sends only");
    }

    spdlog::info("[DOF] Initialized (Xbox feedback-blur triggers, Phase 1)");
}
