//=============================================================================
// P_3_4_3_Sev_Masse
//=============================================================================
class P_3_4_3_Sev_Masse extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_4_3Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int HeardOnce;
var int HeardThrice;
var int HeardTwice;
var int MasseKilled;
var int StopHearing;
var int TimerStarted;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('SAMKilledMasse');
            break;
        case AI_GRABBED:
            EventJump('ManGrabbed');
            break;
        case AI_HEAR_SOMETHING:
            EventJump('HeardIt');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('SeeSAM');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('SeeSAM');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('SeeSAM');
            break;
        case AI_UNCONSCIOUS:
            EventJump('SAMKilledMasse');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "HeardOnce =" @ HeardOnce $ "LINE_BREAK" ;
    strOutput = strOutput @ "HeardThrice =" @ HeardThrice $ "LINE_BREAK" ;
    strOutput = strOutput @ "HeardTwice =" @ HeardTwice $ "LINE_BREAK" ;
    strOutput = strOutput @ "MasseKilled =" @ MasseKilled $ "LINE_BREAK" ;
    strOutput = strOutput @ "StopHearing =" @ StopHearing $ "LINE_BREAK" ;
    strOutput = strOutput @ "TimerStarted =" @ TimerStarted $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EMasse0')
        {
            Characters[1] = P.controller;
            EAIController(Characters[1]).bAllowKnockout = true;
            EAIController(Characters[1]).bAllowKill = true;
            EAIController(Characters[1]).bWasFound = true;
        }
    }

    if (!bInit)
    {
        bInit = true;
        HeardOnce = 0;
        HeardThrice = 0;
        HeardTwice = 0;
        MasseKilled = 0;
        StopHearing = 0;
        TimerStarted = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
ManGrabbed:
    Log("Man was grabbed");
    CheckIfGrabbed(1, 'MasseGrabbed');
    End();
MasseGrabbed:
    Log("Masse was grabbed");
    Jump('TimerOff');
    End();
TimerBypass:
    Log("Bypassing the timer.");
    End();
InteractComp:
    Log("Sam has forced Masse to use his computer.");
    Subtitle(Localize("P_3_4_3_Sev_Masse", "Speech_0001L", "Localization\\P_3_4_3Severonickel"));
    Talk(Sound'S3_4_3Voice.Play_34_61_01', 1, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_4_3_Sev_Masse", "Speech_0002L", "Localization\\P_3_4_3Severonickel"));
    Talk(Sound'S3_4_3Voice.Play_34_61_02', 0, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_4_3_Sev_Masse", "Speech_0003L", "Localization\\P_3_4_3Severonickel"));
    Talk(Sound'S3_4_3Voice.Play_34_61_03', 1, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_4_3_Sev_Masse", "Speech_0004L", "Localization\\P_3_4_3Severonickel"));
    Talk(Sound'S3_4_3Voice.Play_34_61_04', 0, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_4_3_Sev_Masse", "Speech_0005L", "Localization\\P_3_4_3Severonickel"));
    Talk(Sound'S3_4_3Voice.Play_34_61_05', 1, , true, 0);
    GoalCompleted('COOPMASSE');
    ChangeVariableValue(V3_4_3Severonickel(Level.VarObject).SafeToKillMasse, 1, PEDVMT_SetTo);
    Sleep(0.1);
    Close();
    SendUnrealEvent('ESam');
    SendPatternEvent('TerraHaute', 'MasseForced');
    End();
HeardIt:
    Log("Masse is hearing Sam");
    CheckVariables(StopHearing, PEDOT_Equal, 1, 'DoNothing');
    CheckVariables(HeardOnce, PEDOT_Equal, 0, 'FirstHear');
    CheckVariables(HeardTwice, PEDOT_Equal, 0, 'SecondHear');
    CheckVariables(HeardThrice, PEDOT_Equal, 0, 'ThirdHear');
    End();
FirstHear:
    Log("First time Masse Hears Sam");
    ChangeVariableValue(HeardOnce, 1, PEDVMT_SetTo);
    Goal_Set(1, GOAL_Action, 9, , , , , 'LookStNmUp0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Subtitle(Localize("P_3_4_3_Sev_Masse", "Speech_0007L", "Localization\\P_3_4_3Severonickel"));
    Talk(Sound'S3_4_3Voice.Play_34_50_01', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
SecondHear:
    Log("Second time Masse heard Sam");
    ChangeVariableValue(HeardTwice, 1, PEDVMT_SetTo);
    Goal_Set(1, GOAL_Action, 9, , , , , 'LookStNmBk0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(1, GOAL_Action, );
    Subtitle(Localize("P_3_4_3_Sev_Masse", "Speech_0008L", "Localization\\P_3_4_3Severonickel"));
    Talk(Sound'S3_4_3Voice.Play_34_50_02', 1, , true, 0);
    Sleep(0.1);
    Close();
    End();
ThirdHear:
    Log("Third time Masse heard Sam, same as being seen");
    ChangeVariableValue(HeardThrice, 1, PEDVMT_SetTo);
    Jump('SeeSAM');
    End();
SeeSAM:
    Log("Saw or Heard the player");
    ChangeVariableValue(StopHearing, 1, PEDVMT_SetTo);
    CheckVariables(TimerStarted, PEDOT_Equal, 1, 'DoNothing');
    ResetGroupGoals();
    Goal_Set(1, GOAL_MoveTo, 9, , 'focusMasseA', 'MasseKeyboard', 'EMasse_0', , true, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_Action, 8, , , , 'focusMasseA', 'ReacStNmBB0', false, , MOVE_JogAlert, , MOVE_JogAlert);
    Subtitle(Localize("P_3_4_3_Sev_Masse", "Speech_0006L", "Localization\\P_3_4_3Severonickel"));
    Talk(Sound'S3_4_3Voice.Play_34_50_04', 1, , true, 0);
    Sleep(0.1);
    Close();
    Goal_Set(1, GOAL_Wait, 7, , , , 'focusMasseA', 'KbrdStNmNt0', false, , MOVE_JogAlert, , MOVE_JogAlert);
    Jump('TimerOn');
DoNothing:
    End();
TimerEnded:
    Log("Timer Ended");
    CheckVariables(V3_4_3Severonickel(Level.VarObject).SafeToKillMasse, PEDOT_Equal, 1, 'DoNothing');
    SendPatternEvent('LambertAI', 'TimerFailed');
    End();
SAMKilledMasse:
    Log("SAM killed Masse");
    CheckVariables(V3_4_3Severonickel(Level.VarObject).SafeToKillMasse, PEDOT_Equal, 1, 'DoNothing');
    SendPatternEvent('LambertAI', 'Executed');
    Jump('TimerOff');
    End();
KeyBoard:
    Log("This is Masse' behaviour at the keyboard");
    Goal_Set(1, GOAL_Action, 9, , 'focusMasseA', , 'focusMasseA', 'KbrdStNmBg0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_Stop, 8, , 'focusMasseA', , 'focusMasseA', 'KbrdStNmNt0', false, 9, MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_Action, 7, , 'focusMasseA', , 'focusMasseA', 'KbrdStNmEd0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
StandServer:
    Log("This is Masse' behaviour at the first server");
    Goal_Set(1, GOAL_Action, 9, , 'Stander', , 'Stander', 'MineStNmBg0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_Stop, 8, , 'Stander', , 'Stander', 'MineStNmNt0', false, 5, MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_Action, 7, , 'Stander', , 'Stander', 'MineStNmEd0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
CrouchServer:
    Log("This is Masse' behaviour at the second server");
    Goal_Set(1, GOAL_Action, 9, , 'Croucher', , 'Croucher', 'MineCrNmBg0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_Stop, 8, , 'Croucher', , 'Croucher', 'MineCrNmNt0', false, 7, MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_Action, 7, , 'Croucher', , 'Croucher', 'MineCrNmEd0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
WaitForever:
    Log("Once this is triggered, Masse will move to the keyboard and wait forever.");
    ResetGroupGoals();
    Goal_Set(1, GOAL_MoveTo, 9, , 'focusMasseA', 'PLAYER', 'EMasse_0', , true, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_Action, 8, , 'focusMasseA', , , 'KbrdStNmBg0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(1, GOAL_Wait, 9, , 'focusMasseA', , 'focusMasseA', 'KbrdStNmNt0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
TimerOn:
    Log("Start that timer!");
    CheckVariables(TimerStarted, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(TimerStarted, 1, PEDVMT_SetTo);
    SendUnrealEvent('MasseTimer');
    SendPatternEvent('LambertAI', 'TimerWarning');
    End();
TimerOff:
    Log("Kill the timer by sending an event -- only if the timer has already started.");
    CheckVariables(TimerStarted, PEDOT_Equal, 0, 'DoNothing');
    ChangeVariableValue(TimerStarted, 0, PEDVMT_SetTo);
    SendUnrealEvent('MasseTimer');
    End();
}
