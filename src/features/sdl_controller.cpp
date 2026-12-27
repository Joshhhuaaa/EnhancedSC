#include "stdafx.h"
#include "sdl_controller.hpp"

#include "achievement_overlay.hpp"
#include "helper.hpp"
#include "logging.hpp"
#include "hook_dlls.hpp"
#include "script_bool_reader.hpp"

#include <cmath>

#include <SDL3/SDL.h>
#pragma comment(lib, "SDL3-static.lib")

namespace
{
    // No IST_Hold (2): UInput::ReadInput generates holds itself from its KeyDownTable
    constexpr int IST_Press   = 1;
    constexpr int IST_Release = 3;
    constexpr int IST_Axis    = 4;

    constexpr int IK_AnalogUp    = 0xC4;
    constexpr int IK_AnalogDown  = 0xC5;
    constexpr int IK_AnalogLeft  = 0xC6;
    constexpr int IK_AnalogRight = 0xC7;

    constexpr int IK_Joy1  = 0xC8;   // Joy1..Joy16 == 0xC8..0xD7
    constexpr int IK_JoyX  = 0xE0;   // left stick X  -> aStrafe
    constexpr int IK_JoyY  = 0xE1;   // left stick Y  -> aForward
    constexpr int IK_JoyZ  = 0xE2;   // right stick X -> aTurn
    constexpr int IK_JoyR  = 0xE3;   // left trigger  -> aAltFire (analog)
    constexpr int IK_JoyU  = 0xE8;   // right trigger -> aFire    (analog)
    constexpr int IK_JoyV  = 0xE9;   // right stick Y -> aLookUp

    inline int JoyKey(int n) { return IK_Joy1 + (n - 1); }

    constexpr size_t kCauseInputEventVtblIndex = 0x84 / sizeof(void*);

    using CauseInputEventFn = int(__thiscall*)(void* self, int key, int action, float delta);

    constexpr size_t kViewportClientOffset  = 0x18;  // UClient*
    constexpr size_t kUseJoystickFlagOffset = 0x94;  // UClient::UseJoystick
    constexpr size_t kViewportInputOffset   = 0x60;  // UInput*
    constexpr size_t kKeyDownTableOffset    = 0xed0; // UInput::KeyDownTable[256]

    SDL_Gamepad* s_pad = nullptr;
    bool         s_sdlReady = false;
    bool         s_sdlInitFailed = false;

    // Original Xbox menu option-swap point. Movement binds on IK_Analog* would move the character
    // at this deflection, so those keys must stay menu-only
    constexpr float kAnalogDirThreshold = 0.72f;

    // Injected IK codes aren't real VKs, so UpdateInput's end-of-frame keyboard sweep would release
    // them unless GetKeyState reports them down
    uint8_t s_keyHeld[256] = {};

    using KeyStateFn = SHORT(WINAPI*)(int);
    KeyStateFn s_origGetKeyState      = nullptr;
    KeyStateFn s_origGetAsyncKeyState = nullptr;

    struct BtnMap { SDL_GamepadButton sdl; int joy; };
    constexpr BtnMap kButtons[] = {
        { SDL_GAMEPAD_BUTTON_SOUTH,          1  },
        { SDL_GAMEPAD_BUTTON_EAST,           2  },
        { SDL_GAMEPAD_BUTTON_WEST,           3  },
        { SDL_GAMEPAD_BUTTON_NORTH,          4  },
        { SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,  5  },
        { SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, 6  },
        { SDL_GAMEPAD_BUTTON_BACK,           9  },
        { SDL_GAMEPAD_BUTTON_START,          10 },
        { SDL_GAMEPAD_BUTTON_LEFT_STICK,     11 },
        { SDL_GAMEPAD_BUTTON_RIGHT_STICK,    12 },
        { SDL_GAMEPAD_BUTTON_DPAD_UP,        13 },
        { SDL_GAMEPAD_BUTTON_DPAD_DOWN,      14 },
        { SDL_GAMEPAD_BUTTON_DPAD_LEFT,      15 },
        { SDL_GAMEPAD_BUTTON_DPAD_RIGHT,     16 },
    };
    constexpr int kTriggerLeftJoy  = 7;
    constexpr int kTriggerRightJoy = 8;

    constexpr const char* kJoyNames[16] = {
        "Joy1", "Joy2",  "Joy3",  "Joy4",  "Joy5",  "Joy6",  "Joy7",  "Joy8",
        "Joy9", "Joy10", "Joy11", "Joy12", "Joy13", "Joy14", "Joy15", "Joy16",
    };

    SHORT WINAPI GetKeyState_Hook(int vKey)
    {
        if (static_cast<unsigned>(vKey) < 256 && s_keyHeld[vKey])
            return static_cast<SHORT>(0x8000);
        return s_origGetKeyState ? s_origGetKeyState(vKey) : 0;
    }

    SHORT WINAPI GetAsyncKeyState_Hook(int vKey)
    {
        // UWindowsViewport::KeyState is a plain GetAsyncKeyState
        if (static_cast<unsigned>(vKey) < 256 && s_keyHeld[vKey])
            return static_cast<SHORT>(0x8000);
        return s_origGetAsyncKeyState ? s_origGetAsyncKeyState(vKey) : 0;
    }

    void FeedKey(void* vp, int key, int action, float delta)
    {
        if (!vp) return;
        void** vtbl = *reinterpret_cast<void***>(vp);
        auto fn = reinterpret_cast<CauseInputEventFn>(vtbl[kCauseInputEventVtblIndex]);
        fn(vp, key, action, delta);
    }

    uint8_t* EngineKeyDownTable(void* vp)
    {
        if (!vp) return nullptr;
        auto input = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(vp) + kViewportInputOffset);
        return input ? input + kKeyDownTableOffset : nullptr;
    }

    // Diffs against the engine's KeyDown table, not private edge state: UInput::ResetInput zeroes it
    // on level start, which would desync a button held across the load
    void FeedDigital(void* vp, int key, bool nowDown, const char* dbg)
    {
        key &= 0xFF;

        s_keyHeld[key] = (nowDown && g_SDLController.bFeedInput) ? 1 : 0;

        if (!g_SDLController.bFeedInput)
            return;

        const uint8_t* table = EngineKeyDownTable(vp);
        if (!table)
            return;

        const bool engineDown = table[key] != 0;
        if (nowDown == engineDown)
            return;

        if (g_Logging.bVerboseLogging)
            spdlog::info("[SDL] {} {}", dbg, nowDown ? "press" : "release");

        FeedKey(vp, key, nowDown ? IST_Press : IST_Release, 1.0f);
    }

    void FeedButtonEdge(void* vp, int joy, bool nowDown)
    {
        FeedDigital(vp, JoyKey(joy), nowDown, kJoyNames[joy - 1]);
    }

    bool AnyButtonDown()
    {
        if (!s_pad)
            return false;
        for (const auto& b : kButtons)
            if (SDL_GetGamepadButton(s_pad, b.sdl))
                return true;
        if (SDL_GetGamepadButton(s_pad, SDL_GAMEPAD_BUTTON_TOUCHPAD))
            return true;
        return SDL_GetGamepadAxis(s_pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER)  / 32767.0f > g_SDLController.triggerThreshold ||
               SDL_GetGamepadAxis(s_pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.0f > g_SDLController.triggerThreshold;
    }

    // vp is null from blocking loops; the cleared ledger lets the keyboard sweep release the keys later
    void ReleaseAllKeys(void* vp)
    {
        for (const auto& b : kButtons)
            FeedButtonEdge(vp, b.joy, false);
        FeedButtonEdge(vp, kTriggerLeftJoy,  false);
        FeedButtonEdge(vp, kTriggerRightJoy, false);
        FeedDigital(vp, IK_AnalogUp,    false, "AnalogUp");
        FeedDigital(vp, IK_AnalogDown,  false, "AnalogDown");
        FeedDigital(vp, IK_AnalogLeft,  false, "AnalogLeft");
        FeedDigital(vp, IK_AnalogRight, false, "AnalogRight");
    }

    // Radial deadzone with a linear ramp; sensitivity is left to the engine
    void ApplyStick(float& x, float& y, float dz)
    {
        float mag = std::sqrt(x * x + y * y);
        if (mag <= dz || dz >= 1.0f)
        {
            x = 0.0f;
            y = 0.0f;
            return;
        }
        if (mag > 1.0f) mag = 1.0f;

        const float m = (mag - dz) / (1.0f - dz);
        const float scale = m / mag;
        x *= scale;
        y *= scale;
    }

    void FeedAxis(void* vp, int key, float value)
    {
        if (g_SDLController.bFeedInput)
            FeedKey(vp, key, IST_Axis, value);
    }

    void OpenFirstGamepad()
    {
        if (s_pad) return;
        int count = 0;
        SDL_JoystickID* ids = SDL_GetGamepads(&count);
        if (ids)
        {
            for (int i = 0; i < count; ++i)
            {
                s_pad = SDL_OpenGamepad(ids[i]);
                if (s_pad)
                {
                    const char* name = SDL_GetGamepadName(s_pad);
                    const bool hasTrig = SDL_GetBooleanProperty(
                        SDL_GetGamepadProperties(s_pad),
                        SDL_PROP_GAMEPAD_CAP_TRIGGER_RUMBLE_BOOLEAN, false);
                    spdlog::info("[SDL] Opened gamepad: {} (triggerRumble={})",
                                 name ? name : "unknown", hasTrig);
                    break;
                }
            }
            SDL_free(ids);
        }
    }

    int s_savedUseJoystick = -1;
    void RestoreNativeJoystick(void* vp)
    {
        if (!vp || s_savedUseJoystick < 0)
            return;
        auto client = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(vp) + kViewportClientOffset);
        if (client)
            *reinterpret_cast<int*>(client + kUseJoystickFlagOffset) = s_savedUseJoystick;
        s_savedUseJoystick = -1;
    }

    void DrainEvents(void* vp)
    {
        SDL_Event e;
        while (SDL_PollEvent(&e))
        {
            switch (e.type)
            {
            case SDL_EVENT_GAMEPAD_ADDED:
                if (!s_pad) OpenFirstGamepad();
                break;
            case SDL_EVENT_GAMEPAD_REMOVED:
                if (s_pad && e.gdevice.which == SDL_GetGamepadID(s_pad))
                {
                    SDL_CloseGamepad(s_pad);
                    s_pad = nullptr;
                    ReleaseAllKeys(vp);
                    OpenFirstGamepad();
                    if (!s_pad)
                        RestoreNativeJoystick(vp);
                }
                break;
            default:
                break;
            }
        }
    }

    // Skips the native DInput/Xidi poll. UseJoystick is a config property, so the original is restored
    // on disconnect to keep SaveConfig from persisting UseJoystick=False
    void SuppressNativeJoystick(void* vp)
    {
        auto client = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(vp) + kViewportClientOffset);
        if (client)
        {
            int* flag = reinterpret_cast<int*>(client + kUseJoystickFlagOffset);
            if (s_savedUseJoystick < 0)
                s_savedUseJoystick = *flag;
            *flag = 0;
        }
    }

    // SDL must init on the persistent game thread; on the short-lived startup thread Windows detects no devices
    void EnsureSdlInit()
    {
        if (s_sdlReady || s_sdlInitFailed) return;

        // The joystick thread breaks Steam Deck HIDAPI input: the pad enumerates but its buttons never update
        if (!Util::IsSteamOS())
            SDL_SetHint(SDL_HINT_JOYSTICK_THREAD, "1");
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");

        // Trigger rumble needs WGI; RawInput would claim Xbox pads first and XInput would de-dup the WGI copy.
        // HIDAPI stays on for DualSense and Steam Deck (SDL issue #12071)
        if (g_SDLController.bImpulseTriggerRumble && !Util::IsSteamOS())
        {
            SDL_SetHint(SDL_HINT_JOYSTICK_WGI,         "1");
            SDL_SetHint(SDL_HINT_JOYSTICK_RAWINPUT,    "0");
            SDL_SetHint(SDL_HINT_XINPUT_ENABLED,       "0");
            SDL_SetHint(SDL_HINT_JOYSTICK_DIRECTINPUT, "0");
        }

        if (!SDL_Init(SDL_INIT_GAMEPAD))
        {
            spdlog::error("[SDL] SDL_Init(GAMEPAD) failed: {}", SDL_GetError());
            s_sdlInitFailed = true;
            return;
        }
        s_sdlReady = true;

        int jc = 0, gc = 0;
        if (SDL_JoystickID* js = SDL_GetJoysticks(&jc)) SDL_free(js);
        if (SDL_JoystickID* gs = SDL_GetGamepads(&gc)) SDL_free(gs);
        spdlog::info("[SDL] Initialized on poll thread: joysticks={}, gamepads={}, hasGamepad={}",
                     jc, gc, SDL_HasGamepad());

        OpenFirstGamepad();
    }

    constexpr const wchar_t* kBackgroundInputProp = L"bBackgroundInput";

    constexpr const wchar_t* kMoveDeadZoneProp = L"LeftStickDeadZone";
    constexpr const wchar_t* kLookDeadZoneProp = L"RightStickDeadZone";

    // Script bumps Seq and sets Strength per event, because which trigger fired is no longer known
    // by the UpdateRumble hook
    constexpr const wchar_t* kRTriggerImpulseSeqProp = L"RTriggerImpulseSeq";
    constexpr const wchar_t* kRTriggerImpulseStrProp = L"RTriggerImpulseStrength";
    constexpr const wchar_t* kLTriggerImpulseSeqProp = L"LTriggerImpulseSeq";
    constexpr const wchar_t* kLTriggerImpulseStrProp = L"LTriggerImpulseStrength";
    constexpr unsigned       kTriggerImpulseMs       = 120;

    bool GameWindowFocused()
    {
        HWND fg = GetForegroundWindow();
        if (!fg)
            return false;
        DWORD pid = 0;
        GetWindowThreadProcessId(fg, &pid);
        return pid == GetCurrentProcessId();
    }

    bool InputAccepted()
    {
        return GameWindowFocused() || ScriptBoolReader::Read(kBackgroundInputProp);
    }

    // For blocking loops that starve UpdateInput; intro videos can play before the first UpdateInput
    void PumpSdlThrottled()
    {
        const ULONGLONG now = GetTickCount64();
        static ULONGLONG s_lastPump = 0;
        if (now - s_lastPump < 10)
            return;
        s_lastPump = now;

        EnsureSdlInit();
        if (!s_sdlReady)
            return;

        // Blocking loops don't pump window messages, so RawInput/WGI pads would freeze
        SDL_PumpEvents();
        SDL_UpdateGamepads();
        DrainEvents(nullptr);
        if (!s_pad)
            OpenFirstGamepad();
    }

    bool PadAOrStartDown()
    {
        if (!s_pad)
            return false;
        return SDL_GetGamepadButton(s_pad, SDL_GAMEPAD_BUTTON_SOUTH) ||
               SDL_GetGamepadButton(s_pad, SDL_GAMEPAD_BUTTON_START);
    }

    // A press only skips after a release, so a button held from a menu or the previous video doesn't skip
    struct SkipGate { bool armed = false; };

    bool GatedSkip(SkipGate& gate)
    {
        if (!g_SDLController.bFeedInput)
            return false;
        PumpSdlThrottled();
        if (!InputAccepted())
        {
            gate.armed = false;
            return false;
        }
        if (!PadAOrStartDown())
        {
            gate.armed = true;
            return false;
        }
        return gate.armed;
    }

    SkipGate s_movieGate;
    SkipGate s_pressStartGate;

    // Called at each .bik start: back-to-back videos each need a fresh press, and holding A through the
    // last cutscene must not proceed the press-start screen that follows
    void MovieArmReset()
    {
        s_movieGate.armed = false;
        s_pressStartGate.armed = false;
    }
    bool MovieSkipRequested()      { return GatedSkip(s_movieGate); }
    bool PressStartSkipRequested() { return GatedSkip(s_pressStartGate); }

    // lastSeq -1 only syncs on the first read, so loading never pulses
    void PollTriggerImpulse(const wchar_t* seqProp, const wchar_t* strProp,
                            bool rightTrigger, int& lastSeq)
    {
        const int seq = ScriptBoolReader::ReadInt(seqProp);
        if (lastSeq < 0) { lastSeq = seq; return; }
        if (seq == lastSeq) return;
        lastSeq = seq;

        const float str = std::clamp(ScriptBoolReader::ReadFloat(strProp), 0.0f, 1.0f);
        if (rightTrigger)
            SDLController_RumbleTriggers(0.0f, str, kTriggerImpulseMs);
        else
            SDLController_RumbleTriggers(str, 0.0f, kTriggerImpulseMs);
    }

    void PollAndFeed(void* vp)
    {
        for (const auto& b : kButtons)
        {
            bool down = SDL_GetGamepadButton(s_pad, b.sdl);

            // PS touchpad click also counts as Back; a second Joy9 entry would fight this one's edge state
            if (b.sdl == SDL_GAMEPAD_BUTTON_BACK)
                down = down || SDL_GetGamepadButton(s_pad, SDL_GAMEPAD_BUTTON_TOUCHPAD);

            FeedButtonEdge(vp, b.joy, down);
        }

        const float lt = SDL_GetGamepadAxis(s_pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER)  / 32767.0f;
        const float rt = SDL_GetGamepadAxis(s_pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.0f;
        FeedButtonEdge(vp, kTriggerLeftJoy,  lt > g_SDLController.triggerThreshold);
        FeedButtonEdge(vp, kTriggerRightJoy, rt > g_SDLController.triggerThreshold);

        if (g_SDLController.bImpulseTriggerRumble)
        {
            static int s_lastImpulseSeqR = -1;
            static int s_lastImpulseSeqL = -1;
            PollTriggerImpulse(kRTriggerImpulseSeqProp, kRTriggerImpulseStrProp, true,  s_lastImpulseSeqR);
            PollTriggerImpulse(kLTriggerImpulseSeqProp, kLTriggerImpulseStrProp, false, s_lastImpulseSeqL);
        }

        // Joy7/Joy8 drive the shot; the analog pull also goes to aAltFire/aFire like the Xbox build
        FeedAxis(vp, IK_JoyR, lt);
        FeedAxis(vp, IK_JoyU, rt);

        float lx =  SDL_GetGamepadAxis(s_pad, SDL_GAMEPAD_AXIS_LEFTX)  / 32767.0f;
        float ly =  SDL_GetGamepadAxis(s_pad, SDL_GAMEPAD_AXIS_LEFTY)  / 32767.0f;
        float rx =  SDL_GetGamepadAxis(s_pad, SDL_GAMEPAD_AXIS_RIGHTX) / 32767.0f;
        float ry =  SDL_GetGamepadAxis(s_pad, SDL_GAMEPAD_AXIS_RIGHTY) / 32767.0f;

        // SC1's PC engine has no native analog-as-pad path (UseAnalogAsPad is never read)
        FeedDigital(vp, IK_AnalogUp,    ly < -kAnalogDirThreshold, "AnalogUp");
        FeedDigital(vp, IK_AnalogDown,  ly >  kAnalogDirThreshold, "AnalogDown");
        FeedDigital(vp, IK_AnalogLeft,  lx < -kAnalogDirThreshold, "AnalogLeft");
        FeedDigital(vp, IK_AnalogRight, lx >  kAnalogDirThreshold, "AnalogRight");

        const float moveDz = ScriptBoolReader::ReadFloat(kMoveDeadZoneProp);
        const float lookDz = ScriptBoolReader::ReadFloat(kLookDeadZoneProp);

        ApplyStick(lx, ly, moveDz);
        ApplyStick(rx, ry, lookDz);

        if (g_SDLController.bInvertMoveY) ly = -ly;
        if (g_SDLController.bInvertLookY) ry = -ry;

        FeedAxis(vp, IK_JoyX, lx);
        FeedAxis(vp, IK_JoyY, ly);
        FeedAxis(vp, IK_JoyZ, rx);
        FeedAxis(vp, IK_JoyV, ry);
    }
}

void SDLController_OnUpdateInput(void* viewport)
{
    if (!g_SDLController.bEnabled || !viewport)
        return;

    static bool s_firstFire = false;
    if (!s_firstFire)
    {
        s_firstFire = true;
        spdlog::info("[SDL] UpdateInput hook is firing; per-frame poll is active (tid={}).",
                     GetCurrentThreadId());
    }

    EnsureSdlInit();
    if (!s_sdlReady)
        return;

    SDL_UpdateGamepads();
    DrainEvents(viewport);

    if (!s_pad)
    {
        OpenFirstGamepad();
        if (!s_pad)
        {
            static ULONGLONG s_lastLog = 0;
            ULONGLONG now = GetTickCount64();
            if (now - s_lastLog > 3000)
            {
                s_lastLog = now;
                int jc = 0, gc = 0;
                if (SDL_JoystickID* js = SDL_GetJoysticks(&jc)) SDL_free(js);
                if (SDL_JoystickID* gs = SDL_GetGamepads(&gc)) SDL_free(gs);
                spdlog::info("[SDL] waiting for gamepad: joysticks={}, gamepads={}", jc, gc);
            }
            return;
        }
    }

    if (g_SDLController.bSuppressNativeInput)
        SuppressNativeJoystick(viewport);

    // A button still held when the list closes was pressed at the list (B closes
    // it), so feeding it would fire its game action on the frame input returns.
    static bool s_uiHoldoff = false;
    if (AchievementOverlay::IsCapturingInput())
        s_uiHoldoff = true;
    else if (s_uiHoldoff && !AnyButtonDown())
        s_uiHoldoff = false;

    if (!InputAccepted() || s_uiHoldoff)
    {
        ReleaseAllKeys(viewport);
        return;
    }

    PollAndFeed(viewport);
}

bool SDLController_PollUI(SDLControllerUIState& out)
{
    out = SDLControllerUIState{};
    if (!g_SDLController.bEnabled)
        return false;

    // The overlay can be up on a paused level, where UpdateInput's poll may not
    // be running, so pump here as the blocking loops do.
    PumpSdlThrottled();
    if (!s_pad || !InputAccepted())
        return false;

    out.cancel  = SDL_GetGamepadButton(s_pad, SDL_GAMEPAD_BUTTON_EAST);
    out.prevTab = SDL_GetGamepadButton(s_pad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
    out.nextTab = SDL_GetGamepadButton(s_pad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    out.pageUp   = SDL_GetGamepadAxis(s_pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER)  / 32767.0f > g_SDLController.triggerThreshold;
    out.pageDown = SDL_GetGamepadAxis(s_pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.0f > g_SDLController.triggerThreshold;

    out.up      = SDL_GetGamepadButton(s_pad, SDL_GAMEPAD_BUTTON_DPAD_UP);
    out.down    = SDL_GetGamepadButton(s_pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    out.left    = SDL_GetGamepadButton(s_pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT);
    out.right   = SDL_GetGamepadButton(s_pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT);

    float x = SDL_GetGamepadAxis(s_pad, SDL_GAMEPAD_AXIS_LEFTX) / 32767.0f;
    float y = SDL_GetGamepadAxis(s_pad, SDL_GAMEPAD_AXIS_LEFTY) / 32767.0f;
    ApplyStick(x, y, ScriptBoolReader::ReadFloat(kMoveDeadZoneProp));
    out.moveX = x;
    out.moveY = y; // bInvertMoveY is a gameplay preference; a list scrolls the way the stick points
    return true;
}

void SDLController_Rumble(float lowFreq, float highFreq)
{
    if (!s_sdlReady || !s_pad)
        return;

    const Uint16 low  = static_cast<Uint16>(std::clamp(lowFreq,  0.0f, 1.0f) * 0xFFFF);
    const Uint16 high = static_cast<Uint16>(std::clamp(highFreq, 0.0f, 1.0f) * 0xFFFF);

    // SDL rumble expires after its duration, unlike XInput, so a held effect is re-issued before it lapses
    static Uint16     s_lastLow = 0, s_lastHigh = 0;
    static ULONGLONG  s_lastSend = 0;
    constexpr ULONGLONG kRefreshMs  = 200;
    constexpr Uint32    kDurationMs = 500;

    const ULONGLONG now = GetTickCount64();
    const bool changed  = (low != s_lastLow || high != s_lastHigh);
    const bool active   = (low != 0 || high != 0);

    if (!changed && (!active || now - s_lastSend < kRefreshMs))
        return;

    s_lastLow  = low;
    s_lastHigh = high;
    s_lastSend = now;

    SDL_RumbleGamepad(s_pad, low, high, kDurationMs);
}

void SDLController_RumbleTriggers(float left, float right, unsigned durationMs)
{
    if (!s_sdlReady || !s_pad)
        return;

    const Uint16 l = static_cast<Uint16>(std::clamp(left,  0.0f, 1.0f) * 0xFFFF);
    const Uint16 r = static_cast<Uint16>(std::clamp(right, 0.0f, 1.0f) * 0xFFFF);
    SDL_RumbleGamepadTriggers(s_pad, l, r, static_cast<Uint32>(durationMs));
}

void SDLController::Initialize()
{
    if (!g_SDLController.bEnabled)
    {
        spdlog::info("[SDL] Native controller support disabled via config.");
        return;
    }

    ScriptBoolReader::RegisterBool(kBackgroundInputProp, false);

    ScriptBoolReader::RegisterFloat(kMoveDeadZoneProp, g_SDLController.leftDeadzone);
    ScriptBoolReader::RegisterFloat(kLookDeadZoneProp, g_SDLController.rightDeadzone);

    ScriptBoolReader::RegisterInt(kRTriggerImpulseSeqProp, 0);
    ScriptBoolReader::RegisterFloat(kRTriggerImpulseStrProp, 1.0f);
    ScriptBoolReader::RegisterInt(kLTriggerImpulseSeqProp, 0);
    ScriptBoolReader::RegisterFloat(kLTriggerImpulseStrProp, 1.0f);

    spdlog::info("[SDL] Installing input hooks (feed={}, suppressNative={}); SDL inits on first poll.",
                 g_SDLController.bFeedInput, g_SDLController.bSuppressNativeInput);

    // UWindowsViewport::UpdateInput real body, not the exported thunk
    MAKE_HOOK_MID(g_GameDLLs.WinDrv,
        "A1 ? ? ? ? 81 EC 44 02 00 00 55 56 8B F1 8B 08 33 ED 57",
        "Poll SDL gamepad in UWindowsViewport::UpdateInput", {
            SDLController_OnUpdateInput(reinterpret_cast<void*>(ctx.ecx));
        });

    // UInput::Exec, after it parses an Axis bind's DEADZONE=. Only the sticks' own radial deadzone applies
    MAKE_HOOK_MID(g_GameDLLs.Engine, "D9 44 24 28 D8 1D ? ? ? ? 83 C4 18 DF E0 F6 C4 44 0F 8B",
        "Ignore DeadZone in the axis binds while an SDL gamepad is open", {
            if (s_pad)
                *reinterpret_cast<float*>(ctx.esp + 0x28) = 0.0f;
        });

    s_origGetKeyState = reinterpret_cast<KeyStateFn>(
        Memory::ReadIAT(g_GameDLLs.WinDrv, "USER32.dll", "GetKeyState"));
    if (s_origGetKeyState &&
        Memory::WriteIAT(g_GameDLLs.WinDrv, "USER32.dll", "GetKeyState", reinterpret_cast<void*>(&GetKeyState_Hook)))
        spdlog::info("[SDL] WinDrv GetKeyState IAT hook installed (held-key sweep blocker).");
    else
        spdlog::error("[SDL] WinDrv GetKeyState IAT hook FAILED - held buttons will auto-release!");

    s_origGetAsyncKeyState = reinterpret_cast<KeyStateFn>(
        Memory::ReadIAT(g_GameDLLs.WinDrv, "USER32.dll", "GetAsyncKeyState"));
    if (s_origGetAsyncKeyState &&
        Memory::WriteIAT(g_GameDLLs.WinDrv, "USER32.dll", "GetAsyncKeyState", reinterpret_cast<void*>(&GetAsyncKeyState_Hook)))
        spdlog::info("[SDL] WinDrv GetAsyncKeyState IAT hook installed (KeyState consistency).");
    else
        spdlog::error("[SDL] WinDrv GetAsyncKeyState IAT hook FAILED - viewport KeyState may disagree with held pad keys.");

    // Blocking movie loop (Bink videos, *_osprey.bik loading): test eax,eax after the skip check; jnz stops it
    MAKE_HOOK_MID(g_GameDLLs.Engine, "85 C0 75 ? 8B 4F 50 53 53 55 8B 01 FF 50 78",
        "A/Start skips Bink videos and loading screens", {
            static bool s_first = false;
            if (!s_first)
            {
                s_first = true;
                spdlog::info("[SDL] Movie-loop skip hook is firing (tid={}, eax={}).",
                             GetCurrentThreadId(), ctx.eax);
            }
            if (ctx.eax == 0 && MovieSkipRequested())
                ctx.eax = 1;
        });

    // Movie player entry (FUN_103df300), runs once per video
    MAKE_HOOK_MID(g_GameDLLs.Engine, "83 EC 14 53 55 56 57 8B 7C 24 28 33 DB",
        "Re-arm A/Start at each video start (per-video skip)", {
            MovieArmReset();
        });

    // Gameflow press-start wait (FUN_103dfd70 @ 0x103dfe53): test cl,cl on KeyDownTable[RMB]; jnz proceeds.
    MAKE_HOOK_MID(g_GameDLLs.Engine, "84 C9 75 ? 8B 55 00 6A 01 8B CD FF 52",
        "A/Start proceeds on loading / press-start screen", {
            static bool s_first = false;
            if (!s_first)
            {
                s_first = true;
                spdlog::info("[SDL] Press-start proceed hook is firing (tid={}).",
                             GetCurrentThreadId());
            }
            if (PressStartSkipRequested())
                ctx.ecx = (ctx.ecx & ~0xFFu) | 1u;
        });
}
