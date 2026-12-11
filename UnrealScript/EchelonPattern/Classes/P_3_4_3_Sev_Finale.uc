//=============================================================================
// P_3_4_3_Sev_Finale
//=============================================================================
class P_3_4_3_Sev_Finale extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_4_3Voice.uax
#exec OBJ LOAD FILE=..\Sounds\Gun.uax
#exec OBJ LOAD FILE=..\Sounds\Vehicules.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int AleksPlayed;
var int ChainAleks;
var int OKforFinale;
var int ShootoutStarted;
var int SamSpottedOnce;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_SEE_PLAYER_ALERT:
            EventJump('SamSpotted');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('SamSpotted');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('SamSpotted');
            break;
        case AI_HEAR_RICOCHET:
            EventJump('SamSpotted');
            break;
        case AI_GRABBED:
            EventJump('SamSpotted');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "AleksPlayed =" @ AleksPlayed $ "LINE_BREAK" ;
    strOutput = strOutput @ "ChainAleks =" @ ChainAleks $ "LINE_BREAK" ;
    strOutput = strOutput @ "OKforFinale =" @ OKforFinale $ "LINE_BREAK" ;
    strOutput = strOutput @ "ShootoutStarted =" @ ShootoutStarted $ "LINE_BREAK" ;
    strOutput = strOutput @ "SamSpottedOnce =" @ SamSpottedOnce $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;
    local Actor A;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EWilkes0')
            Characters[1] = P.controller;
        if (P.name == 'spetsnaz0')
            Characters[3] = P.controller;
        if (P.name == 'spetsnaz1')
            Characters[4] = P.controller;
        if (P.name == 'spetsnaz2')
            Characters[5] = P.controller;
        // Joshua - Hack to prevent PlayerIdentified from explosion during cinematic
        if (P.name == 'spetsnaz4')
            Characters[6] = P.controller;
        if (P.name == 'spetsnaz6')
            Characters[7] = P.controller;
        if (P.name == 'spetsnaz7')
            Characters[8] = P.controller;
        if (P.name == 'EAzeriColonel0')
        {
            Characters[9] = P.controller;
            // Joshua - Make Alekseevich invincible before/during cinematic so player can't knockout or kill
            EAIController(Characters[9]).bIgnoreDamage = true;
        }

    }

    ForEach AllActors(class'Actor', A)
    {
        if (A.name == 'ESoundTrigger17')
            SoundActors[0] = A;
        if (A.name == 'EAnimatedObject3')
            SoundActors[1] = A;
        if (A.name == 'EAnimatedObject1')
            SoundActors[2] = A;
    }

    if (!bInit)
    {
        bInit = true;
        AleksPlayed = 0;
        ChainAleks = 0;
        OKforFinale = 0;
        ShootoutStarted = 0;
        SamSpottedOnce = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
    Log("This is the pattern for the Osprey and the Final cutscene");
    // cazzhmir - member AI events only matter during the shootout, any jump before then would cut a running cutscene
    DisableMessages(true, false);
IsOspreySafe:
    Log("Checking to see if the SAMs and Server are deactivated so the Osprey can come.");
    CheckVariables(V3_4_3Severonickel(Level.VarObject).OneSAMActive, PEDOT_Equal, 0, 'CheckServer');
    End();
CheckServer:
    Log("The SAMs are down, checking the server");
    CheckVariables(V3_4_3Severonickel(Level.VarObject).ServerActive, PEDOT_Equal, 0, 'SetUp');
    End();
SetUp:
    Log("It is safe to put the Osprey and other actors in their final positions.");
    LockDoor('DoorLockedTilEnd', false, true);
    ChangeVariableValue(OKforFinale, 1, PEDVMT_SetTo);
    // cazzhmir - the hidden hover Osprey starts its hum now, far outside the play area, so its slow fade-in is over before the cutscene
    SoundActors[2].PlaySound(Sound'Vehicules.Play_OspreyIdle', SLOT_SFX);
    // cazzhmir - the Osprey cutscene now waits for EEventTrigger5, unless Sam already passed it
    CheckVariables(AleksPlayed, PEDOT_Equal, 1, 'OspreyCutscene');
    End();
OspreyCutscene:
    Log("Osprey flies over the map and the two courtyard SAMs explode");
    // Joshua - Hack to prevent PlayerIdentified from explosion during cinematic
    EAIController(Characters[6]).bNotInStats = true;
    EAIController(Characters[7]).bNotInStats = true;
    EAIController(Characters[8]).bNotInStats = true;
    // cazzhmir - the courtyard guards must not hear the SAM blasts
    SendPatternEvent('CourtyardSniperX', 'SAMBlastsStart');
    // cazzhmir - opening shot of the hovering Osprey, framed to look like open sky, hidden until now
    CinCamera(0, 'Finale05Cam', 'Finale05Foc', );
    SendUnrealEvent('OspreyHover');
    Sleep(2);
    // cazzhmir - swap to the landed Osprey: the hover one is destroyed by a silent charge, the landed one appears
    SoundActors[2].PlaySound(Sound'Vehicules.Stop_OspreyIdle', SLOT_SFX);
    SendUnrealEvent('OspreyHoverKill');
    SendUnrealEvent('Osprey');
    CinCamera(0, 'Finale10Cam', 'Finale10Foc', );
    // cazzhmir - the landed Osprey's hum starts half a second after the hover one's stop, a stop sent with it would kill it
    Sleep(0.5);
    SoundActors[1].PlaySound(Sound'Vehicules.Play_OspreyIdle', SLOT_SFX);
    Sleep(0.5);
    SendUnrealEvent('SAM2Boom');
    Sleep(0.5);
    SendUnrealEvent('SAM2Boom');
    Sleep(1);
    CinCamera(0, 'Finale20Cam', 'Finale20Foc', );
    Sleep(0.25);
    SendUnrealEvent('SAM1Boom');
    Sleep(0.75);
    SendUnrealEvent('SAM1Boom');
    // cazzhmir - SAM3 was moved off the escape route, it goes down with the courtyard SAMs, set in the map to only change its mesh
    SendUnrealEvent('SAM3Boom');
    SendUnrealEvent('SAM3Boom');
    // cazzhmir - when Sam is at the train yard, cut straight to Alekseevich instead of back to Sam
    CheckVariables(ChainAleks, PEDOT_Equal, 1, 'OspreyToAleks');
    CinCamera(1, , , );
    // Joshua - Hack to prevent PlayerIdentified from explosion during cinematic
    EAIController(Characters[6]).bNotInStats = false;
    EAIController(Characters[7]).bNotInStats = false;
    EAIController(Characters[8]).bNotInStats = false;
    Sleep(2);
    SendPatternEvent('CourtyardSniperX', 'SAMBlastsEnd');
    End();
OspreyToAleks:
    Log("The SAMs are down, hold on the explosion and cut to Alekseevich");
    // Joshua - Hack to prevent PlayerIdentified from explosion during cinematic
    EAIController(Characters[6]).bNotInStats = false;
    EAIController(Characters[7]).bNotInStats = false;
    EAIController(Characters[8]).bNotInStats = false;
    Sleep(1);
    Jump('AleksDies');
    End();
TrainYardCutscenes:
    Log("Sam reached the train yard, play the Osprey cutscene first if it is earned, then Alekseevich");
    ChangeVariableValue(AleksPlayed, 1, PEDVMT_SetTo);
    CheckVariables(OKforFinale, PEDOT_Equal, 1, 'ChainCutscenes');
    Jump('AleksDies');
    End();
ChainCutscenes:
    Log("Both objectives are done, chain the Osprey cutscene into Alekseevich");
    ChangeVariableValue(ChainAleks, 1, PEDVMT_SetTo);
    Jump('OspreyCutscene');
    End();
AleksDies:
    Log("Alekseevich finally gives in and blows hisself away.");
    CinCamera(0, 'Aleks01Cam', 'Aleks01Foc', );
    EAIController(Characters[9]).bIgnoreDamage = false; // Joshua - Allow Alekseevich to take damage now for scripted death
    // cazzhmir - he looks left before setting off, the first shot holds for the length of the look
    Goal_Set(9, GOAL_Action, 9, , , , , 'LookStNmLt0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(9, GOAL_Action, );
    Goal_Default(9, GOAL_Guard, 0, , , , 'AleksEndPoint', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Sleep(2);
    // cazzhmir - the SAM blasts are over when this follows the Osprey cutscene, harmless when it plays alone
    SendPatternEvent('CourtyardSniperX', 'SAMBlastsEnd');
    // cazzhmir - at his end point he turns left to the window, his back to Aleks02Cam
    // cazzhmir - the guard goal takes over on arrival, so it needs the window as its focus too or he turns back to his start
    Goal_Default(9, GOAL_Guard, 0, , 'Aleks02Foc', , 'AleksEndPoint', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(9, GOAL_MoveTo, 9, , 'Aleks02Foc', , 'AleksEndPoint', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(9, GOAL_MoveTo, );
    // cazzhmir - the second shot gets its own target instead of reusing Aleks01Foc
    CinCamera(0, 'Aleks02Cam', 'Aleks02Foc', );
    Subtitle(Localize("P_3_4_3_Sev_TrainYard", "Speech_0001L", "Localization\\P_3_4_3Severonickel"));
    Talk(Sound'S3_4_3Voice.Play_34_60_01', 9, , true, 0);
    Sleep(0.1);
    Close();
    Goal_Set(9, GOAL_Action, 9, , 'Aleks02Foc', , 'Aleks02Foc', 'CiggStNmBg0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Sleep(0.75);
    // cazzhmir - cut away to the Lenin portrait as he shoots himself
    CinCamera(0, 'Aleks03Cam', 'Aleks03Foc', );
    Sleep(0.5);
    // cazzhmir - cinematic cheat: the shot plays from a sound actor just off Aleks03Cam, toward the colonel, so it is loud but still placed
    SoundActors[0].PlaySound(Sound'Gun.Play_M16ASingleShot', SLOT_SFX);
    KillNPC(9, false, false);
    Sleep(1.5);
    CinCamera(1, , , );
    End();
LaunchTest:
    Log("Checking if its okay to launch the finale");
    // cazzhmir - the door sends this every time it opens, the shootout only starts once
    CheckVariables(ShootoutStarted, PEDOT_Equal, 1, 'WilkesHold');
    CheckVariables(OKforFinale, PEDOT_Equal, 1, 'BlastOff');
    End();
DoNothing:
    End();
BlastOff:
    Log("Sam steps out, the spetsnaz burst out of the garage and Wilkes goes down");
    ChangeVariableValue(ShootoutStarted, 1, PEDVMT_SetTo);
    // cazzhmir - the group stays deaf to Sam for the whole cutscene
    SetExclusivity(true);
    PlayerMove(false);
    // cazzhmir - Wilkes and the garage spetsnaz sit with their AI off until now, Wilkes has his own group WilkesDown
    ToggleGroupAI(true, 'GrandFinale', 'WilkesDown', '', '', '', '');
    Teleport(1, 'WilkesIn');
    Goal_Default(1, GOAL_Guard, 0, , , , 'WilkesDies', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    // cazzhmir - Finale30: Osprey establishing shot, Sam in the corner at the door
    CinCamera(0, 'Finale30Cam', 'Finale30Foc', );
    Sleep(3);
    // cazzhmir - Finale40: the garage doors start opening with the shot
    CinCamera(0, 'Finale40Cam', 'Finale40Foc', );
    SendUnrealEvent('FinalDoors');
    // cazzhmir - a move-and-attack to the guard node each one already stands on puts their default patterns into attack,
    // cazzhmir - which starts the Fisher theme now, without anyone aiming at the closed doors
    Goal_Set(3, GOAL_MoveAndAttack, 9, , , , 'FinMem3Guard', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(4, GOAL_MoveAndAttack, 9, , , , 'FinMem4Guard', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(5, GOAL_MoveAndAttack, 9, , , , 'FinMem5Guard', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    // cazzhmir - halfway up the doors are high enough to run under, so they head out during this shot
    Sleep(1.5);
    // cazzhmir - same set-up as the 2_2_3 outro's Osprey hunters: move to the node, then attack the target with the fire flag set
    Goal_Set(3, GOAL_MoveTo, 9, , , , 'FinMem3Attack', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(3, GOAL_Attack, 8, , 'OspreyTarget', 'OspreyTarget', 'FinMem3Attack', , true, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(3, GOAL_Guard, 9, , 'OspreyTarget', 'OspreyTarget', 'FinMem3Attack', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(4, GOAL_MoveTo, 9, , , , 'FinMem4Attack', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(4, GOAL_Attack, 8, , 'OspreyTarget', 'OspreyTarget', 'FinMem4Attack', , true, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(4, GOAL_Guard, 9, , 'OspreyTarget', 'OspreyTarget', 'FinMem4Attack', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(5, GOAL_MoveTo, 9, , , , 'FinMem5Attack', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(5, GOAL_Attack, 8, , 'OspreyTarget', 'OspreyTarget', 'FinMem5Attack', , true, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(5, GOAL_Guard, 9, , 'OspreyTarget', 'OspreyTarget', 'FinMem5Attack', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Sleep(1.5);
    // cazzhmir - Finale50: the spetsnaz reach their attack nodes and open fire on the Osprey
    CinCamera(0, 'Finale50Cam', 'Finale50Foc', );
    Sleep(4);
    // cazzhmir - Finale60: over Wilkes' shoulder, he returns fire and is hit near the end
    CinCamera(0, 'Finale60Cam', 'Finale60Foc', );
    Goal_Set(1, GOAL_Attack, 9, , 'spetsnaz', 'spetsnaz', , , false, , MOVE_JogAlert, , MOVE_CrouchJog);
    Sleep(2.5);
    // cazzhmir - he is hit and stays crouched, falls, sits up wounded and holds; he dies in the post-mission cutscene
    // cazzhmir - the whole chain is queued at once by priority, action into action never stands him up
    // cazzhmir - XxxxCrAlDn0 (22 frames at 8 fps, 2.75 s), cut to Finale65 at its frame 10, Finale70 when TalkDnAlNt0 starts
    ResetGoals(1);
    Goal_Set(1, GOAL_Action, 9, , , , , 'HurtCrAlAR0', false, , , , );
    Goal_Set(1, GOAL_Action, 8, , , , , 'XxxxCrAlDn0', false, , , , );
    Goal_Set(1, GOAL_Action, 7, , , , , 'TalkDnAlBg0', false, , , , );
    Goal_Set(1, GOAL_Action, 6, , , , , 'TalkDnAlNt0', false, , , , );
    Goal_Set(1, GOAL_Action, 6, , , , , 'TalkDnAlNt0', false, , , , );
    Goal_Set(1, GOAL_Action, 6, , , , , 'TalkDnAlNt0', false, , , , );
    // cazzhmir - hurt 2.0 s plus frame 10 of the fall (10 / 8 fps = 1.25 s)
    Sleep(3.25);
    // cazzhmir - Finale65: the rest of the fall (1.5 s) and the sit-up (1.0 s)
    CinCamera(0, 'Finale65Cam', 'Finale65Foc', );
    Sleep(2.5);
    // cazzhmir - Finale70: Wilkes is down but alive, holding TalkDnAlNt0
    CinCamera(0, 'Finale70Cam', 'Finale70Foc', );
    Sleep(3);
    CinCamera(1, , , );
    PlayerMove(true);
    // cazzhmir - back to gameplay, the spetsnaz keep firing on the Osprey until they spot Sam
    DisableMessages(false, false);
    Jump('WilkesHold');
WilkesHold:
    // cazzhmir - one more TalkDnAlNt0 (1.375 s) just before the last one ends, so his list never runs empty
    // cazzhmir - every jump into this pattern after the cutscene comes back here
    Goal_Set(1, GOAL_Action, 6, , , , , 'TalkDnAlNt0', false, , , , );
    Sleep(1.2);
    Jump('WilkesHold');
SamSpotted:
    Log("The spetsnaz spotted Sam, they turn their guns on him");
    // cazzhmir - one reaction is enough, the events keep coming while they see him
    CheckVariables(SamSpottedOnce, PEDOT_Equal, 1, 'WilkesHold');
    ChangeVariableValue(SamSpottedOnce, 1, PEDVMT_SetTo);
    // cazzhmir - same as 2_2_3 GuardPatrolA: attack goals on Sam from their positions, then the default AI joins in
    // cazzhmir - no ResetGoals, their guard default stays as the goal to fall back on
    Goal_Set(3, GOAL_Attack, 9, , 'PLAYER', 'PLAYER', 'FinMem3Attack', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(4, GOAL_Attack, 9, , 'PLAYER', 'PLAYER', 'FinMem4Attack', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(5, GOAL_Attack, 9, , 'PLAYER', 'PLAYER', 'FinMem5Attack', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    SetExclusivity(false);
    Jump('WilkesHold');
Boarded:
    Log("Sam is aboard, close the bay door and end the mission");
    DisableMessages(true, true);
    PlayerMove(false);
    // cazzhmir - this jump ended the WilkesHold loop, so top up his holds to cover the door close
    Goal_Set(1, GOAL_Action, 6, , , , , 'TalkDnAlNt0', false, , , , );
    Goal_Set(1, GOAL_Action, 6, , , , , 'TalkDnAlNt0', false, , , , );
    Goal_Set(1, GOAL_Action, 6, , , , , 'TalkDnAlNt0', false, , , , );
    // cazzhmir - the landed Osprey's second triggered animation is the 3.4 second door close
    SendUnrealEvent('Osprey');
    // cazzhmir - when the close ends the Osprey holds OSP_Fold_nt, door shut, set as its second NeutralAnims entry in the map
    Sleep(3.4);
    GameOver(true, 0);
    // cazzhmir - the world keeps running behind the mission complete screen, so keep Wilkes in his hold
    Jump('WilkesHold');
}
