//=============================================================================
// P_1_2_1DefMin_GoalOneDone
//=============================================================================
class P_1_2_1DefMin_GoalOneDone extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Done;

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

    strOutput = strOutput @ "Done =" @ Done $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    if (!bInit)
    {
        bInit = true;
        Done = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Milestone:
    Log("MilestoneGoalOneDone");
    CheckVariables(Done, PEDOT_Equal, 1, 'End');
    ChangeVariableValue(Done, 1, PEDVMT_SetTo);
    ChangeVariableValue(V1_2_1DefenseMinistry(Level.VarObject).WestWingFastDone, 1, PEDVMT_SetTo);
    SendPatternEvent('FirstNPC', 'Milestone');
    GoalCompleted('1_2_1');
End:
    End();
}
