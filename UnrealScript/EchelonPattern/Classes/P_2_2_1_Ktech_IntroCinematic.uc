//=============================================================================
// P_2_2_1_Ktech_IntroCinematic
//=============================================================================
class P_2_2_1_Ktech_IntroCinematic extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S2_2_1Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int PlayIntroOnce;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('SamKilledWilkes');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('SamKilledWilkes');
            break;
        case AI_UNCONSCIOUS:
            EventJump('SamKilledWilkes');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "PlayIntroOnce =" @ PlayIntroOnce $ "LINE_BREAK" ;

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
        if (P.name == 'ELambert0')
            Characters[2] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        PlayIntroOnce = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
IntroConversation:
    Log("IntroConversation");
    CheckVariables(PlayIntroOnce, PEDOT_Equal, 1, 'DontPlayIntro');
    Subtitle(Localize("P_2_2_1_Ktech_IntroCinematic", "Speech_0014L", "Localization\\P_2_2_1_Kalinatek"));
    Talk(Sound'S2_2_1Voice.Play_22_02_01', 1, , true, 0);
    Subtitle(Localize("P_2_2_1_Ktech_IntroCinematic", "Speech_0015L", "Localization\\P_2_2_1_Kalinatek"));
    Talk(Sound'S2_2_1Voice.Play_22_02_02', 0, , true, 0);
    Subtitle(Localize("P_2_2_1_Ktech_IntroCinematic", "Speech_0016L", "Localization\\P_2_2_1_Kalinatek"));
    Talk(Sound'S2_2_1Voice.Play_22_02_03', 1, , true, 0);
    Subtitle(Localize("P_2_2_1_Ktech_IntroCinematic", "Speech_0017L", "Localization\\P_2_2_1_Kalinatek"));
    Talk(Sound'S2_2_1Voice.Play_22_02_04', 0, , true, 0);
    Close();
    ChangeVariableValue(PlayIntroOnce, 1, PEDVMT_SetTo);
    EndConversation(); // Joshua - EndConversation added to remove the NPC conversation interaction
WilkesTeleport:
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'WilkesLeavingTeleport', , true, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    WaitForGoal(1, GOAL_MoveTo, );
    CheckIfIsDead(1, 'DontPlayIntro'); // Joshua - Don't teleport Wilkes if he's dead
    CheckIfIsUnconscious(1, 'DontPlayIntro'); // Joshua - Don't teleport Wilkes if he's unconscious
    Teleport(1, 'WilkesTeleport');
    SendUnrealEvent('WilkesAI');
    End();
DontPlayIntro:
    End();
SamKilledWilkes:
    Log("If Sam Kills Wilkes");
    DisableMessages(true, true);
    SendPatternEvent('LambertComms', 'WilkesDied');
    End();
}
