//=============================================================================
// P_3_4_1_Sev_Alekseevich
//=============================================================================
class P_3_4_1_Sev_Alekseevich extends EPattern;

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
        case AI_TAKE_DAMAGE:
            EventJump('AlexAlerted');
            break;
        case AI_SHOT_JUST_MISSED:
            EventJump('AlexAlerted');
            break;
        case AI_HEAR_RICOCHET:
            EventJump('AlexAlerted');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('AlexAlerted');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('AlexAlerted');
            break;
        case AI_ALARM_ON_PRIMARY:
            EventJump('AlexAlerted');
            break;
        case AI_ALARM_ON_SECONDARY:
            EventJump('AlexAlerted');
            break;
        case AI_GRABBED:
            EventJump('AlexAlerted');
            break;
        case AI_SEE_PLAYER_AGAIN:
            EventJump('AlexAlerted');
            break;
        case AI_PLAYER_FAR:
            EventJump('AlexAlerted');
            break;
        case AI_PLAYER_CLOSE:
            EventJump('AlexAlerted');
            break;
        case AI_PLAYER_VERYCLOSE:
            EventJump('AlexAlerted');
            break;
        case AI_LOST_PLAYER:
            EventJump('AlexAlerted');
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
    Subtitle(Localize("P_3_4_1_Sev_Alekseevich", "Speech_0004L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_24_01', 1, , true, 0);
    Subtitle(Localize("P_3_4_1_Sev_Alekseevich", "Speech_0005L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_24_02', 2, , true, 0);
    Subtitle(Localize("P_3_4_1_Sev_Alekseevich", "Speech_0006L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_24_03', 1, , true, 0);
    Subtitle(Localize("P_3_4_1_Sev_Alekseevich", "Speech_0007L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_24_04', 2, , true, 0);
    Subtitle(Localize("P_3_4_1_Sev_Alekseevich", "Speech_0008L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_24_05', 1, , true, 0);
    Subtitle(Localize("P_3_4_1_Sev_Alekseevich", "Speech_0009L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_24_06', 2, , true, 0);
    Close();
    Goal_Set(1, GOAL_MoveTo, 9, , 'AlexScAFinal', , 'AlexScAFinal', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(2, GOAL_MoveTo, 9, , 'AdamScAFinal', , 'AdamScAFinal', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(3, GOAL_MoveTo, 9, , 'BorisScAFinal', , 'BorisScAFinal', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Sleep(1.5);
    CinCamera(1, , , );
    // Joshua - He walks his route through the plant instead of vanishing to the holding room
    Teleport(1, 'AdamBlink');
    ResetGroupGoals();
    // cazzhmir - Adam and Boris have their own group now, so the group reset no longer clears their cutaway goals
    ResetGoals(2);
    ResetGoals(3);
    ChangeState(1, 's_default');
    Teleport(2, 'AdamGuard');
    Teleport(3, 'Boris_0');
    SetExclusivity(false);
    // cazzhmir - Adam and Boris are in their own group, so their pattern lets go of them here too
    SendPatternEvent('AlekseevichGuards', 'Release');
    Goal_Default(2, GOAL_Guard, 0, , 'CrusherWalkwayFocusLight1', , 'AdamGuard', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(3, GOAL_Patrol, 0, , , , 'Boris_100', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(1, GOAL_Guard, 0, , , , 'AlexWait1', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'AlexWait1', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    // cazzhmir - AlexCue1 only becomes touchable now, so Sam can't use up the one-shot volume before or during the cutaway
    SendUnrealEvent('AlexCue1');
    End();
AlexLeg2:
    Log("Sam has caught up, Alekseevich crosses the bunk room to the furnace.");
    ResetGoals(1);
    // cazzhmir - He walks on to his second wait past the furnace instead of teleporting there, nothing ever triggered the teleport
    Goal_Default(1, GOAL_Guard, 0, , , , 'AlexWait2', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'AlexBunk1', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    // cazzhmir - No destination on the looks, with one he turned his back on the focus point, and 6 seconds each so the looks read
    Goal_Set(1, GOAL_Wait, 8, , 'AlexBunk1Look', 'AlexBunk1Look', , , false, 6, MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 7, , , , 'AlexBunk2', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_Wait, 6, , 'AlexBunk2Look', 'AlexBunk2Look', , , false, 6, MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 5, , , , 'AlexTurn', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 4, , , , 'AlexFurnace', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 3, , , , 'AlexWait2', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
AlexCue2:
    Log("Lambert has the okay from the JCOS, Alekseevich can head for the exit.");
    // cazzhmir - Leg 3 starts from wherever he is, his route to the exit runs on past his second wait anyway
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
    // cazzhmir - The keypad door stays open 4 seconds and takes about 1 to swing shut, so he vanishes behind it, not in front of Sam
    Sleep(6);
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
    // cazzhmir - Only the first failure reaches Lambert, so his line isn't restarted
    DisableMessages(true, true);
    SendPatternEvent('LambertAI', 'AlexDeathFail');
    End();
AlexAlerted:
    Log("Alekseevich was hurt, shot at, saw Sam, heard an alarm, was grabbed or went after Sam. This is a Game Over Condition.");
    DisableMessages(true, true);
    SendPatternEvent('LambertAI', 'AlexDeathFail');
    End();
}
