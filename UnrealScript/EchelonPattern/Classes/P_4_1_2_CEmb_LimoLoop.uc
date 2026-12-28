//=============================================================================
// P_4_1_2_CEmb_LimoLoop
//=============================================================================
class P_4_1_2_CEmb_LimoLoop extends EPattern;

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
LimoLoop:
    Log("Limo is in place in front of the gate");
    CheckVariables(V4_1_2ChineseEmbassy(Level.VarObject).LimoAtFrontGate, PEDOT_Equal, 1, 'LaserMicAtGateCompleted');
    Jump('Wait');
LaserMicAtGateCompleted:
    Log("LaserMicAtGateCompleted");
    CheckVariables(V4_1_2ChineseEmbassy(Level.VarObject).LaserMicCompleted, PEDOT_Equal, 1, 'GuardInPosition');
    Jump('Wait');
GuardInPosition:
    Log("Check if the soldier is in the booth to open the gate");
    CheckVariables(V4_1_2ChineseEmbassy(Level.VarObject).GateGuardInPosition, PEDOT_Equal, 0, 'Wait');
    Sleep(3);
    SendPatternEvent('FeirongGroup', 'MainGateOpen');
    End();
Wait:
    Log("Loop again if all conditions are not answered");
    Sleep(1);
    Jump('LimoLoop');
}
