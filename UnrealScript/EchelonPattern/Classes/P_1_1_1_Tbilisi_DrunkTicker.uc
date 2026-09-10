//=============================================================================
// P_1_1_1_Tbilisi_DrunkTicker
//=============================================================================
class P_1_1_1_Tbilisi_DrunkTicker extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int AlreadyDown;
var int DrunkCounted;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('Killed');
            break;
        case AI_UNCONSCIOUS:
            EventJump('Knocked');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "AlreadyDown =" @ AlreadyDown $ "LINE_BREAK" ;
    strOutput = strOutput @ "DrunkCounted =" @ DrunkCounted $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'ERussianCivilian1')
        {
            Characters[1] = P.controller;
            EAIController(Characters[1]).bBlockDetection = true; // Joshua - Blocking this drunk to prevent an additional "intruder" stat if the cops see you
        }
    }

    if (!bInit)
    {
        bInit = true;
        AlreadyDown = 0;
        DrunkCounted = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
    Log("This is the pattern that kills or knocks out the drunk and determines the police repsonse");
Knocked:
    Log("The drunk is Unconscious.");
    CheckVariables(AlreadyDown, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(AlreadyDown, 1, PEDVMT_SetTo);
    ResetGoals(1);
    CheckVariables(V1_1_1Tbilisi(Level.VarObject).OKtoKODrunk, PEDOT_Equal, 1, 'LiquoredUp');
    KillNPC(1, true, false);
    End();
LiquoredUp:
    Log("He's been knocked by the liquor");
    SendPatternEvent('CopsAndDrunk', 'CopsReportDrunk');
    KillNPC(1, true, true);
    End();
Killed:
    Log("The drunk is going down because Sam attacked him.");
    CheckVariables(AlreadyDown, PEDOT_Equal, 1, 'Murder');
    ChangeVariableValue(AlreadyDown, 1, PEDVMT_SetTo);
    ResetGoals(1);
Murder:
    Log("The drunk is dead because of Sam, informing Lambert AI");
    CheckVariables(DrunkCounted, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(DrunkCounted, 1, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'BloodyMurder');
    End();
DoNothing:
    Log("Doing nothing");
    End();
}
