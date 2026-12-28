//=============================================================================
// P_3_4_4_Sev_CourtyardReinforcement
//=============================================================================
class P_3_4_4_Sev_CourtyardReinforcement extends EPattern;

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
    Log("This pattern is for the extra sniper over the courtyard");
StartWarrenPatrol:
    Log("Warren enters the courtyard");
    Goal_Set(1, GOAL_MoveTo, 9, , , 'PLAYER', 'PathNode', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(1, GOAL_Patrol, 0, , , 'PLAYER', 'WSpecter_100', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
}
