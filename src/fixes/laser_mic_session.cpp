#include "stdafx.h"
#include "laser_mic_session.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    using SetLaserMicSessionFn = void(__thiscall*)(void* audio, int session);
    SetLaserMicSessionFn g_SetLaserMicSession = nullptr;

    // Only the pattern's end of conversation clears the session, so quitting mid-conversation carried it into
    // the next map and muted its dialogue
    safetyhook::InlineHook g_LoadMapHook{};
    void __fastcall LoadMap_Hook(void* audio, void* /*edx*/, void* data, int num, int max) // FString by value
    {
        g_SetLaserMicSession(audio, 0);
        g_LoadMapHook.thiscall<void>(audio, data, num, max);
    }
}

void LaserMicSession::InitDareAudioHooks()
{
    if (g_GameDLLs.DareAudio != nullptr)
    {
        g_SetLaserMicSession = reinterpret_cast<SetLaserMicSessionFn>(
            GetProcAddress(g_GameDLLs.DareAudio, "?SetLaserMicSession@UDareAudioSubsystem@@EAEXH@Z"));
        void* loadMap = reinterpret_cast<void*>(
            GetProcAddress(g_GameDLLs.DareAudio, "?LoadMap@UDareAudioSubsystem@@UAEXVFString@@@Z"));
        if (g_SetLaserMicSession != nullptr && loadMap != nullptr)
            g_LoadMapHook = safetyhook::create_inline(loadMap, &LoadMap_Hook);
    }

    spdlog::log(g_LoadMapHook ? spdlog::level::info : spdlog::level::warn,
                "[LaserMicSession] Initialized (hook={})", g_LoadMapHook ? "installed" : "FAILED");
}
