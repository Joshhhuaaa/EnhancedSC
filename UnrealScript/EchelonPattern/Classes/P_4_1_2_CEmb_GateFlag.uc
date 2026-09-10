//=============================================================================
// P_4_1_2_CEmb_GateFlag
//=============================================================================
class P_4_1_2_CEmb_GateFlag extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int InsideGate;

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

    strOutput = strOutput @ "InsideGate =" @ InsideGate $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    if (!bInit)
    {
        bInit = true;
        InsideGate = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
GateClosed:
    Log("The Gate is closed");
    CheckVariables(InsideGate, PEDOT_Equal, 1, 'WentThrough');
    SendPatternEvent('LambertBogus', 'GameOver');
    End();
WentThrough:
    Log("Sam is through the gate AND the gate is closed");
    GoalCompleted('4_1_3');
    End();
    Log("Everything below here is added by Clint to fix bugs 2191 and 2192");
GoingThroughTrue:
    Log("Sam has gone through the gate");
    ChangeVariableValue(InsideGate, 1, PEDVMT_SetTo);
    End();
GoingThroughFalse:
    Log("Sam has gone back through the gate onto the streets");
    ChangeVariableValue(InsideGate, 0, PEDVMT_SetTo);
    End();
}
