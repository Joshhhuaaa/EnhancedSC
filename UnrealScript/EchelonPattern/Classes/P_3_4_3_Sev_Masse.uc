//=============================================================================
// P_3_4_3_Sev_Masse
//=============================================================================
class P_3_4_3_Sev_Masse extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_4_3Voice.uax
#exec OBJ LOAD FILE=..\Sounds\Electronic.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int HeardOnce;
var int HeardThrice;
var int HeardTwice;
var int IntroCut;
var int MasseKilled;
var int Panicking;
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
    strOutput = strOutput @ "IntroCut =" @ IntroCut $ "LINE_BREAK" ;
    strOutput = strOutput @ "MasseKilled =" @ MasseKilled $ "LINE_BREAK" ;
    strOutput = strOutput @ "Panicking =" @ Panicking $ "LINE_BREAK" ;
    strOutput = strOutput @ "StopHearing =" @ StopHearing $ "LINE_BREAK" ;
    strOutput = strOutput @ "TimerStarted =" @ TimerStarted $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;
    local Actor A;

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

    ForEach AllActors(class'Actor', A)
    {
        if (A.name == 'EMasse0')
            SoundActors[0] = A;
        if (A.name == 'ECompSonyClv0')
            SoundActors[1] = A;
    }

    if (!bInit)
    {
        bInit = true;
        HeardOnce = 0;
        HeardThrice = 0;
        HeardTwice = 0;
        IntroCut = 0;
        MasseKilled = 0;
        Panicking = 0;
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
    // Joshua - Hack to disable the EForceComputerInteraction after using it
    SoundActors[1].Interaction.SetCollision(false);
    // cazzhmir - the panic shout turns AI events off, a forced interaction during it must not leave them off
    DisableMessages(false, false);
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
    // cazzhmir - nothing stops the typing loop when Sam pulls Masse back from the keyboard
    SoundActors[0].PlaySound(Sound'Electronic.Stop_Sq_ComputerKeyBoard', SLOT_SFX);
    SoundActors[1].PlaySound(Sound'Electronic.Stop_Sq_ComputerKeyBoard', SLOT_SFX);
    SendPatternEvent('TerraHaute', 'MasseForced');
    // cazzhmir - stop it again once the pull back animation is under way, in case the loop restarted
    Sleep(1);
    SoundActors[0].PlaySound(Sound'Electronic.Stop_Sq_ComputerKeyBoard', SLOT_SFX);
    SoundActors[1].PlaySound(Sound'Electronic.Stop_Sq_ComputerKeyBoard', SLOT_SFX);
    End();
HeardIt:
    Log("Masse is hearing Sam");
    // cazzhmir - while the timer runs, go back to watching for the grab
    CheckVariables(TimerStarted, PEDOT_Equal, 1, 'TimerCheck');
    // cazzhmir - while Masse runs for the keyboard, any jump in here would discard the wait for the timer
    CheckVariables(Panicking, PEDOT_Equal, 1, 'WaitKeyboard');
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
    CheckVariables(Panicking, PEDOT_Equal, 1, 'WaitKeyboard');
    CheckVariables(TimerStarted, PEDOT_Equal, 1, 'TimerCheck');
    ChangeVariableValue(Panicking, 1, PEDVMT_SetTo);
    ResetGroupGoals();
    Goal_Set(1, GOAL_MoveTo, 9, , 'focusMasseA', 'MasseKeyboard', 'EMasse_0', , true, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_Action, 8, , , , 'focusMasseA', 'ReacStNmBB0', false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_Wait, 7, , , , 'focusMasseA', 'KbrdStNmNt0', false, , MOVE_JogAlert, , MOVE_JogAlert);
    CheckVariables(IntroCut, PEDOT_Equal, 1, 'PanicShout');
    ChangeVariableValue(IntroCut, 1, PEDVMT_SetTo);
    CheckVariables(V3_4_3Severonickel(Level.VarObject).SafeToKillMasse, PEDOT_Equal, 1, 'PanicShout');
    SendPatternEvent('TerraHaute', 'CutIntro');
PanicShout:
    Log("Masse shouts in panic as he runs for the keyboard");
    // cazzhmir - hold AI events for the shout, any jump in here would cut it off
    DisableMessages(true, false);
    Subtitle(Localize("P_3_4_3_Sev_Masse", "Speech_0006L", "Localization\\P_3_4_3Severonickel"));
    Talk(Sound'S3_4_3Voice.Play_34_50_04', 1, , true, 0);
    Sleep(0.1);
    Close();
    DisableMessages(false, false);
WaitKeyboard:
    Log("Wait for Masse to reach the keyboard and start typing, then start the timer");
    WaitForGoal(1, GOAL_Action, 'KeyboardNotReached');
    Jump('TimerOn');
KeyboardNotReached:
    Log("Masse never started typing, find out why");
    CheckIfGrabbed(1, 'MasseGrabbed');
    CheckIfIsDead(1, 'SAMKilledMasse');
    CheckIfIsUnconscious(1, 'SAMKilledMasse');
    // cazzhmir - anything else (a blocked path) still starts the timer, so Masse can never panic for free
    Jump('TimerOn');
DoNothing:
    End();
TimerEnded:
    Log("Timer Ended");
    CheckVariables(V3_4_3Severonickel(Level.VarObject).SafeToKillMasse, PEDOT_Equal, 1, 'DoNothing');
    // cazzhmir - freeze Sam the moment the timer runs out, as the other mission failures do
    PlayerMove(false);
    SendPatternEvent('LambertAI', 'TimerFailed');
    End();
SAMKilledMasse:
    Log("SAM killed Masse");
    CheckVariables(V3_4_3Severonickel(Level.VarObject).SafeToKillMasse, PEDOT_Equal, 1, 'DoNothing');
    // cazzhmir - freeze Sam and cut the intro comms, as startling Masse does, then straight into the failure line
    PlayerMove(false);
    SendPatternEvent('TerraHaute', 'CutIntro');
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
    CheckVariables(TimerStarted, PEDOT_Equal, 1, 'TimerCheck');
    ChangeVariableValue(TimerStarted, 1, PEDVMT_SetTo);
    ChangeVariableValue(Panicking, 0, PEDVMT_SetTo);
    SendUnrealEvent('MasseTimer');
    SendPatternEvent('LambertAI', 'TimerWarning');
    Jump('TimerCheck');
TimerCheck:
    // cazzhmir - a grab can land while the panic shout has AI events turned off, or in the same moment the timer starts,
    // cazzhmir - and then no grab event ever arrives, so check for it for as long as the timer runs
    CheckIfGrabbed(1, 'MasseGrabbed');
    CheckVariables(TimerStarted, PEDOT_Equal, 0, 'DoNothing');
    Sleep(0.25);
    Jump('TimerCheck');
TimerOff:
    Log("Kill the timer by sending an event -- only if the timer has already started.");
    ChangeVariableValue(Panicking, 0, PEDVMT_SetTo);
    CheckVariables(TimerStarted, PEDOT_Equal, 0, 'DoNothing');
    ChangeVariableValue(TimerStarted, 0, PEDVMT_SetTo);
    SendUnrealEvent('MasseTimer');
    End();
}
