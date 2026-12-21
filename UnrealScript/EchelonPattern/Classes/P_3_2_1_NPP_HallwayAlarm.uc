//=============================================================================
// P_3_2_1_NPP_HallwayAlarm
//=============================================================================
class P_3_2_1_NPP_HallwayAlarm extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Dispatched;
var int Released;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_ALARM_ON_PRIMARY:
            EventJump('Intruder');
            break;
        case AI_ALARM_OFF:
            EventJump('AlarmOver');
            break;
        case AI_HEAR_RICOCHET:
            EventJump('Exclu');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('Exclu');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('Exclu');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('Exclu');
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
    strOutput = strOutput @ "Released =" @ Released $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EFalseRussianSoldier24')
            Characters[1] = P.controller;
        if (P.name == 'EFalseRussianSoldier25')
            Characters[2] = P.controller;
        if (P.name == 'EFalseRussianSoldier19')
            Characters[3] = P.controller;
        if (P.name == 'EFalseRussianSoldier20')
            Characters[4] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        Dispatched = 0;
        Released = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Intruder:
    Log("Walk away and taste the pain, come again some other day.");
    CheckVariables(Dispatched, PEDOT_Equal, 1, 'Nada');
    ChangeVariableValue(Dispatched, 1, PEDVMT_SetTo);
    ChangeGroupState('s_alert');
    Goal_Set(1, GOAL_Stop, 9, , , , , , false, 4, , , );
    Goal_Default(1, GOAL_Patrol, 8, , , , 'Cavalry1_0', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(2, GOAL_Patrol, 9, , , , 'Cavalry2_0', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(3, GOAL_Patrol, 9, , , , 'Cavalry3_0', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Set(4, GOAL_Stop, 9, , , , , , false, 4, , , );
    Goal_Default(4, GOAL_Patrol, 8, , , , 'Cavalry4_0', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    End();
AlarmOver:
    Log("The alarm is off, guards who have met Sam keep their weapons out.");
    CheckVariables(Released, PEDOT_Equal, 0, 'Nada');
    // cazzhmir - Without exclusivity here, the engine puts their weapons away 30 seconds later
    SetExclusivity(true);
    Sleep(0.1);
Exclu:
    Log("Exclusivity false.");
    ChangeVariableValue(Released, 1, PEDVMT_SetTo);
    SetExclusivity(false);
Nada:
    End();
Meltdown:
    Log("The meltdown sends the guards out too, unless an alarm already has.");
    Jump('Intruder');
}
