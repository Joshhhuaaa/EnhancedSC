//=============================================================================
// P_1_1_1_Tbilisi_Gurgenidze
//=============================================================================
class P_1_1_1_Tbilisi_Gurgenidze extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S1_1_0Voice.uax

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
        if (P.name == 'EBaxter0')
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
    Log("This is Gurgenidze's conversation pattern.");
    GoalCompleted('CONTACT');
    ChangeVariableValue(V1_1_0Tbilisi(Level.VarObject).GoalContact, 1, PEDVMT_SetTo);
    ChangeVariableValue(V1_1_0Tbilisi(Level.VarObject).GurgCanDie, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_1_1_1_Tbilisi_Gurgenidze", "Speech_0001L", "Localization\\P_1_1_0Tbilisi"));
    Talk(Sound'S1_1_0Voice.Play_11_09_01', 0, , true, 0);
    Goal_Default(1, GOAL_Wait, 1, , 'PLAYER', , 'ContactEnd', 'TalkDnAlNt0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Subtitle(Localize("P_1_1_1_Tbilisi_Gurgenidze", "Speech_0002L", "Localization\\P_1_1_0Tbilisi"));
    Talk(Sound'S1_1_0Voice.Play_11_09_02', 1, , true, 0);
    Subtitle(Localize("P_1_1_1_Tbilisi_Gurgenidze", "Speech_0003L", "Localization\\P_1_1_0Tbilisi"));
    Talk(Sound'S1_1_0Voice.Play_11_09_03', 0, , true, 0);
    Subtitle(Localize("P_1_1_1_Tbilisi_Gurgenidze", "Speech_0004L", "Localization\\P_1_1_0Tbilisi"));
    Talk(Sound'S1_1_0Voice.Play_11_09_04', 1, , true, 0);
    Subtitle(Localize("P_1_1_1_Tbilisi_Gurgenidze", "Speech_0005L", "Localization\\P_1_1_0Tbilisi"));
    Talk(Sound'S1_1_0Voice.Play_11_09_05', 0, , true, 0);
    Subtitle(Localize("P_1_1_1_Tbilisi_Gurgenidze", "Speech_0006L", "Localization\\P_1_1_0Tbilisi"));
    Talk(Sound'S1_1_0Voice.Play_11_09_06', 1, , true, 0);
    Subtitle(Localize("P_1_1_1_Tbilisi_Gurgenidze", "Speech_0007L", "Localization\\P_1_1_0Tbilisi"));
    Talk(Sound'S1_1_0Voice.Play_11_09_07', 0, , true, 0);
    Subtitle(Localize("P_1_1_1_Tbilisi_Gurgenidze", "Speech_0008L", "Localization\\P_1_1_0Tbilisi"));
    Talk(Sound'S1_1_0Voice.Play_11_09_08', 1, , true, 0);
    AddGoal('BLACKBOX', "", 7, "", "P_1_1_1_Tbilisi_Gurgenidze", "Goal_0012L", "Localization\\P_1_1_0Tbilisi", "P_1_1_1_Tbilisi_Gurgenidze", "Goal_0013L", "Localization\\P_1_1_0Tbilisi");
    AddNote("", "P_1_1_1_Tbilisi_Gurgenidze", "Note_0009L", "Localization\\P_1_1_0Tbilisi");
    Subtitle(Localize("P_1_1_1_Tbilisi_Gurgenidze", "Speech_0010L", "Localization\\P_1_1_0Tbilisi"));
    Talk(Sound'S1_1_0Voice.Play_11_09_09', 0, , true, 0);
    Subtitle(Localize("P_1_1_1_Tbilisi_Gurgenidze", "Speech_0011L", "Localization\\P_1_1_0Tbilisi"));
    Talk(Sound'S1_1_0Voice.Play_11_09_10', 1, , true, 0);
    ChangeVariableValue(V1_1_0Tbilisi(Level.VarObject).GurgCanDie, 1, PEDVMT_SetTo);
    KillNPC(1, false, false);
    Close();
    EndConversation();
    End();
DoNothing:
    Log("Doing nothing");
    End();
}
