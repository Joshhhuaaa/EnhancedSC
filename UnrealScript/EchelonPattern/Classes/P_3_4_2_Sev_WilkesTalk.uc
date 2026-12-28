//=============================================================================
// P_3_4_2_Sev_WilkesTalk
//=============================================================================
class P_3_4_2_Sev_WilkesTalk extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_4_2Voice.uax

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
        if (P.name == 'EWilkes0')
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
Milestone:
    Log("Wilkes briefs Sam through the gate.");
    Subtitle(Localize("P_3_4_2_Sev_WilkesTalk", "Speech_0001L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_01_01', 1, , true, 0);
    Subtitle(Localize("P_3_4_2_Sev_WilkesTalk", "Speech_0002L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_01_02', 0, , true, 0);
    Subtitle(Localize("P_3_4_2_Sev_WilkesTalk", "Speech_0003L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_01_03', 1, , true, 0);
    Subtitle(Localize("P_3_4_2_Sev_WilkesTalk", "Speech_0004L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_01_04', 0, , true, 0);
    Subtitle(Localize("P_3_4_2_Sev_WilkesTalk", "Speech_0005L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_01_05', 1, , true, 0);
    Subtitle(Localize("P_3_4_2_Sev_WilkesTalk", "Speech_0006L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_01_06', 0, , true, 0);
    Subtitle(Localize("P_3_4_2_Sev_WilkesTalk", "Speech_0007L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_01_07', 1, , true, 0);
    Close();
    SendPatternEvent('WilkesAI', 'WalkAway');
    EndConversation();
    End();
}
