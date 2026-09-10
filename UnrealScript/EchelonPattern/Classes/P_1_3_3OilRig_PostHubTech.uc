//=============================================================================
// P_1_3_3OilRig_PostHubTech
//=============================================================================
class P_1_3_3OilRig_PostHubTech extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int BlahDoor;
var int FireComplete;
var int HallCrash;
var int HubWindow;
var int LaptopAcquired;
var int PathSelected;
var int SpecialDoor;
var int Teased;
var int TechRanAlready;
var int Trippin;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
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

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "BlahDoor =" @ BlahDoor $ "LINE_BREAK" ;
    strOutput = strOutput @ "FireComplete =" @ FireComplete $ "LINE_BREAK" ;
    strOutput = strOutput @ "HallCrash =" @ HallCrash $ "LINE_BREAK" ;
    strOutput = strOutput @ "HubWindow =" @ HubWindow $ "LINE_BREAK" ;
    strOutput = strOutput @ "LaptopAcquired =" @ LaptopAcquired $ "LINE_BREAK" ;
    strOutput = strOutput @ "PathSelected =" @ PathSelected $ "LINE_BREAK" ;
    strOutput = strOutput @ "SpecialDoor =" @ SpecialDoor $ "LINE_BREAK" ;
    strOutput = strOutput @ "Teased =" @ Teased $ "LINE_BREAK" ;
    strOutput = strOutput @ "TechRanAlready =" @ TechRanAlready $ "LINE_BREAK" ;
    strOutput = strOutput @ "Trippin =" @ Trippin $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EMercenaryTechnician1')
        {
            Characters[1] = P.controller;
            EAIController(Characters[1]).bAllowKnockout = true;
        }
    }

    if (!bInit)
    {
        bInit = true;
        BlahDoor = 0;
        FireComplete = 0;
        HallCrash = 0;
        HubWindow = 0;
        LaptopAcquired = 0;
        PathSelected = 0;
        SpecialDoor = 0;
        Teased = 0;
        TechRanAlready = 0;
        Trippin = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
RunAway:
    Log("Switcharoo.");
    SendUnrealEvent('Jed2Enable');
    Teleport(1, 'Piotr_3500');
    Goal_Set(1, GOAL_Wait, 1, , 'MiddleComp', 'MiddleComp', , , false, , , , );
    End();
Run:
    Log("Starts Jed a runnin");
    SendUnrealEvent('HubDoor2');
    SendPatternEvent('Blindsider', 'Hub');
    ChangeVariableValue(HubWindow, 1, PEDVMT_SetTo);
    ResetGoals(1);
    ChangeState(1, 's_alert');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'HubJunctionNode', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveTo, 8, , , , 'midstairs', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    WaitForGoal(1, GOAL_MoveTo, );
    WaitForGoal(1, GOAL_MoveTo, );
    Teleport(1, 'TechHold2');
    End();
Boom:
    Log("Post-chopper explosion.");
    Sleep(4);
    Teleport(1, 'midstairs');
    Sleep(0.25);
    Goal_Set(1, GOAL_MoveTo, 8, , , , 'RunningShot', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Sleep(5.5);
    Teleport(1, 'TechHold2');
    SendPatternEvent('FireAI', 'Flame2');
    Goal_Set(1, GOAL_Wait, 7, , , , , , true, , , , );
    End();
BoomTwo:
    Log("Cinematic pattern for Piotr, minus explosion.  This is a backup pattern.");
    Teleport(1, 'midstairs');
    Goal_Set(1, GOAL_MoveTo, 8, , , , 'RunningShot', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Sleep(5.5);
    Teleport(1, 'TechHold2');
    SendPatternEvent('FireAI', 'Flame2');
    Goal_Set(1, GOAL_Wait, 7, , , , , , true, , , , );
    End();
Tease:
    Log("This is the Piotr Tease sequence.");
    SendPatternEvent('LastHurdleAI', 'Fight');
    ResetGoals(1);
    Teleport(1, 'Teaser');
    LockDoor('FenceDoorC', false, true);
    SendUnrealEvent('FenceDoorC');
    Sleep(0.1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'TeleOut', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    SendUnrealEvent('TeaseCineDisable');
    CinCamera(0, 'TeaseCineLocus', 'TeaseCineFocus', );
    Sleep(7.8);
    CinCamera(1, , , );
    ChangeVariableValue(Teased, 1, PEDVMT_SetTo);
    SendUnrealEvent('TeaseCineEnable');
    AddRecon(class 'EReconInfWaterValve');
    Teleport(1, 'TechHold2');
    ResetGoals(1);
    Sleep(3);
    SendUnrealEvent('AfterTeaseExplosionSound');
    ShakeCamera(600, 20000, 4000);
    End();
NaughtySam:
    Log("Will collapse the hallway if Sam is going the wrong way instead of into the Fire Room.");
    CheckVariables(Teased, PEDOT_Equal, 0, 'Jojo');
    CheckVariables(HallCrash, PEDOT_Equal, 1, 'Jojo');
    ChangeVariableValue(HallCrash, 1, PEDVMT_SetTo);
    ShakeCamera(888, 20000, 4444);
    SendUnrealEvent('HallCrashDisp');
    End();
Staircrash:
    Log("What is this Staircrash, a virus, a religion or what?  What's the difference?");
    CheckVariables(Trippin, PEDOT_Equal, 0, 'Jojo');
    Log("Take em out (flag check passed).");
    GoalCompleted('1_3_3');
    SendPatternEvent('LambertAI', 'GetOut');
    ChangeVariableValue(LaptopAcquired, 1, PEDVMT_SetTo);
    End();
Jojo:
    Log("Mojo");
    End();
LaptopCheck:
    Log("Checks to see if the laptop has been acquired before the level switch.");
    CheckVariables(LaptopAcquired, PEDOT_Equal, 0, 'Jojo');
    SendPatternEvent('LambertAI', 'LevelSwitch');
    End();
Telegize:
    Log("Has the fire room been activated?  If so, teleport Piotr.");
    CheckVariables(FireComplete, PEDOT_Equal, 0, 'Jojo');
    CheckVariables(SpecialDoor, PEDOT_Equal, 1, 'Jojo');
    ChangeVariableValue(Trippin, 1, PEDVMT_SetTo);
    SendUnrealEvent('FenceDoor');
    JumpRandom('Tele1', 0.37, 'Tele2', 0.70, 'Tele3', 1.00, , , , );
Tele1:
    Teleport(1, 'Piotr_900');
    Jump('RunLikeHell');
Tele2:
    Teleport(1, 'Danny_100');
    Jump('RunLikeHell');
Tele3:
    Teleport(1, 'Kittie');
RunLikeHell:
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'Adam_700', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveTo, 8, , , , 'Maynard_500', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveTo, 7, , , , 'Piotr_300', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveTo, 6, , , , 'PiotrTele', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(1, GOAL_Stop, 2, , 'Trashed', 'Trashed', 'PiotrTele', 'WaitCrAlFd0', false, 999999, , , );
    End();
FireComplete:
    Log("FireRoom activated, Piotr teleport flag now TRUE.");
    ChangeVariableValue(FireComplete, 1, PEDVMT_SetTo);
    End();
EarlyHallCrash:
    Log("Collapses the hall if somebody goes this way too early.");
    CheckVariables(HubWindow, PEDOT_Equal, 0, 'Jojo');
    CheckVariables(HallCrash, PEDOT_Equal, 1, 'Jojo');
    ChangeVariableValue(HallCrash, 1, PEDVMT_SetTo);
    ShakeCamera(888, 20000, 4444);
    SendUnrealEvent('HallCrashDisp');
    End();
HallCrash:
    Log("Bring it down, suck it down.");
    CheckVariables(FireComplete, PEDOT_Equal, 0, 'Jojo');
    CheckVariables(HallCrash, PEDOT_Equal, 1, 'Jojo');
    ChangeVariableValue(HallCrash, 1, PEDVMT_SetTo);
    ShakeCamera(888, 20000, 4444);
    SendUnrealEvent('HallCrashDisp');
    End();
BlahDoor:
    Log("The boring door, but it's got an explosion!");
    CheckVariables(FireComplete, PEDOT_Equal, 0, 'Jojo');
    CheckVariables(BlahDoor, PEDOT_Equal, 1, 'Jojo');
    ChangeVariableValue(BlahDoor, 1, PEDVMT_SetTo);
    CheckVariables(PathSelected, PEDOT_Equal, 1, 'Jojo');
    ChangeVariableValue(PathSelected, 1, PEDVMT_SetTo);
    LockDoor('FenceDoorB', false, true);
    SendUnrealEvent('FenceDoorB');
    End();
StartYoEngines:
    Log("Teleport and run for the hills, yo.");
    CheckVariables(BlahDoor, PEDOT_Equal, 0, 'Jojo');
    CheckVariables(TechRanAlready, PEDOT_Equal, 1, 'Jojo');
    ChangeVariableValue(TechRanAlready, 1, PEDVMT_SetTo);
    ResetGoals(1);
    DisableMessages(true, false);
    Teleport(1, 'Adam_1450');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'schitzoone', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveTo, 8, , , , 'schitzotwo', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveTo, 7, , , , 'schitzothree', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveTo, 6, , , , 'PreKyuss', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveTo, 5, , , , 'schitzofive', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveTo, 4, , , , 'Danny_0', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveTo, 3, , , , 'Adam_400', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveTo, 2, , , , 'PiotrTele', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_Stop, 1, , 'BoatFocus', 'BoatFocus', 'PiotrTele', 'WaitCrAlFd0', false, 999999, , , );
    End();
SpecialDoor:
    Log("If Sam comes out of the fire room through the bestest of doors.  Sassy!");
    CheckVariables(FireComplete, PEDOT_Equal, 0, 'Jojo');
    CheckVariables(SpecialDoor, PEDOT_Equal, 1, 'Jojo');
    ChangeVariableValue(SpecialDoor, 1, PEDVMT_SetTo);
    CheckVariables(PathSelected, PEDOT_Equal, 1, 'Jojo');
    ChangeVariableValue(PathSelected, 1, PEDVMT_SetTo);
    LockDoor('FenceDoorA', false, true);
    SendUnrealEvent('FenceDoorA');
    ResetGoals(1);
    DisableMessages(true, false);
    Teleport(1, 'RunRunRun');
    Goal_Default(1, GOAL_Guard, 0, , , , 'RunRunRun', , false, , , , );
    Sleep(0.25);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'Adam_1300', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveTo, 8, , , , 'Adam_900', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveTo, 7, , , , 'Adam_700', , false, , MOVE_JogAlert, , MOVE_WalkAlert);
    Goal_Set(1, GOAL_MoveTo, 6, , , , 'Adam_300', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveTo, 5, , , , 'PiotrTele', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(1, GOAL_Stop, 2, , 'BoatFocus', 'BoatFocus', 'PiotrTele', 'WaitCrAlFd0', false, 999999, , , );
    End();
LeetDoor:
    Log("An even better than bestest door!  Extra 1337!!  ULTRA-SASSY!!!");
    CheckVariables(FireComplete, PEDOT_Equal, 0, 'Jojo');
    CheckVariables(SpecialDoor, PEDOT_Equal, 1, 'Jojo');
    ChangeVariableValue(SpecialDoor, 1, PEDVMT_SetTo);
    CheckVariables(PathSelected, PEDOT_Equal, 1, 'Jojo');
    ChangeVariableValue(PathSelected, 1, PEDVMT_SetTo);
    ResetGoals(1);
    DisableMessages(true, false);
    Teleport(1, 'leettwo');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'Adam_1000', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveTo, 7, , , , 'Adam_700', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_MoveTo, 5, , , , 'PiotrTele', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Default(1, GOAL_Stop, 2, , 'BoatFocus', 'BoatFocus', 'PiotrTele', 'WaitCrAlFd0', false, 999999, , , );
    End();
Done:
    Log("Piotr killed/unconscious.");
    SendPatternEvent('LambertAI', 'GetOut');
    End();
Kerplunk:
    Log("Under the sea...");
    DisableMessages(true, true);
    SetExclusivity(true);
    SendPatternEvent('LambertAI', 'Over');
    End();
Nothingness:
    End();
}
