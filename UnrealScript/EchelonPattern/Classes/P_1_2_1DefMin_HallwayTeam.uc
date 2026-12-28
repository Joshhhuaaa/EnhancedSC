//=============================================================================
// P_1_2_1DefMin_HallwayTeam
//=============================================================================
class P_1_2_1DefMin_HallwayTeam extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_HEAR_RICOCHET:
            EventJump('Alerted');
            break;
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
        if (P.name == 'EGeorgianCop0')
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
    Log("Milestone");
    CheckVariables(V1_2_1DefenseMinistry(Level.VarObject).FirstNPCAlerted, PEDOT_Equal, 0, 'End');
    ChangeGroupState('s_investigate');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'FirstPatrolCarpet_300', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(1, GOAL_Patrol, 8, , , , 'FirstPatrolCarpet_300', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    End();
ToCar:
    Log("ToCar");
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'MilestoneTelStairRush', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    WaitForGoal(1, GOAL_MoveTo, );
    Goal_Set(1, GOAL_MoveTo, 8, , , , 'ToTelEndOne', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveTo, 7, , , , 'ScriptToGateTwo_500', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(1, GOAL_MoveTo, 6, , , , 'PathNodeGuardParkingA', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(1, GOAL_Guard, 5, , 'PissFocuss', 'PissFocuss', 'PathNodeGuardParkingA', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    End();
Alerted:
    Log("Alerted");
    ChangeVariableValue(V1_2_1DefenseMinistry(Level.VarObject).HallwayAlerted, 1, PEDVMT_SetTo);
End:
    End();
}
