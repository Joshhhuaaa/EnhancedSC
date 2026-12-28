//=============================================================================
// P_3_4_3_Sev_CourtyardReinforcement
//=============================================================================
class P_3_4_3_Sev_CourtyardReinforcement extends EPattern;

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
SAMBlastsStart:
    Log("The courtyard SAMs are about to explode during the Osprey cutscene, the courtyard guards must not react to the blasts");
    // cazzhmir - taking the group's events and dropping them keeps the default AI from hearing the explosions
    SetExclusivity(true);
    DisableMessages(true, false);
    End();
SAMBlastsEnd:
    Log("The courtyard SAM blasts are over, hand the courtyard guards back to their default AI");
    DisableMessages(false, false);
    SetExclusivity(false);
    End();
}
