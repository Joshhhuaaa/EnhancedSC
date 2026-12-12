//=============================================================================
// P_3_4_1_Sev_Alekseevich
//=============================================================================
class P_3_4_1_Sev_Alekseevich extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_4_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int AtWait2;
var int Cue2Pending;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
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

    strOutput = strOutput @ "AtWait2 =" @ AtWait2 $ "LINE_BREAK" ;
    strOutput = strOutput @ "Cue2Pending =" @ Cue2Pending $ "LINE_BREAK" ;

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
        AtWait2 = 0;
        Cue2Pending = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
ColonelArrival:
    Log("Colonel Alekseevich arrives by Unimog in the garage.");
    SendUnrealEvent('AlexMog');
    // Joshua - The Unimog gets a head start before the gate and cinematic
    Sleep(2.4);
    SendUnrealEvent('AlexGate');
    Sleep(3);
    CinCamera(0, 'AlexScA01Cam', 'AlexScA01Foc', );
    Sleep(5);
    SendUnrealEvent('AlexGate');
    CinCamera(0, 'AlexScA02Cam', 'AlexScA02Foc', );
    Sleep(0.5);
    Teleport(1, 'AlexScAIn');
    Teleport(2, 'AdamScAIn');
    Teleport(3, 'BorisScAIn');
    Goal_Default(1, GOAL_Guard, 0, , 'AlexScA03Foc', , 'AlexScAComplain', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(2, GOAL_Guard, 0, , 'AlexScAComplain', , 'AdamScAListen', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(3, GOAL_Guard, 0, , 'AlexScAComplain', , 'BorisScAListen', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Sleep(3);
    CinCamera(0, 'AlexScA03Cam', 'AlexScA03Foc', );
    Speech(Localize("P_3_4_1_Sev_Alekseevich", "Speech_0004L", "Localization\\P_3_4_2Severonickel"), Sound'S3_4_2Voice.Play_34_24_01', 1, 0, TR_CONVERSATION, 0, false);
    Speech(Localize("P_3_4_1_Sev_Alekseevich", "Speech_0005L", "Localization\\P_3_4_2Severonickel"), Sound'S3_4_2Voice.Play_34_24_02', 2, 0, TR_CONVERSATION, 0, false);
    Speech(Localize("P_3_4_1_Sev_Alekseevich", "Speech_0006L", "Localization\\P_3_4_2Severonickel"), Sound'S3_4_2Voice.Play_34_24_03', 1, 0, TR_CONVERSATION, 0, false);
    Speech(Localize("P_3_4_1_Sev_Alekseevich", "Speech_0007L", "Localization\\P_3_4_2Severonickel"), Sound'S3_4_2Voice.Play_34_24_04', 2, 0, TR_CONVERSATION, 0, false);
    Speech(Localize("P_3_4_1_Sev_Alekseevich", "Speech_0008L", "Localization\\P_3_4_2Severonickel"), Sound'S3_4_2Voice.Play_34_24_05', 1, 0, TR_CONVERSATION, 0, false);
    Speech(Localize("P_3_4_1_Sev_Alekseevich", "Speech_0009L", "Localization\\P_3_4_2Severonickel"), Sound'S3_4_2Voice.Play_34_24_06', 2, 0, TR_CONVERSATION, 0, false);
    Close();
    Goal_Set(1, GOAL_MoveTo, 9, , 'AlexScAFinal', , 'AlexScAFinal', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(2, GOAL_MoveTo, 9, , 'AdamScAFinal', , 'AdamScAFinal', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(3, GOAL_MoveTo, 9, , 'BorisScAFinal', , 'BorisScAFinal', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Sleep(1.5);
    CinCamera(1, , , );
    // Joshua - He walks his route through the plant instead of vanishing to the holding room
    Teleport(1, 'AdamBlink');
    ResetGroupGoals();
    ChangeState(1, 's_default');
    Teleport(2, 'AdamGuard');
    Teleport(3, 'Boris_0');
    SetExclusivity(false);
    Goal_Default(2, GOAL_Guard, 0, , 'CrusherWalkwayFocusLight1', , 'AdamGuard', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(3, GOAL_Patrol, 0, , , , 'Boris_100', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(1, GOAL_Guard, 0, , , , 'AlexWait1', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'AlexWait1', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
AlexLeg2:
    Log("Sam has caught up, Alekseevich crosses the bunk room to the furnace.");
    ResetGoals(1);
    Goal_Default(1, GOAL_Guard, 0, , , , 'AlexFurnace', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'AlexBunk1', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_Wait, 8, , 'AlexBunk1Look', 'AlexBunk1Look', 'AlexBunk1', , false, 3, MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 7, , , , 'AlexBunk2', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_Wait, 6, , 'AlexBunk2Look', 'AlexBunk2Look', 'AlexBunk2', , false, 3, MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 5, , , , 'AlexTurn', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 4, , , , 'AlexFurnace', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
AlexAtFurnace:
    Log("Alekseevich reached the furnace, move him on to his second wait.");
    Teleport(1, 'AlexWait2');
    ResetGoals(1);
    Goal_Default(1, GOAL_Guard, 0, , , , 'AlexWait2', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    ChangeVariableValue(AtWait2, 1, PEDVMT_SetTo);
    CheckVariables(Cue2Pending, PEDOT_Equal, 1, 'AlexLeg3');
    End();
AlexCue2:
    Log("Lambert has the okay from the JCOS, Alekseevich can head for the exit.");
    CheckVariables(AtWait2, PEDOT_Equal, 1, 'AlexLeg3');
    ChangeVariableValue(Cue2Pending, 1, PEDVMT_SetTo);
    End();
AlexLeg3:
    Log("Alekseevich walks to the exit through the keypad door.");
    ResetGoals(1);
    Goal_Default(1, GOAL_Guard, 0, , , , 'AlexExit', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'AlexPath1', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 8, , , , 'AlexPath2', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 7, , , , 'AlexPath3', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 6, , , , 'AlexPath4', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 5, , , , 'AlexPath5', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 4, , , , 'AlexExit', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
AlexAtExit:
    Log("Alekseevich reached the exit, back to the holding room.");
    Teleport(1, 'AlekseevichTeleportDestination');
    ResetGoals(1);
    ChangeState(1, 's_default');
    Goal_Default(1, GOAL_Guard, 9, , 'AlekseevichTeleportDestination', , 'AlekseevichTeleportDestination', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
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
