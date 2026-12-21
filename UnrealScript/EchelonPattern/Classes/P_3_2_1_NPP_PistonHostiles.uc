//=============================================================================
// P_3_2_1_NPP_PistonHostiles
//=============================================================================
class P_3_2_1_NPP_PistonHostiles extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Dispatched;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_ALARM_ON_PRIMARY:
            EventJump('Activate');
            break;
        case AI_ALARM_OFF:
            EventJump('AlarmOver');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "Dispatched =" @ Dispatched $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EFalseRussianSoldier10')
        {
            Characters[1] = P.controller;
            EAIController(Characters[1]).bWasFound = true; // cazzhmir - Sam can't reach his body to hide it, so it must not raise an alarm
        }
        if (P.name == 'EFalseRussianSoldier17')
        {
            Characters[2] = P.controller;
            EAIController(Characters[2]).bWasFound = true; // cazzhmir - Sam can't reach his body to hide it, so it must not raise an alarm
        }
    }

    if (!bInit)
    {
        bInit = true;
        Dispatched = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Activate:
    Log("The Piston alarm has been triggered, activating the 2 catwalk guards.");
    // cazzhmir - Must come first, otherwise the engine ends this pattern and makes them charge at Sam
    SetExclusivity(true);
    IgnoreAlarmStage(true);
    StartAlarm('HallAlarm', 1);
    IgnoreAlarmStage(false);
Meltdown:
    Log("Send them out once, walking with their weapons raised. The meltdown enters here.");
    CheckVariables(Dispatched, PEDOT_Equal, 1, 'Release');
    ChangeVariableValue(Dispatched, 1, PEDVMT_SetTo);
    ToggleGroupAI(true, 'PistonHostilesAI', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
    ChangeGroupState('s_alert');
    // cazzhmir - Their doors are plain movers, NPCs can't open those themselves
    SendUnrealEvent('CatwalkDoors');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'JCDenton_100', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(1, GOAL_Patrol, 8, , , , 'JCDenton_100', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'JRDenton_100', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(2, GOAL_Patrol, 8, , , , 'JRDenton_100', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
Release:
    Log("Let them see and react to Sam.");
    Sleep(0.1);
    SetExclusivity(false);
    End();
AlarmOver:
    Log("The alarm is off, they keep their weapons out.");
    // cazzhmir - Without exclusivity here, the engine puts their weapons away 30 seconds later
    SetExclusivity(true);
    Jump('Release');
}
