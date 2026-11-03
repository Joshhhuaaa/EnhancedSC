//=============================================================================
// P_2_1_2_CIA_EndingP2
//=============================================================================
class P_2_1_2_CIA_EndingP2 extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S2_1_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int HearAlerted;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('ShootAt');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('ShootAt');
            break;
        case AI_UNCONSCIOUS:
            EventJump('ShootAt');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "HearAlerted =" @ HearAlerted $ "LINE_BREAK" ;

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
        if (P.name == 'EBaxter2')
            Characters[2] = P.controller;
        if (P.name == 'ECIASecurity14')
        {
            Characters[3] = P.controller;
            EAIController(Characters[3]).bAllowKnockout = true;
        }
    }

    if (!bInit)
    {
        bInit = true;
        HearAlerted = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
PlayDum:
    Log("PlayDum");
    ResetGroupGoals();
    Goal_Default(1, GOAL_Wait, 9, , , , , , false, , , , );
    Goal_Default(2, GOAL_Wait, 9, , , , , , false, , , , );
    End();
ShootAt:
    Log("ShootAt");
    Close();
    SendPatternEvent('Comms', 'FromWilkesAndBaxterKO');
    SetExclusivity(false);
    ResetGoals(1);
    ResetGoals(2);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'baxterpanikA', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(2, GOAL_Guard, 8, , , , 'baxterpanikA', , false, , , , );
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'wilkespanikA', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(1, GOAL_Guard, 8, , , , 'wilkespanikA', , false, , , , );
    End();
SamThere:
    Log("SamThere");
    CheckVariables(V2_1_2CIA(Level.VarObject).CopOut, PEDOT_Equal, 0, 'JumpFin');
CopGrabbed:
    Log("CopGrabbed");
    CheckVariables(V2_1_2CIA(Level.VarObject).WelcomeDone, PEDOT_Equal, 1, 'JumpFin');
    ChangeVariableValue(V2_1_2CIA(Level.VarObject).WelcomeDone, 1, PEDVMT_SetTo);
    CheckVariables(V2_1_2CIA(Level.VarObject).MitchThere, PEDOT_Equal, 1, 'with');
without:
    Log("Flag  without Dough");
    ChangeVariableValue(V2_1_2CIA(Level.VarObject).InWelcome, 1, PEDVMT_SetTo);
    ResetGoals(1);
    ChangeState(1, 's_default');
    Goal_Set(1, GOAL_Action, 9, , , , , 'OpenStNmUp0', false, , , , );
    SendUnrealEvent('UPS1');
    Goal_Set(1, GOAL_MoveTo, 8, , , , 'PathNode65', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(1, GOAL_Guard, 7, , 'PLAYER', 'PLAYER', 'PathNode65', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0042L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_20', 1, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0043L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_21', 2, , true, 0);
    ResetGoals(2);
    ChangeState(2, 's_default');
    Goal_Set(2, GOAL_MoveTo, 9, , 'EFocusPoint4', , 'PathNode64', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(2, GOAL_Guard, 8, , 'PLAYER', , 'PathNode64', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0044L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_22', 1, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0045L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_23', 0, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0046L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_24', 2, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0047L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_25', 1, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0048L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_26', 0, , true, 0);
    Close();
    Goal_Default(1, GOAL_Wait, 5, , , , , , false, , , , );
    ChangeVariableValue(V2_1_2CIA(Level.VarObject).InWelcome, 0, PEDVMT_SetTo);
    CheckVariables(V2_1_2CIA(Level.VarObject).PutINafterWelcome, PEDOT_Equal, 1, 'DropMitch');
    End();
with:
    Log("flag with Dough");
    ChangeVariableValue(V2_1_2CIA(Level.VarObject).InWelcome, 1, PEDVMT_SetTo);
    ResetGoals(1);
    ChangeState(1, 's_default');
    Goal_Set(1, GOAL_Action, 9, , , , , 'OpenStNmUp0', false, , , , );
    SendUnrealEvent('UPS1');
    Goal_Set(1, GOAL_MoveTo, 8, , , , 'PathNode65', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_Guard, 7, , 'PLAYER', 'PLAYER', 'PathNode65', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0049L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_27', 1, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0050L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_28', 2, , true, 0);
    ResetGoals(2);
    ChangeState(2, 's_default');
    Goal_Set(2, GOAL_MoveTo, 9, , 'EFocusPoint4', , 'PathNode64', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(2, GOAL_Guard, 8, , 'PLAYER', , 'PathNode64', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0051L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_29', 1, , true, 0);
    SendUnrealEvent('UPS1');
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0052L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_30', 0, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0053L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_31', 2, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0054L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_32', 0, , true, 0);
    Close();
    ChangeVariableValue(V2_1_2CIA(Level.VarObject).InWelcome, 0, PEDVMT_SetTo);
    CheckVariables(V2_1_2CIA(Level.VarObject).PutINafterWelcome, PEDOT_Equal, 1, 'DropMitch');
    End();
JumpFin:
    Log("JumpFin");
    End();
ChatChat:
    Log("ChatChat");
    CheckVariables(V2_1_2CIA(Level.VarObject).DickIsTeled, PEDOT_Equal, 0, 'JumpFin');
    CheckVariables(V2_1_2CIA(Level.VarObject).DickIsAlert, PEDOT_Equal, 1, 'JumpFin');
    CheckVariables(V2_1_2CIA(Level.VarObject).CopOut, PEDOT_Equal, 1, 'JumpFin');
    CheckVariables(V2_1_2CIA(Level.VarObject).ConversationOver, PEDOT_Equal, 1, 'JumpFin');
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0055L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_01', 1, , true, 0);
    ResetGoals(2);
    Goal_Set(2, GOAL_Action, 9, , , , , 'TalkStNmCC0', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0056L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_02', 1, , true, 0);
    ResetGoals(3);
    Goal_Set(3, GOAL_Action, 9, , , , , 'TalkStNmDD0', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0057L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_03', 3, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0058L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_04', 2, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0059L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_05', 3, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0060L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_06', 2, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0061L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_07', 1, , true, 0);
    ResetGoals(2);
    Goal_Set(2, GOAL_Action, 9, , , , , 'LstnStNmAA0', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0062L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_08', 3, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0063L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_09', 2, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0064L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_10', 1, , true, 0);
    ResetGoals(2);
    Goal_Set(2, GOAL_Action, 9, , , , , 'TalkStNmBB0', false, , , , );
    Goal_Set(1, GOAL_Action, 8, , , , , 'TalkStNmCC0', false, , , , );
    ResetGoals(3);
    Goal_Default(3, GOAL_Wait, 9, , , , , 'LstnStNmBB0', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0065L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_11', 2, , true, 0);
    ResetGoals(3);
    Goal_Set(3, GOAL_Action, 9, , , , , 'TalkStNmAA0', false, , , , );
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0066L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_12', 3, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0067L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_13', 1, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0068L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_45_14', 2, , true, 0);
    ChangeVariableValue(V2_1_2CIA(Level.VarObject).ConversationOver, 1, PEDVMT_SetTo);
    Close();
    End();
CopAlerted:
    Log("CopAlerted");
    Close();
    ChangeVariableValue(V2_1_2CIA(Level.VarObject).ConversationOver, 1, PEDVMT_SetTo);
    CheckVariables(HearAlerted, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(HearAlerted, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0069L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_44_01', 3, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0070L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_44_02', 1, , true, 0);
    Close();
IfHearBefore:
    Log("IfHearBefore");
    DisableMessages(false, true);
    Close();
    SendPatternEvent('EGroupAI1', 'RunToIT');
    Goal_Set(1, GOAL_Wait, 9, , , , , 'PrsoCrAlCC0', false, , , , );
    Goal_Set(2, GOAL_Wait, 9, , , , , 'PrsoCrAlBB0', false, , , , );
    Sleep(1);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0071L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_44_04', 1, , true, 0);
    Close();
    DisableMessages(false, false);
    End();
DoNothing:
    Log("Do Nothing");
    End();
FinalFin:
    Log("FinalFin");
    DisableMessages(true, true);
    PlayerMove(false);
    ResetGoals(1);
    Goal_Default(1, GOAL_Wait, 9, , 'PLAYER', 'PLAYER', , 'LstnStNmAA0', false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0072L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_60_01', 1, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0073L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_60_02', 0, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0074L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_60_03', 1, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0075L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_60_04', 0, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0076L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_60_05', 1, , true, 0);
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0077L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_60_06', 0, , true, 0);
    Close();
    GameOver(true, 0);
    End();
DropMitch:
    Log("DropMitch");
    Subtitle(Localize("P_2_1_2_CIA_EndingP2", "Speech_0078L", "Localization\\P_2_1_2CIA"));
    Talk(Sound'S2_1_2Voice.Play_21_46_01', 2, , true, 0);
    Close();
    End();
StopPatternItsOver:
    Log("StopPatternItsOver");
    Close();
    DisableMessages(true, true);
    End();
TelGuys:
    Log("TelGuys");
    Teleport(1, 'Wilksyway');
    Teleport(2, 'Baxterway');
    ResetGoals(1);
    ResetGoals(2);
    Goal_Default(1, GOAL_Wait, 9, , , , 'CIAdickPos', 'LeanStNmAA0', false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(2, GOAL_Guard, 9, , 'CIAdickPos', 'CIAdickPos', 'Baxterway', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    End();
OnlyGrabbed:
    Log("OnlyGrabbed");
    ePawn(Characters[2].Pawn).Bark_Type = BARK_NormalGreeting;
    Talk(ePawn(Characters[2].Pawn).Sounds_Barks, 2, 0, false);
    End();
}
