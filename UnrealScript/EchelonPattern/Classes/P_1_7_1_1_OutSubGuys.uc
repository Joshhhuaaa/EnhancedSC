//=============================================================================
// P_1_7_1_1_OutSubGuys
//=============================================================================
class P_1_7_1_1_OutSubGuys extends EPattern;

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
        if (P.name == 'spetsnaz4')
            Characters[1] = P.controller;
        if (P.name == 'spetsnaz5')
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
MilestoneOutSubGuys:
    Log("MilestoneOutSubGuys");
    ToggleGroupAI(true, 'OutSubGuys', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'PostPissPathB', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(1, GOAL_Guard, 8, , 'stairwellbottomdoor', 'stairwellbottomdoor', 'PostPissPathB', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'PostPissPathC', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(2, GOAL_Guard, 8, , 'stairwellbottomdoor', 'stairwellbottomdoor', 'PostPissPathC', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    End();
}
