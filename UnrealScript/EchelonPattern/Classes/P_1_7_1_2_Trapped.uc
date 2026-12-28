//=============================================================================
// P_1_7_1_2_Trapped
//=============================================================================
class P_1_7_1_2_Trapped extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_3_2Voice.uax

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

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'spetsnaz25')
            Characters[1] = P.controller;
        if (P.name == 'spetsnaz12')
            Characters[2] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
MilestoneTrapped:
    Log("MilestoneTrapped");
    ToggleGroupAI(true, 'Trapped', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
    Teleport(1, 'PreContF');
    Teleport(2, 'PreContE');
    Goal_Set(1, GOAL_Guard, 9, , , , 'PreContF', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(2, GOAL_Guard, 9, , , , 'PreContE', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Subtitle(Localize("P_1_7_1_2_Trapped", "Speech_0001L", "Localization\\P_1_7_1_2Vselka"));
    Talk(Sound'S3_3_2Voice.Play_33_56_01', 2, , true, 0);
    Subtitle(Localize("P_1_7_1_2_Trapped", "Speech_0002L", "Localization\\P_1_7_1_2Vselka"));
    Talk(Sound'S3_3_2Voice.Play_33_56_02', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_2_Trapped", "Speech_0003L", "Localization\\P_1_7_1_2Vselka"));
    Talk(Sound'S3_3_2Voice.Play_33_56_03', 2, , true, 0);
    Subtitle(Localize("P_1_7_1_2_Trapped", "Speech_0004L", "Localization\\P_1_7_1_2Vselka"));
    Talk(Sound'S3_3_2Voice.Play_33_56_04', 1, , true, 0);
    Close();
    SetExclusivity(false);
    SendUnrealEvent('ServerDoor');
    ResetGroupGoals();
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'SpathS', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(1, GOAL_Patrol, 8, , , , 'SpathS', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'SpathU', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(2, GOAL_Patrol, 8, , , , 'SpathU', , false, , MOVE_Search, , MOVE_Search);
    End();
}
