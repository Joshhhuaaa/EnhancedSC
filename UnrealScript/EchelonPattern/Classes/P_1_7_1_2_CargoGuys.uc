//=============================================================================
// P_1_7_1_2_CargoGuys
//=============================================================================
class P_1_7_1_2_CargoGuys extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_1_1Voice.uax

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
        if (P.name == 'EFalseRussianSoldier3')
            Characters[1] = P.controller;
        if (P.name == 'spetsnaz7')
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
MilestoneCargoGuys:
    Log("MilestoneCargoGuys");
    ToggleGroupAI(true, 'CargoGuys', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
    SetExclusivity(false);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'WhitePatrolsAfoc', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(1, GOAL_Patrol, 7, , , , 'WhitePatrolsAfoc', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
ConversateCargoGuys:
    Log("ConversateCargoGuys");
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'CargoPatD', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_Guard, 8, , 'Jonny', 'Jonny', 'CargoPatD', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(1, GOAL_Patrol, 7, , , , 'CargoPatD', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(1, GOAL_MoveTo, 'End');
    Subtitle(Localize("P_1_7_1_2_CargoGuys", "Speech_0002L", "Localization\\P_1_7_1_2Vselka"));
    Talk(Sound'S3_1_1Voice.Play_31_06_02', 2, , true, 0);
    Subtitle(Localize("P_1_7_1_2_CargoGuys", "Speech_0003L", "Localization\\P_1_7_1_2Vselka"));
    Talk(Sound'S3_1_1Voice.Play_31_06_03', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_2_CargoGuys", "Speech_0004L", "Localization\\P_1_7_1_2Vselka"));
    Talk(Sound'S3_1_1Voice.Play_31_06_04', 2, , true, 0);
    Subtitle(Localize("P_1_7_1_2_CargoGuys", "Speech_0005L", "Localization\\P_1_7_1_2Vselka"));
    Talk(Sound'S3_1_1Voice.Play_31_06_05', 1, , true, 0);
    ResetGoals(1);
    End();
TelCargoGuys:
    Log("TelCargoGuys");
    CheckIfIsUnconscious(1, 'TelBCargoGuys');
    Teleport(1, 'TelNodeI');
    KillNPC(1, false, false);
TelBCargoGuys:
    Log("TelBCargoGuys");
    CheckIfIsUnconscious(2, 'End');
    Teleport(2, 'TelNodeJ');
    KillNPC(2, false, false);
End:
    End();
}
