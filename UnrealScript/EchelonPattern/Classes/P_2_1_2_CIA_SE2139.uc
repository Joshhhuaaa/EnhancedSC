//=============================================================================
// P_2_1_2_CIA_SE2139
//=============================================================================
class P_2_1_2_CIA_SE2139 extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S2_1_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int bdone;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_ALARM_ON_PRIMARY:
            EventJump('ProjAlert');
            break;
        case AI_HEAR_RICOCHET:
            EventJump('ProjAlert');
            break;
        case AI_HEAR_SOMETHING:
            EventJump('ProjAlert');
            break;
        case AI_SEE_CHANGED_ACTOR:
            EventJump('ProjAlert');
            break;
        case AI_SEE_INTERROGATION:
            EventJump('ProjAlert');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('ProjAlert');
            break;
        case AI_SEE_PLAYER_INVESTIGATE:
            EventJump('ProjAlert');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('ProjAlert');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('ProjAlert');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "bdone =" @ bdone $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'ECIABureaucrat42')
            Characters[1] = P.controller;
        if (P.name == 'ECIABureaucrat43')
            Characters[2] = P.controller;
        if (P.name == 'ECIABureaucrat44')
            Characters[3] = P.controller;
        if (P.name == 'ECIAAgent0')
            Characters[4] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        bdone = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Start_SE2139:
    Log("Auditorium conversation starts");
    CheckVariables(bdone, PEDOT_Equal, 1, 'end');
    ChangeVariableValue(bdone, 1, PEDVMT_SetTo);
    Goal_Set(1, GOAL_Action, 9, , , , , 'SignStNmRt0', false, , , , );
    Goal_Set(1, GOAL_Action, 8, , , , , 'TalkStNmBB0', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_SE2139", "Speech_0001L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_39_01', 1, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_SE2139", "Speech_0002L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_39_02', 1, , true, 0);
    Goal_Set(1, GOAL_Action, 7, , , , , 'SignStNmRt0', false, , , , );
    Goal_Set(1, GOAL_Action, 6, , , , , 'TalkStNmAA0', false, , , , );
    Goal_Set(1, GOAL_Action, 5, , , , , 'SignStNmRt0', false, , , , );
    Goal_Set(1, GOAL_Action, 4, , , , , 'TalkStNmBB0', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_SE2139", "Speech_0003L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_39_03', 1, , true, 0);
    ResetGoals(4);
    Goal_Set(4, GOAL_MoveTo, 9, , , , 'ProgGg', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(4, GOAL_Guard, 8, , 'EFocusPoint17', 'EFocusPoint17', 'ProgGg', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    ResetGoals(1);
    Goal_Set(1, GOAL_Action, 9, , , , , 'CellStNmBg0', false, , , , );
    Goal_Default(1, GOAL_Wait, 8, , , , , 'CellStNmBB0', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_SE2139", "Speech_0004L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_39_04', 1, , true, 0);
    ResetGoals(3);
    Goal_Set(3, GOAL_Action, 9, , , , , 'PrsoAsNmFdA', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_SE2139", "Speech_0005L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_39_05', 1, , true, 0);
    Close();
    ResetGoals(1);
    Goal_Set(1, GOAL_Action, 9, , , , , 'CellStNmCC0', false, , , , );
    Goal_Set(1, GOAL_Action, 8, , , , , 'CellStNmAA0', false, , , , );
    Goal_Default(1, GOAL_Wait, 7, , , , , 'CellStNmBB0', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_SE2139", "Speech_0006L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_39_06', 1, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_SE2139", "Speech_0007L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_39_07', 1, , true, 0);
    Close();
    ResetGoals(3);
    Goal_Set(3, GOAL_Action, 9, , , , , 'WaitAsNmBgB', false, -1, , , );
    Goal_Set(3, GOAL_Action, 8, , , , , 'SittAsAlUp0', false, , , , );
    Goal_Set(3, GOAL_MoveTo, 7, , , , 'PathNode6', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(3, GOAL_MoveTo, 6, , , , 'PathNode33', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(3, GOAL_MoveTo, 5, , , , 'PathNode5', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(3, GOAL_MoveTo, 4, , 'EFocusPoint16', , 'PathNode117', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(3, GOAL_Wait, 4, , 'EFocusPoint16', , 'PathNode117', 'LeanStNmAA0', false, , , , );
    Sleep(1);
    ResetGoals(2);
    Goal_Set(2, GOAL_Action, 9, , , , , 'SittAsNmUp0', false, , , , );
    Goal_Set(2, GOAL_MoveTo, 8, , , , 'PathNode31', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(2, GOAL_MoveTo, 7, , , , 'PathNode34', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(2, GOAL_MoveTo, 6, , 'EFocusPoint15', , 'PathNode118', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(2, GOAL_Wait, 5, , 'EFocusPoint15', , 'PathNode118', 'LstnStNmAA0', false, , , , );
    End();
ProjAlert:
    Log("ProjAlert");
    Close();
    DisableMessages(true, true);
end:
    End();
}
