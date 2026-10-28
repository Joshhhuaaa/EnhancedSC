//=============================================================================
// P_2_2_2_Ktech_TechDyingBonus
//=============================================================================
class P_2_2_2_Ktech_TechDyingBonus extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S2_2_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int killingNPC;
var int techdead;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_TAKE_DAMAGE:
            EventJump('TechGotKilled');
            break;
        case AI_UNCONSCIOUS:
            EventJump('TechGotKilled');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "killingNPC =" @ killingNPC $ "LINE_BREAK" ;
    strOutput = strOutput @ "techdead =" @ techdead $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EMercenaryTechnician7')
            Characters[1] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        killingNPC = 0;
        techdead = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
TechDyingBonus:
    Log("If Sam interacts with the NPC, the conversation starts");
    CheckVariables(V2_2_2_Kalinatek(Level.VarObject).TechDyingFirstConversation, PEDOT_Equal, 1, 'TechRevived');
    Jump('FirstConversation');
FirstConversation:
    Log("FirstConversation");
    ChangeVariableValue(V2_2_2_Kalinatek(Level.VarObject).TechDyingFirstConversation, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_2_2_2_Ktech_TechDyingBonus", "Speech_0001L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_30_01', 0, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_TechDyingBonus", "Speech_0002L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_30_02', 1, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_TechDyingBonus", "Speech_0003L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_30_03', 0, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_TechDyingBonus", "Speech_0004L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_30_04', 1, , true, 0);
    Close();
    EndConversation();
    Goal_Set(1, GOAL_Action, 9, , , , , 'TalkDnAlEd0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    SendPatternEvent('TechDyingBonus', 'Disable');
    KillNPC(1, true, false);
    End();
TechRevived:
    Log("TechRevived");
    Subtitle(Localize("P_2_2_2_Ktech_TechDyingBonus", "Speech_0006L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_31_01', 1, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_TechDyingBonus", "Speech_0007L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_31_02', 0, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_TechDyingBonus", "Speech_0008L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_31_03', 1, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_TechDyingBonus", "Speech_0009L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_31_04', 0, , true, 0);
    AddNote("", "P_2_2_2_Ktech_TechDyingBonus", "Note_0015L", "Localization\\P_2_2_2_Kalinatek");
    Subtitle(Localize("P_2_2_2_Ktech_TechDyingBonus", "Speech_0010L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_31_05', 1, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_TechDyingBonus", "Speech_0012L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_31_06', 0, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_TechDyingBonus", "Speech_0014L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_31_07', 1, , true, 0);
    Close();
    EndConversation();
    ResetGoals(1);
    Goal_Set(1, GOAL_Action, 9, , , , , 'TalkDnAlEd0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    SendPatternEvent('TechDyingBonus', 'Disable');
    KillNPC(1, false, false);
    End();
TechGotKilled:
    Log("TechGotKilled");
    DisableMessages(true, true);
    ResetGoals(1);
    Goal_Set(1, GOAL_Action, 9, , , , , 'TalkDnAlEd0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    KillNPC(1, false, false);
DoNothing:
    End();
Disable:
    Log("Disable Messages");
    DisableMessages(true, false);
    End();
}
