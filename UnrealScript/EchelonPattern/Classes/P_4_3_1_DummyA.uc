//=============================================================================
// P_4_3_1_DummyA
//=============================================================================
class P_4_3_1_DummyA extends EPattern;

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
DestroyFeirongComputer:
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).DestroyFeirongComputer, 1, PEDVMT_SetTo);
    End();
CheckTriggers:
    Log("CheckTriggers");
    CheckVariables(V4_3_1ChineseEmbassy(Level.VarObject).RetinalSoldierSwitch, PEDOT_Equal, 0, 'JumpBack');
    CheckVariables(V4_3_1ChineseEmbassy(Level.VarObject).RetinalColonelSwitch, PEDOT_Equal, 0, 'JumpBack');
    SendPatternEvent('HallRetinalScanner', 'TriggerRetinalScanner');
    Jump('JumpBackB');
    End();
JumpBack:
    Log("JumpBack");
    Sleep(2);
    Jump('CheckTriggers');
    End();
JumpBackB:
    Log("JumpBackB");
    Sleep(2);
    Jump('JumpBack');
    End();
}
