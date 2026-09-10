//=============================================================================
// P_2_2_1_Ktech_MetalDetectorAmbush
//=============================================================================
class P_2_2_1_Ktech_MetalDetectorAmbush extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int AlreadyTeleported;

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

    strOutput = strOutput @ "AlreadyTeleported =" @ AlreadyTeleported $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EMafiaMuscle8')
            Characters[1] = P.controller;
        if (P.name == 'EMafiaMuscle14')
            Characters[2] = P.controller;
        if (P.name == 'EMafiaMuscle10')
            Characters[3] = P.controller;
        if (P.name == 'EMafiaMuscle9')
            Characters[4] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        AlreadyTeleported = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
MetalDetectorSpawnA:
    Log("MetalDetectorSpawnA");
    CheckVariables(AlreadyTeleported, PEDOT_Equal, 1, 'NoTeleport');
    ChangeVariableValue(AlreadyTeleported, 1, PEDVMT_SetTo);
    Teleport(1, 'MetalDetectorSpawn01');
    Teleport(2, 'WelcomePartyPAPointTag1');
    ResetGroupGoals();
    Sleep(0.1);
    StartAlarm('MetalDetectorAlarm', 1);
NoTeleport:
    End();
}
