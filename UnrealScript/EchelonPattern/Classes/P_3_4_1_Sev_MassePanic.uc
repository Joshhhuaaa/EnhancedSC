//=============================================================================
// P_3_4_1_Sev_MassePanic
//=============================================================================
class P_3_4_1_Sev_MassePanic extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_4_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int PartADone;
var int PartBDone;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('SomeoneDOA');
            break;
        case AI_UNCONSCIOUS:
            EventJump('SomeoneDOA');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "PartADone =" @ PartADone $ "LINE_BREAK" ;
    strOutput = strOutput @ "PartBDone =" @ PartBDone $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EMasse0')
            Characters[1] = P.controller;
        if (P.name == 'spetsnaz17')
            Characters[2] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        PartADone = 0;
        PartBDone = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
MasseAPart:
    Log("Philip Masse puts himself in harms way with Nikolai");
    CheckVariables(PartADone, PEDOT_Equal, 1, 'DoNothing');
    GoalCompleted('MASSE');
    ChangeVariableValue(PartADone, 1, PEDVMT_SetTo);
    CinCamera(0, 'MasseCamShot1', 'MasseCamFocus1', );
    Goal_Default(1, GOAL_Wait, 0, , 'MasseFocus', , , , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(2, GOAL_Guard, 0, , 'PhillipMasse', , 'NikWatchMasse', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Sleep(3);
    Goal_Set(1, GOAL_Action, 9, , , , , , false, , , , );
    Speech(Localize("P_3_4_1_Sev_MassePanic", "Speech_0005L", "Localization\\P_3_4_1Severonickel"), Sound'S3_4_2Voice.Play_34_46_01', 1, 0, TR_CONVERSATION, 0, false);
    Speech(Localize("P_3_4_1_Sev_MassePanic", "Speech_0006L", "Localization\\P_3_4_1Severonickel"), Sound'S3_4_2Voice.Play_34_46_02', 2, 0, TR_CONVERSATION, 0, false);
    Speech(Localize("P_3_4_1_Sev_MassePanic", "Speech_0007L", "Localization\\P_3_4_1Severonickel"), Sound'S3_4_2Voice.Play_34_46_03', 1, 0, TR_CONVERSATION, 0, false);
    Speech(Localize("P_3_4_1_Sev_MassePanic", "Speech_0008L", "Localization\\P_3_4_1Severonickel"), Sound'S3_4_2Voice.Play_34_46_04', 1, 0, TR_CONVERSATION, 0, false);
    Close();
    CinCamera(1, , , );
    Sleep(2);
    SendPatternEvent('LambertAI', 'JointChiefsB');
    End();
MasseBPart:
    Log("Masse yells at Nikolai some more.");
    Goal_Set(1, GOAL_Action, 9, , , , , , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Talk(Sound'S3_4_2Voice.Play_34_47_01', 1, , true, 0);
    Talk(Sound'S3_4_2Voice.Play_34_47_02', 2, , true, 0);
    Talk(Sound'S3_4_2Voice.Play_34_47_03', 1, , true, 0);
    Talk(Sound'S3_4_2Voice.Play_34_47_04', 2, , true, 0);
    Talk(Sound'S3_4_2Voice.Play_34_47_05', 1, , true, 0);
    Close();
    SetExclusivity(false);
    Goal_Default(2, GOAL_Patrol, 0, , , , 'Nikolai_300', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'MasseExit', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(1, GOAL_MoveTo, );
    Teleport(1, 'MasseTeleportDestination');
    End();
DoNothing:
    Log("Doing nothing");
    End();
SomeoneDOA:
    Log("Someone has been killed or knocked out.");
    CheckIfIsDead(1, 'MasseDown');
    CheckIfIsUnconscious(1, 'MasseDown');
    End();
MasseDown:
    Log("Masse is dead or unconscious");
    SendPatternEvent('LambertAI', 'MasseDeathFail');
    End();
}
