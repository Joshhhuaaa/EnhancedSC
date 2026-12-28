//=============================================================================
// P_2_1_1_CIA_LevelOBJS
//=============================================================================
class P_2_1_1_CIA_LevelOBJS extends EPattern;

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
MilestoneObj:
    Log("MilestoneObj");
    AddGoal('GoalServer', "", 8, "", "P_2_1_1_CIA_LevelOBJS", "Goal_0001L", "Localization\\P_2_1_1CIA", "P_2_1_1_CIA_LevelOBJS", "Goal_0002L", "Localization\\P_2_1_1CIA");
    AddGoal('GoalFatality', "", 10, "", "P_2_1_1_CIA_LevelOBJS", "Goal_0003L", "Localization\\P_2_1_1CIA", "P_2_1_1_CIA_LevelOBJS", "Goal_0004L", "Localization\\P_2_1_1CIA");
    if (IsEliteMode()) // Joshua - Enhanced change: In Elite difficulty, alarms cannot be triggered until the player accesses the CIA central server
        AddGoal('GoalAlarm', "", 6, "", "P_2_1_1_CIA_LevelOBJS", "Goal_0005L", "Localization\\P_2_1_1CIA", "P_2_1_1_CIA_LevelOBJS", "Goal_0006L", "Localization\\P_2_1_1CIA");
    AddNote("", "P_2_1_1_CIA_LevelOBJS", "Note_0005L", "Localization\\P_2_1_1CIA");
    AddRecon(class 'EReconMapCIA1');
    End();
}
