//=============================================================================
// P_1_6_1_1_BallroomGuys
//=============================================================================
class P_1_6_1_1_BallroomGuys extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_4_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Conv;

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

    strOutput = strOutput @ "Conv =" @ Conv $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'spetsnaz16')
        {
            Characters[1] = P.controller;
            EAIController(Characters[1]).bAllowKnockout = true;
            EAIController(Characters[1]).bWasFound = true;
            EAIController(Characters[1]).bBlockDetection = true;
        }
        if (P.name == 'spetsnaz15')
        {
            Characters[2] = P.controller;
            EAIController(Characters[2]).bAllowKnockout = true;
            EAIController(Characters[2]).bWasFound = true;
            EAIController(Characters[2]).bBlockDetection = true;
        }
        if (P.name == 'spetsnaz14')
        {
            Characters[3] = P.controller;
            EAIController(Characters[3]).bAllowKnockout = true;
            EAIController(Characters[3]).bWasFound = true;
            EAIController(Characters[3]).bBlockDetection = true;
        }
    }

    if (!bInit)
    {
        bInit = true;
        Conv = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
OptionalConv:
    Log("OptionalConv");
    CheckVariables(Conv, PEDOT_Equal, 1, 'End');
    DisableMessages(true, true);
    ChangeVariableValue(Conv, 1, PEDVMT_SetTo);
    Goal_Set(1, GOAL_Action, 9, , , , , 'TalkStNmBB0', false, , , , );
    Subtitle(Localize("P_1_6_1_1_BallroomGuys", "Speech_0005L", "Localization\\P_1_6_1_1KolaCell"));
    Talk(Sound'S3_4_2Voice.Play_34_38_01', 1, , true, 0);
    Goal_Set(2, GOAL_Action, 9, , , , , 'LstnStNmBB0', false, , , , );
    Subtitle(Localize("P_1_6_1_1_BallroomGuys", "Speech_0006L", "Localization\\P_1_6_1_1KolaCell"));
    Talk(Sound'S3_4_2Voice.Play_34_38_02', 2, , true, 0);
    Goal_Set(1, GOAL_Action, 9, , , , , 'LstnStNmCC0', false, , , , );
    Subtitle(Localize("P_1_6_1_1_BallroomGuys", "Speech_0007L", "Localization\\P_1_6_1_1KolaCell"));
    Talk(Sound'S3_4_2Voice.Play_34_38_03', 1, , true, 0);
    Goal_Set(2, GOAL_Action, 9, , , , , 'TalkStNmAA0', false, , , , );
    Subtitle(Localize("P_1_6_1_1_BallroomGuys", "Speech_0008L", "Localization\\P_1_6_1_1KolaCell"));
    Talk(Sound'S3_4_2Voice.Play_34_38_04', 2, , true, 0);
    DisableMessages(false, false);
    End();
MilestoneBallroom:
    Log("MilestoneBallroom");
    ToggleGroupAI(true, 'BallroomFight', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
    Sleep(1.50);
    LockDoor('doorforcedcombat', false, true);
    ResetGoals(1);
    ResetGoals(2);
    ResetGoals(3);
    ChangeGroupState('s_alert');
    Teleport(1, 'LadPathB');
    Teleport(2, 'BallA');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'RushOneBall', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Set(1, GOAL_MoveAndAttack, 8, , , , 'RushAttackOneBall', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Default(1, GOAL_Attack, 7, , 'PLAYER', 'PLAYER', 'RushAttackOneBall', , true, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'RushTwoBall', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Set(2, GOAL_MoveAndAttack, 8, , , , 'RushAttackTwoBall', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Default(2, GOAL_Attack, 7, , 'PLAYER', 'PLAYER', 'RushAttackTwoBall', , true, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(3, GOAL_MoveAndAttack, 9, , , , 'GrenadeSpot', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(3, GOAL_ThrowGrenade, 8, , , , 'grenadeball', , false, 1.3, MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(3, GOAL_Attack, 7, , 'PLAYER', 'PLAYER', 'GrenadeSpot', , true, , MOVE_JogAlert, , MOVE_JogAlert);
    Sleep(10);
    ePawn(Characters[3].Pawn).Bark_Type = BARK_ShootHim;
    Talk(ePawn(Characters[3].Pawn).Sounds_Barks, 3, 0, false);
    Sleep(15);
    SetExclusivity(false);
    ResetGoals(1);
    ResetGoals(2);
    ResetGoals(3);
    ePawn(Characters[3].Pawn).Bark_Type = BARK_GroupScatter;
    Talk(ePawn(Characters[3].Pawn).Sounds_Barks, 3, 0, false);
    Goal_Set(1, GOAL_MoveAndAttack, 9, , , , 'BallFinalSweepOne', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(1, GOAL_Attack, 9, , 'BallFocusA', 'BallFocusA', 'BallFinalSweepOne', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(2, GOAL_MoveAndAttack, 9, , , , 'BallFinalSweepTwo', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(2, GOAL_Attack, 8, , 'BallFocusB', 'BallFocusB', 'BallFinalSweepTwo', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(3, GOAL_MoveAndAttack, 9, , , , 'BallFinalSweepThree', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(3, GOAL_Attack, 8, , 'BallFocusB', 'BallFocusB', 'BallFinalSweepThree', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Sleep(20);
    SendPatternEvent('MasseGroup', 'NikolaiSearch');
    ePawn(Characters[3].Pawn).Bark_Type = BARK_LostPlayer;
    Talk(ePawn(Characters[3].Pawn).Sounds_Barks, 3, 0, false);
    ResetGoals(1);
    ResetGoals(2);
    ResetGoals(3);
    ChangeGroupState('s_default');
    ChangeGroupState('s_investigate');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'BallroomSearchingA', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(1, GOAL_Search, 8, , , , 'BallroomSearchingA', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'BallroomSearchingB', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(2, GOAL_Search, 8, , , , 'BallroomSearchingB', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(3, GOAL_MoveTo, 9, , , , 'BallroomSearchingC', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(3, GOAL_Search, 8, , , , 'BallroomSearchingC', , false, , MOVE_Search, , MOVE_Search);
End:
    End();
}
