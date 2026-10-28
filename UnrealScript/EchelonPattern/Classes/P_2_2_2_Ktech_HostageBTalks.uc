//=============================================================================
// P_2_2_2_Ktech_HostageBTalks
//=============================================================================
class P_2_2_2_Ktech_HostageBTalks extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S2_2_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int FirstTalkDone;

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

    strOutput = strOutput @ "FirstTalkDone =" @ FirstTalkDone $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EMercenaryTechnician2')
            Characters[1] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        FirstTalkDone = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
HostageB:
    Log("When you talk to hostages B");
    CheckVariables(FirstTalkDone, PEDOT_Equal, 1, 'HostageBBark');
    ChangeVariableValue(FirstTalkDone, 1, PEDVMT_SetTo);
    Goal_Set(1, GOAL_Action, 9, , , , , 'PrsoCrAlAA0', false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Subtitle(Localize("P_2_2_2_Ktech_HostageBTalks", "Speech_0002L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_34_05', 1, , true, 0);
    Close();
    End();
HostageBBark:
    Log("HostageBBark");
    Goal_Set(1, GOAL_Action, 9, , , , , 'PrsoCrAlBB0', false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Default(1, GOAL_Wait, 8, , , , , 'WaitCrAlFd0', false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Subtitle(Localize("P_2_2_2_Ktech_HostageBTalks", "Speech_0001L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_34_06', 1, , true, 0);
    Close();
    EndConversation();
    End();
}
