//=============================================================================
// P_3_2_1_NPP_MeltdownAlert
//=============================================================================
class P_3_2_1_NPP_MeltdownAlert extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Once;
var int Thrice;
var int Twice;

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

    strOutput = strOutput @ "Once =" @ Once $ "LINE_BREAK" ;
    strOutput = strOutput @ "Thrice =" @ Thrice $ "LINE_BREAK" ;
    strOutput = strOutput @ "Twice =" @ Twice $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    if (!bInit)
    {
        bInit = true;
        Once = 0;
        Thrice = 0;
        Twice = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Flip:
    Log("Sam has flipped a cooling rod switch.");
    CheckVariables(Once, PEDOT_Equal, 0, 'One');
    CheckVariables(Twice, PEDOT_Equal, 0, 'Two');
    CheckVariables(Thrice, PEDOT_Equal, 0, 'Three');
    Log("SUCCESS!!!");
    // cazzhmir - Not in Pattern Editor. Speech() gets stuck in this pattern, likely because it has no NPC bound
    SendNPCTransmission(Localize("P_3_2_1_NPP_MeltdownAlert", "Speech_0002L", "Localization\\P_3_2_1_PowerPlant"), None);
    // cazzhmir - Sent before the cutaway so the alarm is already playing when it begins
    SendUnrealEvent('MeltdownKlaxon');
    Sleep(0.8); // Joshua - Added delay to prevent a bug where the typing sound continues if a cinematic interrupts Sam's computer interaction
    SendPatternEvent('Evac1AI', 'Cannibal');
    Sleep(24);
    // cazzhmir - Sent after the cutaways, one of these patrols passes right by the second camera
    SendPatternEvent('HallwayAlarmAI', 'Meltdown');
    SendPatternEvent('HallwayAlarmAI_B', 'Meltdown');
    SendPatternEvent('PistonHostilesAI', 'Meltdown');
    SendNPCTransmission(Localize("P_3_2_1_NPP_MeltdownAlert", "Speech_0005L", "Localization\\P_3_2_1_PowerPlant"), None);
    End();
One:
    Log("One cylinder deactivated.");
    ChangeVariableValue(Once, 1, PEDVMT_SetTo);
    SendNPCTransmission(Localize("P_3_2_1_NPP_MeltdownAlert", "Speech_0001L", "Localization\\P_3_2_1_PowerPlant"), None);
    Sleep(2);
    Close();
    End();
Two:
    Log("Two cylinders deactivated.");
    ChangeVariableValue(Twice, 1, PEDVMT_SetTo);
    SendPatternEvent('HalfMeltdownAlertAI', 'Half');
    SendNPCTransmission(Localize("P_3_2_1_NPP_MeltdownAlert", "Speech_0003L", "Localization\\P_3_2_1_PowerPlant"), None);
    Sleep(2);
    Close();
    End();
Three:
    Log("Three cylinders deactivated.");
    ChangeVariableValue(Thrice, 1, PEDVMT_SetTo);
    SendNPCTransmission(Localize("P_3_2_1_NPP_MeltdownAlert", "Speech_0004L", "Localization\\P_3_2_1_PowerPlant"), None);
    Sleep(2);
    Close();
    End();
}
