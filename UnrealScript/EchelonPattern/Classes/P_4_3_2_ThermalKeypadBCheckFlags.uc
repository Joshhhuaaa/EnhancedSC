//=============================================================================
// P_4_3_2_ThermalKeypadBCheckFlags
//=============================================================================
class P_4_3_2_ThermalKeypadBCheckFlags extends EPattern;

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
LoopKeypad:
    Log("LoopKeypad");
    CheckVariables(V4_3_2ChineseEmbassy(Level.VarObject).KeypadBExpiredToggle, PEDOT_Equal, 1, 'CheckDoor');
    Jump('Wait');
CheckDoor:
    Log("CheckDoor");
    CheckVariables(V4_3_2ChineseEmbassy(Level.VarObject).KeypadBDoorClosed, PEDOT_Equal, 1, 'CheckPlayerSide');
    Jump('Wait');
CheckPlayerSide:
    Log("CheckPlayerSide");
    CheckVariables(V4_3_2ChineseEmbassy(Level.VarObject).SamSwitch, PEDOT_Equal, 0, 'CheckColonel');
    Jump('Wait');
CheckColonel:
    Log("CheckColonel");
    CheckVariables(V4_3_2ChineseEmbassy(Level.VarObject).KeypadBColonelSwitch, PEDOT_Equal, 1, 'GameOver');
    Jump('Wait');
GameOver:
    Log("GameOver");
    SendPatternEvent('LambertComms', 'KeypadFailedB');
    End();
Wait:
    Log("Wait");
    Sleep(1);
    Jump('LoopKeypad');
EndLoop:
    Log("EndLoop");
    End();
}
