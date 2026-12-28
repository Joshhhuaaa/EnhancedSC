//=============================================================================
// P_1_6_1_1_BasementAmbush
//=============================================================================
class P_1_6_1_1_BasementAmbush extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_4_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_HEAR_RICOCHET:
            EventJump('SeePlayer');
            break;
        case AI_SEE_INTERROGATION:
            EventJump('SeePlayer');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('SeePlayer');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('SeePlayer');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('SeePlayer');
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
        if (P.name == 'spetsnaz4')
            Characters[1] = P.controller;
        if (P.name == 'spetsnaz6')
            Characters[2] = P.controller;
        if (P.name == 'spetsnaz5')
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
MilestoneBasementAmbush:
    Log("MilestoneBasementAmbush");
    ToggleGroupAI(true, 'GroupBasementAmbush', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
    CheckVariables(V1_6_1_1KolaCell(Level.VarObject).BigDoorOutOpen, PEDOT_Equal, 1, 'BasementCarry');
    SendUnrealEvent('BigDoorsTestOut');
    SendUnrealEvent('OutDoorLight');
    ChangeVariableValue(V1_6_1_1KolaCell(Level.VarObject).BigDoorOutOpen, 1, PEDVMT_SetTo);
    SendPatternEvent('BeforeLast', 'BigDoorOutSound');
BasementCarry:
    Log("BasementCarry");
    CheckVariables(V1_6_1_1KolaCell(Level.VarObject).BigDoorInOpen, PEDOT_Equal, 1, 'BasementCarryB');
    SendUnrealEvent('BigDoorsTest');
    SendUnrealEvent('InDoorLight');
    ChangeVariableValue(V1_6_1_1KolaCell(Level.VarObject).BigDoorInOpen, 1, PEDVMT_SetTo);
    SendPatternEvent('Last', 'BigDoorInSound');
BasementCarryB:
    Log("BasementCarryB");
    LockDoor('ambushbehinddoor', false, true);
    Goal_Set(2, GOAL_InteractWith, 9, , , , 'BasementLights', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    WaitForGoal(2, GOAL_InteractWith, );
    Teleport(1, 'TelHimInBAckA');
    Teleport(2, 'TelFrontGuyOne');
    Teleport(3, 'TelFrontGuyTwo');
    ChangeGroupState('s_alert');
    JumpRandom('AttackRandomOne', 0.33, 'AttackRandomTwo', 0.67, 'AttackRandomThree', 1.00, , , , );
    End();
AttackRandomOne:
    Log("AttackRandomOne");
    Goal_Set(1, GOAL_MoveAndAttack, 9, , , , 'BackGuyAttack', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(1, GOAL_Attack, 8, , 'FocusBack', 'FocusBack', 'BackGuyAttack', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(2, GOAL_MoveAndAttack, 9, , , , 'FrontGuyAttackOne', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(2, GOAL_Attack, 8, , 'FocusTwo', 'FocusTwo', 'FrontGuyAttackOne', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(3, GOAL_MoveAndAttack, 9, , , , 'FrontGuyAttackTwo', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(3, GOAL_Attack, 8, , 'FocusOne', 'FocusOne', 'FrontGuyAttackTwo', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Sleep(10);
    ePawn(Characters[1].Pawn).Bark_Type = BARK_LostPlayer;
    Talk(ePawn(Characters[1].Pawn).Sounds_Barks, 1, 0, false);
    Sleep(5);
    Jump('FailedAttack');
    End();
AttackRandomTwo:
    Log("AttackRandomTwo");
    Goal_Set(1, GOAL_MoveAndAttack, 9, , , , 'BasementNodeOne', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(1, GOAL_Attack, 8, , 'focusflasherpatrolA', 'focusflasherpatrolA', 'BasementNodeOne', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(2, GOAL_MoveAndAttack, 9, , , , 'BasementNodeTwo', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(2, GOAL_Attack, 8, , 'FocusOne', 'FocusOne', 'BasementNodeTwo', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(3, GOAL_MoveAndAttack, 9, , , , 'FrontGuyAttackTwo', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(3, GOAL_Attack, 8, , 'FocusTwo', 'FocusTwo', 'FrontGuyAttackTwo', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Sleep(10);
    ePawn(Characters[1].Pawn).Bark_Type = BARK_LostPlayer;
    Talk(ePawn(Characters[1].Pawn).Sounds_Barks, 1, 0, false);
    Sleep(5);
    Jump('FailedAttack');
    End();
AttackRandomThree:
    Log("AttackRandomThree");
    Goal_Set(1, GOAL_MoveAndAttack, 9, , , , 'BasementNodeOne', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(1, GOAL_Attack, 8, , 'focusflasherpatrolA', 'focusflasherpatrolA', 'BasementNodeOne', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(2, GOAL_MoveAndAttack, 9, , , , 'FrontGuyAttackOne', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(2, GOAL_Attack, 8, , 'ConversFoc', 'ConversFoc', 'FrontGuyAttackOne', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(3, GOAL_MoveAndAttack, 9, , , , 'BasementNodeTwo', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(3, GOAL_Attack, 8, , 'FocusOne', 'FocusOne', 'BasementNodeTwo', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Sleep(10);
    ePawn(Characters[1].Pawn).Bark_Type = BARK_LostPlayer;
    Talk(ePawn(Characters[1].Pawn).Sounds_Barks, 1, 0, false);
    Sleep(5);
    Jump('FailedAttack');
    End();
FailedAttack:
    Log("FailedAttack");
    ePawn(Characters[1].Pawn).Bark_Type = BARK_SearchFailedPlayer;
    Talk(ePawn(Characters[1].Pawn).Sounds_Barks, 1, 0, false);
    SetExclusivity(false);
    ResetGoals(1);
    ResetGoals(2);
    ResetGoals(3);
    ChangeGroupState('s_default');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'PostForcedAttackBack', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(1, GOAL_Guard, 8, , 'ConversFoc', , 'PostForcedAttackBack', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(1, GOAL_Patrol, 1, , , , 'BasePAttE', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'PostForcedAttackFrontTwo', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(2, GOAL_Guard, 8, , 'ConversFoc', , 'PostForcedAttackFrontTwo', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(2, GOAL_Patrol, 1, , , , 'BasePAttF', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(3, GOAL_MoveTo, 9, , , , 'PostForcedAttackFrontOne', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(3, GOAL_Guard, 8, , 'ConversFoc', , 'PostForcedAttackFrontOne', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(3, GOAL_Patrol, 1, , , , 'FlasherOneA', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(3, GOAL_MoveTo, 'afterconversation');
    WaitForGoal(2, GOAL_MoveTo, 'afterconversation');
    WaitForGoal(1, GOAL_MoveTo, 'afterconversation');
    Sleep(1);
    Goal_Set(2, GOAL_Action, 9, , , , , 'TalkStNmBB0', false, , , , );
    Subtitle(Localize("P_1_6_1_1_BasementAmbush", "Speech_0012L", "Localization\\P_1_6_1_1KolaCell"));
    Talk(Sound'S3_4_2Voice.Play_34_36_01', 2, , true, 0);
    Goal_Set(1, GOAL_Action, 9, , , , , 'LstnStNmBB0', false, , , , );
    Subtitle(Localize("P_1_6_1_1_BasementAmbush", "Speech_0013L", "Localization\\P_1_6_1_1KolaCell"));
    Talk(Sound'S3_4_2Voice.Play_34_36_02', 1, , true, 0);
    Goal_Set(2, GOAL_Action, 9, , , , , 'TalkStNmCC0', false, , , , );
    Subtitle(Localize("P_1_6_1_1_BasementAmbush", "Speech_0014L", "Localization\\P_1_6_1_1KolaCell"));
    Talk(Sound'S3_4_2Voice.Play_34_36_03', 2, , true, 0);
    Goal_Set(3, GOAL_Action, 9, , , , , 'TalkStNmAA0', false, , , , );
    Subtitle(Localize("P_1_6_1_1_BasementAmbush", "Speech_0015L", "Localization\\P_1_6_1_1KolaCell"));
    Talk(Sound'S3_4_2Voice.Play_34_36_04', 3, , true, 0);
    Goal_Set(1, GOAL_Action, 9, , , , , 'LstnStNmCC0', false, , , , );
    Subtitle(Localize("P_1_6_1_1_BasementAmbush", "Speech_0016L", "Localization\\P_1_6_1_1KolaCell"));
    Talk(Sound'S3_4_2Voice.Play_34_36_05', 1, , true, 0);
    Goal_Set(3, GOAL_Action, 9, , , , , 'LstnStNmBB0', false, , , , );
    Subtitle(Localize("P_1_6_1_1_BasementAmbush", "Speech_0017L", "Localization\\P_1_6_1_1KolaCell"));
    Talk(Sound'S3_4_2Voice.Play_34_36_06', 3, , true, 0);
    Goal_Set(2, GOAL_Action, 9, , , , , 'TalkStNmAA0', false, , , , );
    Subtitle(Localize("P_1_6_1_1_BasementAmbush", "Speech_0018L", "Localization\\P_1_6_1_1KolaCell"));
    Talk(Sound'S3_4_2Voice.Play_34_36_07', 2, , true, 0);
    Goal_Set(1, GOAL_Action, 9, , , , , 'LstnStNmBB0', false, , , , );
    Subtitle(Localize("P_1_6_1_1_BasementAmbush", "Speech_0019L", "Localization\\P_1_6_1_1KolaCell"));
    Talk(Sound'S3_4_2Voice.Play_34_36_08', 1, , true, 0);
    Goal_Set(3, GOAL_Action, 9, , , , , 'TalkStNmCC0', false, , , , );
    Subtitle(Localize("P_1_6_1_1_BasementAmbush", "Speech_0020L", "Localization\\P_1_6_1_1KolaCell"));
    Talk(Sound'S3_4_2Voice.Play_34_36_09', 3, , true, 0);
    Goal_Set(1, GOAL_Action, 9, , , , , 'LstnStNmBB0', false, , , , );
    Subtitle(Localize("P_1_6_1_1_BasementAmbush", "Speech_0021L", "Localization\\P_1_6_1_1KolaCell"));
    Talk(Sound'S3_4_2Voice.Play_34_36_10', 1, , true, 0);
    Goal_Set(2, GOAL_Action, 9, , , , , 'TalkStNmBB0', false, , , , );
    Subtitle(Localize("P_1_6_1_1_BasementAmbush", "Speech_0022L", "Localization\\P_1_6_1_1KolaCell"));
    Talk(Sound'S3_4_2Voice.Play_34_36_11', 2, , true, 0);
    Sleep(1);
    ePawn(Characters[1].Pawn).Bark_Type = BARK_CombArea;
    Talk(ePawn(Characters[1].Pawn).Sounds_Barks, 1, 0, false);
afterconversation:
    Log("afterconversation");
    ResetGoals(1);
    ResetGoals(2);
    ResetGoals(3);
    ChangeGroupState('s_investigate');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'BasePAttE', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(1, GOAL_Patrol, 8, , , , 'BasePAttE', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'BasePAttF', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(2, GOAL_Patrol, 8, , , , 'BasePAttF', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(3, GOAL_MoveTo, 9, , , , 'FlasherOneA', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(3, GOAL_Patrol, 8, , , , 'FlasherOneA', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
SeePlayer:
    Log("SeePlayer");
    SetExclusivity(false);
    End();
Tel:
    Log("Tel");
    CheckIfIsUnconscious(1, 'TelB');
    Teleport(1, 'BasGarbageC');
    KillNPC(1, false, true);
TelB:
    Log("TelB");
    CheckIfIsUnconscious(2, 'TelC');
    Teleport(2, 'BasGarbageB');
    KillNPC(2, false, true);
TelC:
    Log("TelC");
    CheckIfIsUnconscious(3, 'End');
    Teleport(3, 'BasGarbageA');
    KillNPC(3, false, true);
End:
    End();
}
