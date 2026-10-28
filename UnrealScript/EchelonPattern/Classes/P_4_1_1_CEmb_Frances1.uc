//=============================================================================
// P_4_1_1_CEmb_Frances1
//=============================================================================
class P_4_1_1_CEmb_Frances1 extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S4_1_1Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int TalkOnce;
var int TalkTwice;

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

    strOutput = strOutput @ "TalkOnce =" @ TalkOnce $ "LINE_BREAK" ;
    strOutput = strOutput @ "TalkTwice =" @ TalkTwice $ "LINE_BREAK" ;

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
        TalkOnce = 0;
        TalkTwice = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
ConversationWithFrancesCoen:
    Log("This is the first covnersation with Frances in this level.");
    CheckVariables(TalkOnce, PEDOT_Equal, 1, 'SecondTalk');
    ChangeVariableValue(TalkOnce, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_4_1_1_CEmb_Frances1", "Speech_0012L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_05_01', 1, , true, 0);
    Subtitle(Localize("P_4_1_1_CEmb_Frances1", "Speech_0013L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_10_01', 1, , true, 0);
    Subtitle(Localize("P_4_1_1_CEmb_Frances1", "Speech_0014L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_10_02', 0, , true, 0);
    Subtitle(Localize("P_4_1_1_CEmb_Frances1", "Speech_0015L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_10_03', 1, , true, 0);
    Subtitle(Localize("P_4_1_1_CEmb_Frances1", "Speech_0016L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_10_04', 0, , true, 0);
    Subtitle(Localize("P_4_1_1_CEmb_Frances1", "Speech_0017L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_10_05', 1, , true, 0);
    Subtitle(Localize("P_4_1_1_CEmb_Frances1", "Speech_0018L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_10_06', 0, , true, 0);
    Close();
    End();
SecondTalk:
    Log("SecondTalk");
    CheckVariables(TalkTwice, PEDOT_Equal, 1, 'End');
    ChangeVariableValue(TalkTwice, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_4_1_1_CEmb_Frances1", "Speech_0009L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_11_01', 1, , true, 0);
    Subtitle(Localize("P_4_1_1_CEmb_Frances1", "Speech_0010L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_11_02', 0, , true, 0);
    Subtitle(Localize("P_4_1_1_CEmb_Frances1", "Speech_0011L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_11_03', 1, , true, 0);
    Close();
    EndConversation();
End:
    End();
}
