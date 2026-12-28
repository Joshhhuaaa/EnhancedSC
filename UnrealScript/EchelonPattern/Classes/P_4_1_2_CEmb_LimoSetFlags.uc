//=============================================================================
// P_4_1_2_CEmb_LimoSetFlags
//=============================================================================
class P_4_1_2_CEmb_LimoSetFlags extends EPattern;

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
GuardInBoothON:
    Log("GuardInBoothON");
    ChangeVariableValue(V4_1_2ChineseEmbassy(Level.VarObject).GateGuardInPosition, 1, PEDVMT_SetTo);
    End();
GuardInBoothOFF:
    Log("GuardInBoothOFF");
    ChangeVariableValue(V4_1_2ChineseEmbassy(Level.VarObject).GateGuardInPosition, 0, PEDVMT_SetTo);
    End();
}
