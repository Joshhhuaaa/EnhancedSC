//=============================================================================
// P_2_2_1_Ktech_RappelingRain
//=============================================================================
class P_2_2_1_Ktech_RappelingRain extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int MafiosoOutDone;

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

    strOutput = strOutput @ "MafiosoOutDone =" @ MafiosoOutDone $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EMafiaMuscle0')
            Characters[1] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        MafiosoOutDone = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

// Joshua - Separate from DeadKeyTech so these triggers don't abort its conversation
state Pattern
{
Begin:
RappelingRain:
    Log("Triggers the rain when Sam breaks the glass when rappeling");
    SendUnrealEvent('RainDropA');
    SendUnrealEvent('RainDropB');
    End();
MafiosoOut:
    Log("A mafioso comes out of the building to check the bridge");
    CheckVariables(MafiosoOutDone, PEDOT_Equal, 1, 'AlreadyTriggered');
    ChangeVariableValue(MafiosoOutDone, 1, PEDVMT_SetTo);
    Goal_Default(1, GOAL_Patrol, 9, , , , 'Mafioso03_0', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
AlreadyTriggered:
    End();
}
