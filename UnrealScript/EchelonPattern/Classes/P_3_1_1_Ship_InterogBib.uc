//=============================================================================
// P_3_1_1_Ship_InterogBib
//=============================================================================
class P_3_1_1_Ship_InterogBib extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int pass1;
var int pass2;
var int pass3;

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
    strOutput = strOutput @ "pass2 =" @ pass2 $ "LINE_BREAK" ;
    strOutput = strOutput @ "pass3 =" @ pass3 $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EMercenaryTechnician0')
            Characters[1] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        pass1 = 0;
        pass2 = 0;
        pass3 = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
ElevatorCode:
    Log("");
    CheckIfGrabbed(1, 'Talk1');
    End();
Talk1:
    Log("");
    CheckVariables(pass1, PEDOT_Equal, 1, 'Talk2');
    Speech(Localize("P_3_1_1_Ship_InterogBib", "Speech_0001L", "Localization\\P_3_1_1_ShipYard"), None, 0, 1, TR_CONVERSATION, 0, false);
    Sleep(5);
    Speech(Localize("P_3_1_1_Ship_InterogBib", "Speech_0004L", "Localization\\P_3_1_1_ShipYard"), None, 1, 0, TR_CONVERSATION, 0, false);
    Sleep(1);
    Speech(Localize("P_3_1_1_Ship_InterogBib", "Speech_0005L", "Localization\\P_3_1_1_ShipYard"), None, 0, 0, TR_CONVERSATION, 0, false);
    Sleep(2);
    Speech(Localize("P_3_1_1_Ship_InterogBib", "Speech_0006L", "Localization\\P_3_1_1_ShipYard"), None, 1, 0, TR_CONVERSATION, 0, false);
    Sleep(2);
    Speech(Localize("P_3_1_1_Ship_InterogBib", "Speech_0007L", "Localization\\P_3_1_1_ShipYard"), None, 0, 0, TR_CONVERSATION, 0, false);
    Sleep(1);
    Speech(Localize("P_3_1_1_Ship_InterogBib", "Speech_0008L", "Localization\\P_3_1_1_ShipYard"), None, 1, 1, TR_CONVERSATION, 0, false);
    Sleep(4);
    AddNote("", "P_3_1_1_Ship_InterogBib", "Note_0003L", "Localization\\P_3_1_1_ShipYard");
    AddNote("", "P_3_1_1_Ship_InterogBib", "Note_0014L", "Localization\\P_3_1_1_ShipYard");
    ChangeVariableValue(pass1, 1, PEDVMT_SetTo);
    Speech(Localize("P_3_1_1_Ship_InterogBib", "Speech_0009L", "Localization\\P_3_1_1_ShipYard"), None, 0, 0, TR_CONVERSATION, 0, false);
    Sleep(1);
    Speech(Localize("P_3_1_1_Ship_InterogBib", "Speech_0010L", "Localization\\P_3_1_1_ShipYard"), None, 1, 0, TR_CONVERSATION, 0, false);
    Sleep(1);
    Close();
    End();
Talk2:
    Log("");
    CheckVariables(pass2, PEDOT_Equal, 1, 'talk3');
    Speech(Localize("P_3_1_1_Ship_InterogBib", "Speech_0011L", "Localization\\P_3_1_1_ShipYard"), None, 0, 0, TR_CONVERSATION, 0, false);
    Sleep(3);
    Speech(Localize("P_3_1_1_Ship_InterogBib", "Speech_0002L", "Localization\\P_3_1_1_ShipYard"), None, 1, 0, TR_CONVERSATION, 0, false);
    Sleep(4);
    ChangeVariableValue(pass2, 1, PEDVMT_SetTo);
    Close();
    End();
talk3:
    Log("");
    CheckVariables(pass3, PEDOT_Equal, 1, 'talk4');
    Speech(Localize("P_3_1_1_Ship_InterogBib", "Speech_0012L", "Localization\\P_3_1_1_ShipYard"), None, 1, 0, TR_CONVERSATION, 0, false);
    Sleep(3);
    ChangeVariableValue(pass3, 1, PEDVMT_SetTo);
    Close();
    End();
talk4:
    Log("");
    Speech(Localize("P_3_1_1_Ship_InterogBib", "Speech_0013L", "Localization\\P_3_1_1_ShipYard"), None, 1, 0, TR_CONVERSATION, 0, false);
    Sleep(3);
    Close();
    End();
}
