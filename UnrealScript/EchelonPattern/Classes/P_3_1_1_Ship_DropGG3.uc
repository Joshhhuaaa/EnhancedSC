//=============================================================================
// P_3_1_1_Ship_DropGG3
//=============================================================================
class P_3_1_1_Ship_DropGG3 extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int pass1;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_ALARM_ON_PRIMARY:
            EventJump('AlarmON');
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
AlarmON:
    Log("alarm on so dont teleport");
    ChangeVariableValue(pass1, 1, PEDVMT_SetTo);
    End();
TeleOut:
    Log("");
    SetExclusivity(true);
    CheckVariables(pass1, PEDOT_Equal, 1, 'JumpFin');
    Teleport(1, 'PathNode104');
    ResetGroupGoals();
    Goal_Default(1, GOAL_Wait, 9, , , , 'PathNode104', , false, , , , );
JumpFin:
    Log("");
    End();
}
