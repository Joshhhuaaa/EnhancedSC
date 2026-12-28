//=============================================================================
// P_1_7_1_2_Interro
//=============================================================================
class P_1_7_1_2_Interro extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_1_1Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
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


    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'spetsnaz15')
            Characters[1] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
MilestoneInterro:
    Log("MilestoneInterro");
    Subtitle(Localize("P_1_7_1_2_Interro", "Speech_0001L", "Localization\\P_1_7_1_2Vselka"));
    Talk(Sound'S3_1_1Voice.Play_31_27_01', 0, , true, 0);
    Subtitle(Localize("P_1_7_1_2_Interro", "Speech_0002L", "Localization\\P_1_7_1_2Vselka"));
    Talk(Sound'S3_1_1Voice.Play_31_27_02', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_2_Interro", "Speech_0003L", "Localization\\P_1_7_1_2Vselka"));
    Talk(Sound'S3_1_1Voice.Play_31_27_09', 0, , true, 0);
    Subtitle(Localize("P_1_7_1_2_Interro", "Speech_0004L", "Localization\\P_1_7_1_2Vselka"));
    Talk(Sound'S3_1_1Voice.Play_31_27_12', 1, , true, 0);
    EndConversation();
    End();
}
