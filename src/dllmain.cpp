#include "stdafx.h"
#include "common.hpp"
#include "config.hpp"
#include "logging.hpp"

///Resources
#include "hook_dlls.hpp"
#include "gamevars.hpp"

///Features
#include "intro_skip.hpp"
#include "custom_saves.hpp"
#include "enhanced_profile.hpp"
#include "checkpoint_quickload.hpp"
#include "default_binds.hpp"
#include "controller_rumble.hpp"
#include "sdl_controller.hpp"
#include "restore_script_log.hpp"
#include "dof_feedback.hpp"
#include "video_settings.hpp"
#include "shadow_zbias.hpp"
#include "shadow_cull_refresh.hpp"
#include "display_mode.hpp"
#include "max_fps.hpp"
#include "nightvision_green.hpp"
#include "subtitles.hpp"
#include "language_fonts.hpp"
#include "language_sound_folders.hpp"
#include "achievement_overlay.hpp"
#include "focus_loss.hpp"
#include "background_audio.hpp"
#include "resolution.hpp"
#include "fov.hpp"
#include "fmv.hpp"
#include "hud.hpp"
#include "raw_input.hpp"
#include "hohfu_camera.hpp"
#include "btw_throw.hpp"
#include "inventory_sort.hpp"

///Fixes
#include "restore_eax.hpp"
#include "restore_log_window.hpp"
#include "distance_culling.hpp"
#include "idle_timers.hpp"
#include "mission_complete_timer.hpp"
#include "dlc_map_sequence.hpp"
#include "dare_file_overload.hpp"
#include "custom_map_sequence.hpp"
#include "cut_map_entries.hpp"
#include "map_sound_folders.hpp"
#include "audio_volume_curve.hpp"
#include "custom_map_names.hpp"
#include "mouse_xbuttons_support.hpp"
#include "training_controller_restore.hpp"
#include "unlock_guard.hpp"
#include "clean_exit.hpp"
#include "mouse_look_coast.hpp"
#include "crash_dialog.hpp"
#include "laser_mic_session.hpp"
#include "save_music_volume.hpp"
#include "vision_grain.hpp"
#include "glow_resolution.hpp"
#include "shadow_resolution.hpp"
#include "thermal_backdrop.hpp"
#include "bsp_wireframe.hpp"
#include "stale_lightmap.hpp"
#include "fog_echelon_lights.hpp"
#include "shadow_buffers.hpp"
#include "font_import.hpp"
#include "texture_tick.hpp"
#include "light_effect_tick.hpp"
#include "tex_modifier_tick.hpp"
#include "rain_volume_tick.hpp"
#include "fake_backdrop_hit.hpp"
#include "throw_reticle.hpp"
#include "walk_ledge_tick.hpp"
#include "softbody_tick.hpp"
#include "ledge_grab_tick.hpp"
#include "player_cam_tick.hpp"
#include "ai_move_tick.hpp"
#include "local_directsound.hpp"

//Warnings
#include "check_gamesave_folder.hpp"
#include "steam_deck_features.hpp"
#include "submodule_initiailization.hpp"
#include "version_checker.hpp"
#include "ini_read_state.hpp"

void Initbinw32() //g_GameDLLs.binkw32
{
}

void InitDareAudio() //g_GameDLLs.DareAudio
{
    MapSoundFolders::InitDareAudioHooks();
    AudioVolumeCurve::Initialize();
    LaserMicSession::InitDareAudioHooks();
    SaveMusicVolume::InitDareAudioHooks();
    FocusLoss::InitDareAudioHooks();
}
void Initeax() //g_GameDLLs.eax
{
    LocalDirectSound::InitEaxHooks();
}
void InitEchelon() //g_GameDLLs.Echelon
{
    g_CheckpointQuickload.InitEchelonHooks();
    MouseLookCoast::InitEchelonHooks();
    LedgeGrabTick::InitEchelonHooks();
    PlayerCamTick::InitEchelonHooks();
    AIMoveTick::InitEchelonHooks();
    HOHFUCamera::InitEchelonHooks();
    BTWThrow::InitEchelonHooks();
    InventorySort::InitEchelonHooks();
    ThrowReticle::InitEchelonHooks();
}
void InitEchelonHUD() //g_GameDLLs.EchelonHUD
{
    IdleTimers::Initialize();
    MissionCompleteTimer::Initialize();
    CustomMapSequence::InitEchelonHUDHooks();
    TrainingControllerRestore::Initialize();
    Hud::InitEchelonHUDHooks();
}
void InitEchelonIngredient() //g_GameDLLs.EchelonIngredient
{
}
void InitEchelonMenus() //g_GameDLLs.EchelonMenus
{
    CustomMapNames::Initialize();
}
void InitEditor() //g_GameDLLs.Editor
{
}
void InitSNDdbgV() //g_GameDLLs.SNDdbgV
{
}
void InitSNDDSound3DDLL_VBR() //g_GameDLLs.SNDDSound3DDLL_VBR
{
    Subtitles::InitSNDHooks();
    LanguageSoundFolders::InitSNDHooks();
    BackgroundAudio::InitSNDHooks();
}
void InitSNDext_VBR() //g_GameDLLs.SNDext_VBR
{
    DareFileOverload::InitSNDHooks();
}
void InitUWindow() //g_GameDLLs.UWindow
{
}
void InitWinDrv() //g_GameDLLs.WinDrv
{
    SDLController::Initialize(); // UpdateInput lives in WinDrv.dll; hook here once it's loaded.
    FocusLoss::InitWinDrvHooks();
    Resolution::InitWinDrvHooks();
    RawInput::InitWinDrvHooks();
}

void InitD3DDrv() //g_GameDLLs.D3DDrv
{
    MouseXButtonsSupport::Initialize();
    Resolution::InitD3DDrvHooks();
    FMV::InitD3DDrvHooks();
    UnlockGuard::InitD3DDrvHooks();
    VisionGrain::InitD3DDrvHooks();
    GlowResolution::InitD3DDrvHooks();
    NightVisionGreen::InitD3DDrvHooks();
    ShadowResolution::InitD3DDrvHooks();
    ShadowBuffers::InitD3DDrvHooks();
}

void InitializeSubsystems()
{
    INITIALIZE(g_Logging.LogSysInfo());
    if (Util::iequals(sExeName, "SplinterCell.exe"))
    {
        INITIALIZE(SteamDeckFeatures::Initialize());
        INITIALIZE(g_GameDLLs.Initialize());
        /* At this point Core, Engine, GeometricEvent, and Window dll's are hooked.
        Things reliant on binkw32, D3DDrv, DareAudio, eax, Echelon, EchelonHUD, EchelonIngredient, EchelonMenus, Editor, SNDdbgV, SNDDSound3DDLL_VBR, SNDext_VBR, UWindow, and WinDrv
        need to be hooked via the above Init functions, as they're loaded after ASI loader finishes everything. */

        INITIALIZE(g_GameVars.Initialize());
        INITIALIZE(Config::Read());
        INITIALIZE(CustomSaves::Initialize());
        INITIALIZE(g_CheckpointQuickload.Initialize());
        INITIALIZE(g_DistanceCulling.Initialize());
        INITIALIZE(g_IntroSkip.Initialize());
        INITIALIZE(DLCMapSequence::Initialize());
        INITIALIZE(CustomMapSequence::Initialize());
        INITIALIZE(CutMapEntries::Initialize());
        INITIALIZE(MapSoundFolders::Initialize());
        INITIALIZE(EnhancedProfile::Initialize());
        INITIALIZE(RestoreEAX::Initialize());
        INITIALIZE(RestoreLogWindow::Initialize());
        INITIALIZE(RestoreScriptLog::Initialize());
        INITIALIZE(CheckINIReadPermissions::CheckStatus()); // Before anything writes to SplinterCellUser.ini
        INITIALIZE(DefaultBinds::Initialize());
        INITIALIZE(DOFFeedback::Initialize());
        INITIALIZE(VideoSettings::Initialize());
        INITIALIZE(ShadowZbias::Initialize());
        INITIALIZE(ShadowCullRefresh::Initialize());
        INITIALIZE(DisplayMode::Initialize());
        INITIALIZE(Resolution::Initialize());
        INITIALIZE(FMV::Initialize());
        INITIALIZE(MaxFPS::Initialize());
        INITIALIZE(NightVisionGreen::Initialize());
        INITIALIZE(Subtitles::Initialize());
        INITIALIZE(LanguageFonts::Initialize());
        INITIALIZE(AchievementOverlay::Initialize());
        INITIALIZE(FocusLoss::Initialize());
        INITIALIZE(CleanExit::Initialize());
        INITIALIZE(CrashDialog::Initialize());
        INITIALIZE(VisionGrain::Initialize());
        INITIALIZE(ThermalBackdrop::Initialize());
        INITIALIZE(BspWireframe::Initialize());
        INITIALIZE(StaleLightmap::Initialize());
        INITIALIZE(FogEchelonLights::Initialize());
        INITIALIZE(TextureTick::Initialize());
        INITIALIZE(LightEffectTick::Initialize());
        INITIALIZE(TexModifierTick::Initialize());
        INITIALIZE(RainVolumeTick::Initialize());
        INITIALIZE(FakeBackdropHit::Initialize());
        INITIALIZE(WalkLedgeTick::Initialize());
        INITIALIZE(SoftbodyTick::Initialize());
        INITIALIZE(AIMoveTick::Initialize());
        INITIALIZE(FieldOfView::Initialize());
        INITIALIZE(Hud::Initialize());
        INITIALIZE(ControllerRumble::Fix());
        INITIALIZE(CheckGamesaveFolderWritable::CheckStatus());


        INITIALIZE(CheckForUpdates());
    }
    else if (bEditor || bUCC)
    {
        INITIALIZE(FontImport::Initialize());
    }
    else
    {
        spdlog::error("Game not detected. Please ensure you are running the correct game executable.");
    }
}


std::mutex mainThreadFinishedMutex;
std::condition_variable mainThreadFinishedVar;
bool mainThreadFinished = false;


DWORD __stdcall Main(void*)
{
    auto start = std::chrono::steady_clock::now();
    Logging::Initialize();
    InitializeSubsystems();
    spdlog::info("---- Startup finished in {} ms",
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count());

    // Signal any threads (e.g., the GetStartupInfoA hook) that are waiting for initialization to finish.
    {
        std::lock_guard lock(mainThreadFinishedMutex);
        mainThreadFinished = true;
    }
    mainThreadFinishedVar.notify_all();

    return true;
}



std::mutex gmhMutex;
bool gmhHookCalled = false;
static HMODULE(WINAPI* GetModuleHandleA_Fn)(LPCSTR lpModuleName);
static HMODULE WINAPI GetModuleHandleA_Hook(LPCSTR lpModuleName)
{
    std::lock_guard lock(gmhMutex);

    if (!gmhHookCalled)
    {
        gmhHookCalled = true;

        // Restore the original so future calls bypass our hook.
        Memory::WriteIAT(baseModule, "KERNEL32.dll", "GetModuleHandleA", GetModuleHandleA_Fn);

        // Stall main thread until initialization finishes.
        std::unique_lock finishedLock(mainThreadFinishedMutex);
        mainThreadFinishedVar.wait(finishedLock, []
            {
                return mainThreadFinished;
            });
    }

    // Forward to the next function (real GetModuleHandleA or another hook).
    return reinterpret_cast<decltype(GetModuleHandleA_Fn)>(GetModuleHandleA_Fn)(lpModuleName);
}


BOOL APIENTRY DllMain(HMODULE hModule,
    DWORD  ul_reason_for_call,
    LPVOID lpReserved
)
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
    {

        HMODULE k32 = GetModuleHandleA("KERNEL32.dll");
        if (k32)
        {
            void* currentIAT = Memory::ReadIAT(baseModule, "KERNEL32.dll", "GetModuleHandleA");
            GetModuleHandleA_Fn = reinterpret_cast<decltype(GetModuleHandleA_Fn)>(currentIAT);
            Memory::WriteIAT(baseModule, "KERNEL32.dll", "GetModuleHandleA", &GetModuleHandleA_Hook);
        }

        SetProcessDPIAware();

        if (HANDLE mainHandle = CreateThread(NULL, 0, Main, 0, CREATE_SUSPENDED, 0))
        {
            SetThreadPriority(mainHandle, THREAD_PRIORITY_TIME_CRITICAL); // set our Main thread priority higher than the games thread
            ResumeThread(mainHandle);
            CloseHandle(mainHandle);
        }
        break;

    }
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}
