//=============================================================================
// P_3_1_2_Ship_HangarSniperC
//=============================================================================
class P_3_1_2_Ship_HangarSniperC extends EPattern;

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
        if (P.name == 'spetsnaz6')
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
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'PathNode101', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveTo, 8, , , , 'PathNode47', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(1, GOAL_Attack, 7, , 'EMovableFocusPoint0', 'PLAYER', 'PathNode47', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    End();
}
