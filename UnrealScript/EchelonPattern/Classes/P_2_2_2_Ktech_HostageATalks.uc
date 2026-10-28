//=============================================================================
// P_2_2_2_Ktech_HostageATalks
//=============================================================================
class P_2_2_2_Ktech_HostageATalks extends EPattern;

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
        if (P.name == 'EMercenaryTechnician9')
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
HostageA:
    Log("When you talk to hostages A");
    CheckVariables(FirstTalkDone, PEDOT_Equal, 1, 'HostageABark');
    ChangeVariableValue(FirstTalkDone, 1, PEDVMT_SetTo);
    Goal_Set(1, GOAL_Action, 9, , , , , 'WaitCrAlFd0', false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Subtitle(Localize("P_2_2_2_Ktech_HostageATalks", "Speech_0001L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_34_01', 1, , true, 0);
    Close();
    End();
HostageABark:
    Log("HostageABark");
    Goal_Default(1, GOAL_Wait, 9, , , , , 'WaitCrAlFd0', false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Subtitle(Localize("P_2_2_2_Ktech_HostageATalks", "Speech_0002L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_34_02', 1, , true, 0);
    Close();
    EndConversation();
    End();
}
