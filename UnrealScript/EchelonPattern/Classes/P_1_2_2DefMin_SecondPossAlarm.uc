//=============================================================================
// P_1_2_2DefMin_SecondPossAlarm
//=============================================================================
class P_1_2_2DefMin_SecondPossAlarm extends EPattern;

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
        if (P.name == 'EGeorgianSoldier11')
            Characters[1] = P.controller;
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
    Log("MilestoneSecondPossibleAlarm");
    CheckVariables(V1_2_2DefenseMinistry(Level.VarObject).AlarmSentByWindow, PEDOT_Equal, 1, 'End');
    SetExclusivity(true);
    ResetGroupGoals();
    ChangeGroupState('s_alert');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'NodeInCPUroom', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(1, GOAL_Search, 8, , , , , , false, , MOVE_Search, , MOVE_Search);
    Sleep(0);
    SetExclusivity(false);
    End();
AlarmEndLevel:
    Log("AlarmEndLevel");
    SetExclusivity(true);
    ResetGroupGoals();
    ChangeGroupState('s_alert');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'BackFirstTelThree', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(1, GOAL_Guard, 8, , 'ESlidingDoorElevLastFaaaa', 'ESlidingDoorElevLastFaaaa', 'BackFirstTelThree', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Sleep(0);
    SetExclusivity(false);
End:
    End();
}
