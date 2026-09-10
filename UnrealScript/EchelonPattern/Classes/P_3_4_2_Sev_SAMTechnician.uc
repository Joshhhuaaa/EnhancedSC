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
            Characters[1] = P.controller;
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
    Talk(Sound'S3_4_2Voice.Play_34_33_01', 0, , true, 0);
    Talk(Sound'S3_4_2Voice.Play_34_33_02', 1, , true, 0);
    Talk(Sound'S3_4_2Voice.Play_34_33_03', 1, , true, 0);
    Talk(Sound'S3_4_2Voice.Play_34_33_04', 0, , true, 0);
    Talk(Sound'S3_4_2Voice.Play_34_33_05', 1, , true, 0);
    Talk(Sound'S3_4_2Voice.Play_34_33_06', 0, , true, 0);
    Talk(Sound'S3_4_2Voice.Play_34_33_07', 1, , true, 0);
    Talk(Sound'S3_4_2Voice.Play_34_33_08', 0, , true, 0);
    Talk(Sound'S3_4_2Voice.Play_34_33_09', 1, , true, 0);
    // AddNote("", "P_3_4_2_Sev_SAMTechnician", "Note_0014L", "Localization\\P_3_4_2Severonickel");
    // Joshua - Fixing incorrect note assigned
    AddNote("", "P_3_4_2_Sev_SAMTechnician", "Note_0005L", "Localization\\P_3_4_2Severonickel");
    Talk(Sound'S3_4_2Voice.Play_34_33_10', 0, , true, 0);
    Close();
    End();
Already:
    Log("Theyve already talked.");
    CheckVariables(TheyveTalkedTwice, PEDOT_Equal, 1, 'SecondPoss');
    ChangeVariableValue(TheyveTalkedTwice, 1, PEDVMT_SetTo);
FirstPoss:
    Talk(Sound'S3_4_2Voice.Play_34_33_11', 1, , true, 0);
    Close();
    End();
SecondPoss:
    Talk(Sound'S3_4_2Voice.Play_34_33_12', 1, , true, 0);
    Close();
    EndConversation();
    End();
}
