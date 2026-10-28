//=============================================================================
// P_4_3_0_IntroCinematic
//=============================================================================
class P_4_3_0_IntroCinematic extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S4_3_0Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int TriggerConversationOnce;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('SamKilledFrances');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('SamKilledFrances');
            break;
        case AI_UNCONSCIOUS:
            EventJump('SamKilledFrances');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "TriggerConversationOnce =" @ TriggerConversationOnce $ "LINE_BREAK" ;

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
        TriggerConversationOnce = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
IntroCinematicStart:
    Log("IntroStart");
    Subtitle(Localize("P_4_3_0_IntroCinematic", "Speech_0001L", "Localization\\P_4_3_0ChineseEmbassy"));
    Talk(Sound'S4_3_0Voice.Play_43_03_01', 1, , true, 0);
    Subtitle(Localize("P_4_3_0_IntroCinematic", "Speech_0002L", "Localization\\P_4_3_0ChineseEmbassy"));
    Talk(Sound'S4_3_0Voice.Play_43_03_02', 0, , true, 0);
    Subtitle(Localize("P_4_3_0_IntroCinematic", "Speech_0003L", "Localization\\P_4_3_0ChineseEmbassy"));
    Talk(Sound'S4_3_0Voice.Play_43_03_03', 1, , true, 0);
    Close();
    EndConversation();
    End();
SamKilledFrances:
    Log("If Sam Kills Frances");
    DisableMessages(true, true);
    Sleep(2);
    SendPatternEvent('LambertComms', 'GenericFail');
    End();
}
