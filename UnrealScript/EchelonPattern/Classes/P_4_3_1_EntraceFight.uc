//=============================================================================
// P_4_3_1_EntraceFight
//=============================================================================
class P_4_3_1_EntraceFight extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int AlreadyTriggered;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_ALARM_ON_PRIMARY:
            EventJump('EntraceFight');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "AlreadyTriggered =" @ AlreadyTriggered $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EChineseSoldier17')
            Characters[1] = P.controller;
        if (P.name == 'EChineseSoldier3')
            Characters[2] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        AlreadyTriggered = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
EntraceFight:
    Log("EntraceFight");
    CheckVariables(AlreadyTriggered, PEDOT_Equal, 1, 'NoTrigger');
    ChangeVariableValue(AlreadyTriggered, 1, PEDVMT_SetTo);
    Teleport(1, 'EntraceSoldiersBackupASpawnA');
    Teleport(2, 'EntraceSoldiersBackupASpawnB');
    ResetGroupGoals();
    Goal_Default(1, GOAL_Guard, 9, , 'EntraceFightPostAttackFocus', , 'EntraceSquadPostAttackA', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(2, GOAL_Guard, 9, , 'EntraceFightPostAttackFocus', , 'EntraceSquadPostAttackB', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'EntraceSquadPostAttackA', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'EntraceSquadPostAttackB', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    SetExclusivity(false);
NoTrigger:
    End();
}
