//=============================================================================
// P_4_2_1_Abt_Court2BackSpetz
//=============================================================================
class P_4_2_1_Abt_Court2BackSpetz extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Active;
var int FrontBack;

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

    strOutput = strOutput @ "Active =" @ Active $ "LINE_BREAK" ;
    strOutput = strOutput @ "FrontBack =" @ FrontBack $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'spetsnaz5')
            Characters[1] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        Active = 0;
        FrontBack = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Start:
    Log("");
    ChangeVariableValue(Active, 1, PEDVMT_SetTo);
    SendUnrealEvent('EVolume41');
    CheckVariables(FrontBack, PEDOT_Equal, 0, 'Front');
    CheckVariables(FrontBack, PEDOT_Equal, 1, 'Back');
    End();
Front:
    Log("");
    ChangeVariableValue(FrontBack, 0, PEDVMT_SetTo);
    CheckVariables(Active, PEDOT_Equal, 0, 'JumpFin');
    DisableMessages(false, true);
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'PathNode462', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_ThrowGrenade, 8, , 'PLAYER', 'PLAYER', , , false, 0.75, MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(1, GOAL_ThrowGrenade, );
    Goal_Default(1, GOAL_Attack, 7, , , 'PLAYER', 'PathNode461', , false, , MOVE_CrouchWalk, , MOVE_CrouchWalk);
    Sleep(5);
    DisableMessages(false, false);
    SetExclusivity(false);
    End();
Back:
    Log("");
    ChangeVariableValue(FrontBack, 1, PEDVMT_SetTo);
    CheckVariables(Active, PEDOT_Equal, 0, 'JumpFin');
    DisableMessages(false, true);
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'PathNode461', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_ThrowGrenade, 8, , 'PLAYER', 'PLAYER', , , false, 0.75, MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(1, GOAL_ThrowGrenade, );
    Goal_Default(1, GOAL_Attack, 7, , , 'PLAYER', 'PathNode461', , false, , MOVE_CrouchWalk, , MOVE_CrouchWalk);
    Sleep(5);
    DisableMessages(false, false);
    SetExclusivity(false);
    End();
JumpFin:
    Log("");
    End();
SpawnSpets:
    Log("");
    DisableMessages(false, true);
    SendUnrealEvent('EVolume41');
    CheckVariables(V4_2_1_Abattoir(Level.VarObject).TowerTeleported, PEDOT_Equal, 1, 'SkipTeleport');
    ChangeVariableValue(V4_2_1_Abattoir(Level.VarObject).TowerTeleported, 1, PEDVMT_SetTo);
    Teleport(1, 'PathNode307');
SkipTeleport:
    Log("He has already been teleported, so it won't happen twice");
    Goal_Default(1, GOAL_Guard, 0, , 'EAmmoFn7', , 'PathNode306', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    SetExclusivity(false);
    End();
}
