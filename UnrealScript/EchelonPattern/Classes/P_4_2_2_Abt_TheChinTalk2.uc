//=============================================================================
// P_4_2_2_Abt_TheChinTalk2
//=============================================================================
class P_4_2_2_Abt_TheChinTalk2 extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S4_2_2Voice.uax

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
        if (P.name == 'EChineseDignitary0')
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
Chi2:
    Log("");
    JumpRandom('talk1', 0.34, 'talk2', 0.67, 'talk3', 1.00, , , , );
    End();
talk1:
    Log("");
    Subtitle(Localize("P_4_2_2_Abt_TheChinTalk2", "Speech_0001L", "Localization\\P_4_2_2_Abattoir"));
    Talk(Sound'S4_2_2Voice.Play_42_52_04', 1, , true, 0);
    Close();
    End();
talk2:
    Log("");
    Subtitle(Localize("P_4_2_2_Abt_TheChinTalk2", "Speech_0002L", "Localization\\P_4_2_2_Abattoir"));
    Talk(Sound'S4_2_2Voice.Play_42_52_05', 1, , true, 0);
    Close();
    End();
talk3:
    Log("");
    Subtitle(Localize("P_4_2_2_Abt_TheChinTalk2", "Speech_0003L", "Localization\\P_4_2_2_Abattoir"));
    Talk(Sound'S4_2_2Voice.Play_42_52_06', 1, , true, 0);
    Close();
    End();
}
