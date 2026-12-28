//=============================================================================
// P_1_7_1_1_HellsKitchen
//=============================================================================
class P_1_7_1_1_HellsKitchen extends EPattern;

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
        if (P.name == 'spetsnaz11')
            Characters[1] = P.controller;
        if (P.name == 'spetsnaz10')
            Characters[2] = P.controller;
        if (P.name == 'spetsnaz12')
            Characters[3] = P.controller;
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
MilestoneHellsKitchen:
    Log("MilestoneHellsKitchen");
    ToggleGroupAI(true, 'HellsKitchen', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
    Goal_Set(1, GOAL_Wait, 9, , , , 'ChairUp', , false, , MOVE_Sit, , MOVE_Sit);
    Goal_Default(1, GOAL_Patrol, 1, , , , 'SeeBobrov', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(2, GOAL_Wait, 9, , , , 'ChairRight', , false, , MOVE_Sit, , MOVE_Sit);
    Goal_Default(2, GOAL_Patrol, 1, , , , 'KitdUpPathC', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(3, GOAL_Wait, 9, , , , 'ChairDown', , false, , MOVE_Sit, , MOVE_Sit);
    Goal_Default(3, GOAL_Patrol, 1, , , , 'KitdDownPathC', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Sleep(8);
    Close();
    Subtitle(Localize("P_1_7_1_1_HellsKitchen", "Speech_0001L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_15_01', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_1_HellsKitchen", "Speech_0002L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_15_02', 2, , true, 0);
    Subtitle(Localize("P_1_7_1_1_HellsKitchen", "Speech_0003L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_15_03', 3, , true, 0);
    Subtitle(Localize("P_1_7_1_1_HellsKitchen", "Speech_0004L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_15_04', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_1_HellsKitchen", "Speech_0005L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_15_05', 3, , true, 0);
    Subtitle(Localize("P_1_7_1_1_HellsKitchen", "Speech_0006L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_15_07', 1, , true, 0);
    Close();
    ChangeGroupState('s_investigate');
    ResetGoals(2);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'KitdUpPathC', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(2, GOAL_Patrol, 8, , , , 'KitdUpPathC', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Sleep(0.5);
    ResetGoals(3);
    Goal_Set(3, GOAL_MoveTo, 9, , , , 'KitdDownPathC', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(3, GOAL_Patrol, 8, , , , 'KitdDownPathC', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Sleep(1);
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'SeeBobrov', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(1, GOAL_Patrol, 8, , , , 'SeeBobrov', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
TelHellsKitchen:
    Log("TelHellsKitchen");
    CheckIfIsUnconscious(1, 'TelHellsKitchenB');
    Teleport(1, 'TelNodeK');
    KillNPC(1, false, false);
TelHellsKitchenB:
    Log("TelHellsKitchenB");
    CheckIfIsUnconscious(2, 'TelHellsKitchenC');
    Teleport(2, 'TelNodeL');
    KillNPC(2, false, false);
TelHellsKitchenC:
    Log("TelHellsKitchenC");
    CheckIfIsUnconscious(3, 'End');
    Teleport(3, 'TelNodeM');
    KillNPC(3, false, false);
End:
    End();
}
