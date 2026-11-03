//=============================================================================
// P_2_1_0_CIA_Shaken
//=============================================================================
class P_2_1_0_CIA_Shaken extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S2_1_0Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Alert;
var int PlayerIn;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_ALARM_ON_PRIMARY:
            EventJump('Alerted');
            break;
        case AI_DEAD:
            EventJump('Alerted');
            break;
        case AI_GRABBED:
            EventJump('Alerted');
            break;
        case AI_HEAR_RICOCHET:
            EventJump('Alerted');
            break;
        case AI_HEAR_SOMETHING:
            EventJump('Alerted');
            break;
        case AI_SEE_CHANGED_ACTOR:
            EventJump('Alerted');
            break;
        case AI_SEE_INTERROGATION:
            EventJump('Alerted');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('Alerted');
            break;
        case AI_SEE_PLAYER_INVESTIGATE:
            EventJump('Alerted');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('Alerted');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('Alerted');
            break;
        case AI_UNCONSCIOUS:
            EventJump('Alerted');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "Alert =" @ Alert $ "LINE_BREAK" ;
    strOutput = strOutput @ "PlayerIn =" @ PlayerIn $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'ECIAAgent0')
            Characters[1] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        Alert = 0;
        PlayerIn = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Start:
    Log("Start Crisi_Shaken scripted event");
    Goal_Set(1, GOAL_Wait, 9, , , , , 'CellStNmBB0', false, , , , );
    Goal_Default(1, GOAL_Patrol, 1, , , , 'PatrDuoTwoA', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Subtitle(Localize("P_2_1_0_CIA_Shaken", "Speech_0001L", "Localization\\P_2_1_0CIA"));
    Talk(Sound'S2_1_0Voice.Play_21_07_01', 1, , true, 0);
    Close();
    Sleep(2);
    Subtitle(Localize("P_2_1_0_CIA_Shaken", "Speech_0003L", "Localization\\P_2_1_0CIA"));
    Talk(Sound'S2_1_0Voice.Play_21_07_03', 1, , false, 0);
    Close();
    Sleep(2);
    Subtitle(Localize("P_2_1_0_CIA_Shaken", "Speech_0007L", "Localization\\P_2_1_0CIA"));
    Talk(Sound'S2_1_0Voice.Play_21_07_05', 1, , true, 0);
    Close();
    Sleep(3);
    Goal_Set(1, GOAL_Action, 9, , , , , 'CellStNmAA0', false, , , , );
    Subtitle(Localize("P_2_1_0_CIA_Shaken", "Speech_0009L", "Localization\\P_2_1_0CIA"));
    Talk(Sound'S2_1_0Voice.Play_21_07_07', 1, , true, 0);
    Close();
    Sleep(2);
    Subtitle(Localize("P_2_1_0_CIA_Shaken", "Speech_0011L", "Localization\\P_2_1_0CIA"));
    Talk(Sound'S2_1_0Voice.Play_21_07_09', 1, , true, 0);
    Close();
    ResetGoals(1);
    Goal_Set(1, GOAL_InteractWith, 9, , , , 'EElevatorButton7', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(1, GOAL_InteractWith, );
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'PathNode275', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(1, GOAL_MoveTo, 8, , 'EFocusPoint49', 'EFocusPoint49', 'PathNode283', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(1, GOAL_Guard, 7, , 'EFocusPoint49', 'EFocusPoint49', 'PathNode283', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Sleep(1);
    SendUnrealEvent('EElevatorButton4');
    End();
TelElevGuy:
    Log("TelElevGuy");
    CheckVariables(Alert, PEDOT_Equal, 1, 'TestPlayer');
TelNPC:
    Teleport(1, 'TelHereA');
    KillNPC(1, true, false);
    End();
TestPlayer:
    Log("Testing to see if the player is in the elevator...");
    CheckVariables(PlayerIn, PEDOT_Equal, 0, 'TelNPC');
    End();
Alerted:
    Log("Alerted");
    Close();
    ChangeVariableValue(Alert, 1, PEDVMT_SetTo);
    SetExclusivity(false);
    End();
End:
    Log("End");
    End();
PlayerIn:
    Log("Player is in the elevator");
    ChangeVariableValue(PlayerIn, 1, PEDVMT_SetTo);
    End();
PlayerOut:
    Log("Player is out of the elevator.");
    ChangeVariableValue(PlayerIn, 0, PEDVMT_SetTo);
    End();
}
