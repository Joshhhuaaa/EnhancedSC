//=============================================================================
// P_4_3_2_FeirongInterro
//=============================================================================
class P_4_3_2_FeirongInterro extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S4_3_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Once;
var int Twice;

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

    strOutput = strOutput @ "Once =" @ Once $ "LINE_BREAK" ;
    strOutput = strOutput @ "Twice =" @ Twice $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EFeirong0')
            Characters[1] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        Once = 0;
        Twice = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
FeirongIntelA:
    Log("FeirongIntelA");
    CheckVariables(Once, PEDOT_Equal, 1, 'FeirongIntelB');
    ChangeVariableValue(Once, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_4_3_2_FeirongInterro", "Speech_0001L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_46_01', 0, , true, 0);
    Subtitle(Localize("P_4_3_2_FeirongInterro", "Speech_0002L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_46_02', 1, , true, 0);
    Subtitle(Localize("P_4_3_2_FeirongInterro", "Speech_0003L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_46_03', 0, , true, 0);
    Subtitle(Localize("P_4_3_2_FeirongInterro", "Speech_0004L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_46_04', 1, , true, 0);
    Subtitle(Localize("P_4_3_2_FeirongInterro", "Speech_0005L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_46_05', 0, , true, 0);
    Close();
    End();
FeirongIntelB:
    Log("FeirongIntelB");
    CheckVariables(Twice, PEDOT_Equal, 1, 'RandomCalisse');
    ChangeVariableValue(Twice, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_4_3_2_FeirongInterro", "Speech_0006L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_46_06', 0, , true, 0);
    Subtitle(Localize("P_4_3_2_FeirongInterro", "Speech_0007L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_46_07', 1, , true, 0);
    Subtitle(Localize("P_4_3_2_FeirongInterro", "Speech_0008L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_46_08', 0, , true, 0);
    Subtitle(Localize("P_4_3_2_FeirongInterro", "Speech_0009L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_46_09', 1, , true, 0);
    Close();
    End();
RandomCalisse:
    Log("RandomCalisse");
    Log("These two RED commands should solve PC Bug 377. If it doesn't, talk to Clint");
    EndConversation();
    JumpRandom('FeirongIntelC', 0.50, 'FeirongIntelD', 1.00, , , , , , );
    End();
FeirongIntelC:
    Log("FeirongIntelC");
    Subtitle(Localize("P_4_3_2_FeirongInterro", "Speech_0010L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_46_10', 1, , true, 0);
    Close();
    End();
FeirongIntelD:
    Log("FeirongIntelD");
    Subtitle(Localize("P_4_3_2_FeirongInterro", "Speech_0011L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_46_11', 1, , true, 0);
    Close();
    End();
}
