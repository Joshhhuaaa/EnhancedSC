//=============================================================================
// P_3_1_1_Ship_DropG1backup
//=============================================================================
class P_3_1_1_Ship_DropG1backup extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int pass1;
var int pass2;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_SEE_PLAYER_ALERT:
            EventJump('AlarmPpl');
            break;
        case AI_SEE_PLAYER_INVESTIGATE:
            EventJump('AlarmPpl');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('AlarmPpl');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('AlarmPpl');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "pass1 =" @ pass1 $ "LINE_BREAK" ;
    strOutput = strOutput @ "pass2 =" @ pass2 $ "LINE_BREAK" ;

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
        pass1 = 0;
        pass2 = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
GoOut:
    Log("");
    CheckVariables(pass1, PEDOT_Equal, 1, 'JumpFin');
    Sleep(5);
    Teleport(1, 'PathNode147');
    ResetGroupGoals();
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'spetsnaz4_500', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(1, GOAL_Guard, 8, , 'PathNode155', , 'spetsnaz4_500', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    WaitForGoal(1, GOAL_MoveTo, );
    Sleep(2);
    Goal_Set(1, GOAL_MoveTo, 7, , , , 'spetsnaz4_0', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(1, GOAL_Guard, 6, , 'EFocusPoint9', , 'spetsnaz4_0', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
NoTeleport:
    Log("");
    ChangeVariableValue(pass1, 1, PEDVMT_SetTo);
JumpFin:
    Log("");
    End();
AlarmPpl:
    Log("");
    CheckVariables(pass2, PEDOT_Equal, 1, 'JumpFin');
    ChangeVariableValue(pass2, 1, PEDVMT_SetTo);
    SendPatternEvent('EGroupAI23', 'OutsideOn');
    End();
}
