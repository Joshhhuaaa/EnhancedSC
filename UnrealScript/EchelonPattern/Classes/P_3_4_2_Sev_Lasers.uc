//=============================================================================
// P_3_4_2_Sev_Lasers
//=============================================================================
class P_3_4_2_Sev_Lasers extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;


    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    if (!bInit)
    {
        bInit = true;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
LasersHit:
    Log("LasersHit");
    // cazzhmir - Anatoly sleeps until now so he can't hear Sam at the jammed door, woken first so the alarm reaches him
    ToggleGroupAI(true, 'LaserDude', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
    StartAlarm('EAlarm_Foundry', 1);
    SendUnrealEvent('SevLasers');
    // cazzhmir - The door past the lasers stays jammed until they're tripped
    LockDoor('LaserDoor', false, true);
    End();
}
