//=============================================================================
// P_3_4_2_Sev_SAMTechnician
//=============================================================================
class P_3_4_2_Sev_SAMTechnician extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_4_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int TheyveTalked;
var int TheyveTalkedTwice;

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

    strOutput = strOutput @ "TheyveTalked =" @ TheyveTalked $ "LINE_BREAK" ;
    strOutput = strOutput @ "TheyveTalkedTwice =" @ TheyveTalkedTwice $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EMercenaryTechnician2')
        {
            Characters[1] = P.controller;
            EAIController(Characters[1]).bAllowKnockout = true;
        }
    }

    if (!bInit)
    {
        bInit = true;
        TheyveTalked = 0;
        TheyveTalkedTwice = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
TalkTech:
    Log("This is the interrogation pattern for the tech in the foundry.");
    CheckIfGrabbed(1, 'talk');
    End();
talk:
    CheckVariables(TheyveTalked, PEDOT_Equal, 1, 'Already');
    ChangeVariableValue(TheyveTalked, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_3_4_2_Sev_SAMTechnician", "Speech_0008L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_33_01', 0, , true, 0);
    Subtitle(Localize("P_3_4_2_Sev_SAMTechnician", "Speech_0009L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_33_02', 1, , true, 0);
    Subtitle(Localize("P_3_4_2_Sev_SAMTechnician", "Speech_0010L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_33_03', 1, , true, 0);
    Subtitle(Localize("P_3_4_2_Sev_SAMTechnician", "Speech_0011L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_33_04', 0, , true, 0);
    Subtitle(Localize("P_3_4_2_Sev_SAMTechnician", "Speech_0012L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_33_05', 1, , true, 0);
    Subtitle(Localize("P_3_4_2_Sev_SAMTechnician", "Speech_0013L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_33_06', 0, , true, 0);
    Subtitle(Localize("P_3_4_2_Sev_SAMTechnician", "Speech_0001L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_33_07', 1, , true, 0);
    Subtitle(Localize("P_3_4_2_Sev_SAMTechnician", "Speech_0002L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_33_08', 0, , true, 0);
    Subtitle(Localize("P_3_4_2_Sev_SAMTechnician", "Speech_0003L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_33_09', 1, , true, 0);
    // AddNote("", "P_3_4_2_Sev_SAMTechnician", "Note_0014L", "Localization\\P_3_4_2Severonickel");
    // Joshua - Fixing incorrect note assigned
    AddNote("", "P_3_4_2_Sev_SAMTechnician", "Note_0005L", "Localization\\P_3_4_2Severonickel");
    Subtitle(Localize("P_3_4_2_Sev_SAMTechnician", "Speech_0004L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_33_10', 0, , true, 0);
    Close();
    End();
Already:
    Log("Theyve already talked.");
    CheckVariables(TheyveTalkedTwice, PEDOT_Equal, 1, 'SecondPoss');
    ChangeVariableValue(TheyveTalkedTwice, 1, PEDVMT_SetTo);
FirstPoss:
    Subtitle(Localize("P_3_4_2_Sev_SAMTechnician", "Speech_0006L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_33_11', 1, , true, 0);
    Close();
    End();
SecondPoss:
    Subtitle(Localize("P_3_4_2_Sev_SAMTechnician", "Speech_0007L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_33_12', 1, , true, 0);
    Close();
    EndConversation();
    End();
}
