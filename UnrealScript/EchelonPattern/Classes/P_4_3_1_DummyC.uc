//=============================================================================
// P_4_3_1_DummyC
//=============================================================================
class P_4_3_1_DummyC extends EPattern;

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
    CheckVariables(V4_3_1ChineseEmbassy(Level.VarObject).KeypadExpiredToggle, PEDOT_Equal, 1, 'CheckDoor');
    Jump('Wait');
CheckDoor:
    Log("CheckDoor");
    CheckVariables(V4_3_1ChineseEmbassy(Level.VarObject).ThermalKeypadADoorClosed, PEDOT_Equal, 1, 'CheckPlayerSide');
    Jump('Wait');
CheckPlayerSide:
    Log("CheckPlayerSide");
    CheckVariables(V4_3_1ChineseEmbassy(Level.VarObject).SamSwitch, PEDOT_Equal, 0, 'CheckSoldier');
    Jump('Wait');
CheckSoldier:
    Log("CheckSoldier");
    CheckVariables(V4_3_1ChineseEmbassy(Level.VarObject).KeypadASoldierSwitch, PEDOT_Equal, 1, 'CheckColonel');
    Jump('Wait');
CheckColonel:
    Log("CheckColonel");
    CheckVariables(V4_3_1ChineseEmbassy(Level.VarObject).KeypadAColonelSwitch, PEDOT_Equal, 1, 'GameOver');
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
