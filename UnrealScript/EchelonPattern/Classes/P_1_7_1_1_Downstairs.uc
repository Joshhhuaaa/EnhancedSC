//=============================================================================
// P_1_7_1_1_Downstairs
//=============================================================================
class P_1_7_1_1_Downstairs extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_1_1Voice.uax
#exec OBJ LOAD FILE=..\Sounds\water.uax

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_ALARM_ON_PRIMARY:
            EventJump('KillSoundDownstairs');
            break;
        case AI_GRABBED:
            EventJump('KillSoundDownstairs');
            break;
        case AI_HEAR_RICOCHET:
            EventJump('KillSoundDownstairs');
            break;
        case AI_HEAR_SOMETHING:
            EventJump('KillSoundDownstairs');
            break;
        case AI_SEE_CHANGED_ACTOR:
            EventJump('KillSoundDownstairs');
            break;
        case AI_SEE_INTERROGATION:
            EventJump('KillSoundDownstairs');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('KillSoundDownstairs');
            break;
        case AI_SEE_PLAYER_INVESTIGATE:
            EventJump('KillSoundDownstairs');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('KillSoundDownstairs');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('KillSoundDownstairs');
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
    local Actor A;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'spetsnaz6')
            Characters[1] = P.controller;
        if (P.name == 'spetsnaz7')
            Characters[2] = P.controller;
    }

    ForEach AllActors(class'Actor', A)
    {
        if (A.name == 'spetsnaz6')
            SoundActors[0] = A;
        if (A.name == 'spetsnaz7')
            SoundActors[1] = A;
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
MilestoneDownstairs:
    Log("MilestoneDownstairs");
    ToggleGroupAI(true, 'Downstairs', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'otherurinoirnode', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Sleep(2.5);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'toiletnode', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(1, GOAL_Guard, 8, , 'urinoirB', 'urinoirB', 'otherurinoirnode', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(2, GOAL_Guard, 8, , 'urinoir', 'urinoir', 'toiletnode', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(1, GOAL_Guard, 1, , 'posterfocusA', 'posterfocusA', 'RoomAP', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(2, GOAL_Patrol, 1, , , , 'PostPissPathA', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    WaitForGoal(1, GOAL_MoveTo, );
    Subtitle(Localize("P_1_7_1_1_Downstairs", "Speech_0001L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_37_01', 1, , false, 0);
    Sleep(2.5);
    Goal_Set(1, GOAL_Action, 9, , , , , 'PissStNmBg0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    Subtitle(Localize("P_1_7_1_1_Downstairs", "Speech_0002L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_37_02', 2, , false, 0);
    Goal_Set(1, GOAL_Action, 9, , , , , 'PissStNmNt0', false, , , , );
	SoundActors[0].PlaySound(Sound'water.Play_NpcPee', SLOT_SFX);
    WaitForGoal(1, GOAL_Action, );
    Subtitle(Localize("P_1_7_1_1_Downstairs", "Speech_0003L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_37_03', 1, , false, 0);
    Goal_Set(1, GOAL_Action, 9, , , , , 'PissStNmNt0', false, , , , );
    Goal_Set(2, GOAL_Action, 9, , , , , 'PissStNmBg0', false, , , , );
    WaitForGoal(2, GOAL_Action, );
    Goal_Set(1, GOAL_Action, 9, , , , , 'PissStNmNt0', false, , , , );
    Goal_Set(2, GOAL_Action, 9, , , , , 'PissStNmNt0', false, , , , );
	SoundActors[1].PlaySound(Sound'water.Play_NpcPee', SLOT_SFX);
    WaitForGoal(1, GOAL_Action, );
    Goal_Set(2, GOAL_Action, 9, , , , , 'PissStNmNt0', false, , , , );
    Goal_Set(1, GOAL_Action, 9, , , , , 'PissStNmEd0', false, , , , );
	SoundActors[0].PlaySound(Sound'water.Stop_NpcPee', SLOT_SFX);
    WaitForGoal(2, GOAL_Action, );
    Goal_Set(2, GOAL_Action, 9, , , , , 'PissStNmNt0', false, , , , );
    ResetGoals(1);
    WaitForGoal(2, GOAL_Action, );
    Goal_Set(2, GOAL_Action, 9, , , , , 'PissStNmEd0', false, , , , );
	SoundActors[1].PlaySound(Sound'water.Stop_NpcPee', SLOT_SFX);
    WaitForGoal(2, GOAL_Action, );
    ResetGoals(2);
    Subtitle(Localize("P_1_7_1_1_Downstairs", "Speech_0004L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_37_06', 2, , true, 0);
    Subtitle(Localize("P_1_7_1_1_Downstairs", "Speech_0005L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_37_07', 1, , true, 0);
    End();
KillSoundDownstairs:
    Log("KillSoundDownstairs");
	SoundActors[0].PlaySound(Sound'water.Stop_NpcPee', SLOT_SFX);
	SoundActors[1].PlaySound(Sound'water.Stop_NpcPee', SLOT_SFX);
    End();
TelDownstairs:
    Log("TelDownstairs");
    CheckIfIsUnconscious(1, 'TelDownstairsB');
    Teleport(1, 'TelNodeE');
    KillNPC(1, false, false);
TelDownstairsB:
    Log("TelDownstairsB");
    CheckIfIsUnconscious(2, 'End');
    Teleport(2, 'TelNodeF');
    KillNPC(2, false, false);
End:
    End();
}
