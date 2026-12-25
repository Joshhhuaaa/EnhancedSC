//=============================================================================
// P_1_7_1_1_NVCRoom
//=============================================================================
class P_1_7_1_1_NVCRoom extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int TelDone;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_ALARM_ON_PRIMARY:
            EventJump('GoFalseNVCRoom');
            break;
        case AI_HEAR_RICOCHET:
            EventJump('GoFalseNVCRoom');
            break;
        case AI_SEE_INTERROGATION:
            EventJump('GoFalseNVCRoom');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('GoFalseNVCRoom');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('GoFalseNVCRoom');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('GoFalseNVCRoom');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "TelDone =" @ TelDone $ "LINE_BREAK" ;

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
        if (P.name == 'spetsnaz22')
            Characters[2] = P.controller;
        if (P.name == 'spetsnaz21')
            Characters[3] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        TelDone = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
MilestoneNVCRoom:
    Log("MilestoneNVCRoom");
    CheckVariables(V1_7_1_1VselkaInfiltration(Level.VarObject).ContDoorsOpen, PEDOT_Equal, 0, 'SkipCloseDoors');
    Log("Closes the Control room door if its open, and skip if it's already closed because of a previous alarm");
    SendUnrealEvent('ControlRoomDoors');
    ChangeVariableValue(V1_7_1_1VselkaInfiltration(Level.VarObject).ContDoorsOpen, 0, PEDVMT_SetTo);
    ChangeVariableValue(V1_7_1_1VselkaInfiltration(Level.VarObject).DisableDoor, 1, PEDVMT_SetTo);
SkipCloseDoors:
    Log("SkipCloseDoors");
    // cazzhmir - He leads the rush, so the teleport now waits for him at the first landing instead of the floor above
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'StairsPApathH', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Sleep(2);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'StairsPApathG', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(3, GOAL_MoveTo, 9, , , , 'StairsPApathH', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    // cazzhmir - Waited on soldier 3, who could never reach StairsPApathH while soldier 1 stood on it
    WaitForGoal(1, GOAL_MoveTo, );
    Teleport(1, 'OtherPathFourthC');
    Teleport(2, 'NVtelA');
    Teleport(3, 'NVtelB');
    ChangeVariableValue(TelDone, 1, PEDVMT_SetTo);
    ResetGroupGoals();
    Goal_Set(1, GOAL_MoveAndAttack, 9, , , , 'NVposC', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_Attack, 8, , 'NVroomFokus', 'NVroomFokus', 'NVposC', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(1, GOAL_Patrol, 1, , , , 'PatrolFourthFloorA', , false, , MOVE_Search, , MOVE_Search);
    Sleep(10);
    Goal_Set(2, GOAL_MoveAndAttack, 7, , , , 'NVposA', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(2, GOAL_Attack, 6, , 'NVroomFokus', 'NVroomFokus', 'NVposA', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Default(2, GOAL_Patrol, 1, , , , 'OtherPathFourthA', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(3, GOAL_MoveAndAttack, 9, , , , 'NVposB', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(3, GOAL_Attack, 8, , 'NVroomFokus', 'NVroomFokus', 'NVposB', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Default(3, GOAL_Patrol, 1, , , , 'DormPathE', , false, , MOVE_Search, , MOVE_Search);
    Sleep(14);
    ChangeVariableValue(V1_7_1_1VselkaInfiltration(Level.VarObject).DisableDoor, 1, PEDVMT_SetTo);
    CheckVariables(V1_7_1_1VselkaInfiltration(Level.VarObject).ContDoorsOpen, PEDOT_Equal, 1, 'NVattackANVCRoom');
    SendUnrealEvent('ControlRoomDoors');
    ChangeVariableValue(V1_7_1_1VselkaInfiltration(Level.VarObject).ContDoorsOpen, 1, PEDVMT_SetTo);
NVattackANVCRoom:
    Log("NVattackANVCRoom");
    Goal_Set(1, GOAL_Action, 9, , , , , 'SignStAlFd0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    ResetGoals(2);
    Goal_Set(2, GOAL_MoveAndAttack, 9, , , , 'MoveAndAttackTwo', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Set(2, GOAL_MoveAndAttack, 8, , , , 'MoveAndAttackFour', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Set(2, GOAL_Attack, 7, , , , 'MoveAndAttackFour', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Sleep(2);
    ResetGoals(3);
    Goal_Set(3, GOAL_MoveAndAttack, 9, , , , 'MoveAndAttackThree', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Set(3, GOAL_MoveAndAttack, 8, , , , 'MoveAndAttackFive', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Set(3, GOAL_Attack, 7, , , , 'MoveAndAttackFive', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Sleep(1);
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveAndAttack, 9, , , , 'MoveAndAttackOne', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Set(1, GOAL_Attack, 8, , 'NVroomFokus', 'NVroomFokus', 'MoveAndAttackOne', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Sleep(14);
    ePawn(Characters[1].Pawn).Bark_Type = BARK_GroupScatter;
    Talk(ePawn(Characters[1].Pawn).Sounds_Barks, 1, 0, false);
    ResetGroupGoals();
    ChangeGroupState('s_default');
    ChangeGroupState('s_investigate');
    SetExclusivity(false);
    End();
CSNVCRoom:
    Log("CSNVCRoom");
    StartAlarm('DecompAlarm', 0);
    SendUnrealEvent('SubWareDoors');
    Sleep(1.5);
    ToggleGroupAI(true, 'NVCRoom', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
    Teleport(1, 'PreWareNodeA');
    Teleport(2, 'FirstWareNodeA');
    Teleport(3, 'WarehousePathA');
    Goal_Set(1, GOAL_MoveAndAttack, 9, , 'LalalalFocusA', 'LalalalFocusA', 'FloorFirst', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_Attack, 8, , , , 'FloorThird', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(2, GOAL_Guard, 8, , 'stairwellbottomdoor', 'stairwellbottomdoor', 'AfterPiss', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(3, GOAL_Attack, 8, , 'LalalalFocusA', 'LalalalFocusA', 'PostPissPathC', , false, , MOVE_JogAlert, , MOVE_CrouchJog);
    WaitForGoal(1, GOAL_MoveAndAttack, );
    ResetGoals(2);
    Goal_Set(2, GOAL_MoveAndAttack, 9, , , , 'FloorSecond', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Sleep(1);
    Goal_Set(3, GOAL_MoveAndAttack, 9, , , , 'FloorSecond', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    End();
GoFalseNVCRoom:
    Log("GoFalseNVCRoom");
    CheckVariables(TelDone, PEDOT_Equal, 0, 'End');
    SetExclusivity(false);
    End();
TelNVCRoom:
    Log("TelNVCRoom");
    CheckIfIsUnconscious(1, 'TelNVCRoomB');
    Teleport(1, 'TelNodeV');
    KillNPC(1, false, false);
TelNVCRoomB:
    Log("TelNVCRoomB");
    CheckIfIsUnconscious(2, 'TelNVCRoomC');
    Teleport(2, 'TelNodeW');
    KillNPC(2, false, false);
TelNVCRoomC:
    Log("TelNVCRoomC");
    CheckIfIsUnconscious(3, 'End');
    Teleport(3, 'TelNodeX');
    KillNPC(3, false, false);
End:
    End();
}
