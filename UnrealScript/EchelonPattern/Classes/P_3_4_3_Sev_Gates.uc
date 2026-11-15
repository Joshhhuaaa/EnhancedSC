//=============================================================================
// P_3_4_3_Sev_Gates
//=============================================================================
class P_3_4_3_Sev_Gates extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int GatesOpened;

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

    strOutput = strOutput @ "GatesOpened =" @ GatesOpened $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    if (!bInit)
    {
        bInit = true;
        GatesOpened = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
    Log("This pattern controls the two locked gates in the level.");
    End();
OpenFromSwitch0:
    Log("ELightSwitch0 was used, use up ELightSwitch1 as well and open the gates");
    // cazzhmir - a pattern-sent trigger flips the other switch and removes its interaction (TriggerOnlyOnce), without sending it back to this pattern
    SendUnrealEvent('GateSwitch1');
    Jump('OpenFirstSet');
OpenFromSwitch1:
    Log("ELightSwitch1 was used, use up ELightSwitch0 as well and open the gates");
    // cazzhmir - a pattern-sent trigger flips the other switch and removes its interaction (TriggerOnlyOnce), without sending it back to this pattern
    SendUnrealEvent('GateSwitch0');
    Jump('OpenFirstSet');
OpenFirstSet:
    Log("The first set of gates are being opened permanently.");
    CheckVariables(GatesOpened, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(GatesOpened, 1, PEDVMT_SetTo);
    SendUnrealEvent('Gate01');
    End();
DoNothing:
    End();
}
