#pragma once

class SDLController
{
public:
    static void Initialize();

    bool  bEnabled            = true;
    bool  bFeedInput          = true;
    bool  bSuppressNativeInput = true;

    float leftDeadzone        = 0.15f;
    float rightDeadzone       = 0.15f;
    float triggerThreshold    = 0.25f;
    bool  bInvertLookY        = false;
    bool  bInvertMoveY        = true;

    bool  bImpulseTriggerRumble = true;
};

inline SDLController g_SDLController;

// The achievement list reads the pad directly because the engine feed is suppressed while it is open.
// PollUI returns false when the pad is absent or input is not accepted (unfocused, controller disabled).
struct SDLControllerUIState
{
    bool  cancel;                 // B / Circle
    bool  prevTab, nextTab;       // LB / RB
    bool  pageUp, pageDown;       // LT / RT, past the gameplay trigger threshold
    bool  up, down, left, right;  // d-pad
    float moveX, moveY;           // left stick after deadzone, +Y down
};

bool SDLController_PollUI(SDLControllerUIState& out);

void SDLController_Rumble(float lowFreq, float highFreq);

void SDLController_RumbleTriggers(float left, float right, unsigned durationMs);
