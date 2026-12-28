//=============================================================================
// P_4_1_1CEmb_Sewer
//=============================================================================
class P_4_1_1CEmb_Sewer extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S4_1_1Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('CheckIfDead');
            break;
        case AI_UNCONSCIOUS:
            EventJump('CheckIfDead');
            break;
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
        if (P.name == 'EChineseSoldier10')
            Characters[1] = P.controller;
        if (P.name == 'EChineseSoldier11')
            Characters[2] = P.controller;
        if (P.name == 'EChineseSoldier12')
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
SewerPatrol:
    Log("Sewer Patrol Starts");
    Goal_Default(1, GOAL_Guard, 9, , 'SoldierChat01Focus01', , 'SoldierChat03', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(2, GOAL_Guard, 9, , 'SoldierChat01Focus01', , 'SoldierChat01', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(3, GOAL_Guard, 9, , 'SoldierChat01Focus01', , 'SoldierChat02', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0001L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_01', 1, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0038L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_02', 2, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0002L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_03', 1, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0003L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_04', 2, , true, 0);
EndOfFirstSpeech:
    Log("When the first guard speech ends");
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'SoldierChat2Node01', , true, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(1, GOAL_Guard, 8, , 'LookNervouslyA', , 'LookNervouslyA', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0033L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_05', 1, , true, 0);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'SoldierChat2Node02', , true, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(2, GOAL_Guard, 8, , 'LookNervouslyA', , 'SoldierChat2Node02', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0039L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_06', 2, , true, 0);
    Goal_Set(3, GOAL_MoveTo, 9, , , , 'CheckPointA', , true, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0034L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_07', 3, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0035L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_08', 1, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0036L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_09', 2, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0037L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_10', 3, , true, 0);
    Close();
    WaitForGoal(3, GOAL_MoveTo, );
    ChangeState(3, 's_investigate');
    Goal_Set(3, GOAL_Guard, 9, , 'LookNervouslyA', , 'CheckPointA', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Sleep(3);
    ResetGoals(3);
    Goal_Set(3, GOAL_MoveTo, 9, , , , 'Soldier3PatrolCheck01', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(3, GOAL_MoveTo, );
    Goal_Set(3, GOAL_Stop, 9, , 'Soldier3PatrolCheckFocus01', , 'Soldier3PatrolCheck01', , false, 3, MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(3, GOAL_Stop, 8, , 'Soldier3PatrolCheckFocus02', , 'Soldier3PatrolCheck01', , false, 3, MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(3, GOAL_MoveTo, 7, , , , 'SoldierChat2Node03', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    WaitForGoal(3, GOAL_MoveTo, );
    Goal_Default(3, GOAL_Guard, 9, , 'SoldierChat2Focus01', , 'SoldierChat2Node03', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    ResetGroupGoals();
    ChangeState(3, 's_default');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'SoldierChat3Node01', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(1, GOAL_Guard, 8, , 'SoldierChat3Focus01', , 'SoldierChat3Node01', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Sleep(1.5);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'SoldierChat3Node02', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(2, GOAL_Guard, 8, , 'SoldierChat3Focus01', , 'SoldierChat3Node02', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Sleep(2);
    Goal_Set(3, GOAL_MoveTo, 9, , 'SoldierChat3Focus01', , 'SoldierChat3Node03', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(3, GOAL_Guard, 8, , 'SoldierChat3Focus01', , 'SoldierChat3Node03', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0010L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_11', 1, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0011L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_12', 2, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0012L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_13', 1, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0013L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_14', 2, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0014L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_15', 3, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0015L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_16', 1, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0016L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_17', 2, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0017L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_18', 1, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0018L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_19', 3, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0019L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_20', 1, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0020L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_21', 3, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0021L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_22', 1, , true, 0);
    Close();
    ResetGoals(3);
    ChangeState(3, 's_investigate');
    Goal_Set(3, GOAL_MoveTo, 9, , , , 'ECS411016_200', , true, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(3, GOAL_MoveTo, 8, , , , 'ECS411016_0', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(3, GOAL_Stop, 7, , , , 'ECS411016_0', , false, 6, MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(3, GOAL_Stop, );
    ResetGoals(3);
    ChangeState(3, 's_default');
    Goal_Set(3, GOAL_MoveTo, 9, , , , 'SoldierChat3Node03', , true, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    WaitForGoal(3, GOAL_MoveTo, );
    Goal_Default(3, GOAL_Guard, 9, , 'SoldierChat3Focus01', , 'SoldierChat3Node03', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0022L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_23', 3, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0023L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_24', 2, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0024L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_25', 1, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0025L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_26', 1, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0026L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_27', 2, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0027L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_28', 1, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0028L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_29', 3, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0029L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_30', 1, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0030L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_31', 2, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0031L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_32', 3, , true, 0);
    Subtitle(Localize("P_4_1_1CEmb_Sewer", "Speech_0032L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_12_33', 1, , true, 0);
    Close();
    ResetGroupGoals();
    Goal_Default(2, GOAL_Patrol, 9, , , , 'ECS411015_0', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Sleep(1.5);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'ECS411016_800', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(1, GOAL_Guard, 8, , 'LookSHereA', , 'ECS411015_400', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Sleep(1.5);
    Goal_Default(3, GOAL_Patrol, 9, , , , 'ECS411016_900', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    End();
CheckIfDead:
    Log("Checks if one of the 3 guards is dead, and if yes, gives their default patrol");
    ResetGroupGoals();
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'ECS411016_900', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(1, GOAL_Patrol, 9, , , , 'ECS411016_900', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'ECS411015_0', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(2, GOAL_Patrol, 9, , , , 'ECS411015_0', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(3, GOAL_MoveTo, 9, , , , 'ECS411015_400', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(3, GOAL_Guard, 9, , 'LookSHereA', , 'ECS411015_400', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    End();
}
