//=============================================================================
// P_4_1_1_CEmb_CIAContact
//=============================================================================
class P_4_1_1_CEmb_CIAContact extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S4_1_1Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int TalkOnce;
var int TalkThird;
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
    strOutput = strOutput @ "TalkThird =" @ TalkThird $ "LINE_BREAK" ;
    strOutput = strOutput @ "TalkTwice =" @ TalkTwice $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'ECIABureaucrat0')
            Characters[1] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        TalkOnce = 0;
        TalkThird = 0;
        TalkTwice = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
ConversationWithCIAContact:
    Log("This is the conversation with the CIA contact");
    CheckVariables(TalkOnce, PEDOT_Equal, 1, 'TalkTwo');
    ChangeVariableValue(TalkOnce, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_4_1_1_CEmb_CIAContact", "Speech_0013L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_17_01', 0, , true, 0);
    Subtitle(Localize("P_4_1_1_CEmb_CIAContact", "Speech_0001L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_17_02', 1, , true, 0);
    Goal_Set(1, GOAL_Action, 9, , 'PLAYER', 'PLAYER', , 'GiveStNmBg0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    AddRecon(class 'EReconMap4_1');
    Goal_Set(1, GOAL_Action, 9, , 'PLAYER', 'PLAYER', , 'GiveStNmNt0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    Goal_Set(1, GOAL_Action, 9, , 'PLAYER', 'PLAYER', , 'GiveStNmEd0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    Goal_Default(1, GOAL_Guard, 9, , 'PLAYER', 'PLAYER', , , false, , , , );
    GoalCompleted('4_1_1');
    ChangeVariableValue(V4_1_1ChineseEmbassy(Level.VarObject).GoalAgencyContact, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_4_1_1_CEmb_CIAContact", "Speech_0002L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_17_03', 1, , true, 0);
    Subtitle(Localize("P_4_1_1_CEmb_CIAContact", "Speech_0003L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_17_04', 0, , true, 0);
    Subtitle(Localize("P_4_1_1_CEmb_CIAContact", "Speech_0004L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_17_05', 1, , true, 0);
    Subtitle(Localize("P_4_1_1_CEmb_CIAContact", "Speech_0005L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_17_06', 0, , true, 0);
    Subtitle(Localize("P_4_1_1_CEmb_CIAContact", "Speech_0006L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_17_07', 1, , true, 0);
    Subtitle(Localize("P_4_1_1_CEmb_CIAContact", "Speech_0007L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_17_08', 0, , true, 0);
    Subtitle(Localize("P_4_1_1_CEmb_CIAContact", "Speech_0008L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_17_09', 1, , true, 0);
    AddGoal('4_1_3', "", 10, "", "P_4_1_1_CEmb_CIAContact", "Goal_0022L", "Localization\\P_4_1_1ChineseEmbassy", "P_4_1_1_CEmb_CIAContact", "Goal_0023L", "Localization\\P_4_1_1ChineseEmbassy");
    Subtitle(Localize("P_4_1_1_CEmb_CIAContact", "Speech_0009L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_17_10', 0, , true, 0);
    Subtitle(Localize("P_4_1_1_CEmb_CIAContact", "Speech_0010L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_17_11', 1, , true, 0);
    Close();
    SendPatternEvent('contactonroof', 'Milestone');
    End();
TalkTwo:
    Log("TalkTwo");
    CheckVariables(TalkTwice, PEDOT_Equal, 1, 'TalkThree');
    ChangeVariableValue(TalkTwice, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_4_1_1_CEmb_CIAContact", "Speech_0014L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_17_12', 0, , true, 0);
    Subtitle(Localize("P_4_1_1_CEmb_CIAContact", "Speech_0015L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_17_13', 1, , true, 0);
    Close();
    End();
TalkThree:
    Log("TalkThree");
    CheckVariables(TalkThird, PEDOT_Equal, 1, 'LastTalk');
    ChangeVariableValue(TalkThird, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_4_1_1_CEmb_CIAContact", "Speech_0016L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_17_14', 0, , true, 0);
    Subtitle(Localize("P_4_1_1_CEmb_CIAContact", "Speech_0017L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_17_15', 1, , true, 0);
    Close();
    End();
LastTalk:
    Log("LastTalk");
    JumpRandom('lasttalkone', 0.50, 'lasttalktwo', 1.00, , , , , , );
    End();
lasttalkone:
    Log("lasttalkone");
    Subtitle(Localize("P_4_1_1_CEmb_CIAContact", "Speech_0018L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_17_16', 1, , true, 0);
    Close();
    End();
lasttalktwo:
    Log("lasttalktwo");
    Subtitle(Localize("P_4_1_1_CEmb_CIAContact", "Speech_0019L", "Localization\\P_4_1_1ChineseEmbassy"));
    Talk(Sound'S4_1_1Voice.Play_41_17_17', 1, , true, 0);
    Close();
End:
    End();
}
