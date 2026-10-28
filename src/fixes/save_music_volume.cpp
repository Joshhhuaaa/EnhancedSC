#include "stdafx.h"
#include "save_music_volume.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    constexpr uintptr_t kPausedOffset        = 0x64; // UDareAudioSubsystem, set by PauseSound
    constexpr uintptr_t kPreDuckVolumeOffset = 0xb0; // UDareAudioSubsystem, MTT tracks 0-2 before PauseSound's -6 dB
    constexpr uintptr_t kSavedVolumeOffset   = 0x384; // ALevelInfo, MTT tracks 0-2 restored by LoadAudio

    void** g_viewport = nullptr;

    // UGameEngine::SaveGame calls PauseSound before SaveAudio, so the saved MTT volumes were the ducked ones and
    // every save/load cycle lost another 6 dB
    safetyhook::InlineHook g_SaveAudioHook{};
    void __fastcall SaveAudio_Hook(uint8_t* audio, void* /*edx*/)
    {
        g_SaveAudioHook.thiscall<void>(audio);

        if (*reinterpret_cast<int*>(audio + kPausedOffset) == 0)
            return;

        auto* viewport  = reinterpret_cast<uint8_t*>(*g_viewport);
        auto* actor     = *reinterpret_cast<uint8_t**>(viewport + 0x34);  // UViewport::Actor
        auto* level     = *reinterpret_cast<uint8_t**>(actor + 0x70);     // AActor::XLevel
        auto* levelInfo = **reinterpret_cast<uint8_t***>(level + 0x2c);   // Actors(0)
        memcpy(levelInfo + kSavedVolumeOffset, audio + kPreDuckVolumeOffset, 3 * sizeof(float));
    }
}

void SaveMusicVolume::InitDareAudioHooks()
{
    if (g_GameDLLs.DareAudio != nullptr)
    {
        g_viewport = reinterpret_cast<void**>(
            GetProcAddress(g_GameDLLs.DareAudio, "?m_pViewport@UDareAudioSubsystem@@2PAVUViewport@@A"));
        void* saveAudio = reinterpret_cast<void*>(
            GetProcAddress(g_GameDLLs.DareAudio, "?SaveAudio@UDareAudioSubsystem@@EAEXXZ"));
        if (g_viewport != nullptr && saveAudio != nullptr)
            g_SaveAudioHook = safetyhook::create_inline(saveAudio, &SaveAudio_Hook);
    }

    spdlog::log(g_SaveAudioHook ? spdlog::level::info : spdlog::level::warn,
                "[SaveMusicVolume] Initialized (hook={})", g_SaveAudioHook ? "installed" : "FAILED");
}
