//=============================================================================
// P_3_4_1a_Sev_Alekseevich
//=============================================================================
class P_3_4_1a_Sev_Alekseevich extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_4_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('AlexCheck');
            break;
        case AI_UNCONSCIOUS:
            EventJump('AlexCheck');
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
        if (P.name == 'EAzeriColonel0')
            Characters[1] = P.controller;
        if (P.name == 'spetsnaz22')
            Characters[2] = P.controller;
        if (P.name == 'spetsnaz23')
            Characters[3] = P.controller;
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
ColonelArrival:
    Log("Colonel Alekseevich arrives by Unimog in the garage.");
    SendUnrealEvent('AlexMog');
    SendUnrealEvent('AlexGate');
    Sleep(2);
    CinCamera(0, 'AlexScA01Cam', 'AlexScA01Foc', );
    Sleep(5);
    SendUnrealEvent('AlexGate');
    CinCamera(1, , , );
    CinCamera(0, 'AlexScA02Cam', 'AlexScA02Foc', );
    Sleep(0.5);
    Teleport(1, 'AlexScAIn');
    Teleport(2, 'AdamScAIn');
    Teleport(3, 'BorisScAIn');
    Goal_Default(1, GOAL_Guard, 0, , 'AlexScA03Foc', , 'AlexScAComplain', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(2, GOAL_Guard, 0, , 'AlexScAComplain', , 'AdamScAListen', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(3, GOAL_Guard, 0, , 'AlexScAComplain', , 'BorisScAListen', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Sleep(3);
    CinCamera(1, , , );
    CinCamera(0, 'AlexScA03Cam', 'AlexScA03Foc', );
    Speech(Localize("P_3_4_1a_Sev_Alekseevich", "Speech_0004L", "Localization\\P_3_4_1Severonickel"), Sound'S3_4_2Voice.Play_34_24_01', 1, 0, TR_CONVERSATION, 0, false);
    Speech(Localize("P_3_4_1a_Sev_Alekseevich", "Speech_0005L", "Localization\\P_3_4_1Severonickel"), Sound'S3_4_2Voice.Play_34_24_02', 2, 0, TR_CONVERSATION, 0, false);
    Goal_Set(1, GOAL_Action, 9, , , , , 'TalkStNmCC0', false, , , , );
    Goal_Set(1, GOAL_Action, 8, , , , , 'TalkStNmCC0', false, , , , );
    Speech(Localize("P_3_4_1a_Sev_Alekseevich", "Speech_0006L", "Localization\\P_3_4_1Severonickel"), Sound'S3_4_2Voice.Play_34_24_03', 1, 0, TR_CONVERSATION, 0, false);
    Goal_Set(2, GOAL_Action, 9, , , , , 'TalkStNmBB0', false, , , , );
    Speech(Localize("P_3_4_1a_Sev_Alekseevich", "Speech_0007L", "Localization\\P_3_4_1Severonickel"), Sound'S3_4_2Voice.Play_34_24_04', 2, 0, TR_CONVERSATION, 0, false);
    Goal_Set(1, GOAL_Action, 9, , , , , 'TalkStNmAA0', false, , , , );
    Goal_Set(3, GOAL_Stop, 9, , , , , , false, 0.5, , , );
    Goal_Set(3, GOAL_Action, 8, , , , , 'PrsoStNmEE0', false, , , , );
    Speech(Localize("P_3_4_1a_Sev_Alekseevich", "Speech_0008L", "Localization\\P_3_4_1Severonickel"), Sound'S3_4_2Voice.Play_34_24_05', 1, 0, TR_CONVERSATION, 0, false);
    Speech(Localize("P_3_4_1a_Sev_Alekseevich", "Speech_0009L", "Localization\\P_3_4_1Severonickel"), Sound'S3_4_2Voice.Play_34_24_06', 2, 0, TR_CONVERSATION, 0, false);
    Close();
    Goal_Set(1, GOAL_MoveTo, 9, , 'AlexScAFinal', , 'AlexScAFinal', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(2, GOAL_MoveTo, 9, , 'AdamScAFinal', , 'AdamScAFinal', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(3, GOAL_MoveTo, 9, , 'BorisScAFinal', , 'BorisScAFinal', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Sleep(1.5);
    CinCamera(1, , , );
    SendPatternEvent('LambertAI', 'AlexIsComing');
    Teleport(1, 'AlekseevichTeleportDestination');
    ResetGroupGoals();
    ChangeState(1, 's_default');
    Goal_Default(1, GOAL_Guard, 9, , 'AlekseevichTeleportDestination', , 'AlekseevichTeleportDestination', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Teleport(2, 'AdamGuard');
    Teleport(3, 'Boris_0');
    SetExclusivity(false);
    Goal_Default(2, GOAL_Guard, 0, , 'CrusherWalkwayFocusLight1', , 'AdamGuard', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(3, GOAL_Patrol, 0, , , , 'Boris_100', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
Jackpot:
    Log("Watch the dish blow up");
    End();
AlexCheck:
    Log("Someone in Alekseevichs group has been killed or knocked out.");
    CheckIfIsDead(1, 'AlexKilled');
    CheckIfIsUnconscious(1, 'AlexKilled');
    End();
AlexKilled:
    Log("Alekseevich has been killed or knocked out. This is a Game Over Condition.");
    SendPatternEvent('LambertAI', 'AlexDeathFail');
    End();
}
