//=============================================================================
// P_1_7_1_1_BobTalks
//=============================================================================
class P_1_7_1_1_BobTalks extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_1_1Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int TalkedFourth;
var int TalkedOnce;
var int TalkedThree;
var int TalkedTwice;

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

    strOutput = strOutput @ "TalkedFourth =" @ TalkedFourth $ "LINE_BREAK" ;
    strOutput = strOutput @ "TalkedOnce =" @ TalkedOnce $ "LINE_BREAK" ;
    strOutput = strOutput @ "TalkedThree =" @ TalkedThree $ "LINE_BREAK" ;
    strOutput = strOutput @ "TalkedTwice =" @ TalkedTwice $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EBobrov0')
            Characters[1] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        TalkedFourth = 0;
        TalkedOnce = 0;
        TalkedThree = 0;
        TalkedTwice = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
MilestoneBobTalks:
    Log("MilestoneBobTalks");
    SendPatternEvent('Downstairs', 'KillSoundDownstairs');
    CheckVariables(TalkedOnce, PEDOT_Equal, 1, 'SecondBobTalks');
    ChangeVariableValue(TalkedOnce, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0003L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_01', 0, , true, 0);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0004L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_02', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0005L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_03', 0, , true, 0);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0006L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_04', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0007L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_05', 0, , true, 0);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0008L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_06', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0009L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_07', 0, , true, 0);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0010L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_08', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0011L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_09', 0, , true, 0);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0012L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_10', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0013L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_11', 0, , true, 0);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0014L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_12', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0015L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_13', 0, , true, 0);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0016L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_14', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0017L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_15', 0, , true, 0);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0018L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_16', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0019L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_17', 0, , true, 0);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0020L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_18', 1, , true, 0);
    Close();
    AddNote("", "P_1_7_1_1_BobTalks", "Note_0028L", "Localization\\P_1_7_1_1VselkaInfiltration");
    AddNote("", "P_1_7_1_1_BobTalks", "Note_0029L", "Localization\\P_1_7_1_1VselkaInfiltration");
    ChangeVariableValue(V1_7_1_1VselkaInfiltration(Level.VarObject).BobDone, 1, PEDVMT_SetTo);
    SendUnrealEvent('ControlRoomDoors');
    SendPatternEvent('LambertGoals', 'SubmarineInfiltrateLambertGoals');
    End();
SecondBobTalks:
    Log("SecondBobTalks");
    CheckVariables(TalkedTwice, PEDOT_Equal, 1, 'ThirdBobTalks');
    ChangeVariableValue(TalkedTwice, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0021L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_19', 1, , true, 0);
    Close();
    End();
ThirdBobTalks:
    Log("ThirdBobTalks");
    CheckVariables(TalkedThree, PEDOT_Equal, 1, 'FourthBobTalks');
    ChangeVariableValue(TalkedThree, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0022L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_20', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0023L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_21', 0, , true, 0);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0024L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_22', 1, , true, 0);
    Close();
    End();
FourthBobTalks:
    Log("FourthBobTalks");
    CheckVariables(TalkedFourth, PEDOT_Equal, 1, 'FifthBobTalks');
    ChangeVariableValue(TalkedFourth, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0025L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_23', 1, , true, 0);
    Close();
    End();
FifthBobTalks:
    Log("FifthBobTalks");
    Subtitle(Localize("P_1_7_1_1_BobTalks", "Speech_0026L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_20_24', 1, , true, 0);
    Close();
    EndConversation();
    End();
}
