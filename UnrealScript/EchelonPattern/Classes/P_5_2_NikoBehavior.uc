//=============================================================================
// P_5_2_NikoBehavior
//=============================================================================
class P_5_2_NikoBehavior extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S5_1_2Voice.uax
#exec OBJ LOAD FILE=..\Sounds\FisherVoice.uax
#exec OBJ LOAD FILE=..\Sounds\FisherEquipement.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int DontMove;
var int GuysAreHere;
var int LambertHasSpoken;
var int NikoIsTeleported;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('DeadCheck');
            break;
        case AI_RELEASED:
            EventJump('Released');
            break;
        case AI_UNCONSCIOUS:
            EventJump('DeadCheck');
            break;
        default:
            break;
        }
    }
}

function InitPattern()
{
    local Pawn P;
    local Actor A;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'ENikoladze1')
            Characters[1] = P.controller;
        if (P.name == 'ELambert0')
            Characters[2] = P.controller;
        if (P.name == 'EEliteForceCristavi1')
        {
            Characters[3] = P.controller;
            EAIController(Characters[3]).bAllowKnockout = true;
            EAIController(Characters[3]).bBlockDetection = true;
            EAIController(Characters[3]).bWasFound = true;
        }
        if (P.name == 'EEliteForceCristavi4')
        {
            Characters[4] = P.controller;
            EAIController(Characters[4]).bAllowKnockout = true;
            EAIController(Characters[4]).bBlockDetection = true;
            EAIController(Characters[4]).bWasFound = true;
        }
        if (P.name == 'EEliteForceCristavi2')
        {
            Characters[5] = P.controller;
            EAIController(Characters[5]).bAllowKnockout = true;
            EAIController(Characters[5]).bBlockDetection = true;
            EAIController(Characters[5]).bWasFound = true;
        }
        if (P.name == 'EEliteForceCristavi7')
        {
            Characters[6] = P.controller;
            EAIController(Characters[6]).bAllowKnockout = true;
            EAIController(Characters[6]).bBlockDetection = true;
            EAIController(Characters[6]).bWasFound = true;
        }
        if (P.name == 'EEliteForceCristavi3')
        {
            Characters[7] = P.controller;
            EAIController(Characters[7]).bAllowKnockout = true;
            EAIController(Characters[7]).bBlockDetection = true;
            EAIController(Characters[7]).bWasFound = true;
        }
        if (P.name == 'EEliteForceCristavi14')
        {
            Characters[8] = P.controller;
            EAIController(Characters[8]).bAllowKnockout = true;
            EAIController(Characters[8]).bBlockDetection = true;
            EAIController(Characters[8]).bWasFound = true;
        }
        if (P.name == 'EEliteForceCristavi13')
        {
            Characters[9] = P.controller;
            EAIController(Characters[9]).bAllowKnockout = true;
            EAIController(Characters[9]).bBlockDetection = true;
            EAIController(Characters[9]).bWasFound = true;
        }
    }

    ForEach AllActors(class'Actor', A)
    {
        if (A.name == 'EEliteForceCristavi1')
            SoundActors[0] = A;
    }

    if (!bInit)
    {
    bInit = true;
    DontMove = 1;
    GuysAreHere = 0;
    LambertHasSpoken = 0;
    NikoIsTeleported = 0;
    }

}

// Joshua - Moved out of the global EPattern.SendUnrealEvent so the hack only applies to this pattern
function SendUnrealEvent(name EventName)
{
    if (EventName == 'SaveWhoAreYou' && EPlayerController(Characters[0]).bShouldTurnFast)
        GotoState(, 'KillNikoAndPlayerBecauseMoved');
    else
        Super.SendUnrealEvent(EventName);
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Milestone:
    Log("Milestone");
    Goal_Set(1, GOAL_Wait, 9, , , , , 'TalkStNmCC0', false, , , , );
    Goal_Default(1, GOAL_Wait, 1, , , , , 'ReacStNmFd0', false, , , , );
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0036L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_50_01', 1, , true, 0);
    Close();
    Sleep(3);
    Goal_Set(1, GOAL_Action, 9, , 'Nbac', 'Nbac', , 'TalkStNmBB0', false, , , , );
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0037L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_50_02', 1, , true, 0);
    Close();
    Sleep(2);
    Goal_Set(1, GOAL_Action, 9, , 'NikoCrazyTwo', 'NikoCrazyTwo', , 'TalkStNmCC0', false, , , , );
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0038L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_51_01', 1, , true, 0);
    Close();
    Sleep(1);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0039L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_51_02', 1, , true, 0);
    Close();
    Sleep(2);
    Goal_Set(1, GOAL_Action, 9, , 'NA', 'NA', , 'ReacStNmFd0', false, , , , );
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0040L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_51_03', 1, , true, 0);
    Close();
    Sleep(3);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0041L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_51_04', 1, , true, 0);
    Close();
    Sleep(4);
    Goal_Set(1, GOAL_Action, 9, , 'Nbac', 'Nbac', , 'TalkStNmAA0', false, , , , );
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0042L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_51_05', 1, , true, 0);
    Close();
    ResetGoals(1);
    Goal_Default(1, GOAL_Wait, 9, , , , , 'ReacStNmFd0', false, , , , );
    End();
DeadCheck:
    Log("DeadCheck");
    CheckIfIsDead(1, 'NikoHasBeenKilledOrKnocked');
    CheckIfIsUnconscious(1, 'NikoHasBeenKilledOrKnocked');
    CheckVariables(V5_1_2_PresidentialPalace(Level.VarObject).DarknessVault, PEDOT_Equal, 1, 'End');
    CheckVariables(GuysAreHere, PEDOT_Equal, 1, 'KillNikoAndPlayerBecauseMoved');
    End();
NikoHasBeenKilledOrKnocked:
    Log("NikoHasBeenKilledOrKnocked");
    CheckVariables(NikoIsTeleported, PEDOT_Equal, 1, 'End');
    CheckVariables(GuysAreHere, PEDOT_Equal, 1, 'makeplayerkillhere');
    SetProfileDeletion();
    DisableMessages(true, true);
    IgnoreAlarmStage(true);
    PlayerMove(false);
    Speech(Localize("P_5_2_NikoBehavior", "Speech_0003L", "Localization\\P_5_1_2_PresidentialPalace"), Sound'S5_1_2Voice.Play_51_91_01', 2, 0, TR_HEADQUARTER, 0, true);
    Speech(Localize("P_5_2_NikoBehavior", "Speech_0004L", "Localization\\P_5_1_2_PresidentialPalace"), Sound'S5_1_2Voice.Play_51_91_02', 0, 0, TR_CONVERSATION, 0, true);
    Speech(Localize("P_5_2_NikoBehavior", "Speech_0005L", "Localization\\P_5_1_2_PresidentialPalace"), Sound'S5_1_2Voice.Play_51_91_03', 2, 0, TR_HEADQUARTER, 0, true);
    Close();
    GameOver(false, 0);
    End();
RetinalWOWSequence:
    Log("RetinalWOWSequence");
    Close();
    SendPatternEvent('testinterroBad', 'StopTalkInt');
    SendPatternEvent('LibraryMassacre', 'FakeEliteCrisAttack');
    SendPatternEvent('BeAsIce', 'Cycle');
    GoalCompleted('Retinal');
    GoalCompleted('Ark');
    SetExclusivity(true);
    ChangeVariableValue(GuysAreHere, 1, PEDVMT_SetTo);
    ResetGoals(3);
    ResetGoals(6);
    ResetGoals(5);
    ResetGoals(4);
    ResetGoals(7);
    ResetGoals(8);
    ResetGoals(9);
    Teleport(3, 'PathTelOneOfSeven');
    Teleport(6, 'PathTelTwoOfSeven');
    Teleport(5, 'BasementBloodbathStart5');
    Teleport(4, 'EscortServA');
    Teleport(7, 'BasementBloodbathStart3');
    Teleport(8, 'BasementBloodbathStart2');
    Teleport(9, 'BasementBloodbathStart1');
    Goal_Set(3, GOAL_MoveTo, 9, , , , 'NikoPosition', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(3, GOAL_Guard, 8, , 'NikoAfterReleaseAA', 'NikoAfterReleaseAA', 'NikoPosition', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(6, GOAL_MoveTo, 9, , , , 'EscortPosition', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(6, GOAL_Guard, 8, , 'PLAYER', 'PLAYER', 'EscortPosition', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(5, GOAL_MoveTo, 9, , , , 'NewTelForSecMeat', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(5, GOAL_Guard, 8, , 'PLAYER', 'PLAYER', 'NewTelForSecMeat', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(4, GOAL_MoveTo, 9, , , , 'NewPositionForSix', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(4, GOAL_Guard, 8, , 'PLAYER', 'PLAYER', 'NewPositionForSix', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(7, GOAL_MoveTo, 9, , , , 'EscortPositionfrooo', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(7, GOAL_Guard, 8, , 'PLAYER', 'PLAYER', 'EscortPositionfrooo', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(8, GOAL_MoveTo, 9, , , , 'CoverSyandBy', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(8, GOAL_Guard, 8, , 'PLAYER', 'PLAYER', 'CoverSyandBy', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(9, GOAL_MoveTo, 9, , , , 'BetterPosichionA', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(9, GOAL_Guard, 8, , 'PLAYER', 'PLAYER', 'BetterPosichionA', , false, , MOVE_JogAlert, , MOVE_CrouchJog);
    Sleep(1);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0043L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_55_01', 3, , true, 0);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0044L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_55_02', 3, , true, 0);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0045L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_55_03', 3, , true, 0);
    Close();
    End();
Released:
    Log("Released");
    AddNote("", "P_5_2_NikoBehavior", "Note_0033L", "Localization\\P_5_1_2_PresidentialPalace");
	PlaySound(Sound'FisherVoice.Play_Sq_FisherHeartBeat', SLOT_Ambient);
    CheckVariables(GuysAreHere, PEDOT_Equal, 0, 'End');
    EchelonGameInfo(Level.Game).pPlayer.bDisableWhistle = true; // Joshua - Prevent the whistle while surrounded
    ChangeVariableValue(V5_1_2_PresidentialPalace(Level.VarObject).NowSurrounded, 1, PEDVMT_SetTo);
    ResetGoals(1);
    ChangeState(1, 's_default');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'NikoAfterReleaseAA', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(1, GOAL_Wait, 8, , , , 'BasementBloodbathElite1', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Sleep(2);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0046L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_55_04', 3, , true, 0);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0047L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_55_05', 1, , true, 0);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0048L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_55_06', 3, , true, 0);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0049L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_55_07', 1, , true, 0);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0050L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_55_08', 3, , true, 0);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0051L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_55_09', 1, , true, 0);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0052L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_55_10', 3, , true, 0);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0053L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_55_11', 1, , true, 0);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0054L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_55_12', 3, , true, 0);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0055L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_55_13', 1, , true, 0);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0056L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_55_14', 3, , true, 0);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0057L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_55_15', 1, , true, 0);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0058L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_55_16', 3, , true, 0);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0059L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_55_17', 1, , true, 0);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0060L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_55_18', 3, , true, 0);
    Close();
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'NikoTalking', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 8, , , , 'EscortServA', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 7, , , , 'OhMickeyYouSoFineA', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(1, GOAL_Guard, 6, , , , 'OhMickeyYouSoFineA', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Sleep(3);
    ResetGoals(3);
    Goal_Default(3, GOAL_Guard, 9, , 'PLAYER', 'PLAYER', 'NikoPosition', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0061L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_55_19', 3, , true, 0);
    ResetGoals(6);
    Goal_Set(6, GOAL_MoveTo, 9, , , , 'EscortServA', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Set(6, GOAL_MoveTo, 8, , , , 'OhMickeyYouSoFineA', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(6, GOAL_Guard, 7, , , , 'OhMickeyYouSoFineA', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Close();
    ResetGoals(8);
    Goal_Set(8, GOAL_MoveTo, 9, , , , 'EscortServA', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Set(8, GOAL_MoveTo, 8, , , , 'OhMickeyYouSoFineA', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(8, GOAL_Guard, 7, , , , 'OhMickeyYouSoFineA', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Sleep(2);
    SendUnrealEvent('SaveWhoAreYou');
    Sleep(1);
    Speech(Localize("P_5_2_NikoBehavior", "Speech_0007L", "Localization\\P_5_1_2_PresidentialPalace"), Sound'S5_1_2Voice.Play_51_56_01', 2, 0, TR_HEADQUARTER, 0, false);
    Close();
    Sleep(2);
    Subtitle(Localize("P_5_2_NikoBehavior", "Speech_0062L", "Localization\\P_5_1_2_PresidentialPalace"));
    Talk(Sound'S5_1_2Voice.Play_51_57_01', 3, , true, 0);
    Close();
lightsOFF:
    Log("lightsOFF");
    SendUnrealEvent('DARKNESS');
    SendUnrealEvent('ESam');
    SendPatternEvent('BeAsIce', 'End');
    ChangeVariableValue(DontMove, 0, PEDVMT_SetTo);
    ChangeVariableValue(V5_1_2_PresidentialPalace(Level.VarObject).DarknessVault, 1, PEDVMT_SetTo);
    EchelonGameInfo(Level.Game).pPlayer.bDisableWhistle = false; // Joshua - Prevent the whistle while surrounded
    DisableMessages(true, false);
    ePawn(Characters[3].Pawn).Bark_Type = BARK_LightsOut;
    Talk(ePawn(Characters[3].Pawn).Sounds_Barks, 3, 0, false);
    Goal_Set(3, GOAL_Action, 9, , , , , 'ReacStAlFd0', false, , , , );
    Goal_Set(5, GOAL_Action, 9, , , , , 'ReacStAlFd0', false, , , , );
    Goal_Set(4, GOAL_Action, 9, , , , , 'ReacStNmFd0', false, , , , );
    Goal_Set(7, GOAL_Action, 9, , , , , 'ReacStAlFd0', false, , , , );
    Goal_Set(9, GOAL_Action, 9, , , , , 'ReacStNmFd0', false, , , , );
    Sleep(4);
	PlaySound(Sound'FisherVoice.Stop_Sq_FisherHeartBeat', SLOT_Ambient);
	SoundActors[0].PlaySound(Sound'FisherEquipement.Play_GoggleRun', SLOT_SFX);
    ResetGoals(3);
    ResetGoals(5);
    ResetGoals(4);
    ResetGoals(7);
    ResetGoals(9);
    ChangeState(3, 's_alert');
    ChangeState(5, 's_alert');
    ChangeState(4, 's_alert');
    ChangeState(7, 's_alert');
    ChangeState(9, 's_alert');
    Goal_Set(3, GOAL_MoveAndAttack, 9, , , , 'CornerVaultCaas', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(3, GOAL_Attack, 8, , 'PLAYER', 'PLAYER', 'CornerVaultCaas', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(5, GOAL_MoveAndAttack, 9, , 'PLAYER', 'PLAYER', 'CornerVaultCaas', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Default(5, GOAL_Attack, 8, , 'PLAYER', 'PLAYER', 'CornerVaultCaas', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Set(4, GOAL_MoveAndAttack, 9, , , , 'CoverSyandBy', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Default(4, GOAL_Attack, 8, , 'PLAYER', 'PLAYER', 'CoverSyandBy', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Set(7, GOAL_MoveAndAttack, 9, , , , 'CoverExitaassw', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Set(7, GOAL_MoveAndAttack, 8, , , , 'WayToLibThree', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(7, GOAL_Attack, 7, , 'PLAYER', 'PLAYER', 'WayToLibThree', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(9, GOAL_MoveAndAttack, 9, , 'PLAYER', 'PLAYER', 'NikoTalking', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(9, GOAL_Attack, 8, , 'PLAYER', 'PLAYER', 'NikoTalking', , false, , MOVE_JogAlert, , MOVE_JogAlert);
JumpFromThreeStooges:
    Log("JumpFromThreeStooges");
    Teleport(1, 'TelNPCOFFa');
    ChangeVariableValue(NikoIsTeleported, 1, PEDVMT_SetTo);
    Teleport(6, 'TelNPCOFFb');
    Teleport(8, 'TelNPCOFFc');
    KillNPC(6, false, false);
    KillNPC(8, false, false);
    KillNPC(1, false, false);
    End();
KillNikoAndPlayerBecauseMoved:
    Log("KillNikoAndPlayerBecauseMoved");
    CheckVariables(V5_1_2_PresidentialPalace(Level.VarObject).DarknessVault, PEDOT_Equal, 1, 'End');
    CheckVariables(GuysAreHere, PEDOT_Equal, 0, 'End');
makeplayerkillhere:
    Log("makeplayerkillhere");
    Close();
    ePawn(Characters[3].Pawn).Bark_Type = BARK_ShootHim;
    Talk(ePawn(Characters[3].Pawn).Sounds_Barks, 3, 0, false);
    DisableMessages(true, true);
    IgnoreAlarmStage(true);
    ResetGoals(9);
    ResetGoals(8);
    ResetGoals(7);
    ResetGoals(4);
    ResetGoals(5);
    ResetGoals(6);
    ResetGoals(3);
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'WayToLibOne', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(3, GOAL_Attack, 9, , 'PLAYER', 'PLAYER', , , true, , , , );
    Goal_Default(8, GOAL_Attack, 9, , 'PLAYER', 'PLAYER', , , false, , , , );
    Goal_Default(6, GOAL_Attack, 9, , 'PLAYER', 'PLAYER', , , true, , , , );
    Goal_Default(5, GOAL_Attack, 9, , 'PLAYER', 'PLAYER', , , true, , , , );
    Goal_Default(4, GOAL_Attack, 9, , 'PLAYER', 'PLAYER', , , true, , , , );
    Goal_Default(7, GOAL_Attack, 9, , 'PLAYER', 'PLAYER', , , true, , , , );
    Goal_Default(9, GOAL_Attack, 9, , 'PLAYER', 'PLAYER', , , true, , , , );
    Sleep(1);
    ResetGoals(9);
    ResetGoals(8);
    ResetGoals(7);
    ResetGoals(4);
    ResetGoals(5);
    ResetGoals(6);
    ResetGoals(3);
    Goal_Default(9, GOAL_Attack, 9, , 'NikoSucks', 'NikoSucks', , , false, , , , );
    Goal_Default(8, GOAL_Attack, 9, , 'NikoSucks', 'NikoSucks', , , false, , , , );
    Goal_Default(7, GOAL_Attack, 9, , 'NikoSucks', 'NikoSucks', , , false, , , , );
    Goal_Default(4, GOAL_Attack, 9, , 'NikoSucks', 'NikoSucks', , , false, , , , );
    Goal_Default(5, GOAL_Attack, 9, , 'NikoSucks', 'NikoSucks', , , false, , , , );
    Goal_Default(6, GOAL_Attack, 9, , 'NikoSucks', 'NikoSucks', , , false, , , , );
    Goal_Default(3, GOAL_Attack, 9, , 'NikoSucks', 'NikoSucks', , , false, , , , );
    Sleep(0.25);
    KillNPC(0, false, false);
    Sleep(0.50);
    SetExclusivity(false);
    End();
TeleportThreeStooges:
    Log("TeleportThreeStooges");
    DisableMessages(true, true);
    SetExclusivity(true);
    ResetGoals(3);
    ResetGoals(5);
    ResetGoals(4);
    ResetGoals(7);
    ResetGoals(9);
    ChangeGroupState('s_default');
    Goal_Default(3, GOAL_Search, 9, , , , 'CornerVaultCaas', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(5, GOAL_Search, 9, , , , 'SearchTestLas', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(4, GOAL_Search, 9, , , , 'OtherVaultSeercha', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(7, GOAL_Search, 9, , , , 'NearVaultExcar', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(9, GOAL_Search, 9, , , , 'BasementBloodbathStart5', , false, , MOVE_Search, , MOVE_Search);
    Sleep(0.50);
    SetExclusivity(false);
    End();
LambertWantsNikoDead:
    Log("LambertWantsNikoDead");
    CheckVariables(DontMove, PEDOT_Equal, 1, 'End');
    CheckVariables(LambertHasSpoken, PEDOT_Equal, 1, 'End');
    ChangeVariableValue(LambertHasSpoken, 1, PEDVMT_SetTo);
    SendPatternEvent('GoalBogus', 'NikoKillOrder');
    Jump('TeleportThreeStooges');
End:
    End();
}
