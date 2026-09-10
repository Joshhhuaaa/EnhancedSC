//=============================================================================
// P_3_2_2_NPP_RelayTechConversatio
//=============================================================================
class P_3_2_2_NPP_RelayTechConversatio extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int One;
var int Three;
var int Two;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_GRABBED:
            EventJump('SpillIt');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "One =" @ One $ "LINE_BREAK" ;
    strOutput = strOutput @ "Three =" @ Three $ "LINE_BREAK" ;
    strOutput = strOutput @ "Two =" @ Two $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    if (!bInit)
    {
        bInit = true;
        One = 0;
        Three = 0;
        Two = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
SpillIt:
    Log("Interrogation dialog for Merc Tech at relay.");
    CheckIfGrabbed(1, 'Go');
    End();
Go:
    Log("");
    CheckVariables(One, PEDOT_Equal, 1, 'Twice');
    ChangeVariableValue(One, 1, PEDVMT_SetTo);
    Speech(Localize("P_3_2_2_NPP_RelayTechConversatio", "Speech_0001L", "Localization\\P_3_2_2_PowerPlant"), None, 0, 0, TR_CONVERSATION, 0, false);
    Sleep(3);
    Speech(Localize("P_3_2_2_NPP_RelayTechConversatio", "Speech_0002L", "Localization\\P_3_2_2_PowerPlant"), None, 1, 0, TR_CONVERSATION, 0, false);
    Sleep(1);
    Speech(Localize("P_3_2_2_NPP_RelayTechConversatio", "Speech_0003L", "Localization\\P_3_2_2_PowerPlant"), None, 0, 0, TR_CONVERSATION, 0, false);
    Sleep(1.6);
    Speech(Localize("P_3_2_2_NPP_RelayTechConversatio", "Speech_0004L", "Localization\\P_3_2_2_PowerPlant"), None, 1, 0, TR_CONVERSATION, 0, false);
    Sleep(4);
    Speech(Localize("P_3_2_2_NPP_RelayTechConversatio", "Speech_0005L", "Localization\\P_3_2_2_PowerPlant"), None, 0, 0, TR_CONVERSATION, 0, false);
    Sleep(4);
    Speech(Localize("P_3_2_2_NPP_RelayTechConversatio", "Speech_0006L", "Localization\\P_3_2_2_PowerPlant"), None, 1, 0, TR_CONVERSATION, 0, false);
    Sleep(3);
    Speech(Localize("P_3_2_2_NPP_RelayTechConversatio", "Speech_0007L", "Localization\\P_3_2_2_PowerPlant"), None, 0, 0, TR_CONVERSATION, 0, false);
    Sleep(1.25);
    Speech(Localize("P_3_2_2_NPP_RelayTechConversatio", "Speech_0008L", "Localization\\P_3_2_2_PowerPlant"), None, 1, 0, TR_CONVERSATION, 0, false);
    Sleep(6);
    Speech(Localize("P_3_2_2_NPP_RelayTechConversatio", "Speech_0009L", "Localization\\P_3_2_2_PowerPlant"), None, 0, 0, TR_CONVERSATION, 0, false);
    Sleep(1.2);
    Speech(Localize("P_3_2_2_NPP_RelayTechConversatio", "Speech_0010L", "Localization\\P_3_2_2_PowerPlant"), None, 1, 0, TR_CONVERSATION, 0, false);
    Sleep(1.25);
    Close();
    End();
Twice:
    Log("");
    CheckVariables(Two, PEDOT_Equal, 1, 'Thrice');
    ChangeVariableValue(Two, 1, PEDVMT_SetTo);
    Speech(Localize("P_3_2_2_NPP_RelayTechConversatio", "Speech_0011L", "Localization\\P_3_2_2_PowerPlant"), None, 0, 0, TR_CONVERSATION, 0, false);
    Sleep(2.5);
    Speech(Localize("P_3_2_2_NPP_RelayTechConversatio", "Speech_0012L", "Localization\\P_3_2_2_PowerPlant"), None, 1, 0, TR_CONVERSATION, 0, false);
    Sleep(8);
    Speech(Localize("P_3_2_2_NPP_RelayTechConversatio", "Speech_0013L", "Localization\\P_3_2_2_PowerPlant"), None, 0, 0, TR_CONVERSATION, 0, false);
    Sleep(1.2);
    Speech(Localize("P_3_2_2_NPP_RelayTechConversatio", "Speech_0014L", "Localization\\P_3_2_2_PowerPlant"), None, 1, 0, TR_CONVERSATION, 0, false);
    Sleep(3);
    Close();
    End();
Thrice:
    Log("");
    CheckVariables(Three, PEDOT_Equal, 1, 'Foursies');
    ChangeVariableValue(Three, 1, PEDVMT_SetTo);
    Speech(Localize("P_3_2_2_NPP_RelayTechConversatio", "Speech_0015L", "Localization\\P_3_2_2_PowerPlant"), None, 1, 0, TR_CONVERSATION, 0, false);
    Sleep(2);
    Close();
    End();
Foursies:
    Log("");
    ChangeVariableValue(Three, 0, PEDVMT_SetTo);
    Speech(Localize("P_3_2_2_NPP_RelayTechConversatio", "Speech_0016L", "Localization\\P_3_2_2_PowerPlant"), None, 1, 0, TR_CONVERSATION, 0, false);
    Sleep(1.5);
    Close();
    End();
}
