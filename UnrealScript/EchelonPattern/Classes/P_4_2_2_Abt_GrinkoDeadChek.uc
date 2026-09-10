//=============================================================================
// P_4_2_2_Abt_GrinkoDeadChek
//=============================================================================
class P_4_2_2_Abt_GrinkoDeadChek extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int GrinkoPass1;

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

    strOutput = strOutput @ "GrinkoPass1 =" @ GrinkoPass1 $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    if (!bInit)
    {
        bInit = true;
        GrinkoPass1 = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Start:
    Log("");
    Sleep(1);
Grinko:
    Log("");
    CheckVariables(V4_2_2_Abattoir(Level.VarObject).DeadGrinko, PEDOT_Equal, 0, 'Start');
TeamA1:
    Log("");
    CheckVariables(V4_2_2_Abattoir(Level.VarObject).DeadA1, PEDOT_Equal, 0, 'NotAll');
TeamA2:
    Log("");
    CheckVariables(V4_2_2_Abattoir(Level.VarObject).DeadA2, PEDOT_Equal, 0, 'NotAll');
OfficerC1:
    Log("");
    CheckVariables(V4_2_2_Abattoir(Level.VarObject).DeadC1, PEDOT_Equal, 0, 'NotAll');
OfficerC2:
    Log("");
    CheckVariables(V4_2_2_Abattoir(Level.VarObject).DeadC2, PEDOT_Equal, 0, 'NotAll');
    Log("Flag combat ended.  All member dead");
    ChangeVariableValue(V4_2_2_Abattoir(Level.VarObject).GrinkoCombatEnded, 1, PEDVMT_SetTo);
    Sleep(0.5);
    SendPatternEvent('EGroupAI27', 'GrinkoDead');
    End();
NotAll:
    Log("");
    CheckVariables(GrinkoPass1, PEDOT_Equal, 1, 'Start');
    SendPatternEvent('EGroupAI27', 'GrinkoDead');
    ChangeVariableValue(GrinkoPass1, 1, PEDVMT_SetTo);
    End();
}
