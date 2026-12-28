//=============================================================================
// P_0_0_3_TrainingT3_Hidebody06
//=============================================================================
class P_0_0_3_TrainingT3_Hidebody06 extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S0_0_3Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int CongratsPlayed;
var int PatrolStarted;
var int ReachedMidPoint;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('ManDown');
            break;
        case AI_HEAR_SOMETHING:
            EventJump('OffHeard');
            break;
        case AI_SEE_CHANGED_ACTOR:
            EventJump('OffSawBody');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('OffSaw');
            break;
        case AI_SEE_PLAYER_INVESTIGATE:
            EventJump('OffSaw');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('OffSaw');
            break;
        case AI_UNCONSCIOUS:
            EventJump('OffDamage');
            break;
        case AI_GRABBED: // Joshua - Fail for grabbing the CIA security
            EventJump('OffGrabbed');
            break;
        default:
            break;
        }
    }
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'ECIASecurity3')
            Characters[1] = P.controller;
        if (P.name == 'spetsnaz0')
        {
            Characters[2] = P.controller;
            EAIController(Characters[2]).bAllowKnockout = true;
        }
        if (P.name == 'ELambert0')
            Characters[3] = P.controller;
    }

    if (!bInit)
    {
    bInit = true;
    CongratsPlayed = 0;
    PatrolStarted = 0;
    ReachedMidPoint = 0;
    }

}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Setup:
    Log("Startup - Hidebody06");
    ResetNPC(1, false);
    ResetNPC(2, false);
    DisableMessages(false, false);
    End();
CheckIfValid:
    Log("CheckIfValid - HideBody06");
    CheckIfIsUnconscious(1, 'OffDamage');
    End();
Completed:
    Log("Completed - HideBody06");
    GoalCompleted('Hide06B');
    SendUnrealEvent('HideBodyRoomLights');
    DisableMessages(true, false);
    ResetGoals(1);
    Goal_Default(1, GOAL_Guard, 1, , 'LookyEnd', 'LookyEnd', 'StartNPCHideBody06', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    PlayerMove(false);
    Speech(Localize("P_0_0_3_TrainingT3_Hidebody06", "Speech_0009L", "Localization\\P_0_0_3_Training"), Sound'S0_0_3Voice.Play_00_99_23', 3, 0, TR_HEADQUARTER, 0, false);
    Close();
    PlayerMove(true);
    End();
OffHeard:
    Log("OffHeard - Hidebody06");
    DisableMessages(true, true);
    Subtitle(Localize("P_0_0_3_TrainingT3_Hidebody06", "Speech_0010L", "Localization\\P_0_0_3_Training"));
    Talk(Sound'S0_0_3Voice.Play_00_25_11', 1, , true, 0);
    Jump('Failed');
OffSaw:
    Log("OffSaw - Hidebody06");
    DisableMessages(true, true);
    Subtitle(Localize("P_0_0_3_TrainingT3_Hidebody06", "Speech_0011L", "Localization\\P_0_0_3_Training"));
    Talk(Sound'S0_0_3Voice.Play_00_25_12', 1, , true, 0);
    Jump('Failed');
OffSawBody:
    Log("");
    DisableMessages(true, true);
    Subtitle(Localize("P_0_0_3_TrainingT3_Hidebody06", "Speech_0012L", "Localization\\P_0_0_3_Training"));
    Talk(Sound'S0_0_3Voice.Play_00_25_13', 1, , true, 0);
    Jump('Failed');
OffDamage:
    Log("OffDamage - Hidebody06");
    CheckIfIsUnconscious(1, 'OffDamage2');
    End();
OffDamage2:
    Log("OffDamage2");
    DisableMessages(true, true);
    Speech(Localize("P_0_0_3_TrainingT3_Hidebody06", "Speech_0006L", "Localization\\P_0_0_3_Training"), Sound'S0_0_3Voice.Play_00_99_14', 3, 0, TR_HEADQUARTER, 0, false);
    Jump('Failed');
OffGrabbed:
    Log("OffGrabbed");
    // Joshua - Do not fail if you grab the opponent
    if (EchelonGameInfo(Level.Game).pPlayer.m_AttackTarget == Characters[2].Pawn)
        Jump('End');
    DisableMessages(true, true);
    Sleep(1);
    Speech(Localize("P_0_0_3_TrainingT3_Hidebody06", "Speech_0006L", "Localization\\P_0_0_3_Training"), Sound'S0_0_3Voice.Play_00_99_14', 3, 0, TR_HEADQUARTER, 0, false);
    Jump('Failed');
Failed:
    Log("Failed - HideBody06");
    Close();
Reset:
    Log("Reset - HideBody06");
    QuickSaveLoad(false, true);
    End();
StartPatrol:
    Log("StartPatrol - HideBody06");
    CheckVariables(PatrolStarted, PEDOT_Equal, 1, 'DoNothing');
    CheckIfIsUnconscious(2, 'StartPatrol2');
    CheckIfGrabbed(2, 'HoldEmTicker');
    End();
HoldEmTicker:
    Log("Ticking every two seconds to see if the guard has been knocked out after being taken conscious into the nook.");
    DisableMessages(true, true);
    CheckIfIsUnconscious(2, 'StartPatrol2');
    Sleep(2);
    Jump('HoldEmTicker');
    End();
StartPatrol2:
    Log("StartPatrol2");
    GoalCompleted('HideBody06');
    AddGoal('Hide06B', "", 4, "", "P_0_0_3_TrainingT3_Hidebody06", "Goal_0010L", "Localization\\P_0_0_3_Training", "P_0_0_3_TrainingT3_Hidebody06", "Goal_0011L", "Localization\\P_0_0_3_Training");
    CheckVariables(PatrolStarted, PEDOT_Equal, 1, 'End');
    DisableMessages(false, true);
    ChangeVariableValue(PatrolStarted, 1, PEDVMT_SetTo);
    Speech(Localize("P_0_0_3_TrainingT3_Hidebody06", "Speech_0007L", "Localization\\P_0_0_3_Training"), Sound'S0_0_3Voice.Play_00_99_15', 3, 0, TR_HEADQUARTER, 0, false);
    Close();
    Goal_Default(1, GOAL_Patrol, 0, , , , 'BodySeeker_50', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    DisableMessages(false, false);
    End();
ReachedMidPoint:
    Log("ReachedMidPoint - HideBody06");
    CheckVariables(PatrolStarted, PEDOT_Equal, 0, 'End');
    ChangeVariableValue(ReachedMidPoint, 1, PEDVMT_SetTo);
    SendUnrealEvent('HideBodyDoor');
    End();
ReachedEndPoint:
    Log("ReachedEndPoint - HideBody06");
    CheckVariables(ReachedMidPoint, PEDOT_Equal, 1, 'Completed');
    End();
WentPastDoor:
    Log("WentPastDoor - HideBody06");
End:
    End();
Cleanup:
    Log("Cleanup - HideBody06");
    Teleport(1, 'NPCTeleport07');
    ResetNPC(1, false);
    Goal_Default(1, GOAL_Guard, 9, , , , 'NPCTeleport07', , false, , , , );
    Teleport(2, 'NPC2Teleport07');
    ResetNPC(2, false);
    Goal_Default(1, GOAL_Guard, 9, , , , 'NPC2Teleport07', , false, , , , );
    Teleport(3, 'Lambert07');
    ResetNPC(3, false);
    Goal_Default(3, GOAL_Guard, 9, , 'PLAYER', 'PLAYER', 'Lambert07', , false, , , , );
    End();
Disable:
    Log("Disable - HideBody06");
    DisableMessages(true, false);
    End();
FinaleTeleport:
    Log("Sending Security Guard to finale position");
    Teleport(1, 'SecurityInTeleport');
    ResetGoals(1);
    ChangeState(1, 's_default');
    JumpRandom('ASpot', 0.33, 'BSpot', 0.66, 'CSpot', 1.00, , , , );
    End();
ASpot:
    Log("Security guard A Spot behaviour");
    ResetGoals(1);
    Goal_Default(1, GOAL_Guard, 0, , 'ClipboardFocus', , 'BodySeekAFinal', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 9, , 'ClipboardFocus', , 'BodySeekAFinal', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(1, GOAL_MoveTo, );
    Goal_Set(1, GOAL_Action, 8, , 'ClipboardFocus', , 'ClipboardFocus', 'PrsoStNmDD0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(1, GOAL_Action, );
    JumpRandom('BSpot', 0.50, 'CSpot', 1.00, , , , , , );
    End();
BSpot:
    Log("Security guard B Spot behaviour");
    ResetGoals(1);
    Goal_Default(1, GOAL_Guard, 0, , 'CompFocus', , 'BodySeekBFinal', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 9, , 'CompFocus', , 'BodySeekBFinal', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_Action, 8, , 'RackFocus', 'RackFocus', 'RackFocus', 'MineStNmBg0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(1, GOAL_Action, );
    Goal_Set(1, GOAL_Wait, 7, , 'RackFocus', 'RackFocus', 'RackFocus', 'MineStNmNt0', false, 8, MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_Action, 6, , 'RackFocus', 'RackFocus', 'RackFocus', 'MineStNmEd0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(1, GOAL_Action, );
    JumpRandom('ASpot', 0.50, 'CSpot', 1.00, , , , , , );
    End();
CSpot:
    Log("Security guard C Spot behaviour");
    ResetGoals(1);
    Goal_Default(1, GOAL_Guard, 0, , 'CompFocus', , 'BodySeekCFinal', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 9, , 'CompFocus', , 'BodySeekCFinal', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_Action, 8, , 'CompFocus', 'CompFocus', 'CompFocus', 'KbrdStNmBg0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(1, GOAL_Action, );
    Goal_Set(1, GOAL_Wait, 7, , 'CompFocus', 'CompFocus', 'CompFocus', 'KbrdStNmNt0', false, 6, MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_Action, 6, , 'CompFocus', 'CompFocus', 'CompFocus', 'KbrdStNmBg0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(1, GOAL_Action, );
    JumpRandom('ASpot', 0.50, 'BSpot', 1.00, , , , , , );
    End();
ManDown:
    Log("");
    CheckIfIsDead(1, 'Murder');
    CheckIfIsDead(2, 'Murder');
    End();
Murder:
    SendPatternEvent('T3CommsGroup', 'BloodyMurder');
DoNothing:
    Log("Doing nothing");
    End();
}
