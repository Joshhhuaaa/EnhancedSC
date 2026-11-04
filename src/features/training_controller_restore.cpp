#include "stdafx.h"
#include "training_controller_restore.hpp"
#include "helper.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"
#include "script_bool_reader.hpp"
#include "script_enum_reader.hpp"

namespace
{
    // EchelonHUD.dll
    constexpr ptrdiff_t kDrawTrainingInfo_Offset       = 0x0F460;
    constexpr ptrdiff_t kDrawTrainingController_Offset = 0x0E030;

    constexpr ptrdiff_t kHUD_EPC_Offset      = 0x2B4;
    constexpr ptrdiff_t kHUD_TrainIdx_Offset = 0x4CC; // current TrainingList index

    constexpr ptrdiff_t kEPC_TrainListData_Offset = 0x4A4; // TrainingList TArray data

    constexpr ptrdiff_t kTData_ShowCtrl_Offset = 0x44;

    // EControllerIcon, must match EPlayerController.uc
    constexpr uint8_t CI_Xbox        = 0;
    constexpr uint8_t CI_PlayStation = 1;
    constexpr uint8_t CI_GameCube    = 2;
    constexpr uint8_t CI_None        = 3;

    // EControllerScheme, must match EPlayerController.uc
    constexpr uint8_t CS_User = 3;

    // DrawTrainingController(canvas), the Xbox controller overlay; it has no callers on PC
    using DrawTrainingController_t = void(__thiscall*)(void*, void*);

    DrawTrainingController_t g_DrawTrainingController = nullptr;

    SafetyHookInline g_hkDrawTrainingInfo{};

    static char* GetCurrentTrainingData(void* self)
    {
        auto* hudBase = static_cast<char*>(self);

        auto* epc = *reinterpret_cast<char**>(hudBase + kHUD_EPC_Offset);
        if (!epc) return nullptr;

        int idx = *reinterpret_cast<int*>(hudBase + kHUD_TrainIdx_Offset);

        auto* listData = *reinterpret_cast<char**>(epc + kEPC_TrainListData_Offset);
        if (!listData) return nullptr;

        return *reinterpret_cast<char**>(listData + idx * sizeof(void*));
    }

    void __fastcall DrawTrainingInfo_Hook(void* self, void* /*edx*/,
                                          void* canvas,
                                          int   x,
                                          int   y,
                                          int   width,
                                          int   height)
    {
        char* tData = GetCurrentTrainingData(self);

        // The restored controller textures are Xbox button art, and the highlighted buttons assume a fixed layout
        const uint8_t icon = ScriptEnumReader::Read(L"ControllerIcon");
        const bool showController = tData &&
            (*reinterpret_cast<int*>(tData + kTData_ShowCtrl_Offset) != 0) &&
            ScriptBoolReader::Read(L"bUseController") &&
            (icon == CI_Xbox || icon == CI_None) &&
            ScriptEnumReader::Read(L"ControllerScheme") != CS_User;

        if (!showController)
        {
            g_hkDrawTrainingInfo.unsafe_fastcall<void>(self, nullptr, canvas, x, y, width, height);
            return;
        }

        // The original sets up font/state first; the controller image covers its text
        g_hkDrawTrainingInfo.unsafe_fastcall<void>(self, nullptr, canvas, x, y, width, height);

        if (g_DrawTrainingController)
            g_DrawTrainingController(self, canvas);
    }

}

void TrainingControllerRestore::Initialize()
{
    spdlog::info("TrainingControllerRestore: Initializing...");

    ScriptBoolReader::RegisterBool(L"bUseController", false);

    ScriptEnumReader::RegisterEnum(L"ControllerIcon", CI_None);
    ScriptEnumReader::RegisterEnum(L"ControllerScheme", 0);

    uintptr_t base = reinterpret_cast<uintptr_t>(g_GameDLLs.EchelonHUD);

    // AEGameMenuHUD::DrawTrainingInfo real body, not its thunk at +0x14CE
    uint8_t* pDrawTrainingInfo = Memory::PatternScan(
        g_GameDLLs.EchelonHUD,
        "51 53 55 56 8B 74 24 14 57 8B F9",
        "DrawTrainingInfo");

    if (!pDrawTrainingInfo)
    {
        spdlog::warn("TrainingControllerRestore: DrawTrainingInfo pattern not found; skipping.");
        return;
    }

    spdlog::info("TrainingControllerRestore: DrawTrainingInfo found at 0x{:08X} (offset +0x{:X})",
                 reinterpret_cast<uintptr_t>(pDrawTrainingInfo),
                 reinterpret_cast<uintptr_t>(pDrawTrainingInfo) - base);

    uint8_t* pDrawTrainingController = Memory::PatternScan(
        g_GameDLLs.EchelonHUD,
        "83 EC 28 53 55 56 8B F1",
        "DrawTrainingController");

    if (!pDrawTrainingController)
    {
        spdlog::warn("TrainingControllerRestore: DrawTrainingController pattern not found; "
                     "controller display will be skipped.");
    }
    else
    {
        spdlog::info("TrainingControllerRestore: DrawTrainingController found at 0x{:08X} "
                     "(offset +0x{:X})",
                     reinterpret_cast<uintptr_t>(pDrawTrainingController),
                     reinterpret_cast<uintptr_t>(pDrawTrainingController) - base);

        g_DrawTrainingController =
            reinterpret_cast<DrawTrainingController_t>(pDrawTrainingController);
    }

    g_hkDrawTrainingInfo = safetyhook::create_inline(
        pDrawTrainingInfo, reinterpret_cast<void*>(&DrawTrainingInfo_Hook));

    if (!g_hkDrawTrainingInfo)
    {
        spdlog::error("TrainingControllerRestore: failed to create inline hook on DrawTrainingInfo.");
        return;
    }

    spdlog::info("TrainingControllerRestore: Hook installed successfully.");
}
