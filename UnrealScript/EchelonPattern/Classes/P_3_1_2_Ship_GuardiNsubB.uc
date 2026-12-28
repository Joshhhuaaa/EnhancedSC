//=============================================================================
// P_3_1_2_Ship_GuardiNsubB
//=============================================================================
class P_3_1_2_Ship_GuardiNsubB extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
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


    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'spetsnaz3')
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
Start:
    Log("");
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'PathNode27', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 8, , , , 'PathNode30', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Set(1, GOAL_MoveAndAttack, 7, , , , 'PathNode7', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(1, GOAL_MoveTo, 6, , , , 'PathNode277', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Set(1, GOAL_MoveAndAttack, 5, , , , 'PathNode276', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(1, GOAL_Guard, 4, , , , 'PathNode276', , false, , MOVE_WalkAlert, , MOVE_CrouchJog);
    End();
}
