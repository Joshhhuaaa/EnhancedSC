//=============================================================================
// P_3_2_2_NPP_SubspaceConduit
//=============================================================================
class P_3_2_2_NPP_SubspaceConduit extends EPattern;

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
    Log("3_2_1's goals, notes and recon, for when 3_2_2 is loaded from the menu. A level change carries them over instead.");
    AddGoal('1', "", 3, "", "P_3_2_1_NPP_LambertComms", "Goal_0020L", "Localization\\P_3_2_1_PowerPlant", "P_3_2_1_NPP_LambertComms", "Goal_0024L", "Localization\\P_3_2_1_PowerPlant");
    AddGoal('3', "", 8, "", "P_3_2_1_NPP_LambertComms", "Goal_0021L", "Localization\\P_3_2_1_PowerPlant", "P_3_2_1_NPP_LambertComms", "Goal_0025L", "Localization\\P_3_2_1_PowerPlant");
    AddGoal('4', "", 9, "", "P_3_2_1_NPP_LambertComms", "Goal_0022L", "Localization\\P_3_2_1_PowerPlant", "P_3_2_1_NPP_LambertComms", "Goal_0026L", "Localization\\P_3_2_1_PowerPlant");
    AddGoal('5', "", 2, "", "P_3_2_1_NPP_Piston", "Goal_0006L", "Localization\\P_3_2_1_PowerPlant", "P_3_2_1_NPP_Piston", "Goal_0023L", "Localization\\P_3_2_1_PowerPlant");
    GoalCompleted('1');
    GoalCompleted('5');
    AddNote("", "P_3_2_1_NPP_LambertComms", "Note_0023L", "Localization\\P_3_2_1_PowerPlant");
    AddNote("", "P_3_2_1_NPP_LambertComms", "Note_0011L", "Localization\\P_3_2_1_PowerPlant");
    AddNote("", "P_3_2_1_NPP_PistonInterro", "Note_0023L", "Localization\\P_3_2_1_PowerPlant");
    AddRecon(class 'EReconFullText3_2AF_B');
    AddRecon(class 'EReconMap3_2Cooling');
    End();
}
