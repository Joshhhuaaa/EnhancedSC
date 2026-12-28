//=============================================================================
// P_1_6_1_1_Masse
//=============================================================================
class P_1_6_1_1_Masse extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_4_2Voice.uax
#exec OBJ LOAD FILE=..\Sounds\Electronic.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int CSplayed;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('Death');
            break;
        case AI_UNCONSCIOUS:
        // Joshua - The player must kill Masse to complete the mission, a knockout will no longer complete the objective
            EventJump('UnconsciousMasse');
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
        if (P.name == 'EMasse0')
        {
            Characters[1] = P.controller;
            EAIController(Characters[1]).bAllowKill = true;
            EAIController(Characters[1]).bAllowKnockout = true;
            EAIController(Characters[1]).bWasFound = true;
        }
        if (P.name == 'spetsnaz13')
        {
            Characters[2] = P.controller;
            EAIController(Characters[2]).bAllowKnockout = true;
        }
    }

    ForEach AllActors(class'Actor', A)
    {
        if (A.name == 'ECompSonyClv2')
            SoundActors[0] = A;
    }

    if (!bInit)
    {
    bInit = true;
    CSplayed = 0;
    }

}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
MilestoneMasse:
    Log("MilestoneMasse");
    Sleep(7);
    Goal_Set(1, GOAL_Action, 9, , 'Nikolai', , , 'TalkStNmAA0', false, , , , );
    Goal_Set(1, GOAL_Action, 8, , 'Nikolai', , , 'LstnStNmCC0', false, , , , );
    Goal_Set(1, GOAL_Action, 7, , , , , 'TalkStNmBB0', false, , , , );
    Subtitle(Localize("P_1_6_1_1_Masse", "Speech_0005L", "Localization\\P_1_6_1_1KolaCell"));
    Talk(Sound'S3_4_2Voice.Play_34_46_01', 1, , true, 0);
    Goal_Set(2, GOAL_Action, 9, , , , , 'LstnStNmBB0', false, , , , );
    Subtitle(Localize("P_1_6_1_1_Masse", "Speech_0006L", "Localization\\P_1_6_1_1KolaCell"));
    Talk(Sound'S3_4_2Voice.Play_34_46_02', 2, , true, 0);
    Goal_Set(1, GOAL_Action, 9, , 'Nikolai', , , 'LstnStNmCC0', false, , , , );
    Subtitle(Localize("P_1_6_1_1_Masse", "Speech_0007L", "Localization\\P_1_6_1_1KolaCell"));
    Talk(Sound'S3_4_2Voice.Play_34_46_03', 1, , true, 0);
    Goal_Set(2, GOAL_Action, 9, , , , , 'TalkStNmAA0', false, , , , );
    Subtitle(Localize("P_1_6_1_1_Masse", "Speech_0008L", "Localization\\P_1_6_1_1KolaCell"));
    Talk(Sound'S3_4_2Voice.Play_34_46_04', 2, , true, 0);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'BaffoonG', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(2, GOAL_Patrol, 8, , , , 'BaffoonG', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    End();
MasseCS:
    Log("MasseCS");
    ToggleGroupAI(true, 'MasseGroup', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
    CheckVariables(CSplayed, PEDOT_Equal, 1, 'End');
    ChangeVariableValue(CSplayed, 1, PEDVMT_SetTo);
    Sleep(0.50);
    CinCamera(0, 'MasseCinTestA', 'MasseCinTestB', );
	SoundActors[0].PlaySound(Sound'Electronic.Play_Sq_ComputerKeyBoard', SLOT_SFX);
    Sleep(3.50);
	SoundActors[0].PlaySound(Sound'Electronic.Stop_Sq_ComputerKeyBoard', SLOT_SFX);
    CinCamera(1, , , );
    ResetGoals(1);
    Goal_Default(1, GOAL_Patrol, 9, , , , 'MasseA', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Jump('MilestoneMasse');
    End();
Bark:
    Log("Bark");
    ePawn(Characters[1].Pawn).Bark_Type = BARK_BegForLife;
    Talk(ePawn(Characters[1].Pawn).Sounds_Barks, 1, 0, false);
    End();
Death:
    Log("Death");
    CheckIfIsDead(1, 'MasseDeath');
    // Joshua - We don't want to go to MasseDeath for unconscious state anymore
    End();
MasseDeath:
    Log("MasseDeath");
    CheckVariables(V1_6_1_1KolaCell(Level.VarObject).PCObj, PEDOT_Equal, 0, 'TooSoon');
    CheckIfIsDead(1, 'KillIsDone');
    // Joshua - Only completing the objective if Masse is actually dead, not just unconscious
    End();
KillIsDone:
    Log("KillIsDone");
    CheckVariables(V1_6_1_1KolaCell(Level.VarObject).KillObj, PEDOT_Equal, 1, 'End');
    ChangeVariableValue(V1_6_1_1KolaCell(Level.VarObject).KillObj, 1, PEDVMT_SetTo);
    GoalCompleted('Kill');
    SendPatternEvent('GroupIntroCall', 'ExtractionGoal');
    End();
TooSoon:
    Log("TooSoon");
    SetProfileDeletion();
    GameOver(false, 6);
    End();
UnconsciousMasse:
    Log("UnconsciousMasse");
    CheckIfIsUnconscious(1, 'MasseDeath');
    End();
NikolaiAttack:
    Log("NikolaiAttack");
    ResetGoals(2);
    ChangeState(2, 's_alert');
    Goal_Set(2, GOAL_MoveAndAttack, 9, , , , 'NikolaiSpotA', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(2, GOAL_Attack, 8, , 'MrMasse', , 'NikolaiSpotA', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    End();
NikolaiSearch:
    Log("NikolaiSearch");
    ResetGoals(2);
    ChangeState(2, 's_default');
    ChangeState(2, 's_investigate');
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'RushOneBall', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(2, GOAL_Search, 8, , , , 'RushOneBall', , false, , MOVE_Search, , MOVE_Search);
End:
    End();
}
