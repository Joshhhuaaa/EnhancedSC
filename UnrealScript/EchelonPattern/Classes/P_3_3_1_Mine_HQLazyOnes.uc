//=============================================================================
// P_3_3_1_Mine_HQLazyOnes
//=============================================================================
class P_3_3_1_Mine_HQLazyOnes extends EPattern;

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
        if (P.name == 'spetsnaz18')
            Characters[1] = P.controller;
        if (P.name == 'spetsnaz19')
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
Alerted:
    Log("Alerted");
    ChangeVariableValue(V3_3_1MiningTown(Level.VarObject).InsideHQAlerted, 1, PEDVMT_SetTo);
    End();
WasNotStealthOutside:
    Log("WasNotStealthOutside");
    CheckVariables(V3_3_1MiningTown(Level.VarObject).OutsideHQAlerted, PEDOT_Equal, 1, 'GoCheck');
    End();
GoCheck:
    Log("GoCheck");
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'PostPatrolBTMC', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(2, GOAL_MoveTo, );
    Goal_Default(2, GOAL_Guard, 8, , 'ELightToLookAA', 'ELightToLookAA', 'PostPatrolBTMC', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Sleep(4);
    ResetGoals(2);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'HQLazyAAAA', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(2, GOAL_Guard, 8, , 'Build3', 'Build3', 'HQLazyAAAA', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    End();
}
