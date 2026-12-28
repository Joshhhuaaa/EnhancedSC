//=============================================================================
// P_2_1_1_CIA_GuardPost
//=============================================================================
class P_2_1_1_CIA_GuardPost extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_SEE_PLAYER_ALERT:
            EventJump('Out');
            break;
        case AI_SEE_PLAYER_INVESTIGATE:
            EventJump('Out');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('Out');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('Out');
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
        if (P.name == 'ECIASecurity5')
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
    SetExclusivity(true);
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'PathNode82', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Sleep(3);
    SetExclusivity(false);
    End();
Out:
    Log("");
    SetExclusivity(false);
    End();
}
