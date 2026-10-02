#include "stdafx.h"
#include "hohfu_camera.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    constexpr unsigned kCamMode       = 0x12B0; // AEPlayerCam::m_camMode
    constexpr unsigned kCamController = 0x12B4; // AEPlayerCam::m_EPC
    constexpr uint8_t  kModeHOHFP     = 15;     // ECM_HOHFP

    using FNameCtorFn      = void(__thiscall*)(int* name, const wchar_t* text, int findType);
    using IsCurrentStateFn = int(__thiscall*)(void* object, const int* stateName);

    FNameCtorFn      g_FNameCtor      = nullptr;
    IsCurrentStateFn g_IsCurrentState = nullptr;
    int              g_TargetingState = -1;

    // SCPT turns the yaw limits of its ECM_HOHFPHanged modes around Sam's back (Sam hangs facing away from his aim).
    // SC1 has no such modes, so EPlayerCam lends them the ECM_HOHFP slot while in s_HOHFUTargeting.
    void BeforeSamYawReduce(SafetyHookContext& ctx)
    {
        char* cam = reinterpret_cast<char*>(ctx.esi);
        if (static_cast<uint8_t>(cam[kCamMode]) != kModeHOHFP)
            return;

        void* controller = *reinterpret_cast<void**>(cam + kCamController);
        if (controller == nullptr)
            return;

        if (g_TargetingState < 0)
            g_FNameCtor(&g_TargetingState, L"s_HOHFUTargeting", 1 /* FNAME_Add */);

        if (g_IsCurrentState(controller, &g_TargetingState))
            ctx.ebp += 0x8000;
    }
}

void HOHFUCamera::InitEchelonHooks()
{
    static SafetyHookMid hook{};
    if (g_GameDLLs.Echelon != nullptr && g_GameDLLs.Core != nullptr)
    {
        g_FNameCtor      = reinterpret_cast<FNameCtorFn>(GetProcAddress(g_GameDLLs.Core, "??0FName@@QAE@PBGW4EFindName@@@Z"));
        g_IsCurrentState = reinterpret_cast<IsCurrentStateFn>(GetProcAddress(g_GameDLLs.Core, "?IsCurrentState@UObject@@QAEHABVFName@@@Z"));

        if (g_FNameCtor != nullptr && g_IsCurrentState != nullptr)
        {
            if (uint8_t* result = Memory::PatternScan(g_GameDLLs.Echelon,
                    "89 54 24 30 81 E5 FF FF 00 00 8B C5 3D FF 7F 00 00", "AEPlayerCam Sam yaw"))
                hook = safetyhook::create_mid(result + 4, &BeforeSamYawReduce); // and ebp, 0FFFFh
        }
    }

    spdlog::log(hook ? spdlog::level::info : spdlog::level::warn,
                "[HOHFUCamera] Initialized (hook={})", hook ? "installed" : "FAILED");
}
