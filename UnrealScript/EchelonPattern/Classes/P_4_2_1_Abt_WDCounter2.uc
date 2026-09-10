//=============================================================================
// P_4_2_1_Abt_WDCounter2
//=============================================================================
class P_4_2_1_Abt_WDCounter2 extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int pass1;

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
Start:
    Log("");
    CheckVariables(pass1, PEDOT_Equal, 1, 'NoSpeach');
    ChangeVariableValue(pass1, 1, PEDVMT_SetTo);
    End();
NoSpeach:
    Log("");
    SendPatternEvent('EGroupAI30', 'JumpFin');
    SendPatternEvent('ggCourt1', 'JustCine');
    End();
}
