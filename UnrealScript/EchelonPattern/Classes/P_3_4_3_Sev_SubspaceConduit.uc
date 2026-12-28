//=============================================================================
// P_3_4_3_Sev_SubspaceConduit
//=============================================================================
class P_3_4_3_Sev_SubspaceConduit extends EPattern;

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
    Log("This is the travelling without moving data, folding space if you will.");
    AddGoal('INTTECH', "", 1, "", "P_3_4_3_Sev_SubspaceConduit", "Goal_0071L", "Localization\\P_3_4_3Severonickel", "P_3_4_3_Sev_SubspaceConduit", "Goal_0072L", "Localization\\P_3_4_3Severonickel");
    GoalCompleted('INTTECH');
    AddGoal('ALARM', "", 4, "", "P_3_4_3_Sev_SubspaceConduit", "Goal_0073L", "Localization\\P_3_4_3Severonickel", "P_3_4_3_Sev_SubspaceConduit", "Goal_0074L", "Localization\\P_3_4_3Severonickel");
    GoalCompleted('ALARM');
    AddGoal('MASSE', "", 8, "", "P_3_4_3_Sev_SubspaceConduit", "Goal_0075L", "Localization\\P_3_4_3Severonickel", "P_3_4_3_Sev_SubspaceConduit", "Goal_0076L", "Localization\\P_3_4_3Severonickel");
    GoalCompleted('MASSE');
    AddGoal('UPS', "", 3, "", "P_3_4_3_Sev_SubspaceConduit", "Goal_0077L", "Localization\\P_3_4_3Severonickel", "P_3_4_3_Sev_SubspaceConduit", "Goal_0078L", "Localization\\P_3_4_3Severonickel");
    GoalCompleted('UPS');
    AddGoal('GENNY', "", 2, "", "P_3_4_3_Sev_SubspaceConduit", "Goal_0079L", "Localization\\P_3_4_3Severonickel", "P_3_4_3_Sev_SubspaceConduit", "Goal_0080L", "Localization\\P_3_4_3Severonickel");
    GoalCompleted('GENNY');
    AddGoal('COOPMASSE', "", 1, "", "P_3_4_3_Sev_LambertComms", "Goal_0023L", "Localization\\P_3_4_3Severonickel", "P_3_4_3_Sev_LambertComms", "Goal_0061L", "Localization\\P_3_4_3Severonickel");
    AddGoal('ALEKS', "", 10, "", "P_3_4_3_Sev_LambertComms", "Goal_0056L", "Localization\\P_3_4_3Severonickel", "P_3_4_3_Sev_LambertComms", "Goal_0062L", "Localization\\P_3_4_3Severonickel");
    AddNote("", "SEV14Text", "Note", "Localization\\MemoryStick");
    AddNote("", "SEV11Text", "Note", "Localization\\MemoryStick");
    AddNote("", "SEV16Text", "Note", "Localization\\MemoryStick");
    AddRecon(class 'EReconFullTextAlek');
    AddRecon(class 'EReconPicAlekseevich');
    AddRecon(class 'EReconFullProgDesc');
    End();
}
