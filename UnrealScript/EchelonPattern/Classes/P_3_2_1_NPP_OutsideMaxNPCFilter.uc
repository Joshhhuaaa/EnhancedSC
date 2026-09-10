//=============================================================================
// P_3_2_1_NPP_OutsideMaxNPCFilter
//=============================================================================
class P_3_2_1_NPP_OutsideMaxNPCFilter extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Alarm;
var int OneDown;
var int TwoDown;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_ALARM_ON_PRIMARY:
            EventJump('Alarm');
            break;
        case AI_DEAD:
            EventJump('OneDown');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "Alarm =" @ Alarm $ "LINE_BREAK" ;
    strOutput = strOutput @ "OneDown =" @ OneDown $ "LINE_BREAK" ;
    strOutput = strOutput @ "TwoDown =" @ TwoDown $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EFalseRussianSoldier4')
            Characters[1] = P.controller;
        if (P.name == 'EFalseRussianSoldier2')
            Characters[2] = P.controller;
        if (P.name == 'EFalseRussianSoldier1')
            Characters[3] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        Alarm = 0;
        OneDown = 0;
        TwoDown = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
DeathInTheFamily:
    Log("Alarm has been triggered or NPC killed, checking for dead NPCs.");
    CheckVariables(Alarm, PEDOT_Equal, 0, 'Nada');
    CheckVariables(OneDown, PEDOT_Equal, 0, 'Nada');
    Log("Sending call to Reinforce 1");
    SendPatternEvent('Reinforcements1', 'Send');
    CheckVariables(TwoDown, PEDOT_Equal, 0, 'Nada');
    SendPatternEvent('Reinforcements1', 'Send');
    End();
Nada:
    Log("Nothingness lasts forever (NPCMaxFilter Null).");
    End();
OneDown:
    Log("One guard is dead.  Flag it so.");
    CheckVariables(OneDown, PEDOT_Equal, 1, 'TwoDown');
    ChangeVariableValue(OneDown, 1, PEDVMT_SetTo);
    CheckVariables(Alarm, PEDOT_Equal, 1, 'DeathInTheFamily');
    End();
TwoDown:
    Log("Two guards are dead.  Flag it so.");
    ChangeVariableValue(TwoDown, 1, PEDVMT_SetTo);
    Jump('DeathInTheFamily');
    End();
Alarm:
    Log("Sets the Alarm flag TRUE.");
    ChangeVariableValue(Alarm, 1, PEDVMT_SetTo);
    Jump('DeathInTheFamily');
    End();
}
