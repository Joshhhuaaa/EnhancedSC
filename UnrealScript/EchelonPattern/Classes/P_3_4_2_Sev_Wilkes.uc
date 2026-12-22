//=============================================================================
// P_3_4_2_Sev_Wilkes
//=============================================================================
class P_3_4_2_Sev_Wilkes extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int WalkedAway;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('WilkesKilled');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('WilkesKilled');
            break;
        case AI_UNCONSCIOUS:
            EventJump('WilkesKilled');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "WalkedAway =" @ WalkedAway $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EWilkes0')
            Characters[1] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        WalkedAway = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
    End();
WalkAway:
    Log("Wilkes heads off round the corner.");
    // cazzhmir - Both the end of his talk and the trigger at Vasilii can send him, only the first one counts
    CheckVariables(WalkedAway, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(WalkedAway, 1, PEDVMT_SetTo);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'WilkesExit', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(1, GOAL_MoveTo, 'Vanish');
Vanish:
    Log("Wilkes is out of sight; parking him.");
    Teleport(1, 'WilkesGone');
    // cazzhmir - He isn't needed again, so his AI is switched off
    ToggleGroupAI(false, 'WilkesAI', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
    End();
WilkesKilled:
    Log("Sam has attacked Wilkes, this is a Game Over Condition.");
    DisableMessages(true, true);
    SendPatternEvent('LambertAI', 'WilkesDied');
    End();
DoNothing:
    Log("Wilkes has already left.");
    End();
}
