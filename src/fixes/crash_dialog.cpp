#include "stdafx.h"
#include "crash_dialog.hpp"

#include "common.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    // WinMain's catch(...) calls this instead of showing the crash box, so the crash ends unhandled and
    // reaches the dump handler / debugger
    safetyhook::InlineHook g_HandleErrorHook{};
    void __fastcall HandleError_Hook(void* /*error*/)
    {
        spdlog::error("[CrashDialog] fatal error, crash box skipped");
        RaiseException(EXCEPTION_ACCESS_VIOLATION, EXCEPTION_NONCONTINUABLE, 0, nullptr);
    }
}

void CrashDialog::Initialize()
{
    // FOutputDeviceWindowsError::HandleError, verified up to its `cmp [ecx+8], 0x318`
    if (uint8_t* fn = Memory::PatternScan(baseModule,
            "55 8B EC 6A FF 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 64 89 25 00 00 00 00 51 81 EC 70 02 00 00 "
            "53 56 57 89 65 F0 89 8D 8C FD FF FF C7 45 FC 00 00 00 00 A1 ?? ?? ?? ?? C7 00 00 00 00 00 "
            "8B 0D ?? ?? ?? ?? C7 01 00 00 00 00 8B 15 ?? ?? ?? ?? C7 02 01 00 00 00 A1 ?? ?? ?? ?? "
            "C7 00 00 00 00 00 FF 15 ?? ?? ?? ?? 8B 8D 8C FD FF FF 81 79 08 18 03 00 00", "Crash dialog"))
        g_HandleErrorHook = safetyhook::create_inline(fn, &HandleError_Hook);

    spdlog::log(g_HandleErrorHook ? spdlog::level::info : spdlog::level::warn,
                "[CrashDialog] Initialized (hook={})", g_HandleErrorHook ? "installed" : "FAILED");
}
