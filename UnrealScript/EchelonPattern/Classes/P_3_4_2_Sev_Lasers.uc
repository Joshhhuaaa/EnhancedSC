//=============================================================================
// P_3_4_2_Sev_Lasers
//=============================================================================
class P_3_4_2_Sev_Lasers extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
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
    StartAlarm('EAlarm_Foundry', 1);
    SendUnrealEvent('SevLasers');
    End();
}
