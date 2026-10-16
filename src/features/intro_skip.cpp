#include "stdafx.h"
#include "common.hpp"
#include "config.hpp"
#include "logging.hpp"
#include "intro_skip.hpp"

#include "hook_dlls.hpp"

namespace
{
    Config::Value bSkipIntroVideos{ "Echelon.EchelonGameInfo", "bSkipIntroVideos", false };

    // UGameEngine::Init takes only the first token as the map URL, UnrealEd's Play Map puts the map there.
    bool LaunchedWithMap()
    {
        int argc = 0;
        LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
        if (!argv)
        {
            return false;
        }

        bool hasMap = argc > 1 && argv[1][0] != L'\0' && argv[1][0] != L'-' && argv[1][0] != L'?';
        LocalFree(argv);
        return hasMap;
    }
}

void IntroSkip::Initialize() const
{
    const bool launchedWithMap = LaunchedWithMap();
    if (!bSkipIntroVideos && !launchedWithMap)
    {
        return;
    }

    if (uint8_t* IntroSkipScan2 = Memory::PatternScan(g_GameDLLs.Engine, "39 3D ? ? ? ? 75 ? 39 3D", "Skip Intro Videos"))
    {
        static SafetyHookMid Initialization3 {};
        Initialization3 = safetyhook::create_mid(IntroSkipScan2,
            [](SafetyHookContext& ctx)
            {
                ctx.edi = 1;
                spdlog::info("Intro movies skipped!");
            });

    }

    if (!bSkipIntroVideos)
    {
        return;
    }

    if (uint8_t* IntroSkipScan = Memory::PatternScan(g_GameDLLs.Engine, "E8 ? ? ? ? 6A ? 6A ? 68 ? ? ? ? 56", "Skip Intro Videos (Idle Replay)"))
    {
        Memory::PatchBytes((uintptr_t)IntroSkipScan, "\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90", 20);
    }

}
