//=============================================================================
// P_4_1_2_CEmb_Frances1
//=============================================================================
class P_4_1_2_CEmb_Frances1 extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S4_1_2Voice.uax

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
        if (P.name == 'EFrances0')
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
    Log("Milestone");
    DisableMessages(true, true);
    Subtitle(Localize("P_4_1_2_CEmb_Frances1", "Speech_0005L", "Localization\\P_4_1_2ChineseEmbassy"));
    Talk(Sound'S4_1_2Voice.Play_41_46_01', 1, , true, 0);
    Subtitle(Localize("P_4_1_2_CEmb_Frances1", "Speech_0006L", "Localization\\P_4_1_2ChineseEmbassy"));
    Talk(Sound'S4_1_2Voice.Play_41_46_03', 1, , true, 0);
    Close();
    EndConversation();
    GameOver(true, 0);
    End();
}
