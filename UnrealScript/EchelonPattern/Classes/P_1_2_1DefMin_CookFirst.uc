//=============================================================================
// P_1_2_1DefMin_CookFirst
//=============================================================================
class P_1_2_1DefMin_CookFirst extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S1_1_Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Smoking;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('Milestone');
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

    strOutput = strOutput @ "Smoking =" @ Smoking $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'ECook2')
            Characters[1] = P.controller;
        if (P.name == 'ELambert0')
            Characters[2] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        Smoking = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Milestone:
    Log("MilestoneCookFirst");
    CheckVariables(V1_2_1DefenseMinistry(Level.VarObject).CookTwoDead, PEDOT_Equal, 1, 'BothDead');
    ChangeVariableValue(V1_2_1DefenseMinistry(Level.VarObject).CookOneDead, 1, PEDVMT_SetTo);
    Speech(Localize("P_1_2_1DefMin_CookFirst", "Speech_0001L", "Localization\\P_1_2_1DefenseMinistry"), Sound'S1_1_Voice.Play_11_90_01', 2, 0, TR_HEADQUARTER, 0, false);
    Close();
    End();
BothDead:
    Log("BothDeadCookFirst");
    SetProfileDeletion();
    DisableMessages(true, true);
    IgnoreAlarmStage(true);
    PlayerMove(false);
    Speech(Localize("P_1_2_1DefMin_CookFirst", "Speech_0002L", "Localization\\P_1_2_1DefenseMinistry"), Sound'S1_1_Voice.Play_11_90_02', 2, 0, TR_HEADQUARTER, 0, true);
    Close();
    GameOver(false, 2);
    End();
WindowPuffing:
    Log("WindowPuffing");
    CheckVariables(V1_2_1DefenseMinistry(Level.VarObject).InterroDone, PEDOT_Equal, 0, 'End');
    DisableMessages(false, true);
    SendUnrealEvent('WindowVolumePreventsBug');
    SendUnrealEvent('KitchenAeration');
    Goal_Default(1, GOAL_Wait, 1, , 'EFocusPointForFirstCook', 'EFocusPointForFirstCook', 'CookInitialPositionA', '1220cook2', false, , , , );
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'SniperOptMovesHereA', , true, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    CinCamera(0, 'WindowShortCS', 'WindowShortCSFok', );
    Goal_Set(1, GOAL_Guard, 8, , 'CigaretteFocus', 'CigaretteFocus', 'SniperOptMovesHereA', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Sleep(2);
    ResetGoals(1);
    Goal_Set(1, GOAL_Action, 9, , 'CigaretteFocus', 'CigaretteFocus', , 'CiggStNmBg0', false, , , , );
    Goal_Set(1, GOAL_Action, 8, , 'CigaretteFocus', 'CigaretteFocus', , 'CiggStNmPf0', false, , , , );
    Sleep(3);
    CinCamera(1, , , );
    SetExclusivity(false);
    WaitForGoal(1, GOAL_Action, );
    Goal_Set(1, GOAL_Action, 7, , 'CigaretteFocus', 'CigaretteFocus', , 'CiggStNmEd0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'CookInitialPositionA', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    WaitForGoal(1, GOAL_MoveTo, );
    Goal_Set(1, GOAL_Guard, 8, , 'EFocusPointForFirstCook', 'EFocusPointForFirstCook', 'CookInitialPositionA', , false, , , , );
    Sleep(1);
    ResetGoals(1);
    Goal_Default(1, GOAL_Wait, 9, , 'EFocusPointForFirstCook', 'EFocusPointForFirstCook', , 'CookStNmAA0', false, , , , );
    SetExclusivity(false);
    End();
Alerted:
    Log("Alerted");
    ChangeVariableValue(V1_2_1DefenseMinistry(Level.VarObject).CooksAlerted, 1, PEDVMT_SetTo);
    SetExclusivity(false);
End:
    End();
}
