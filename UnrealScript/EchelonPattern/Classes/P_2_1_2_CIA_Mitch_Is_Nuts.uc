//=============================================================================
// P_2_1_2_CIA_Mitch_Is_Nuts
//=============================================================================
class P_2_1_2_CIA_Mitch_Is_Nuts extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S2_1_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int coladone;
var int pass1;
var int pass2;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_ALARM_ON_PRIMARY:
            EventJump('WentHiding');
            break;
        case AI_DEAD:
            EventJump('Grab');
            break;
        case AI_GRABBED:
            EventJump('Grab');
            break;
        case AI_HEAR_RICOCHET:
            EventJump('WentHiding');
            break;
        case AI_SEE_INTERROGATION:
            EventJump('WentHiding');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('WentHiding');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('WentHiding');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('WentHiding');
            break;
        case AI_UNCONSCIOUS:
            EventJump('Grab');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "coladone =" @ coladone $ "LINE_BREAK" ;
    strOutput = strOutput @ "pass1 =" @ pass1 $ "LINE_BREAK" ;
    strOutput = strOutput @ "pass2 =" @ pass2 $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EMitch7')
        {
            Characters[1] = P.controller;
            EAIController(Characters[1]).bAllowKnockout = true;
        }
        if (P.name == 'ECIABureaucrat45')
            Characters[2] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        coladone = 0;
        pass1 = 0;
        pass2 = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
start2125:
    Log("Mitch gets up and walks to printer.");
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'EMitch_0', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(1, GOAL_Patrol, 8, , , , 'EMitch_0', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
mitch_no_move:
    End();
ChatStart:
    Log("Don and Mitch start to chit-chat");
    CheckVariables(V2_1_2CIA(Level.VarObject).MichWentHiding, PEDOT_Equal, 1, 'JumpFin');
    ResetGoals(1);
    Goal_Default(1, GOAL_Patrol, 1, , , , 'Mitch_two_0', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 9, , 'donwait', 'donwait', 'PathNode18', , true, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(1, GOAL_Action, 8, , 'donwait', 'donwait', , 'TalkStNmCC0', false, , , , );
    Goal_Default(1, GOAL_Wait, 7, , , , 'donwait', 'LstnStNmBB0', false, , , , );
    ResetGoals(2);
    Goal_Set(2, GOAL_MoveTo, 9, , 'PathNode18', , 'donwait', , true, , , , );
    Goal_Default(2, GOAL_Wait, 8, , 'EMitch7', 'EMitch7', 'donwait', 'TalkStNmAAC', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_Mitch_Is_Nuts", "Speech_0013L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_40_01', 1, , true, 0);
    ResetGoals(2);
    Goal_Set(2, GOAL_Action, 9, , 'EMitch7', 'EMitch7', , 'SpilStNmNtC', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_Mitch_Is_Nuts", "Speech_0014L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_40_02', 2, , true, 0);
    ResetGoals(1);
    Goal_Set(1, GOAL_Action, 9, , 'donwait', 'donwait', , 'TalkStNmCC0', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_Mitch_Is_Nuts", "Speech_0015L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_40_03', 1, , true, 0);
    ResetGoals(2);
    Goal_Set(2, GOAL_Action, 9, , 'EMitch7', 'EMitch7', , 'TalkStNmBBC', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_Mitch_Is_Nuts", "Speech_0016L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_40_04', 2, , true, 0);
    ResetGoals(1);
    Goal_Set(1, GOAL_Action, 9, , 'donwait', 'donwait', , 'TalkStNmCC0', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_Mitch_Is_Nuts", "Speech_0017L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_40_05', 1, , true, 0);
    ResetGoals(2);
    Goal_Set(2, GOAL_Action, 9, , 'EMitch7', 'EMitch7', , 'TalkStNmBBC', false, , , , );
    Goal_Set(2, GOAL_Action, 8, , 'EMitch7', 'EMitch7', , 'SpilStNmNtC', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_Mitch_Is_Nuts", "Speech_0018L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_40_06', 2, , true, 0);
    ResetGoals(1);
    Goal_Set(1, GOAL_Action, 9, , 'donwait', 'donwait', , 'TalkStNmBB0', false, , , , );
    ResetGoals(2);
    Goal_Set(2, GOAL_Action, 9, , 'EMitch7', 'EMitch7', , 'DrnkStNmUpC', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_Mitch_Is_Nuts", "Speech_0019L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_40_07', 1, , true, 0);
    ResetGoals(2);
    Goal_Set(2, GOAL_Action, 9, , 'EMitch7', 'EMitch7', , 'TalkStNmBBC', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_Mitch_Is_Nuts", "Speech_0020L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_40_08', 2, , true, 0);
    ResetGoals(1);
    Goal_Set(1, GOAL_Action, 9, , 'donwait', 'donwait', , 'LstnStNmBB0', false, , , , );
    Goal_Set(1, GOAL_Action, 8, , 'donwait', 'donwait', , 'LstnStNmBB0', false, , , , );
    Goal_Set(1, GOAL_Action, 7, , 'donwait', 'donwait', , 'TalkStNmBB0', false, , , , );
    ResetGoals(2);
    Goal_Set(2, GOAL_Action, 9, , 'EMitch7', 'EMitch7', , 'DrnkStNmUpC', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_Mitch_Is_Nuts", "Speech_0021L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_40_09', 1, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_Mitch_Is_Nuts", "Speech_0022L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_40_10', 2, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_Mitch_Is_Nuts", "Speech_0023L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_40_11', 1, , true, 0);
    ResetGoals(2);
    Goal_Set(2, GOAL_Action, 9, , 'EMitch7', 'EMitch7', , 'SpilStNmNtC', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_Mitch_Is_Nuts", "Speech_0024L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_40_12', 2, , true, 0);
    Close();
    ResetGoals(1);
    Goal_Default(1, GOAL_Patrol, 9, , , , 'Mitch_two_0', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Sleep(3);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'ToiletPAtrolH', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(2, GOAL_MoveTo, 8, , , , 'BookLookA', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(2, GOAL_Wait, 7, , , , 'EFocusPointBooks', , false, , , , );
    End();
Grab:
    Log("");
    CheckIfIsDead(1, 'DoughKilled');
    CheckIfGrabbed(1, 'GrabContinue');
    CheckIfIsUnconscious(1, 'GrabContinue');
    End();
GrabContinue:
    Log("GrabContinue");
    ChangeVariableValue(V2_1_2CIA(Level.VarObject).MichWentHiding, 1, PEDVMT_SetTo);
    CheckVariables(pass2, PEDOT_Equal, 1, 'JumpFin');
    ChangeVariableValue(pass2, 1, PEDVMT_SetTo);
    SendPatternEvent('Comms', 'MitchKO');
    End();
JumpFin:
    Log("");
    End();
ColaWait:
    Log("");
    CheckVariables(V2_1_2CIA(Level.VarObject).MichWentHiding, PEDOT_Equal, 1, 'JumpFin');
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'PathNode120', , false, , , , );
    Goal_Set(1, GOAL_MoveTo, 8, , , , 'PathNode119', , false, , , , );
    Goal_Set(1, GOAL_Action, 7, , , , , 'DispStNmBg0', false, , , , );
    Goal_Set(1, GOAL_Action, 6, , , , , 'DispStNmOn0', false, , , , );
    Goal_Set(1, GOAL_Action, 5, , , , , 'DispStNmEd0', false, , , , );
    Goal_Set(1, GOAL_Action, 4, , , , , 'DispStNmAA0', false, , , , );
    Goal_Default(1, GOAL_Wait, 3, , , , , 'DispStNmBB0', false, , , , );
    End();
ColaAction:
    Log("ColaAction");
    CheckVariables(V2_1_2CIA(Level.VarObject).MichWentHiding, PEDOT_Equal, 1, 'JumpFin');
    CheckVariables(V2_1_2CIA(Level.VarObject).mitchcomp, PEDOT_Equal, 0, 'JumpFin');
    CheckVariables(coladone, PEDOT_Equal, 1, 'JumpFin');
    ChangeVariableValue(coladone, 1, PEDVMT_SetTo);
    SendUnrealEvent('DeleteVolumeCola');
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'EMitch_800', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(1, GOAL_Patrol, 8, , , , 'EMitch_800', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
WentHiding:
    Log("WentHiding");
    CheckVariables(V2_1_2CIA(Level.VarObject).MichWentHiding, PEDOT_Equal, 1, 'JumpFin');
    ChangeVariableValue(V2_1_2CIA(Level.VarObject).MichWentHiding, 1, PEDVMT_SetTo);
    End();
DoughKilled:
    Log("DoughKilled");
    SendPatternEvent('Comms', 'FromWilkesAndBaxterKO');
    End();
InSmokingZone:
    Log("InSmokingZone");
    ChangeVariableValue(V2_1_2CIA(Level.VarObject).MitchReachSmoke, 1, PEDVMT_SetTo);
    End();
EarlyFudge:
    Log("EarlyFudge");
    CheckVariables(V2_1_2CIA(Level.VarObject).MichWentHiding, PEDOT_Equal, 0, 'JumpFin');
    ePawn(Characters[1].Pawn).Bark_Type = BARK_BegForLife;
    Talk(ePawn(Characters[1].Pawn).Sounds_Barks, 1, 0, false);
    SendPatternEvent('EGroupAI2', 'FromEarlyFudge');
    SendPatternEvent('StorageGroup', 'AlsoFromEarlyFudge');
    End();
}
