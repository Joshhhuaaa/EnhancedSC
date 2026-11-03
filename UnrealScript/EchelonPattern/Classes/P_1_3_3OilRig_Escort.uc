//=============================================================================
// P_1_3_3OilRig_Escort
//=============================================================================
class P_1_3_3OilRig_Escort extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S1_3_3Voice.uax
#exec OBJ LOAD FILE=..\Sounds\DestroyableObjet.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int bHubDoor1Opened;
var int BridgeTrigger;
var int Check1;
var int Check1Adam;
var int Check1Maynard;
var int Check1Piotr;
var int Check2;
var int Check2Adam;
var int Check2Maynard;
var int Check2Piotr;
var int Check3;
var int Check3Adam;
var int Check3Maynard;
var int Check3Piotr;
var int Check4Adam;
var int Check4Maynard;
var int Check4Piotr;
var int Check5Adam;
var int Check5Maynard;
var int Check5Piotr;
var int Check6;
var int Check6Adam;
var int Check6Maynard;
var int Check6Piotr;
var int CookingWithSausage;
var int DonkeyTown;
var int FirstTimeWarning;
var int KitchenPosition;
var int OverGame;
var int SecondTimeWarning;
var int SpecCase;
var int SpeechRun;
var int Started;
var int TeleportHack;
var int ThirdTimeWarning;
var int WhatWasThat;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('GameOverMan');
            break;
        case AI_GRABBED:
            EventJump('GameOverMan');
            break;
        case AI_HEAR_RICOCHET:
            EventJump('WhatWasThat');
            break;
        case AI_HEAR_SOMETHING:
            EventJump('WhatWasThat');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('GameOverMan');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('GameOverMan');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('GameOverMan');
            break;
        case AI_UNCONSCIOUS:
            EventJump('GameOverMan');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "bHubDoor1Opened =" @ bHubDoor1Opened $ "LINE_BREAK" ;
    strOutput = strOutput @ "BridgeTrigger =" @ BridgeTrigger $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check1 =" @ Check1 $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check1Adam =" @ Check1Adam $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check1Maynard =" @ Check1Maynard $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check1Piotr =" @ Check1Piotr $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check2 =" @ Check2 $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check2Adam =" @ Check2Adam $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check2Maynard =" @ Check2Maynard $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check2Piotr =" @ Check2Piotr $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check3 =" @ Check3 $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check3Adam =" @ Check3Adam $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check3Maynard =" @ Check3Maynard $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check3Piotr =" @ Check3Piotr $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check4Adam =" @ Check4Adam $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check4Maynard =" @ Check4Maynard $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check4Piotr =" @ Check4Piotr $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check5Adam =" @ Check5Adam $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check5Maynard =" @ Check5Maynard $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check5Piotr =" @ Check5Piotr $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check6 =" @ Check6 $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check6Adam =" @ Check6Adam $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check6Maynard =" @ Check6Maynard $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check6Piotr =" @ Check6Piotr $ "LINE_BREAK" ;
    strOutput = strOutput @ "CookingWithSausage =" @ CookingWithSausage $ "LINE_BREAK" ;
    strOutput = strOutput @ "DonkeyTown =" @ DonkeyTown $ "LINE_BREAK" ;
    strOutput = strOutput @ "FirstTimeWarning =" @ FirstTimeWarning $ "LINE_BREAK" ;
    strOutput = strOutput @ "KitchenPosition =" @ KitchenPosition $ "LINE_BREAK" ;
    strOutput = strOutput @ "OverGame =" @ OverGame $ "LINE_BREAK" ;
    strOutput = strOutput @ "SecondTimeWarning =" @ SecondTimeWarning $ "LINE_BREAK" ;
    strOutput = strOutput @ "SpecCase =" @ SpecCase $ "LINE_BREAK" ;
    strOutput = strOutput @ "SpeechRun =" @ SpeechRun $ "LINE_BREAK" ;
    strOutput = strOutput @ "Started =" @ Started $ "LINE_BREAK" ;
    strOutput = strOutput @ "TeleportHack =" @ TeleportHack $ "LINE_BREAK" ;
    strOutput = strOutput @ "ThirdTimeWarning =" @ ThirdTimeWarning $ "LINE_BREAK" ;
    strOutput = strOutput @ "WhatWasThat =" @ WhatWasThat $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;
    local Actor A;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EMercenaryTechnician0')
            Characters[1] = P.controller;
        if (P.name == 'EGeorgianSoldier0')
            Characters[2] = P.controller;
        if (P.name == 'EGeorgianSoldier1')
            Characters[3] = P.controller;
    }

    ForEach AllActors(class'Actor', A)
    {
        if (A.name == 'ESoundTrigger24')
            SoundActors[0] = A;
        if (A.name == 'ESoundTrigger27')
            SoundActors[1] = A;
    }

    if (!bInit)
    {
        bInit = true;
        bHubDoor1Opened = 0;
        BridgeTrigger = 0;
        Check1 = 0;
        Check1Adam = 0;
        Check1Maynard = 0;
        Check1Piotr = 0;
        Check2 = 0;
        Check2Adam = 0;
        Check2Maynard = 0;
        Check2Piotr = 0;
        Check3 = 0;
        Check3Adam = 0;
        Check3Maynard = 0;
        Check3Piotr = 0;
        Check4Adam = 0;
        Check4Maynard = 0;
        Check4Piotr = 0;
        Check5Adam = 0;
        Check5Maynard = 0;
        Check5Piotr = 0;
        Check6 = 0;
        Check6Adam = 0;
        Check6Maynard = 0;
        Check6Piotr = 0;
        CookingWithSausage = 0;
        DonkeyTown = 0;
        FirstTimeWarning = 0;
        KitchenPosition = 0;
        OverGame = 0;
        SecondTimeWarning = 0;
        SpecCase = 0;
        SpeechRun = 0;
        Started = 0;
        TeleportHack = 0;
        ThirdTimeWarning = 0;
        WhatWasThat = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
BoatDock:
    Log("And so, it begins.");
    ChangeVariableValue(Started, 1, PEDVMT_SetTo);
    SendPatternEvent('HOSERS', 'Boat');
    Teleport(1, 'PiotrTele');
    Teleport(2, 'ATele');
    Teleport(3, 'BTele');
    SendPatternEvent('JustinAI', 'FortySixnTwo');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'Piotr_0', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(1, GOAL_Patrol, 8, , , , 'Piotr_0', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(2, GOAL_Stop, 9, , , , , , false, 2, , , );
    Goal_Set(2, GOAL_MoveTo, 8, , , , 'Maynard_0', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(2, GOAL_Patrol, 7, , , , 'Maynard_0', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(3, GOAL_Stop, 9, , , , , , false, 3.25, , , );
    Goal_Set(3, GOAL_MoveTo, 8, , , , 'Adam_0', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(3, GOAL_Patrol, 7, , , , 'Adam_0', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
Timer:
    Log("Time this byatch!!!");
    Sleep(96);
    ChangeVariableValue(FirstTimeWarning, 1, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'Hurry');
    Sleep(55);
    ChangeVariableValue(SecondTimeWarning, 1, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'HurryDeux');
    Sleep(33);
    ChangeVariableValue(ThirdTimeWarning, 1, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'TimeOut');
    End();
BridgeZone:
    Log("Bridgezone - volume trigger sets this flag.");
    CheckVariables(BridgeTrigger, PEDOT_Equal, 1, 'Null');
    ChangeVariableValue(BridgeTrigger, 1, PEDVMT_SetTo);
    CheckVariables(Check1, PEDOT_Equal, 1, 'SassySassquatch');
    End();
Check1Maynard:
    Log("Slide a mile six inches at a time (Maynard C1)");
    ChangeVariableValue(Check1Maynard, 1, PEDVMT_SetTo);
    Jump('Check1Filter');
    End();
Check1Piotr:
    Log("Piotr C1- Check it, check it.");
    ChangeVariableValue(Check1Piotr, 1, PEDVMT_SetTo);
    Jump('Check1Filter');
    End();
Check1Adam:
    Log("What you want and what you need don't mean a thing to me (Adam C1)");
    ChangeVariableValue(Check1Adam, 1, PEDVMT_SetTo);
    Jump('Check1Filter');
    End();
Check1Filter:
    Log("Processing Check1 flags..");
    CheckVariables(Check1Adam, PEDOT_Equal, 0, 'Null');
    CheckVariables(Check1Maynard, PEDOT_Equal, 0, 'Null');
    CheckVariables(Check1Piotr, PEDOT_Equal, 0, 'Null');
    SendPatternEvent('DispatcherHackerAI', 'Check1');
    Jump('Sassquatch');
    End();
Sassquatch:
    Log("SASSY");
    ChangeVariableValue(Check1, 1, PEDVMT_SetTo);
    CheckVariables(BridgeTrigger, PEDOT_Equal, 0, 'Timer');
SassySassquatch:
    Log("Super sassy!");
    CheckVariables(Check1Adam, PEDOT_Equal, 0, 'Null');
    CheckVariables(Check1Maynard, PEDOT_Equal, 0, 'Null');
    CheckVariables(Check1Piotr, PEDOT_Equal, 0, 'Null');
    SendUnrealEvent('Check1');
    End();
Jets:
    Log("What we need is jets.  We can't hope to take down a monkey of that size without jets.");
    Goal_Set(1, GOAL_Stop, 9, , , , , , false, 7.5, , , );
    Goal_Set(2, GOAL_Stop, 9, , , , , , false, 7.5, , , );
    Goal_Set(3, GOAL_Stop, 9, , , , , , false, 7.5, , , );
    End();
LookOut:
    Log("Incoming US attack.");
    SendUnrealEvent('FirstExplosion');
    SendPatternEvent('USCorpse', 'FirstExplosion');
    SendPatternEvent('JustinAI', 'Explosion');
    ShakeCamera(640, 16000, 3000);
    Goal_Set(1, GOAL_Action, 9, , , , , 'ReacStNmBB0', false, , , , );
    Goal_Set(2, GOAL_Action, 9, , , , , 'ReacStNmFd0', false, , , , );
    Goal_Set(3, GOAL_Action, 9, , , , , 'ReacStAlFd0', false, , , , );
    SendPatternEvent('TopDudes', 'Incoming');
    ChangeGroupState('s_alert');
    Subtitle(Localize("P_1_3_3OilRig_Escort", "Speech_0015L", "Localization\\P_1_3_3CaspianOilRefinery"));
    Talk(Sound'S1_3_3Voice.Play_13_35_01', 1, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_1_3_3OilRig_Escort", "Speech_0016L", "Localization\\P_1_3_3CaspianOilRefinery"));
    Talk(Sound'S1_3_3Voice.Play_13_35_02', 2, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_1_3_3OilRig_Escort", "Speech_0017L", "Localization\\P_1_3_3CaspianOilRefinery"));
    Talk(Sound'S1_3_3Voice.Play_13_35_03', 1, , true, 0);
    Sleep(0.01);
    Subtitle(Localize("P_1_3_3OilRig_Escort", "Speech_0018L", "Localization\\P_1_3_3CaspianOilRefinery"));
    Talk(Sound'S1_3_3Voice.Play_13_35_04', 2, , true, 0);
    Sleep(0.1);
    Close();
    End();
Check2Maynard:
    Log("Kinda like the way you're breathing, kinda like the way you're looking away (Maynard C2)");
    ChangeVariableValue(Check2Maynard, 1, PEDVMT_SetTo);
    Jump('Check2Filter');
    End();
Check2Piotr:
    Log("Piotr C2- Check it, check it.");
    ChangeVariableValue(Check2Piotr, 1, PEDVMT_SetTo);
    Jump('Check2Filter');
    End();
Check2Adam:
    Log("Like phosphorescent desert buttons, singing one familiar song (Adam C2)");
    ChangeVariableValue(Check2Adam, 1, PEDVMT_SetTo);
    Jump('Check2Filter');
    End();
Check2Filter:
    Log("Processing Check2 flags..");
    CheckVariables(Check2Adam, PEDOT_Equal, 0, 'Null');
    CheckVariables(Check2Maynard, PEDOT_Equal, 0, 'Null');
    CheckVariables(Check2Piotr, PEDOT_Equal, 0, 'Null');
    SendUnrealEvent('Check2');
    SendPatternEvent('DispatcherHackerAI', 'Check2');
    End();
Check2Trigger:
    Log("SAM's 2nd checkpoint.");
    ChangeVariableValue(Check2, 1, PEDVMT_SetTo);
    Jump('Check3Filter');
    End();
Check3Maynard:
    Log("Find a comfortable space, that's not only comfortable, but vulnerable (Maynard C3)");
    ChangeVariableValue(Check3Maynard, 1, PEDVMT_SetTo);
    Jump('Check3Filter');
    End();
Check3Piotr:
    Log("Piotr C3- Check it, check it.");
    ChangeVariableValue(Check3Piotr, 1, PEDVMT_SetTo);
    Jump('Check3Filter');
    End();
Check3Adam:
    Log("Jesus won't you fucking whistle, something but the past and done (Adam C3)");
    ChangeVariableValue(Check3Adam, 1, PEDVMT_SetTo);
    Jump('Check3Filter');
    End();
Check3Filter:
    Log("Processing Check3 flags..");
    CheckVariables(Check3Adam, PEDOT_Equal, 0, 'Null');
    CheckVariables(Check3Maynard, PEDOT_Equal, 0, 'Null');
    CheckVariables(Check3Piotr, PEDOT_Equal, 0, 'Null');
    CheckVariables(Check2, PEDOT_Equal, 0, 'Check3Timer');
    SendUnrealEvent('Check3');
    SendPatternEvent('DispatcherHackerAI', 'Check3');
    SendUnrealEvent('MachiDistractEnableZoneAI');
    SendPatternEvent('BoomTimerAI', 'BoomTimerTwoThree');
    End();
Check3Timer:
    Log("Sloth timer for the second checkpoint.");
    Sleep(33);
    CheckVariables(FirstTimeWarning, PEDOT_Equal, 1, 'C3T2');
    ChangeVariableValue(FirstTimeWarning, 1, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'Hurry');
    Sleep(25);
C3T2:
    Log("First timer warning already played, skipping to next.");
    CheckVariables(SecondTimeWarning, PEDOT_Equal, 1, 'C3T3');
    ChangeVariableValue(SecondTimeWarning, 1, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'HurryDeux');
    Sleep(33);
C3T3:
    Log("Second timer warning already played, skipping to next.");
    Sleep(5);
    SendPatternEvent('LambertAI', 'TimeOut');
    End();
Tense:
    Log("Plays the tension creating anim.");
    SendUnrealEvent('VisionHackVol');
    Goal_Set(3, GOAL_Action, 9, , , , , 'LookStNmRt2', false, , , , );
    WaitForGoal(1, GOAL_Action, 'endeth');
    Goal_Set(1, GOAL_Action, 9, , , , , 'LookStNmLt2', false, , , , );
    WaitForGoal(1, GOAL_Action, 'endeth');
endeth:
    SendUnrealEvent('VisionHackVol');
    End();
Check4Maynard:
    Log("And I want you to go there, and we'll meet you on the other side... (Maynard C4)");
    ChangeVariableValue(Check4Maynard, 1, PEDVMT_SetTo);
    ePawn(Characters[2].Pawn).Bark_Type = BARK_NormalGreeting;
    Talk(ePawn(Characters[2].Pawn).Sounds_Barks, 2, 0, false);
    Jump('Check4Filter');
    End();
Check4Piotr:
    Log("Piotr C4- Check it, check it.");
    ChangeVariableValue(Check4Piotr, 1, PEDVMT_SetTo);
    ePawn(Characters[1].Pawn).Bark_Type = BARK_NormalGreeting;
    Talk(ePawn(Characters[1].Pawn).Sounds_Barks, 1, 0, false);
    Jump('Check4Filter');
    End();
Check4Adam:
    Log("I have found some kind of sanity in this, sh!t blood and cum on my hands (Adam C4)");
    ChangeVariableValue(Check4Adam, 1, PEDVMT_SetTo);
    Jump('Check4Filter');
    End();
Check4Filter:
    Log("Processing Check4 flags..");
    CheckVariables(Check4Adam, PEDOT_Equal, 0, 'Null');
    CheckVariables(Check4Maynard, PEDOT_Equal, 0, 'Null');
    CheckVariables(Check4Piotr, PEDOT_Equal, 0, 'Null');
    CheckVariables(Check3, PEDOT_Equal, 0, 'Check4Timer');
    SendUnrealEvent('Check4');
    SendPatternEvent('DispatcherHackerAI', 'Check4');
    SendPatternEvent('BoomTimerAI', 'BoomTimerThreeFour');
    End();
Check3Trigger:
    Log("SAM's 3rd checkpoint.");
    ChangeVariableValue(Check3, 1, PEDVMT_SetTo);
    Jump('Check4Filter');
    End();
Check4Timer:
    Log("Sloth timer for the third checkpoint.");
    Sleep(22);
    CheckVariables(FirstTimeWarning, PEDOT_Equal, 1, 'C4T2');
    ChangeVariableValue(FirstTimeWarning, 1, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'Hurry');
    Sleep(22);
C4T2:
    Log("First timer warning already played, skipping to next.");
    CheckVariables(SecondTimeWarning, PEDOT_Equal, 1, 'C4T3');
    ChangeVariableValue(SecondTimeWarning, 1, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'HurryDeux');
    Sleep(20);
C4T3:
    Log("Second timer warning already played, YOU'RE SCREWED, BYATCH!!");
    Sleep(5);
    SendPatternEvent('LambertAI', 'TimeOut');
    End();
Check5Maynard:
    Log("Shrouding all the ground around me is this holy crow above me (Maynard C5)");
    CheckVariables(SpeechRun, PEDOT_Equal, 1, 'SpecCase');
    ChangeVariableValue(Check5Maynard, 1, PEDVMT_SetTo);
    Jump('Check5Filter');
    End();
Check5Piotr:
    Log("Piotr C5- Check it, check it.");
    CheckVariables(SpeechRun, PEDOT_Equal, 1, 'SpecCase');
    ChangeVariableValue(Check5Piotr, 1, PEDVMT_SetTo);
    Jump('Check5Filter');
    End();
Check5Adam:
    Log("I just want to start this over (Adam C5)");
    CheckVariables(SpeechRun, PEDOT_Equal, 1, 'SpecCase');
    ChangeVariableValue(Check5Adam, 1, PEDVMT_SetTo);
    Jump('Check5Filter');
    End();
Check5Filter:
    Log("Processing Check5 flags..");
    CheckVariables(Check5Adam, PEDOT_Equal, 0, 'Null');
    CheckVariables(Check5Maynard, PEDOT_Equal, 0, 'Null');
    CheckVariables(Check5Piotr, PEDOT_Equal, 0, 'Null');
    ChangeVariableValue(KitchenPosition, 1, PEDVMT_SetTo);
    SendPatternEvent('DispatcherHackerAI', 'Check5');
    SendPatternEvent('BoomTimerAI', 'BoomTimerFourFive');
    Jump('ArriveAtDeadEnd');
    End();
ArriveAtDeadEnd:
    Log("When the group arrives at the dead end.");
    ChangeVariableValue(CookingWithSausage, 1, PEDVMT_SetTo);
    CheckVariables(DonkeyTown, PEDOT_Equal, 1, 'Inroom');
    Jump('NotThere');
    End();
NotThere:
    Log("Uh oh Sam, you're too slow..");
    Sleep(33);
    CheckVariables(FirstTimeWarning, PEDOT_Equal, 1, 'natchtwo');
    ChangeVariableValue(FirstTimeWarning, 1, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'Hurry');
    Sleep(25);
natchtwo:
    CheckVariables(SecondTimeWarning, PEDOT_Equal, 1, 'natchthree');
    ChangeVariableValue(SecondTimeWarning, 1, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'HurryDeux');
    Sleep(20);
natchthree:
    Sleep(3);
    ChangeVariableValue(ThirdTimeWarning, 1, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'TimeOut');
    End();
Inroom:
    Log("When Samuel Sophocles Fisher enters the room.");
    ChangeVariableValue(DonkeyTown, 1, PEDVMT_SetTo);
    CheckVariables(CookingWithSausage, PEDOT_Equal, 0, 'Null');
    CheckVariables(KitchenPosition, PEDOT_Equal, 1, 'DeadEndSpeech');
DeadEndSpeech:
    Log("Runs the dead end speech pattern, and sends the group back from whence they came.");
    ChangeVariableValue(SpeechRun, 1, PEDVMT_SetTo);
    SendPatternEvent('BoomTimerAI', 'DelayedPK');
    Subtitle(Localize("P_1_3_3OilRig_Escort", "Speech_0019L", "Localization\\P_1_3_3CaspianOilRefinery"));
    Talk(Sound'S1_3_3Voice.Play_13_30_01', 2, , true, 0);
    Subtitle(Localize("P_1_3_3OilRig_Escort", "Speech_0020L", "Localization\\P_1_3_3CaspianOilRefinery"));
    Talk(Sound'S1_3_3Voice.Play_13_30_02', 3, , true, 0);
    Subtitle(Localize("P_1_3_3OilRig_Escort", "Speech_0021L", "Localization\\P_1_3_3CaspianOilRefinery"));
    Talk(Sound'S1_3_3Voice.Play_13_30_03', 2, , true, 0);
    Subtitle(Localize("P_1_3_3OilRig_Escort", "Speech_0022L", "Localization\\P_1_3_3CaspianOilRefinery"));
    Talk(Sound'S1_3_3Voice.Play_13_30_04', 1, , true, 0);
    Subtitle(Localize("P_1_3_3OilRig_Escort", "Speech_0023L", "Localization\\P_1_3_3CaspianOilRefinery"));
    Talk(Sound'S1_3_3Voice.Play_13_30_05', 2, , true, 0);
    SendUnrealEvent('Check5');
    Subtitle(Localize("P_1_3_3OilRig_Escort", "Speech_0024L", "Localization\\P_1_3_3CaspianOilRefinery"));
    Talk(Sound'S1_3_3Voice.Play_13_30_06', 3, , true, 0);
    Close();
    End();
SpecCase:
    Log("Special event for fuck up of dead end dialog.");
    CheckVariables(SpecCase, PEDOT_Equal, 1, 'Null');
    ChangeVariableValue(SpecCase, 1, PEDVMT_SetTo);
    SendUnrealEvent('Check5');
    End();
    Log("Into the hub.  Hakuna matada.");
Check6Maynard:
    Log("");
    ChangeVariableValue(Check6Maynard, 1, PEDVMT_SetTo);
    Jump('Check6Filter');
    End();
Check6Piotr:
    Log("");
    ChangeVariableValue(Check6Piotr, 1, PEDVMT_SetTo);
    Jump('Check6Filter');
    End();
Check6Adam:
    Log("");
    ChangeVariableValue(Check6Adam, 1, PEDVMT_SetTo);
    Jump('Check6Filter');
    End();
Check6Filter:
    Log("");
    CheckVariables(Check6Adam, PEDOT_Equal, 0, 'Null');
    CheckVariables(Check6Maynard, PEDOT_Equal, 0, 'Null');
    CheckVariables(Check6Piotr, PEDOT_Equal, 0, 'Null');
    SendUnrealEvent('Check6');
    SendPatternEvent('DispatcherHackerAI', 'Check6');
    CheckVariables(bHubDoor1Opened, PEDOT_Equal, 1, 'Null');
    ChangeVariableValue(bHubDoor1Opened, 1, PEDVMT_SetTo);
    SendUnrealEvent('HubDoor1');
    End();
Skipper:
    Log("Skip trigger activated.");
    CheckVariables(Started, PEDOT_Equal, 1, 'Null');
Slam:
    Log("Sheh de doh!");
    SendPatternEvent('escort2AI', 'KitchenFlag');
    SendUnrealEvent('HubDoor1');
    ShakeCamera(1200, 17000, 3000);
	SoundActors[0].PlaySound(Sound'DestroyableObjet.Play_ExplosionBridge', SLOT_SFX);
    Log("Energize.");
    Teleport(1, 'TexasSwitch1');
    Teleport(2, 'TexasSwitch2');
    Teleport(3, 'TexasSwitch3');
    ResetGroupGoals();
    Goal_Default(1, GOAL_Guard, 0, , , , 'TexasSwitch1', , false, , , , );
    Goal_Default(2, GOAL_Guard, 0, , , , 'TexasSwitch2', , false, , , , );
    Goal_Default(3, GOAL_Guard, 0, , , , 'TexasSwitch3', , false, , , , );
    SendUnrealEvent('JedDisable');
    SendPatternEvent('escort2AI', 'PostHub');
    SendPatternEvent('Merctech2AI', 'RunAway');
    Sleep(0.2);
	SoundActors[1].PlaySound(Sound'DestroyableObjet.Play_BarrilExplosion', SLOT_SFX);
    Sleep(2.75);
    SendPatternEvent('LambertAI', 'TechniCase');
    End();
GameOverMan:
    Log("We just got our asses kicked back there pal!");
    DisableMessages(true, true);
    CheckVariables(OverGame, PEDOT_Equal, 1, 'Null');
ReallyOver:
    Log("Redundancy check completed.");
    SetExclusivity(false);
    ePawn(Characters[2].Pawn).Bark_Type = BARK_SeePlayer;
    Talk(ePawn(Characters[2].Pawn).Sounds_Barks, 2, 0, false);
    ePawn(Characters[3].Pawn).Bark_Type = BARK_SeePlayer;
    Talk(ePawn(Characters[3].Pawn).Sounds_Barks, 3, 0, false);
    ChangeVariableValue(OverGame, 1, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'Over');
    End();
Null:
    Log("Null.");
    End();
WhatWasThat:
    Log("Escort group has heard something, pausing the mojo.");
    CheckVariables(WhatWasThat, PEDOT_Equal, 1, 'Null');
    ChangeVariableValue(WhatWasThat, 1, PEDVMT_SetTo);
    SendPatternEvent('HOSERS', 'EscortTimer');
    ePawn(Characters[3].Pawn).Bark_Type = BARK_HeardFoot;
    Talk(ePawn(Characters[3].Pawn).Sounds_Barks, 3, 0, false);
    JumpRandom('TierOne', 0.50, 'TierTwo', 1.00, , , , , , );
    End();
TierOne:
    Log("WhatWasThat Stop Randomizer Tier 1.");
    JumpRandom('WWTSCOne', 0.20, 'WWTSCTwo', 0.40, 'WWTSCThree', 0.60, 'WWTSCFour', 0.80, 'WWTSCFive', 1.00);
    End();
WWTSCOne:
    Log("WhatWasThat Stop Config 1.");
    Goal_Set(1, GOAL_Stop, 9, , , , , , false, 3, , , );
    Goal_Set(1, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 4, , , );
    Goal_Set(2, GOAL_Stop, 9, , , , , , false, 1, , , );
    Goal_Set(2, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 6, , , );
    Goal_Set(3, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 7, , , );
    End();
WWTSCTwo:
    Log("WhatWasThat Stop Config 2.");
    Goal_Set(1, GOAL_Stop, 9, , , , , , false, 2, , , );
    Goal_Set(1, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 5, , , );
    Goal_Set(2, GOAL_Stop, 9, , , , , , false, 0.4, , , );
    Goal_Set(2, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 6.6, , , );
    Goal_Set(3, GOAL_Stop, 9, , 'PLAYER', 'PLAYER', , , false, 7, , , );
    End();
WWTSCThree:
    Log("WhatWasThat Stop Config 3.");
    Goal_Set(1, GOAL_Stop, 9, , , , , , false, 1, , , );
    Goal_Set(1, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 6, , , );
    Goal_Set(2, GOAL_Stop, 9, , , , , , false, 2, , , );
    Goal_Set(2, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 5, , , );
    Goal_Set(3, GOAL_Stop, 9, , , , , , false, 1.5, , , );
    Goal_Set(3, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 5.5, , , );
    End();
WWTSCFour:
    Log("WhatWasThat Stop Config 4.");
    Goal_Set(1, GOAL_Action, 9, , , , , 'PrsoStNmBB0', false, , , , );
    Goal_Set(1, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 6.5, , , );
    Goal_Set(2, GOAL_Stop, 9, , , , , , false, 0.75, , , );
    Goal_Set(2, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 6.25, , , );
    Goal_Set(3, GOAL_Stop, 9, , 'PLAYER', 'PLAYER', , , false, 7, , , );
    End();
WWTSCFive:
    Log("WhatWasThat Stop Config 5.");
    Goal_Set(1, GOAL_Action, 9, , 'PLAYER', 'PLAYER', , 'LookStNmFd0', false, , , , );
    Goal_Set(1, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 6.5, , , );
    Goal_Set(2, GOAL_Stop, 9, , 'PLAYER', 'PLAYER', , , false, 7, , , );
    Goal_Set(3, GOAL_Stop, 9, , , , , , false, 1, , , );
    Goal_Set(3, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 6, , , );
    End();
WWTSC2One:
    Log("WhatWasThat Stop Tier 2 Config 1.");
    Goal_Set(1, GOAL_Wait, 9, , , , , 'PrsoCrAlCC0', false, , , , );
    Goal_Set(2, GOAL_Stop, 9, , , , , , false, 0.25, , , );
    Goal_Set(2, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 6.75, , , );
    Goal_Set(3, GOAL_Stop, 9, , , , , , false, 1.69, , , );
    Goal_Set(3, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 5.31, , , );
    End();
WWTSC2Two:
    Log("WhatWasThat Stop Tier 2 Config 2.");
    Goal_Set(1, GOAL_Stop, 9, , , , , , false, 0.75, , , );
    Goal_Set(1, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 6.25, , , );
    Goal_Set(2, GOAL_Stop, 9, , , , , , false, 0.5, , , );
    Goal_Set(2, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 6.5, , , );
    Goal_Set(3, GOAL_Stop, 9, , , , , , false, 0.25, , , );
    Goal_Set(3, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 6.75, , , );
    End();
WWTSC2Three:
    Log("WhatWasThat Stop Tier 2 Config 3.");
    Goal_Set(1, GOAL_Stop, 9, , , , , , false, 0.4, , , );
    Goal_Set(1, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 6.6, , , );
    Goal_Set(2, GOAL_Stop, 9, , , , , , false, 0.1, , , );
    Goal_Set(2, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 6.9, , , );
    Goal_Set(3, GOAL_Stop, 9, , , , , , false, 0.35, , , );
    Goal_Set(3, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 6.65, , , );
    End();
WWTSC2Four:
    Log("WhatWasThat Stop Tier 2 Config 4.");
    Goal_Set(1, GOAL_Action, 9, , , , , 'PrsoStNmAA0', false, , , , );
    Goal_Set(1, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 7, , , );
    Goal_Set(2, GOAL_Action, 9, , , , , 'FireStAlEd0', false, , , , );
    Goal_Set(2, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 7, , , );
    Goal_Set(3, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 7, , , );
    End();
WWTSC2Five:
    Log("WhatWasThat Stop Tier 2 Config 5.");
    Goal_Set(1, GOAL_Stop, 8, , , , , , false, 7, , , );
    Goal_Set(2, GOAL_Stop, 9, , , , , , false, 0.69, , , );
    Goal_Set(2, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 6.31, , , );
    Goal_Set(3, GOAL_Stop, 8, , 'PLAYER', 'PLAYER', , , false, 7, , , );
    End();
TierTwo:
    Log("WhatWasThat Stop Randomizer Tier 1.");
    JumpRandom('WWTSC2One', 0.20, 'WWTSC2Two', 0.40, 'WWTSC2Three', 0.60, 'WWTSC2Four', 0.80, 'WWTSC2Five', 1.00);
    End();
CancelStop:
    Log("Breaks the escort out of stop.");
    ChangeVariableValue(WhatWasThat, 0, PEDVMT_SetTo);
    ResetGroupGoals();
    End();
}
