//=============================================================================
// P_3_2_2_NPP_Bathroom
//=============================================================================
class P_3_2_2_NPP_Bathroom extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_2_2Voice.uax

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
Grabbed:
    Log("Pisser grabbed.");
    CheckIfGrabbed(1, 'Interrogate');
    End();
Interrogate:
    Log("Interrogating Pisser.");
    CheckVariables(Once, PEDOT_Equal, 1, 'Twice');
    ChangeVariableValue(Once, 1, PEDVMT_SetTo);
    Talk(Sound'S3_2_2Voice.Play_32_41_01', 0, , true, 0);
    Sleep(0.1);
    Talk(Sound'S3_2_2Voice.Play_32_41_02', 1, , true, 0);
    Sleep(0.1);
    Talk(Sound'S3_2_2Voice.Play_32_41_03', 0, , true, 0);
    Sleep(0.1);
    Talk(Sound'S3_2_2Voice.Play_32_41_04', 1, , true, 0);
    Sleep(0.1);
    Talk(Sound'S3_2_2Voice.Play_32_41_05', 0, , true, 0);
    Sleep(0.1);
    Talk(Sound'S3_2_2Voice.Play_32_41_06', 1, , true, 0);
    Sleep(0.1);
    Talk(Sound'S3_2_2Voice.Play_32_41_07', 0, , true, 0);
    Sleep(0.1);
    Talk(Sound'S3_2_2Voice.Play_32_41_08', 1, , true, 0);
    Sleep(0.1);
    Talk(Sound'S3_2_2Voice.Play_32_41_09', 0, , true, 0);
    Sleep(0.1);
    Talk(Sound'S3_2_2Voice.Play_32_41_10', 1, , true, 0);
    Sleep(0.1);
    Talk(Sound'S3_2_2Voice.Play_32_41_11', 0, , true, 0);
    Sleep(0.1);
    Talk(Sound'S3_2_2Voice.Play_32_41_12', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
Twice:
    Log("Sam has prodded the Inventory tech 2 times.");
    CheckVariables(Twice, PEDOT_Equal, 1, 'Thrice');
    ChangeVariableValue(Twice, 1, PEDVMT_SetTo);
    Talk(Sound'S3_2_2Voice.Play_32_41_13', 0, , true, 0);
    Sleep(0.1);
    Talk(Sound'S3_2_2Voice.Play_32_41_14', 1, , true, 0);
    Sleep(0.1);
    Talk(Sound'S3_2_2Voice.Play_32_41_15', 0, , true, 0);
    Sleep(0.1);
    Talk(Sound'S3_2_2Voice.Play_32_41_16', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
Thrice:
    Log("Sam has prodded the Inventory tech 3+ times.");
    CheckVariables(Thrice, PEDOT_Equal, 1, 'Foursies');
    ChangeVariableValue(Thrice, 1, PEDVMT_SetTo);
    Talk(Sound'S3_2_2Voice.Play_32_41_17', 1, , true, 0);
    Sleep(2.5);
    Close();
    End();
Foursies:
    Log("Sam has prodded the Inventory tech 4+ times.");
    ChangeVariableValue(Thrice, 0, PEDVMT_SetTo);
    Talk(Sound'S3_2_2Voice.Play_32_41_18', 1, , true, 0);
    Sleep(2.5);
    Close();
    End();
}
