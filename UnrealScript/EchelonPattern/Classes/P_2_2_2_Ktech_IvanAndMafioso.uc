//=============================================================================
// P_2_2_2_Ktech_IvanAndMafioso
//=============================================================================
class P_2_2_2_Ktech_IvanAndMafioso extends EPattern;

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
            EventJump('MafiosoDead');
            break;
        case AI_HEAR_SOMETHING:
            EventJump('MafiosoMetSam');
            break;
        case AI_LOST_PLAYER:
            EventJump('MafiosoMetSam');
            break;
        case AI_SEE_CHANGED_ACTOR:
            EventJump('MafiosoMetSam');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('MafiosoMetSam');
            break;
        case AI_SEE_PLAYER_INVESTIGATE:
            EventJump('MafiosoMetSam');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('MafiosoMetSam');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('MafiosoMetSam');
            break;
        case AI_UNCONSCIOUS:
            EventJump('MafiosoDead');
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
        if (P.name == 'EMafiaMuscle17')
        {
            Characters[1] = P.controller;
            EAIController(Characters[1]).bAllowKnockout = true;
        }
        if (P.name == 'EIvan0')
            Characters[2] = P.controller;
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
IvanAndMafioso:
    Log("When a mafioso finds Ivan");
    ChangeState(1, 's_alert');
    Goal_Set(1, GOAL_Guard, 9, , 'IvanFocus01', , 'IvanAndMafiosoNode02', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(2, GOAL_Wait, 9, , 'IvanFocus01', , , 'IvanCrAlNt0', false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Subtitle(Localize("P_2_2_2_Ktech_IvanAndMafioso", "Speech_0001L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_01', 1, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_IvanAndMafioso", "Speech_0002L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_02', 2, , true, 0);
    Goal_Set(2, GOAL_Action, 9, , , , , 'IvanCrAlPr0', false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Subtitle(Localize("P_2_2_2_Ktech_IvanAndMafioso", "Speech_0003L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_03', 1, , true, 0);
    Goal_Set(2, GOAL_Action, 9, , , , , 'IvanCrAlBB0', false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Subtitle(Localize("P_2_2_2_Ktech_IvanAndMafioso", "Speech_0004L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_04', 2, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_IvanAndMafioso", "Speech_0005L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_05', 1, , true, 0);
    Goal_Set(2, GOAL_Action, 9, , , , , 'IvanCrAlAA0', false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Subtitle(Localize("P_2_2_2_Ktech_IvanAndMafioso", "Speech_0006L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_06', 2, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_IvanAndMafioso", "Speech_0007L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_07', 1, , true, 0);
    Goal_Set(2, GOAL_Action, 9, , , , , 'IvanCrAlAA0', false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Subtitle(Localize("P_2_2_2_Ktech_IvanAndMafioso", "Speech_0008L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_08', 2, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_IvanAndMafioso", "Speech_0009L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_09', 1, , true, 0);
    Goal_Set(2, GOAL_Action, 9, , , , , 'IvanCrAlPr0', false, , MOVE_JogAlert, , MOVE_JogAlert);
    Subtitle(Localize("P_2_2_2_Ktech_IvanAndMafioso", "Speech_0010L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_10', 2, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_IvanAndMafioso", "Speech_0011L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_11', 1, , true, 0);
    Goal_Set(2, GOAL_Action, 9, , , , , 'IvanCrAlAA0', false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Subtitle(Localize("P_2_2_2_Ktech_IvanAndMafioso", "Speech_0012L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_12', 2, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_IvanAndMafioso", "Speech_0013L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_13', 1, , true, 0);
    Goal_Set(2, GOAL_Action, 9, , , , , 'IvanCrAlCC0', false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Subtitle(Localize("P_2_2_2_Ktech_IvanAndMafioso", "Speech_0014L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_14', 2, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_IvanAndMafioso", "Speech_0015L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_15', 1, , true, 0);
    Close();
    Goal_Set(1, GOAL_Attack, 9, , 'Ivan', 'Ivan', 'IvanAndMafiosoNode02', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    WaitForGoal(1, GOAL_Attack, );
    End();
MafiosoDead:
    Log("Check If AI is dead");
    CheckIfIsDead(1, 'MafiosoReallyDead');
    CheckIfIsUnconscious(1, 'MafiosoReallyDead');
    End();
MafiosoReallyDead:
    Log("MafiosoReallyDead");
    ResetGoals(2);
    Goal_Set(2, GOAL_Action, 9, , 'PLAYER', 'PLAYER', , 'WaitCrAlBg0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(2, GOAL_Action, );
    Goal_Default(2, GOAL_Wait, 9, , 'PLAYER', 'PLAYER', , 'IvanStAlNtA', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
MafiosoMetSam:
    Log("Post attack and investigate for the mafioso - Kills Ivan");
    Goal_Default(1, GOAL_Attack, 9, , 'Ivan', 'Ivan', 'IvanAndMafiosoNode02', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    End();
}
