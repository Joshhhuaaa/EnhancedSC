//=============================================================================
// P_4_2_1_Abt_Lvl1Room2
//=============================================================================
class P_4_2_1_Abt_Lvl1Room2 extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S4_2_1Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int pass1;
var int pass2;
var int Pass3;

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

    strOutput = strOutput @ "pass1 =" @ pass1 $ "LINE_BREAK" ;
    strOutput = strOutput @ "pass2 =" @ pass2 $ "LINE_BREAK" ;
    strOutput = strOutput @ "Pass3 =" @ Pass3 $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'spetsnaz12')
            Characters[1] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        pass1 = 0;
        pass2 = 0;
        Pass3 = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Start:
    Log("");
    CheckIfGrabbed(1, 'Talk1');
    End();
Talk1:
    Log("");
    CheckVariables(pass1, PEDOT_Equal, 1, 'Talk1b');
    ChangeVariableValue(pass1, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_4_2_1_Abt_Lvl1Room2", "Speech_0001L", "Localization\\P_4_2_1_Abattoir"));
    Talk(Sound'S4_2_1Voice.Play_42_25_01', 1, , true, 0);
    Subtitle(Localize("P_4_2_1_Abt_Lvl1Room2", "Speech_0002L", "Localization\\P_4_2_1_Abattoir"));
    Talk(Sound'S4_2_1Voice.Play_42_25_02', 0, , true, 0);
    Subtitle(Localize("P_4_2_1_Abt_Lvl1Room2", "Speech_0003L", "Localization\\P_4_2_1_Abattoir"));
    Talk(Sound'S4_2_1Voice.Play_42_25_03', 1, , true, 0);
    Subtitle(Localize("P_4_2_1_Abt_Lvl1Room2", "Speech_0004L", "Localization\\P_4_2_1_Abattoir"));
    Talk(Sound'S4_2_1Voice.Play_42_25_04', 0, , true, 0);
    Subtitle(Localize("P_4_2_1_Abt_Lvl1Room2", "Speech_0005L", "Localization\\P_4_2_1_Abattoir"));
    Talk(Sound'S4_2_1Voice.Play_42_25_05', 1, , true, 0);
    Subtitle(Localize("P_4_2_1_Abt_Lvl1Room2", "Speech_0006L", "Localization\\P_4_2_1_Abattoir"));
    Talk(Sound'S4_2_1Voice.Play_42_25_06', 0, , true, 0);
    Subtitle(Localize("P_4_2_1_Abt_Lvl1Room2", "Speech_0007L", "Localization\\P_4_2_1_Abattoir"));
    Talk(Sound'S4_2_1Voice.Play_42_25_07', 1, , true, 0);
    Close();
    End();
Talk1b:
    Log("");
    CheckVariables(pass2, PEDOT_Equal, 1, 'Talk2');
    ChangeVariableValue(pass2, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_4_2_1_Abt_Lvl1Room2", "Speech_0009L", "Localization\\P_4_2_1_Abattoir"));
    Talk(Sound'S4_2_1Voice.Play_42_25_08', 0, , true, 0);
    Subtitle(Localize("P_4_2_1_Abt_Lvl1Room2", "Speech_0010L", "Localization\\P_4_2_1_Abattoir"));
    Talk(Sound'S4_2_1Voice.Play_42_25_09', 1, , true, 0);
    Subtitle(Localize("P_4_2_1_Abt_Lvl1Room2", "Speech_0011L", "Localization\\P_4_2_1_Abattoir"));
    Talk(Sound'S4_2_1Voice.Play_42_25_10', 0, , true, 0);
    Subtitle(Localize("P_4_2_1_Abt_Lvl1Room2", "Speech_0012L", "Localization\\P_4_2_1_Abattoir"));
    Talk(Sound'S4_2_1Voice.Play_42_25_11', 1, , true, 0);
    Close();
    End();
Talk2:
    Log("");
    CheckVariables(Pass3, PEDOT_Equal, 1, 'JumpFin');
    ChangeVariableValue(Pass3, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_4_2_1_Abt_Lvl1Room2", "Speech_0008L", "Localization\\P_4_2_1_Abattoir"));
    Talk(Sound'S4_2_1Voice.Play_42_25_12', 1, , true, 0);
    Close();
    EndConversation();
    End();
}
