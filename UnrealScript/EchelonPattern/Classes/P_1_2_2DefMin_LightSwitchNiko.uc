//=============================================================================
// P_1_2_2DefMin_LightSwitchNiko
//=============================================================================
class P_1_2_2DefMin_LightSwitchNiko extends EPattern;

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
Milestone:
    Log("Milestone");
    CheckVariables(V1_2_2DefenseMinistry(Level.VarObject).NikoLight, PEDOT_Equal, 1, 'WasOn');
WasOff:
    Log("WasOff");
    ChangeVariableValue(V1_2_2DefenseMinistry(Level.VarObject).NikoLight, 1, PEDVMT_SetTo);
    End();
WasOn:
    Log("WasOn");
    ChangeVariableValue(V1_2_2DefenseMinistry(Level.VarObject).NikoLight, 0, PEDVMT_SetTo);
    End();
}
