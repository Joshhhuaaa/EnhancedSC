//=============================================================================
// P_3_1_1_Ship_DropFlashGuard
//=============================================================================
class P_3_1_1_Ship_DropFlashGuard extends EPattern;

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
        if (P.name == 'EMafiaMuscle1')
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
DropFlashGuard:
    Log("Dropoint Flashlight guard");
    CheckVariables(pass1, PEDOT_Equal, 1, 'JumpEnd');
    ChangeVariableValue(pass1, 1, PEDVMT_SetTo);
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , 'EFocusPoint86', , 'PathNode155', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(1, GOAL_Guard, 8, , 'EFocusPoint86', , 'PathNode155', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Sleep(3);
    Goal_Set(1, GOAL_MoveTo, 7, , 'EFocusPoint87', , 'PathNode77', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(1, GOAL_Guard, 6, , 'EFocusPoint87', , 'PathNode77', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Sleep(2);
    Goal_Set(1, GOAL_MoveTo, 5, , 'EFocusPoint88', , 'PathNode164', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(1, GOAL_Guard, 4, , 'EFocusPoint88', , 'PathNode164', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Sleep(2);
    ResetGoals(1);
    Goal_Default(1, GOAL_Patrol, 9, , , , 'spetsnaz4_500', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
JumpEnd:
    Log("jump");
    End();
ResetPass1:
    Log("");
    ChangeVariableValue(pass1, 0, PEDVMT_SetTo);
    End();
OutsideOn:
    Log("Outside light on");
    CheckVariables(pass2, PEDOT_Equal, 1, 'JumpEnd');
    ChangeVariableValue(pass2, 1, PEDVMT_SetTo);
    SendPatternEvent('EGroupAI23', 'OutsideOn');
    End();
Dead:
    Log("dead");
    SendPatternEvent('EGroupAI25', 'GoOut');
    End();
}
