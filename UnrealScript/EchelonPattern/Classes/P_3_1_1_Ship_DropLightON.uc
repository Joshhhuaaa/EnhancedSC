//=============================================================================
// P_3_1_1_Ship_DropLightON
//=============================================================================
class P_3_1_1_Ship_DropLightON extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int pass1;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_HEAR_RICOCHET:
            EventJump('OutsideOn');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('OutsideOn');
            break;
        case AI_SEE_PLAYER_INVESTIGATE:
            EventJump('OutsideOn');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('OutsideOn');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('OutsideOn');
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

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EMafiaMuscle1')
            Characters[1] = P.controller;
        if (P.name == 'EMafiaMuscle2')
            Characters[2] = P.controller;
        if (P.name == 'EMafiaMuscle7')
            Characters[3] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        pass1 = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
OutsideOn:
    Log("Outside light on");
    CheckVariables(pass1, PEDOT_Equal, 1, 'JumpEnd');
    ChangeVariableValue(pass1, 1, PEDVMT_SetTo);
    ResetGroupGoals();
    SendPatternEvent('EGroupAI25', 'NoTeleport');
    Goal_Set(1, GOAL_InteractWith, 9, , , , 'ELightSwitch10', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveAndAttack, 8, , , , 'PathNode147', , false, , MOVE_JogAlert, , MOVE_CrouchJog);
    Goal_Default(1, GOAL_Attack, 7, , 'PLAYER', 'PLAYER', 'PathNode147', , false, , MOVE_JogAlert, , MOVE_CrouchJog);
    Goal_Set(2, GOAL_MoveAndAttack, 9, , , , 'PathNode100', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(2, GOAL_Attack, 8, , 'PLAYER', 'PLAYER', 'PathNode100', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(3, GOAL_MoveAndAttack, 9, , , , 'EMafiaMuscle_400', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Set(3, GOAL_MoveAndAttack, 8, , , , 'spetsnaz4_400', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(3, GOAL_Search, 7, , , , 'spetsnaz4_500', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    End();
JumpEnd:
    Log("");
    End();
BackBase:
    Log("back to basic combat");
    SetExclusivity(false);
    ChangeVariableValue(pass1, 1, PEDVMT_SetTo);
    End();
}
