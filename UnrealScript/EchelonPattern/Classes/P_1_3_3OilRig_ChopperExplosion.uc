//=============================================================================
// P_1_3_3OilRig_ChopperExplosion
//=============================================================================
class P_1_3_3OilRig_ChopperExplosion extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int AlreadyFlag;
var int Early;
var int Ready;
var int Regular;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        default:
            break;
        }
    }
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        // Joshua - These are the NPCs who explode from the chopper cinematic, it shouldn't be included in stats
        if (P.name == 'EGeorgianSoldier6')
        {
            Characters[1] = P.controller;
            EAIController(Characters[1]).bNotInStats = true;
        }
        if (P.name == 'EGeorgianSoldier7')
        {
            Characters[2] = P.controller;
            EAIController(Characters[2]).bNotInStats = true;
        }
        if (P.name == 'EGeorgianSoldier8')
        {
            Characters[3] = P.controller;
            EAIController(Characters[3]).bNotInStats = true;
        }
        if (P.name == 'EGeorgianSoldier9')
        {
            Characters[4] = P.controller;
            EAIController(Characters[4]).bNotInStats = true;
        }
    }

    if (!bInit)
    {
    bInit = true;
    AlreadyFlag = 0;
    Early = 0;
    Ready = 0;
    Regular = 0;
    }

}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
BoomSya:
    Log("Sidewinder missile slams into the Georgian helicopter.");
    CheckVariables(Ready, PEDOT_Equal, 0, 'Null');
    CheckVariables(Early, PEDOT_Equal, 1, 'AlreadyDone');
    CheckVariables(Regular, PEDOT_Equal, 1, 'Null');
    ChangeVariableValue(Regular, 1, PEDVMT_SetTo);
    DisableMessages(true, true);
    SendUnrealEvent('StairBlocker');
    SendUnrealEvent('ChopperCineDisable');
    SendUnrealEvent('ChopperCineDisableTwo');
    CinCamera(0, 'cameralocus', 'newone', );
    SendPatternEvent('TopDudes', 'GoodEyeOpen');
    SendUnrealEvent('Missile');
    SendUnrealEvent('MissileSmoke');
    SendUnrealEvent('BoatMover');
    SendUnrealEvent('BoatWreckMover');
    Sleep(1.8);
    SendPatternEvent('DannyAI', 'JerkOff');
    SendPatternEvent('JustinAI', 'JerkOff');
    LockDoor('SassyDoor', false, true);
    LockDoor('Otherdoor', false, true);
    LockDoor('fencedooruno', false, true);
    LockDoor('fencedoordos', false, true);
    SendUnrealEvent('ChopChop');
    ShakeCamera(1600, 14000, 2750);
    KillNPC(1, false, false);
    KillNPC(2, false, false);
    KillNPC(3, false, false);
    KillNPC(4, false, false);
mojo:
    Log("");
    SendPatternEvent('Merctech2AI', 'Boom');
    SendPatternEvent('escort2AI', 'ChopChop');
    SendPatternEvent('USCorpse', 'DieGorman');
    Sleep(2.5);
    ShakeCamera(700, 20000, 4000);
    SendUnrealEvent('ChopperSecondaryExplosion');
    Sleep(0.75);
    ShakeCamera(500, 20000, 4000);
    SendUnrealEvent('ChopperSecondaryExplosionTwo');
    Sleep(0.25);
    ShakeCamera(460, 22000, 3600);
    SendUnrealEvent('ChopperSecondaryExplosionThree');
    Sleep(0.25);
    ShakeCamera(400, 22000, 3600);
    SendUnrealEvent('ChopperSecondaryExplosionThree');
    Sleep(1.75);
    CinCamera(1, , , );
    DisableMessages(false, false);
    SendUnrealEvent('ChopperCineEnableTwo');
    SendUnrealEvent('StairBlocker');
    Teleport(1, 'ChopDeadOne');
    Teleport(2, 'ChopDeadTwo');
    Teleport(3, 'ChopDeadThree');
    Teleport(4, 'ChopDeadFour');
    CinCamera(0, 'RunCamera', 'RunTarget', );
    Sleep(1);
    SendUnrealEvent('PostChopExpExp');
    ShakeCamera(700, 14000, 4444);
    Sleep(2);
    CinCamera(1, , , );
    SendUnrealEvent('ChopperCineEnable');
    Sleep(14);
    SendUnrealEvent('PostChopExpExp');
    ShakeCamera(700, 16000, 4000);
    End();
AlreadyDone:
    Log("Cinematic starts here if chop already blown.");
    CheckVariables(AlreadyFlag, PEDOT_Equal, 1, 'Null');
    ChangeVariableValue(AlreadyFlag, 1, PEDVMT_SetTo);
    SendPatternEvent('MercTech2AI', 'BoomTwo');
    SendPatternEvent('escort2AI', 'ChopChopTwo');
    CinCamera(0, 'RunCamera', 'RunTarget', );
    Sleep(2);
    SendUnrealEvent('PostChopExpExp');
    SendPatternEvent('USCorpse', 'DieGorman');
    SendPatternEvent('DannyAI', 'JerkOff');
    SendPatternEvent('JustinAI', 'JerkOff');
    ShakeCamera(700, 14000, 4444);
    Sleep(2);
    CinCamera(1, , , );
    End();
Panic:
    Log("This is when we kill the danca!  Death of The Prodigy danca!!  Everybody run around like chickens with their heads cut off!");
    ChangeGroupState('s_alert');
    SetExclusivity(true);
    Goal_Default(1, GOAL_Patrol, 2, , , , 'Lars1_100', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Default(2, GOAL_Patrol, 2, , , , 'James1_100', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Default(3, GOAL_Patrol, 2, , , , 'Jason1_100', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(4, GOAL_Patrol, 2, , , , 'Kirk1_100', , false, , MOVE_JogAlert, , MOVE_JogAlert);
Ready:
    Log("Primes the chopper explosion.");
    ChangeVariableValue(Ready, 1, PEDVMT_SetTo);
Null:
    End();
EarlyChop:
    Log("Sam is being naughty and getting on the top floor early, so like a spiteful god I shall remove his stairway to the heavens.");
    CheckVariables(Regular, PEDOT_Equal, 1, 'Null');
    CheckVariables(Early, PEDOT_Equal, 1, 'Null');
    ChangeVariableValue(Early, 1, PEDVMT_SetTo);
    SendUnrealEvent('ChopChop');
    ShakeCamera(1500, 14000, 2750);
    KillNPC(1, false, true);
    KillNPC(2, false, true);
    KillNPC(3, false, true);
    KillNPC(4, false, true);
    SendPatternEvent('TopDudes', 'EarlyChop');
    SendPatternEvent('Blindsider', 'EarlyChop');
    Teleport(1, 'ChopDeadOne');
    Teleport(2, 'ChopDeadTwo');
    Teleport(3, 'ChopDeadThree');
    Teleport(4, 'ChopDeadFour');
    End();
}
