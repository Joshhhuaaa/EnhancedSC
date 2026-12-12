//=============================================================================
// P_3_2_2_NPP_InventoryTech
//=============================================================================
class P_3_2_2_NPP_InventoryTech extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_2_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Eight;
var int Eleven;
var int Five;
var int Four;
var int Nine;
var int One;
var int Seven;
var int Six;
var int Ten;
var int Thirteen;
var int Three;
var int Twelve;
var int Two;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_GRABBED:
            EventJump('Grabbed');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "Eight =" @ Eight $ "LINE_BREAK" ;
    strOutput = strOutput @ "Eleven =" @ Eleven $ "LINE_BREAK" ;
    strOutput = strOutput @ "Five =" @ Five $ "LINE_BREAK" ;
    strOutput = strOutput @ "Four =" @ Four $ "LINE_BREAK" ;
    strOutput = strOutput @ "Nine =" @ Nine $ "LINE_BREAK" ;
    strOutput = strOutput @ "One =" @ One $ "LINE_BREAK" ;
    strOutput = strOutput @ "Seven =" @ Seven $ "LINE_BREAK" ;
    strOutput = strOutput @ "Six =" @ Six $ "LINE_BREAK" ;
    strOutput = strOutput @ "Ten =" @ Ten $ "LINE_BREAK" ;
    strOutput = strOutput @ "Thirteen =" @ Thirteen $ "LINE_BREAK" ;
    strOutput = strOutput @ "Three =" @ Three $ "LINE_BREAK" ;
    strOutput = strOutput @ "Twelve =" @ Twelve $ "LINE_BREAK" ;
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
        Eight = 0;
        Eleven = 0;
        Five = 0;
        Four = 0;
        Nine = 0;
        One = 0;
        Seven = 0;
        Six = 0;
        Ten = 0;
        Thirteen = 0;
        Three = 0;
        Twelve = 0;
        Two = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Grabbed:
    Log("Tim's been grabbed in a bad place!!  Oh no!!!");
    CheckIfGrabbed(1, 'Interrogate');
    End();
Interrogate:
    Log("Interrogating Tim.");
    CheckVariables(One, PEDOT_Equal, 1, 'One');
    ChangeVariableValue(One, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0003L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_01', 0, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0004L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_02', 1, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0005L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_03', 0, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0006L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_04', 1, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0007L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_05', 0, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0008L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_06', 1, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0009L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_07', 0, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0010L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_08', 1, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0011L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_09', 0, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0012L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_10', 1, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0013L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_11', 0, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0014L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_12', 1, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0015L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_13', 0, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0016L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_14', 1, , true, 0);
    Sleep(0.1);
    Close();
    SendPatternEvent('LambertAI', 'Inventory');
    End();
One:
    Log("Sam is prodding the Inventory tech.");
    CheckVariables(Two, PEDOT_Equal, 1, 'Two');
    ChangeVariableValue(Two, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0017L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_15', 0, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0018L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_16', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
Two:
    Log("Sam has prodded the Inventory tech 2 times.");
    CheckVariables(Three, PEDOT_Equal, 1, 'Three');
    ChangeVariableValue(Three, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0019L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_17', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
Three:
    Log("Sam has prodded the Inventory tech 3 times.");
    CheckVariables(Four, PEDOT_Equal, 1, 'Four');
    ChangeVariableValue(Four, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0020L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_18', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
Four:
    Log("Sam has prodded the Inventory tech 4 times.");
    CheckVariables(Five, PEDOT_Equal, 1, 'Five');
    ChangeVariableValue(Five, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0021L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_17', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
Five:
    Log("Sam has prodded the Inventory tech 5 times.");
    CheckVariables(Six, PEDOT_Equal, 1, 'Six');
    ChangeVariableValue(Six, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0022L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_18', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
Six:
    Log("Sam has prodded the Inventory tech 6 times.");
    CheckVariables(Seven, PEDOT_Equal, 1, 'Seven');
    ChangeVariableValue(Seven, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0023L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_17', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
Seven:
    Log("Sam has prodded the Inventory tech 7 times.");
    CheckVariables(Eight, PEDOT_Equal, 1, 'Eight');
    ChangeVariableValue(Eight, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0024L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_18', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
Eight:
    Log("Sam has prodded the Inventory tech 8 times.");
    CheckVariables(Nine, PEDOT_Equal, 1, 'Nine');
    ChangeVariableValue(Nine, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0025L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_17', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
Nine:
    Log("Sam has prodded the Inventory tech 9 times.");
    CheckVariables(Ten, PEDOT_Equal, 1, 'Ten');
    ChangeVariableValue(Ten, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0026L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_18', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
Ten:
    Log("Sam has prodded the Inventory tech 10 times.");
    CheckVariables(Eleven, PEDOT_Equal, 1, 'Eleven');
    ChangeVariableValue(Eleven, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0027L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_17', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
Eleven:
    Log("Sam has prodded the Inventory tech 11 times.");
    CheckVariables(Twelve, PEDOT_Equal, 1, 'Twelve');
    ChangeVariableValue(Twelve, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0028L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_18', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
Twelve:
    Log("Sam has prodded the Inventory tech 12 times.");
    CheckVariables(Thirteen, PEDOT_Equal, 1, 'Thirteen');
    ChangeVariableValue(Thirteen, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0029L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_17', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
Thirteen:
    Log("Sam has prodded the Inventory tech 13 times. LUCKY THIRTEEN!!");
    ChangeVariableValue(Three, 0, PEDVMT_SetTo);
    ChangeVariableValue(Four, 0, PEDVMT_SetTo);
    ChangeVariableValue(Five, 0, PEDVMT_SetTo);
    ChangeVariableValue(Six, 0, PEDVMT_SetTo);
    ChangeVariableValue(Seven, 0, PEDVMT_SetTo);
    ChangeVariableValue(Eight, 0, PEDVMT_SetTo);
    ChangeVariableValue(Nine, 0, PEDVMT_SetTo);
    ChangeVariableValue(Ten, 0, PEDVMT_SetTo);
    ChangeVariableValue(Eleven, 0, PEDVMT_SetTo);
    ChangeVariableValue(Twelve, 0, PEDVMT_SetTo);
    ChangeVariableValue(Thirteen, 0, PEDVMT_SetTo);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0001L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_19', 0, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_2_NPP_InventoryTech", "Speech_0002L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_35_20', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
}
