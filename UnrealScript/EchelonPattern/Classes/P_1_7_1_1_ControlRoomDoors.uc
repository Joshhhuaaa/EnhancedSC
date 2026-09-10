//=============================================================================
// P_1_7_1_1_ControlRoomDoors
//=============================================================================
class P_1_7_1_1_ControlRoomDoors extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int PatternPlayed;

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

    strOutput = strOutput @ "PatternPlayed =" @ PatternPlayed $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    if (!bInit)
    {
        bInit = true;
        PatternPlayed = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
MilestoneControlRoomDoors:
    Log("MilestoneControlRoomDoors");
    StartAlarm('DecompAlarm', 1);
    CheckVariables(V1_7_1_1VselkaInfiltration(Level.VarObject).DisableDoor, PEDOT_Equal, 1, 'End');
    CheckVariables(PatternPlayed, PEDOT_Equal, 1, 'End');
    ChangeVariableValue(PatternPlayed, 1, PEDVMT_SetTo);
    SendUnrealEvent('ControlRoomDoors');
    ChangeVariableValue(V1_7_1_1VselkaInfiltration(Level.VarObject).ContDoorsOpen, 0, PEDVMT_SetTo);
End:
    End();
}
