#include "stdafx.h"
#include "btw_throw.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    constexpr unsigned kActorRotationYaw = 0xE4;  // AActor::Rotation.Yaw
    constexpr unsigned kPawnBaseHeight   = 0x1B0; // the Z the native arc starts from
    constexpr unsigned kPawnFlags        = 0x2AC; // bit 2: bIsCrouched
    constexpr unsigned kControllerPawn   = 0x454; // AEPlayerController::ePawn
    constexpr unsigned kControllerFlags  = 0x508; // bit 1: m_BTWSide (right)

    using FNameCtorFn      = void(__thiscall*)(int* name, const wchar_t* text, int findType);
    using IsCurrentStateFn = int(__thiscall*)(void* object, const int* stateName);

    FNameCtorFn      g_FNameCtor      = nullptr;
    IsCurrentStateFn g_IsCurrentState = nullptr;
    int              g_ThrowState     = -1;

    // The throw arc starts at a fixed pawn-local point beside Sam's right hip. SCPT moves it to the
    // hand reaching around the corner while bBTWthrow is set (AEPlayerController::PawnRendered).
    void AfterArcStart(SafetyHookContext& ctx)
    {
        char* controller = reinterpret_cast<char*>(ctx.ebp);
        if (g_ThrowState < 0)
            g_FNameCtor(&g_ThrowState, L"s_PlayerBTWThrow", 1 /* FNAME_Add */);
        if (!g_IsCurrentState(controller, &g_ThrowState))
            return;

        char* pawn = *reinterpret_cast<char**>(controller + kControllerPawn);
        float* start = reinterpret_cast<float*>(ctx.esp + 0x20); // pawn-local X/Y/Z, pitch offsets already applied

        const bool crouched = (pawn[kPawnFlags] & 4) != 0;
        const bool right = (*reinterpret_cast<uint32_t*>(controller + kControllerFlags) & 2) != 0;
        const float yaw = static_cast<float>(*reinterpret_cast<int*>(controller + kActorRotationYaw) -
                                             *reinterpret_cast<int*>(pawn + kActorRotationYaw)) + 1200.0f;
        const float stockZ = *reinterpret_cast<float*>(pawn + kPawnBaseHeight) + (crouched ? 42.0f : 0.0f);

        float x, y, z;
        if (right)
        {
            x = 50.0f;
            y = crouched ? yaw * 0.005f + 75.0f : yaw * 0.007f + 78.0f;
            z = 0.0f;
        }
        else
        {
            x = 45.0f;
            y = crouched ? -85.0f - yaw * 0.005f : -85.0f;
            z = 5.0f;
        }

        start[0] += x - 50.0f;
        start[1] = y;
        start[2] += z - stockZ;
    }
}

void BTWThrow::InitEchelonHooks()
{
    static SafetyHookMid hook{};
    if (g_GameDLLs.Echelon != nullptr && g_GameDLLs.Core != nullptr)
    {
        g_FNameCtor      = reinterpret_cast<FNameCtorFn>(GetProcAddress(g_GameDLLs.Core, "??0FName@@QAE@PBGW4EFindName@@@Z"));
        g_IsCurrentState = reinterpret_cast<IsCurrentStateFn>(GetProcAddress(g_GameDLLs.Core, "?IsCurrentState@UObject@@QAEHABVFName@@@Z"));

        if (g_FNameCtor != nullptr && g_IsCurrentState != nullptr)
        {
            if (uint8_t* result = Memory::PatternScan(g_GameDLLs.Echelon,
                    "52 D9 5C 24 2C 8B 01 DD D8 FF 90 84 00 00 00 D9 44 24 20 D9 5C 24 30", "AEPlayerController throw arc start"))
                hook = safetyhook::create_mid(result + 15, &AfterArcStart); // fld [esp+20h], after Pawn->LocalToWorld()
        }
    }

    spdlog::log(hook ? spdlog::level::info : spdlog::level::warn,
                "[BTWThrow] Initialized (hook={})", hook ? "installed" : "FAILED");
}
