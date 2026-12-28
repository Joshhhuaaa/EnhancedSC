//=============================================================================
// P_1_2_1DefMin_ZoNextLeavel
//=============================================================================
class P_1_2_1DefMin_ZoNextLeavel extends EPattern;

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
    ChangeVariableValue(V1_2_1DefenseMinistry(Level.VarObject).TooFastLaserMic, 1, PEDVMT_SetTo);
    CheckVariables(V1_2_1DefenseMinistry(Level.VarObject).LaserMicDone, PEDOT_Equal, 0, 'TooSoonToLevChange');
    LevelChange("1_2_2DefenseMinistry");
    End();
TooSoonToLevChange:
    Log("TooSoonToLevChange");
    SendPatternEvent('GrinkoMasse', 'JumpHereLaserMicFuck');
    End();
}
