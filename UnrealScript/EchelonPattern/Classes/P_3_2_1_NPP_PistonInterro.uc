//=============================================================================
// P_3_2_1_NPP_PistonInterro
//=============================================================================
class P_3_2_1_NPP_PistonInterro extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_2_1Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Foursies;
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

    strOutput = strOutput @ "Foursies =" @ Foursies $ "LINE_BREAK" ;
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
        Foursies = 0;
        Once = 0;
        Thrice = 0;
        Twice = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Grabbed:
    Log("AI_GRABBED");
    CheckIfGrabbed(1, 'Interrogate');
    End();
Interrogate:
    Log("Sam has grabbed Esfir.");
    CheckVariables(Once, PEDOT_Equal, 1, 'Twice');
    ChangeVariableValue(Once, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_3_2_1_NPP_PistonInterro", "Speech_0007L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_29_01', 0, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_1_NPP_PistonInterro", "Speech_0008L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_29_02', 1, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_1_NPP_PistonInterro", "Speech_0009L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_29_03', 0, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_1_NPP_PistonInterro", "Speech_0010L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_29_04', 1, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_1_NPP_PistonInterro", "Speech_0011L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_29_05', 0, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_1_NPP_PistonInterro", "Speech_0012L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_29_06', 1, , true, 0);
    SendPatternEvent('PistonTech', 'CodeAcquired');
    Sleep(0.1);
    GoalCompleted('5');
    AddNote("", "P_3_2_1_NPP_PistonInterro", "Note_0023L", "Localization\\P_3_2_1_PowerPlant");
    SendPatternEvent('LambertAI', 'Coded');
    Subtitle(Localize("P_3_2_1_NPP_PistonInterro", "Speech_0013L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_29_07', 0, , true, 0);
    Sleep(0.1);
    Close();
    End();
Twice:
    Log("Sam has prodded Esfir twice.");
    CheckVariables(Twice, PEDOT_Equal, 1, 'Thrice');
    ChangeVariableValue(Twice, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_3_2_1_NPP_PistonInterro", "Speech_0014L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_29_08', 0, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_1_NPP_PistonInterro", "Speech_0015L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_29_09', 1, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_1_NPP_PistonInterro", "Speech_0016L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_29_10', 0, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_1_NPP_PistonInterro", "Speech_0017L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_29_11', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
Thrice:
    Log("Sam has prodded Esfir 3 times.");
    CheckVariables(Thrice, PEDOT_Equal, 1, 'Four');
    ChangeVariableValue(Thrice, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_3_2_1_NPP_PistonInterro", "Speech_0018L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_29_12', 0, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_2_1_NPP_PistonInterro", "Speech_0019L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_29_13', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
Four:
    Log("Sam has prodded Esfir 4+ times.");
    CheckVariables(Foursies, PEDOT_Equal, 1, 'Five');
    ChangeVariableValue(Foursies, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_3_2_1_NPP_PistonInterro", "Speech_0020L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_29_14', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
Five:
    Log("Sam has prodded Esfir 5+ times.");
    ChangeVariableValue(Foursies, 0, PEDVMT_SetTo);
    Subtitle(Localize("P_3_2_1_NPP_PistonInterro", "Speech_0021L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_29_15', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
}
