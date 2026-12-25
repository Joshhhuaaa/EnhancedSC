#include "stdafx.h"
#include "focus_loss.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"
#include "script_bool_reader.hpp"
#include "display_mode.hpp"

#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <audioclient.h>
#include <intrin.h>
#pragma intrinsic(_ReturnAddress)

namespace
{
    constexpr DWORD kPollMs = 100;
    constexpr const wchar_t* kPropPause = L"bPauseOnFocusLoss";

    volatile bool g_focusLost        = false;
    volatile bool g_frozen           = false;
    volatile bool g_capNextDelta     = false;
    volatile bool g_pauseOnFocusLoss = true;
    volatile bool g_fullscreen       = false;
    HWND volatile g_viewportWnd   = nullptr; // WinDrv's window, learned from its first hooked call
    volatile bool g_wasForeground = false;   // set once that window has been foreground

    constexpr ptrdiff_t kDareSoundPaused = 0x64; // UDareAudioSubsystem, set by PauseSound, cleared by ResumeSound

    using SndVoidFn = void(__cdecl*)();
    SndVoidFn        g_pauseAllSounds  = nullptr; // SND_fn_vPauseAllSoundObjectTypes
    SndVoidFn        g_resumeAllSounds = nullptr; // SND_fn_vResumeAllSoundObjectTypes
    SafetyHookInline g_dareUpdateHook{};
    void* volatile   g_dareAudio = nullptr;

    void __fastcall DareUpdate_Hook(void* self, void*)
    {
        g_dareAudio = self;
        g_dareUpdateHook.thiscall<void>(self);
    }

    // The in-game menu and inventory pause voices per type without a pause level, which the global resume would undo
    bool GameSoundPaused()
    {
        void* dare = g_dareAudio;
        return dare != nullptr && *reinterpret_cast<volatile int*>(static_cast<char*>(dare) + kDareSoundPaused) != 0;
    }

    bool GameIsForeground()
    {
        HWND fg = GetForegroundWindow();
        if (fg == nullptr)
            return false;
        DWORD pid = 0;
        GetWindowThreadProcessId(fg, &pid);
        return pid == GetCurrentProcessId();
    }

    // Silences the process session (DARE, Bink and EAX) through its channel volumes, which the
    // Volume Mixer doesn't show, so the mixer mute and slider are never touched.
    // Channel volumes are only accessible through a client in the same session. An unstarted shared client
    // on the default endpoint joins the default session. Only touched from the poll thread.
    class SessionSilencer
    {
    public:
        void Silence()
        {
            UINT32 count = 0;
            HRESULT hr = Open(count);
            if (SUCCEEDED(hr) && count > 0)
            {
                m_saved.assign(count, 1.0f);
                if (FAILED(m_channels->GetAllVolumes(count, m_saved.data())))
                    m_saved.assign(count, 1.0f);
                const std::vector<float> silent(count, 0.0f);
                hr = m_channels->SetAllVolumes(count, silent.data(), nullptr);
            }
            if (FAILED(hr) || count == 0)
            {
                spdlog::warn("[FocusLoss] silencing the session failed: 0x{:08x}", static_cast<unsigned long>(hr));
                Release();
            }
        }

        void Restore()
        {
            if (m_channels != nullptr && !m_saved.empty())
            {
                const HRESULT hr = m_channels->SetAllVolumes(static_cast<UINT32>(m_saved.size()), m_saved.data(), nullptr);
                if (FAILED(hr))
                    spdlog::warn("[FocusLoss] restoring the session failed: 0x{:08x}", static_cast<unsigned long>(hr));
            }
            Release();
        }

        // A crash while tabbed out could leave the session silent if Windows keeps the channel volumes
        void RepairSilent()
        {
            UINT32 count = 0;
            if (SUCCEEDED(Open(count)) && count > 0)
            {
                std::vector<float> volumes(count, 1.0f);
                if (SUCCEEDED(m_channels->GetAllVolumes(count, volumes.data()))
                    && std::all_of(volumes.begin(), volumes.end(), [](float v) { return v <= 0.0f; }))
                {
                    const std::vector<float> full(count, 1.0f);
                    m_channels->SetAllVolumes(count, full.data(), nullptr);
                    spdlog::warn("[FocusLoss] session channels were silent at startup, restored");
                }
            }
            Release();
        }

        bool Active() const { return m_channels != nullptr; }

    private:
        HRESULT Open(UINT32& count)
        {
            Release();
            count = 0;
            IMMDeviceEnumerator* enumerator = nullptr;
            IMMDevice*           device     = nullptr;
            WAVEFORMATEX*        format     = nullptr;

            HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                          __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&enumerator));
            if (SUCCEEDED(hr))
                hr = enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &device);
            if (SUCCEEDED(hr))
                hr = device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&m_client));
            if (SUCCEEDED(hr))
                hr = m_client->GetMixFormat(&format);
            if (SUCCEEDED(hr))
                hr = m_client->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 10000000, 0, format, nullptr);
            if (SUCCEEDED(hr))
                hr = m_client->GetService(__uuidof(IChannelAudioVolume), reinterpret_cast<void**>(&m_channels));
            if (SUCCEEDED(hr))
                hr = m_channels->GetChannelCount(&count);

            if (format)     CoTaskMemFree(format);
            if (device)     device->Release();
            if (enumerator) enumerator->Release();
            return hr;
        }

        void Release()
        {
            if (m_channels) m_channels->Release();
            if (m_client)   m_client->Release();
            m_channels = nullptr;
            m_client   = nullptr;
            m_saved.clear();
        }

        IAudioClient*        m_client   = nullptr;
        IChannelAudioVolume* m_channels = nullptr;
        std::vector<float>   m_saved;
    };

    DWORD WINAPI PollThread(void*)
    {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        SessionSilencer silencer;
        silencer.RepairSilent();
        bool voicesFrozen = false;
        for (;;)
        {
            const bool focused = GameIsForeground();
            if (focused && g_viewportWnd != nullptr && GetForegroundWindow() == g_viewportWnd)
                g_wasForeground = true;
            if (focused == g_focusLost)
            {
                g_focusLost = !focused;
                if (!focused)
                    g_capNextDelta = true;
                if (!focused)
                {
                    // Minimized exclusive fullscreen stops ticking on its own; elsewhere the engine tick is skipped.
                    // DARE plays on its own thread either way, so its voices are frozen in place and the silencer
                    // catches the rest, or a Speech() line would finish unseen.
                    g_frozen = g_fullscreen || g_pauseOnFocusLoss;
                    voicesFrozen = g_frozen && g_pauseAllSounds != nullptr && g_resumeAllSounds != nullptr && !GameSoundPaused();
                    if (voicesFrozen)
                        g_pauseAllSounds();
                    if (g_frozen)
                        silencer.Silence();
                    spdlog::info("[FocusLoss] focus lost - {}{}", voicesFrozen ? "frozen, voices paused, " : g_frozen ? "frozen, " : "",
                                 silencer.Active() ? "silenced" : g_frozen ? "silencing failed" : "running in the background");
                }
                else
                {
                    g_frozen = false;
                    if (voicesFrozen)
                        g_resumeAllSounds();
                    if (voicesFrozen || silencer.Active())
                        spdlog::info("[FocusLoss] focus gained - {}", voicesFrozen ? "voices resumed, restored" : "restored");
                    voicesFrozen = false;
                    if (silencer.Active())
                        silencer.Restore();
                }
            }
            Sleep(kPollMs);
        }
    }

    // WinDrv's SetMouseCapture and ResizeViewport run on every SetRes and pull an alt-tabbed game to the front.
    // Pass-through until the viewport window has been foreground once; the splash is a different window.
    using SetForegroundWindowFn = BOOL(WINAPI*)(HWND);
    using SetWindowPosFn        = BOOL(WINAPI*)(HWND, HWND, int, int, int, int, UINT);
    SetForegroundWindowFn g_origSetForegroundWindow = nullptr;
    SetWindowPosFn        g_origSetWindowPos        = nullptr;

    uintptr_t WinDrvRva(void* ret)
    {
        return reinterpret_cast<uintptr_t>(ret) - reinterpret_cast<uintptr_t>(g_GameDLLs.WinDrv);
    }

    BOOL WINAPI SetForegroundWindow_Hook(HWND hwnd)
    {
        if (g_viewportWnd == nullptr)
            g_viewportWnd = hwnd;
        if (g_wasForeground && !GameIsForeground())
        {
            spdlog::info("[FocusLoss] blocked SetForegroundWindow from WinDrv+0x{:x}", WinDrvRva(_ReturnAddress()));
            return FALSE;
        }
        return g_origSetForegroundWindow(hwnd);
    }

    BOOL WINAPI SetWindowPos_Hook(HWND hwnd, HWND after, int x, int y, int cx, int cy, UINT flags)
    {
        if (g_viewportWnd == nullptr)
            g_viewportWnd = hwnd;
        if (g_wasForeground && !GameIsForeground() && (flags & SWP_NOACTIVATE) == 0)
        {
            spdlog::info("[FocusLoss] SetWindowPos from WinDrv+0x{:x} made non-activating (flags 0x{:x})",
                         WinDrvRva(_ReturnAddress()), flags);
            flags |= SWP_NOACTIVATE | SWP_NOZORDER;
        }
        return g_origSetWindowPos(hwnd, after, x, y, cx, cy, flags);
    }

    // STARTMINIMIZED minimizes first and leaves the link to the next engine tick, which doesn't run while frozen
    SafetyHookInline g_setClientTravelHook{};
    void __fastcall SetClientTravel_Hook(void* self, void*, void* player, const wchar_t* url, int items, int travelType, const wchar_t* extra)
    {
        const wchar_t* link = url;
        while (link != nullptr && *link == L' ')
            ++link;
        if (link != nullptr && _wcsnicmp(link, L"https://", 8) == 0)
        {
            const auto result = reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr, L"open", link, nullptr, nullptr, SW_SHOWNORMAL));
            spdlog::log(result > 32 ? spdlog::level::info : spdlog::level::warn, "[FocusLoss] web link opened: result {}", result);
            return;
        }
        g_setClientTravelHook.thiscall<void>(self, player, url, items, travelType, extra);
    }
}

void FocusLoss::Tick()
{
    g_pauseOnFocusLoss = ScriptBoolReader::Read(kPropPause);
    g_fullscreen       = DisplayMode::Current() == 0; // DM_Fullscreen
}

bool FocusLoss::Frozen()
{
    return g_frozen;
}

// Restored from minimized fullscreen, the first tick carries the whole time away as one step, which runs
// time-driven script (the comms box scroll) past its end
float FocusLoss::CapResumeDelta(float deltaTime)
{
    constexpr float kMaxResumeDelta = 0.1f;
    if (!g_capNextDelta)
        return deltaTime;
    g_capNextDelta = false;
    if (deltaTime <= kMaxResumeDelta)
        return deltaTime;
    spdlog::info("[FocusLoss] resume time step {:.3f}s capped to {:.1f}s", deltaTime, kMaxResumeDelta);
    return kMaxResumeDelta;
}

void FocusLoss::InitDareAudioHooks()
{
    // DareAudio links the SND DLL statically, so it is loaded here even if its own init hasn't run yet
    if (HMODULE snd = GetModuleHandleA("SNDDSound3DDLL_VBR.dll"))
    {
        g_pauseAllSounds  = reinterpret_cast<SndVoidFn>(GetProcAddress(snd, "SND_fn_vPauseAllSoundObjectTypes"));
        g_resumeAllSounds = reinterpret_cast<SndVoidFn>(GetProcAddress(snd, "SND_fn_vResumeAllSoundObjectTypes"));
    }
    if (auto* update = GetProcAddress(g_GameDLLs.DareAudio, "?Update@UDareAudioSubsystem@@UAEXXZ"))
        g_dareUpdateHook = safetyhook::create_inline(update, &DareUpdate_Hook);

    spdlog::log((g_pauseAllSounds && g_resumeAllSounds && g_dareUpdateHook) ? spdlog::level::info : spdlog::level::warn,
        "[FocusLoss] fullscreen voice freeze: SND pause/resume={} DARE Update={}",
        (g_pauseAllSounds && g_resumeAllSounds) ? "found" : "MISSING", g_dareUpdateHook ? "hooked" : "FAILED");
}

void FocusLoss::Initialize()
{
    ScriptBoolReader::RegisterBool(kPropPause, true);

    if (auto* travel = GetProcAddress(g_GameDLLs.Engine, "?SetClientTravel@UGameEngine@@UAEXPAVUPlayer@@PBGHW4ETravelType@@1@Z"))
        g_setClientTravelHook = safetyhook::create_inline(travel, &SetClientTravel_Hook);
    spdlog::log(g_setClientTravelHook ? spdlog::level::info : spdlog::level::warn,
        "[FocusLoss] web links: SetClientTravel={}", g_setClientTravelHook ? "hooked" : "FAILED");

    HANDLE thread = CreateThread(nullptr, 0, PollThread, nullptr, 0, nullptr);
    if (thread != nullptr)
        CloseHandle(thread);
    spdlog::log(thread ? spdlog::level::info : spdlog::level::warn,
        "[FocusLoss] Initialized (silence on focus loss, poll thread {})", thread ? "started" : "FAILED");
}

void FocusLoss::InitWinDrvHooks()
{
    g_origSetForegroundWindow = reinterpret_cast<SetForegroundWindowFn>(
        Memory::ReadIAT(g_GameDLLs.WinDrv, "USER32.dll", "SetForegroundWindow"));
    g_origSetWindowPos = reinterpret_cast<SetWindowPosFn>(
        Memory::ReadIAT(g_GameDLLs.WinDrv, "USER32.dll", "SetWindowPos"));

    const bool fg  = g_origSetForegroundWindow != nullptr &&
                     Memory::WriteIAT(g_GameDLLs.WinDrv, "USER32.dll", "SetForegroundWindow", &SetForegroundWindow_Hook);
    const bool pos = g_origSetWindowPos != nullptr &&
                     Memory::WriteIAT(g_GameDLLs.WinDrv, "USER32.dll", "SetWindowPos", &SetWindowPos_Hook);

    spdlog::info("[FocusLoss] WinDrv foreground guard: SetForegroundWindow={} SetWindowPos={}",
                 fg ? "hooked" : "FAILED", pos ? "hooked" : "FAILED");
}
