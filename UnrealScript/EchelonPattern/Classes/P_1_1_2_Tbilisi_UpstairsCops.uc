//=============================================================================
// P_1_1_2_Tbilisi_UpstairsCops
//=============================================================================
class P_1_1_2_Tbilisi_UpstairsCops extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_ALARM_ON_PRIMARY:
            EventJump('UpAlarmSound');
            break;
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
    Log("This pattern governs the use state of the Surveillance room computers.");
ComputerActivity:
    Log("Checking to see if the computer should have info on it or not");
    CheckVariables(V1_1_2Tbilisi(Level.VarObject).BodyFound, PEDOT_Equal, 0, 'DoNothing');
    CheckVariables(V1_1_2Tbilisi(Level.VarObject).GotTape, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(V1_1_2Tbilisi(Level.VarObject).GotTape, 1, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'InSecurityRoom');
    End();
DoNothing:
    Log("Doing nothing");
    End();
}
