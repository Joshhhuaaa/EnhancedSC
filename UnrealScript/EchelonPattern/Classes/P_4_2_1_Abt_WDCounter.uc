//=============================================================================
// P_4_2_1_Abt_WDCounter
//=============================================================================
class P_4_2_1_Abt_WDCounter extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int DeathCount1;
var int U1dead;
var int U2dead;
var int U3dead;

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

    strOutput = strOutput @ "DeathCount1 =" @ DeathCount1 $ "LINE_BREAK" ;
    strOutput = strOutput @ "U1dead =" @ U1dead $ "LINE_BREAK" ;
    strOutput = strOutput @ "U2dead =" @ U2dead $ "LINE_BREAK" ;
    strOutput = strOutput @ "U3dead =" @ U3dead $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EGeorgianSoldier5')
            Characters[1] = P.controller;
        if (P.name == 'EGeorgianSoldier6')
            Characters[2] = P.controller;
        if (P.name == 'EGeorgianSoldier7')
            Characters[3] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        DeathCount1 = 0;
        U1dead = 0;
        U2dead = 0;
        U3dead = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Start:
    Log("");
U1chek:
    CheckIfIsDead(1, 'Unit1Dead');
    CheckIfIsUnconscious(1, 'Unit1Dead');
U2chek:
    CheckIfIsDead(2, 'Unit2Dead');
    CheckIfIsUnconscious(2, 'Unit2Dead');
U3chek:
    CheckIfIsDead(3, 'Unit3Dead');
    CheckIfIsUnconscious(3, 'Unit3Dead');
EndPart1:
    Log("");
Send1:
    Log("");
    CheckVariables(U1dead, PEDOT_Equal, 0, 'Send2');
    SendPatternEvent('EGroupAI31', 'Start');
    Sleep(0.6);
Send2:
    Log("");
    CheckVariables(U2dead, PEDOT_Equal, 0, 'Send3');
    SendPatternEvent('EGroupAI31', 'Start');
    Sleep(0.6);
Send3:
    Log("");
    CheckVariables(U3dead, PEDOT_Equal, 0, 'EndPart2');
    SendPatternEvent('EGroupAI31', 'Start');
    Sleep(0.6);
EndPart2:
    Log("");
    SendPatternEvent('ggCourt1', 'Speach');
    End();
Unit1Dead:
    Log("");
    ChangeVariableValue(U1dead, 1, PEDVMT_SetTo);
    Jump('U2chek');
Unit2Dead:
    Log("");
    ChangeVariableValue(U2dead, 1, PEDVMT_SetTo);
    Jump('U3chek');
Unit3Dead:
    Log("");
    ChangeVariableValue(U3dead, 1, PEDVMT_SetTo);
    Jump('EndPart1');
JumpFin:
    Log("");
    End();
}
