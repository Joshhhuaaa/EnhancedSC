#include "stdafx.h"
#include "video_settings.hpp"

#include "script_bool_reader.hpp"
#include "wrapper_link.hpp"
#include "logging.hpp"

namespace
{
    constexpr const wchar_t* kPropAniso = L"AnisotropicFiltering";
    constexpr const wchar_t* kPropSMAA  = L"bEnableSMAA";
    constexpr const wchar_t* kPropVSync = L"bEnableVSync";

    // EAnisotropicFiltering ordinal -> multiplier, the wrapper treats 1 as off
    constexpr int kAnisoMul[] = { 1, 2, 4, 8, 16 };
    constexpr uint8_t kAnisoMaxIdx = 4;

    constexpr uint8_t kAnisoDefaultIdx = kAnisoMaxIdx;

    void(WINAPI* g_SetVideoParams)(int, int) = nullptr;
    bool g_exportMissingLogged = false;
    bool g_exportFoundLogged   = false;

    bool ResolveExport()
    {
        if (g_SetVideoParams != nullptr)
            return true;

        if (!WrapperLink::HasFeature(SC_FEAT_VIDEO_PARAMS))
            return false;

        g_SetVideoParams = reinterpret_cast<decltype(g_SetVideoParams)>(
            WrapperLink::GetProc("SC_SetVideoParams"));

        if (g_SetVideoParams == nullptr)
        {
            if (!g_exportMissingLogged)
            {
                g_exportMissingLogged = true;
                spdlog::warn("[Video] wrapper advertises SC_FEAT_VIDEO_PARAMS but "
                             "SC_SetVideoParams did not resolve - live SMAA/aniso disabled");
            }
            return false;
        }

        if (!g_exportFoundLogged)
        {
            g_exportFoundLogged = true;
            spdlog::info("[Video] SC_SetVideoParams resolved at 0x{:08x} (wrapper '{}')",
                         reinterpret_cast<uintptr_t>(g_SetVideoParams),
                         WrapperLink::Name());
        }
        return true;
    }

    void(WINAPI* g_SetVSync)(int) = nullptr;
    bool g_vsyncMissingLogged = false;
    bool g_vsyncFoundLogged   = false;

    // Enhanced.ini is only flushed at exit, so the wrapper reads bEnableVSync from GameInfo memory on Reset
    void(WINAPI* g_SetVSyncSource)(const void*, unsigned) = nullptr;
    bool  g_vsyncSrcResolveTried = false;
    void* g_lastVSyncAddr = reinterpret_cast<void*>(~static_cast<uintptr_t>(0));
    uint32_t g_lastVSyncMask = 0;

    bool ResolveVSyncExport()
    {
        if (g_SetVSync != nullptr)
            return true;

        if (!WrapperLink::HasFeature(SC_FEAT_VSYNC))
            return false;

        g_SetVSync = reinterpret_cast<decltype(g_SetVSync)>(
            WrapperLink::GetProc("SC_SetVSync"));

        if (g_SetVSync == nullptr)
        {
            if (!g_vsyncMissingLogged)
            {
                g_vsyncMissingLogged = true;
                spdlog::warn("[Video] wrapper advertises SC_FEAT_VSYNC but "
                             "SC_SetVSync did not resolve - live vsync disabled");
            }
            return false;
        }

        if (!g_vsyncFoundLogged)
        {
            g_vsyncFoundLogged = true;
            spdlog::info("[Video] SC_SetVSync resolved at 0x{:08x} (wrapper '{}')",
                         reinterpret_cast<uintptr_t>(g_SetVSync),
                         WrapperLink::Name());
        }

        if (!g_vsyncSrcResolveTried)
        {
            g_vsyncSrcResolveTried = true;
            g_SetVSyncSource = reinterpret_cast<decltype(g_SetVSyncSource)>(
                WrapperLink::GetProc("SC_SetVSyncSource"));
            spdlog::info("[Video] SC_SetVSyncSource {}",
                         g_SetVSyncSource ? "resolved (live GameInfo read enabled)"
                                          : "not present (wrapper predates it)");
        }
        return true;
    }

    void PushVSyncSource()
    {
        if (g_SetVSyncSource == nullptr)
            return;
        uint32_t mask = 0;
        void* addr = ScriptBoolReader::GetAddress(kPropVSync, &mask);
        if (addr == g_lastVSyncAddr && mask == g_lastVSyncMask)
            return;
        g_lastVSyncAddr = addr;
        g_lastVSyncMask = mask;
        g_SetVSyncSource(addr, mask);
        spdlog::info("[Video] pushed VSync source addr=0x{:08x} mask=0x{:x}",
                     reinterpret_cast<uintptr_t>(addr), mask);
    }

    int g_lastAniso = -1;
    int g_lastSMAA  = -1;
    int g_lastVSync = -1;

    void OnFrame(void* /*playerController*/)
    {
        if (ResolveExport())
        {
            uint8_t idx = ScriptBoolReader::ReadByte(kPropAniso);
            if (idx > kAnisoMaxIdx)
                idx = kAnisoMaxIdx;
            const int aniso = kAnisoMul[idx];
            const int smaa  = ScriptBoolReader::Read(kPropSMAA) ? 1 : 0;

            if (aniso != g_lastAniso || smaa != g_lastSMAA)
            {
                g_lastAniso = aniso;
                g_lastSMAA  = smaa;
                g_SetVideoParams(aniso, smaa);

                spdlog::info("[Video] pushed AnisotropicFiltering={}x  SMAA={}",
                             aniso, smaa ? "on" : "off");
            }
        }

        if (ResolveVSyncExport())
        {
            PushVSyncSource();

            const int vsync = ScriptBoolReader::Read(kPropVSync) ? 1 : 0;
            if (vsync != g_lastVSync)
            {
                g_lastVSync = vsync;
                g_SetVSync(vsync);

                spdlog::info("[Video] pushed VSync={}", vsync ? "on" : "off");
            }
        }
    }
}

void VideoSettings::Initialize()
{
    ScriptBoolReader::RegisterByte(kPropAniso, kAnisoDefaultIdx);
    ScriptBoolReader::RegisterBool(kPropSMAA, true);
    ScriptBoolReader::RegisterBool(kPropVSync, false);

    ScriptBoolReader::RegisterPerFrameCallback(&OnFrame);

    spdlog::info("[Video] Initialized (live anisotropic filtering + SMAA + VSync -> d3d8 wrapper)");
}
