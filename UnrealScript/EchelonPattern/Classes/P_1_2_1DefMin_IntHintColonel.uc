//=============================================================================
// P_1_2_1DefMin_IntHintColonel
//=============================================================================
class P_1_2_1DefMin_IntHintColonel extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S1_2_1Voice.uax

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
        if (P.name == 'EGeorgianCop7')
            Characters[1] = P.controller;
        if (P.name == 'ECook2')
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
TurnOn:
    Log("TurnOn");
    CheckVariables(V1_2_1DefenseMinistry(Level.VarObject).CooksAlerted, PEDOT_Equal, 1, 'GoTurnOn');
    CheckVariables(V1_2_1DefenseMinistry(Level.VarObject).HallwayAlerted, PEDOT_Equal, 1, 'GoTurnOn');
    End();
GoTurnOn:
    Log("GoTurnOn");
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'InConfRoom', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_InteractWith, 8, , , , 'LonerTurnOn', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 7, , , , 'Joey_0', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(1, GOAL_Patrol, 6, , , , 'Joey_0', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
SpiterStart:
    Log("SpiterStart");
    ResetGoals(1);
    CheckVariables(V1_2_1DefenseMinistry(Level.VarObject).CooksAlerted, PEDOT_Equal, 1, 'SkipSpitConv');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'SpitSpot', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(1, GOAL_Guard, 8, , 'SpitThis', 'SpitThis', 'SpitSpot', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(1, GOAL_Patrol, 1, , , , 'Joey_150', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    WaitForGoal(1, GOAL_MoveTo, );
    CheckVariables(V1_2_1DefenseMinistry(Level.VarObject).CooksAlerted, PEDOT_Equal, 1, 'SkipSpitConv');
    Subtitle(Localize("P_1_2_1DefMin_IntHintColonel", "Speech_0008L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_22_01', 1, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_IntHintColonel", "Speech_0009L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_22_02', 2, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_IntHintColonel", "Speech_0010L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_22_03', 1, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_IntHintColonel", "Speech_0011L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_22_04', 2, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_IntHintColonel", "Speech_0015L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_22_05', 1, , false, 0);
    Sleep(0.15);
    Goal_Set(1, GOAL_Action, 9, , , , , 'CookStNmBB0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    Subtitle(Localize("P_1_2_1DefMin_IntHintColonel", "Speech_0013L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_22_06', 1, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_IntHintColonel", "Speech_0014L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_22_07', 2, , true, 0);
    Close();
    ResetGoals(1);
SkipSpitConv:
    Log("SkipSpitConv");
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'Joey_0', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(1, GOAL_Patrol, 8, , , , 'Joey_0', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
End:
    End();
}
