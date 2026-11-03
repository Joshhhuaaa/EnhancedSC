//=============================================================================
// P_5_2_NikoInterro
//=============================================================================
class P_5_2_NikoInterro extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S5_1_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int TOne;
var int TThree;
var int TTwo;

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

    strOutput = strOutput @ "TOne =" @ TOne $ "LINE_BREAK" ;
    strOutput = strOutput @ "TThree =" @ TThree $ "LINE_BREAK" ;
    strOutput = strOutput @ "TTwo =" @ TTwo $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'ENikoladze1')
            Characters[1] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        TOne = 0;
        TThree = 0;
        TTwo = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Milestone:
    Log("Milestone");
    CheckIfGrabbed(1, 'Talk');
    End();
Talk:
    Log("Talk");
    CheckVariables(TOne, PEDOT_Equal, 1, 'Talk2');
    Subtitle(Localize("P_5_2_NikoInterro", "Speech_0001L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_52_01', 0, , true, 0);
    Sleep(0.10);
    Subtitle(Localize("P_5_2_NikoInterro", "Speech_0002L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_52_02', 1, , true, 0);
    Sleep(0.10);
    Subtitle(Localize("P_5_2_NikoInterro", "Speech_0003L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_52_03', 0, , true, 0);
    Sleep(0.10);
    Subtitle(Localize("P_5_2_NikoInterro", "Speech_0004L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_52_04', 1, , true, 0);
    Sleep(0.10);
    Close();
    ChangeVariableValue(TOne, 1, PEDVMT_SetTo);
    End();
Talk2:
    Log("Talk2");
    CheckVariables(TTwo, PEDOT_Equal, 1, 'Talk3');
    Subtitle(Localize("P_5_2_NikoInterro", "Speech_0005L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_52_05', 0, , true, 0);
    Subtitle(Localize("P_5_2_NikoInterro", "Speech_0006L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_52_06', 1, , true, 0);
    Subtitle(Localize("P_5_2_NikoInterro", "Speech_0007L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_52_07', 0, , true, 0);
    Subtitle(Localize("P_5_2_NikoInterro", "Speech_0008L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_52_08', 1, , true, 0);
    Close();
    ChangeVariableValue(TTwo, 1, PEDVMT_SetTo);
    End();
Talk3:
    Log("Talk3");
    Subtitle(Localize("P_5_2_NikoInterro", "Speech_0009L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_52_09', 0, , true, 0);
    Subtitle(Localize("P_5_2_NikoInterro", "Speech_0010L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_52_10', 1, , true, 0);
    Close();
    EndConversation();
End:
    End();
}
