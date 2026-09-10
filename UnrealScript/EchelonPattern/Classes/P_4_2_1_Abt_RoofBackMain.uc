//=============================================================================
// P_4_2_1_Abt_RoofBackMain
//=============================================================================
class P_4_2_1_Abt_RoofBackMain extends EPattern;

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
RoofNoise:
    Log("");
    CheckVariables(pass1, PEDOT_Equal, 1, 'JumpFin');
jump1:
    SendPatternEvent('EGroupAI1', 'RoofNoise');
    ChangeVariableValue(pass1, 1, PEDVMT_SetTo);
    End();
ResetPass1:
    Log("");
    ChangeVariableValue(pass1, 0, PEDVMT_SetTo);
    End();
AlarmINstudio:
    Log("");
    SendPatternEvent('EGroupAI1', 'AlarmINstudio');
    End();
JumpFin:
    Log("");
    End();
GrinkoTalk:
    Log("");
    SendPatternEvent('EGroupAI1', 'GrinkoTalk');
    End();
StopTalk:
    Log("");
    CheckVariables(pass1, PEDOT_Equal, 1, 'JumpFin');
    SendPatternEvent('EGroupAI1', 'StopTalk');
    End();
}
