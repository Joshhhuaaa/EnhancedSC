//=============================================================================
// P_1_2_2DefMin_ThirdPossAlarm
//=============================================================================
class P_1_2_2DefMin_ThirdPossAlarm extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_ALARM_ON_PRIMARY:
            EventJump('Milestone');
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
        if (P.name == 'EGeorgianSoldier12')
            Characters[1] = P.controller;
        if (P.name == 'EGeorgianSoldier13')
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
Milestone:
    Log("MilestoneThirdPossAlarm");
    CheckVariables(V1_2_2DefenseMinistry(Level.VarObject).AlarmSentByWindow, PEDOT_Equal, 1, 'End');
    SetExclusivity(true);
    ResetGroupGoals();
    ChangeGroupState('s_alert');
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'PatrolNearNikoOff_0', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(2, GOAL_MoveTo, 8, , , , 'ThirdAlarmPointA', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(2, GOAL_Search, 7, , , , , , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'BackFirstTelThree', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveTo, 8, , , , 'ThirdAlarmPointB', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(1, GOAL_Search, 7, , , , , , false, , MOVE_Search, , MOVE_Search);
    Sleep(0);
    SetExclusivity(false);
    End();
AlarmEndLevel:
    Log("AlarmEndLevel");
    Sleep(10);
    SetExclusivity(true);
    ResetGroupGoals();
    ChangeGroupState('s_alert');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'StratThirdA', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_Search, 8, , , , 'StratThirdA', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(1, GOAL_Search, 7, , , , 'UnreachableA', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(1, GOAL_Search, 6, , , , 'StratThirdA', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(1, GOAL_Search, 5, , , , 'UnreachableA', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(1, GOAL_Search, 4, , , , 'StratThirdA', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(1, GOAL_Search, 3, , , , 'UnreachableA', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(1, GOAL_Search, 2, , , , 'StratThirdA', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(1, GOAL_MoveTo, 1, , , , 'NodeInCPUroom', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(1, GOAL_Guard, 0, , 'EFocusPointvent', 'EFocusPointvent', 'NodeInCPUroom', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'NodeInCPUroom', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(2, GOAL_Search, 8, , , , 'NodeInCPUroom', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(2, GOAL_Search, 7, , , , 'UnreachableC', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(2, GOAL_Search, 6, , , , 'NodeInCPUroom', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(2, GOAL_Search, 5, , , , 'UnreachableC', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(2, GOAL_Search, 4, , , , 'NodeInCPUroom', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(2, GOAL_Search, 3, , , , 'UnreachableC', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(2, GOAL_Search, 2, , , , 'NodeInCPUroom', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(2, GOAL_MoveTo, 1, , , , 'UnreachableB', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(2, GOAL_Guard, 0, , 'InImpossibleVent', 'InImpossibleVent', 'UnreachableB', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Sleep(0);
    SetExclusivity(false);
End:
    End();
}
