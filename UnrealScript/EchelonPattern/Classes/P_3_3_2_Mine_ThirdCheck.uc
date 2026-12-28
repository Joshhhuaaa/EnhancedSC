//=============================================================================
// P_3_3_2_Mine_ThirdCheck
//=============================================================================
class P_3_3_2_Mine_ThirdCheck extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_SEE_PLAYER_ALERT:
            EventJump('Alerted');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('Alerted');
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
        if (P.name == 'spetsnaz24')
            Characters[1] = P.controller;
        if (P.name == 'spetsnaz36')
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
Milestone2:
    Log("Milestone2ThirdCheck");
    ResetGroupGoals();
    ChangeGroupState('s_alert');
    SetFlashLight(1, true);
    SetFlashLight(2, true);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'Smallelev', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'Smallelev2', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(2, GOAL_Guard, 8, , 'focuselevvvv', , 'Smallelev2', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(1, GOAL_Guard, 8, , 'focuselevvvv', , 'Smallelev', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    WaitForGoal(1, GOAL_MoveTo, );
addconversationsound:
    Talk(None, 1, , true, 0);
    Talk(None, 2, , true, 0);
    Talk(None, 1, , true, 0);
    Talk(None, 2, , true, 0);
    Sleep(2);
    ResetGroupGoals();
    ChangeGroupState('s_investigate');
    SetFlashLight(1, true);
    SetFlashLight(2, true);
    Talk(None, 1, , true, 0);
    Talk(None, 2, , true, 0);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'ThirdCover2', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'RockyPathsecnd1', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(1, GOAL_Guard, 8, , 'OreHiddenFocusA', 'OreHiddenFocusA', 'ThirdCover2', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(2, GOAL_Patrol, 8, , , , 'RockyPathsecnd1', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    End();
CheckCargo:
    Log("CheckCargo");
    ResetGoals(1);
    ChangeState(1, 's_alert');
    SetFlashLight(1, true);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'ElevFocusA', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Set(1, GOAL_Guard, 8, , 'Incargogogo', , 'ElevFocusA', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    WaitForGoal(1, GOAL_MoveTo, );
    Sleep(5);
    ResetGoals(1);
    ChangeState(1, 's_default');
    SetFlashLight(1, false);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'ThirdCover2', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(1, GOAL_Guard, 8, , 'OreHiddenFocusA', , 'ThirdCover2', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
Alerted:
    Log("Alerted");
    ChangeVariableValue(V3_3_2MiningTown(Level.VarObject).GameplayMineFirstAlerted, 1, PEDVMT_SetTo);
    End();
}
