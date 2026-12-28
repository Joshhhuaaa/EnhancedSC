//=============================================================================
// P_2_2_2_Ktech_HostageRescue
//=============================================================================
class P_2_2_2_Ktech_HostageRescue extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S2_2_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('HostageDied');
            break;
        case AI_UNCONSCIOUS:
            EventJump('HostageDied');
            break;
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
        if (P.name == 'EMercenaryTechnician9')
            Characters[1] = P.controller;
        if (P.name == 'EMercenaryTechnician2')
            Characters[2] = P.controller;
        if (P.name == 'EMercenaryTechnician4')
            Characters[3] = P.controller;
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
WallMineOff:
    Log("Check If Sam Has Disabled the wall mines");
    CheckVariables(V2_2_2_Kalinatek(Level.VarObject).WallMinesOff, PEDOT_Equal, 1, 'HostageRescue');
    Goal_Set(3, GOAL_Wait, 9, , 'PLAYER', , , , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Subtitle(Localize("P_2_2_2_Ktech_HostageRescue", "Speech_0012L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_27_05', 3, , true, 0);
    Close();
    ResetGoals(3);
    End();
HostageRescue:
    Log("If Wall Mines = OFF then start speech");
    CheckVariables(V2_2_2_Kalinatek(Level.VarObject).ConversationA, PEDOT_Equal, 1, 'BarkA');
    ChangeVariableValue(V2_2_2_Kalinatek(Level.VarObject).ConversationA, 1, PEDVMT_SetTo);
    Goal_Default(3, GOAL_Wait, 9, , 'PLAYER', 'PLAYER', , , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Subtitle(Localize("P_2_2_2_Ktech_HostageRescue", "Speech_0001L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_26_01', 0, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_HostageRescue", "Speech_0003L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_26_02', 3, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_HostageRescue", "Speech_0004L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_26_03', 0, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_HostageRescue", "Speech_0005L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_26_04', 3, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_HostageRescue", "Speech_0006L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_26_05', 0, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_HostageRescue", "Speech_0007L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_26_06', 3, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_HostageRescue", "Speech_0008L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_26_07', 0, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_HostageRescue", "Speech_0009L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_26_08', 3, , true, 0);
    Close();
    AddNote("", "P_2_2_2_Ktech_HostageRescue", "Note_0002L", "Localization\\P_2_2_2_Kalinatek");
    ResetGoals(3);
    GoalCompleted('Hostages');
    ChangeVariableValue(V2_2_2_Kalinatek(Level.VarObject).HostagesDone, 1, PEDVMT_SetTo);
    SendPatternEvent('LambertComms', 'DefuseBomb');
    End();
BarkA:
    Log("BarkA");
    CheckVariables(V2_2_2_Kalinatek(Level.VarObject).BarkA, PEDOT_Equal, 1, 'BarkB');
    ChangeVariableValue(V2_2_2_Kalinatek(Level.VarObject).BarkA, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_2_2_2_Ktech_HostageRescue", "Speech_0013L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_27_01', 1, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_HostageRescue", "Speech_0014L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_27_02', 0, , true, 0);
    Close();
    End();
BarkB:
    Log("BarkB");
    CheckVariables(V2_2_2_Kalinatek(Level.VarObject).BarkB, PEDOT_Equal, 1, 'BarkC');
    ChangeVariableValue(V2_2_2_Kalinatek(Level.VarObject).BarkB, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_2_2_2_Ktech_HostageRescue", "Speech_0015L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_27_03', 0, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_HostageRescue", "Speech_0016L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_27_04', 1, , true, 0);
    Close();
    End();
BarkC:
    Log("BarkC");
    Subtitle(Localize("P_2_2_2_Ktech_HostageRescue", "Speech_0017L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_27_06', 1, , true, 0);
    Close();
    End();
HostageDied:
    Log("If an Hostage dies");
    DisableMessages(true, true);
    SendPatternEvent('HostageWallMinesGroup', 'AbortComms');
    Sleep(2);
    SendPatternEvent('LambertComms', 'HostageKilled');
AlreadyStarted:
    End();
ArchivesRoomOpen:
    Log("If the Archives room opens before Sam has rescued the hostages");
    CheckVariables(V2_2_2_Kalinatek(Level.VarObject).WallMinesOff, PEDOT_Equal, 1, 'AlreadyStarted');
    CinCamera(0, 'TechRunsInWallMinesCamera01', 'TechRunsInWallMinesTarget01', );
    Goal_Set(3, GOAL_MoveTo, 9, , , , 'RoomCleanUpNode11', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    End();
}
