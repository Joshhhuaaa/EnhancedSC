#include "stdafx.h"
#include "restore_log_window.hpp"
#include "common.hpp"
#include "logging.hpp"

#include <spdlog/spdlog.h>

namespace
{
    // The launcher only assigns GExitSplahsFunc when it shows the splash, so under -log
    // UGameEngine::Init calls a null pointer
    void __cdecl ExitSplashStub() {}

    // Core.dll's void (*GExitSplahsFunc)() export; "Splahs" is Ubisoft's spelling
    constexpr const char* kExitSplashExport = "?GExitSplahsFunc@@3P6AXXZA";
}

void RestoreLogWindow::Initialize()
{
    HMODULE coreModule = GetModuleHandleA("Core.dll");
    if (!coreModule)
    {
        spdlog::error("Restore -log: Core.dll not loaded; cannot restore the log window.");
        return;
    }

    auto ppExitSplash = reinterpret_cast<void**>(GetProcAddress(coreModule, kExitSplashExport));
    if (!ppExitSplash)
    {
        spdlog::error("Restore -log: failed to resolve GExitSplahsFunc from Core.dll.");
        return;
    }

    if (*ppExitSplash == nullptr)
    {
        Memory::Write<void*>(reinterpret_cast<uintptr_t>(ppExitSplash),
                             reinterpret_cast<void*>(&ExitSplashStub));
        spdlog::info("Restore -log: GExitSplahsFunc was null; installed safe stub (-log no longer crashes).");
    }
    else
    {
        spdlog::info("Restore -log: GExitSplahsFunc already set by launcher; no patch needed.");
    }
}
