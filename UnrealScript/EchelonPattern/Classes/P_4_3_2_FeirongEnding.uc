//=============================================================================
// P_4_3_2_FeirongEnding
//=============================================================================
class P_4_3_2_FeirongEnding extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S4_3_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int BarkA;
var int BarkB;
var int BarkC;
var int BarkD;
var int BarkE;
var int FeinrongTalksDone;
var int FeirongTalkOver;
var int FeirongTalksBDone;
var int FeirongTalksCDone;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('FeirongDied');
            break;
        case AI_UNCONSCIOUS:
            EventJump('FeirongDied');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "BarkA =" @ BarkA $ "LINE_BREAK" ;
    strOutput = strOutput @ "BarkB =" @ BarkB $ "LINE_BREAK" ;
    strOutput = strOutput @ "BarkC =" @ BarkC $ "LINE_BREAK" ;
    strOutput = strOutput @ "BarkD =" @ BarkD $ "LINE_BREAK" ;
    strOutput = strOutput @ "BarkE =" @ BarkE $ "LINE_BREAK" ;
    strOutput = strOutput @ "FeinrongTalksDone =" @ FeinrongTalksDone $ "LINE_BREAK" ;
    strOutput = strOutput @ "FeirongTalkOver =" @ FeirongTalkOver $ "LINE_BREAK" ;
    strOutput = strOutput @ "FeirongTalksBDone =" @ FeirongTalksBDone $ "LINE_BREAK" ;
    strOutput = strOutput @ "FeirongTalksCDone =" @ FeirongTalksCDone $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EFeirong0')
            Characters[1] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        BarkA = 0;
        BarkB = 0;
        BarkC = 0;
        BarkD = 0;
        BarkE = 0;
        FeinrongTalksDone = 0;
        FeirongTalkOver = 0;
        FeirongTalksBDone = 0;
        FeirongTalksCDone = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
SamInTheHouse:
    Log("When Sam approaches Feirong");
    PlayerMove(false);
    CinCamera(0, 'FeirongEndingPosition01', 'FeirongEndingTarget01', );
    Subtitle(Localize("P_4_3_2_FeirongEnding", "Speech_0003L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_44_01', 1, , true, 0);
    CinCamera(1, , , );
    CinCamera(0, 'FeirongEndingPosition02', 'FeirongEndingTarget01', );
    Subtitle(Localize("P_4_3_2_FeirongEnding", "Speech_0004L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_44_02', 0, , true, 0);
    Goal_Set(1, GOAL_Wait, 9, , 'PLAYER', 'PLAYER', 'FeirongChair', 'FeirAsNmAA0', false, 3.5, MOVE_WalkRelaxed, , MOVE_Sit);
    Subtitle(Localize("P_4_3_2_FeirongEnding", "Speech_0029L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_45_01', 1, , true, 0);
    ResetGoals(1);
    Close();
    CinCamera(1, , , );
    PlayerMove(true);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'FeirongEndingNode04', , true, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(1, GOAL_MoveTo, );
    Goal_Set(1, GOAL_Attack, 9, , 'PLAYER', 'PLAYER', , 'FeirStNmSh0', false, 3, , , );
    WaitForGoal(1, GOAL_Attack, );
    Goal_Set(1, GOAL_Action, 9, , , , , 'FeirStNmDk0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    Goal_Default(1, GOAL_Guard, 9, , 'PLAYER', 'PLAYER', 'FeirongEndingNode04', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Subtitle(Localize("P_4_3_2_FeirongEnding", "Speech_0006L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_45_02', 1, , true, 0);
    Goal_Set(1, GOAL_Attack, 9, , 'PLAYER', 'PLAYER', , 'FeirStNmSh0', false, 3, , , );
    WaitForGoal(1, GOAL_Attack, );
    Goal_Set(1, GOAL_Action, 9, , , , , 'FeirStNmDk0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    Subtitle(Localize("P_4_3_2_FeirongEnding", "Speech_0007L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_45_03', 1, , true, 0);
    Goal_Set(1, GOAL_Attack, 9, , 'PLAYER', 'PLAYER', , 'FeirStNmSh0', false, 3, , , );
    WaitForGoal(1, GOAL_Attack, );
    Goal_Set(1, GOAL_Action, 9, , , , , 'FeirStNmDk0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    Subtitle(Localize("P_4_3_2_FeirongEnding", "Speech_0008L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_45_04', 1, , true, 0);
    Goal_Set(1, GOAL_Attack, 9, , 'PLAYER', 'PLAYER', , 'FeirStNmSh0', false, 3, , , );
    WaitForGoal(1, GOAL_Attack, );
    Goal_Set(1, GOAL_Action, 9, , , , , 'FeirStNmDk0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    Subtitle(Localize("P_4_3_2_FeirongEnding", "Speech_0009L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_45_05', 1, , true, 0);
    Goal_Set(1, GOAL_Attack, 9, , 'PLAYER', 'PLAYER', , 'FeirStNmSh0', false, 3, , , );
    WaitForGoal(1, GOAL_Attack, );
    Goal_Set(1, GOAL_Action, 9, , , , , 'FeirStNmDk0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    Subtitle(Localize("P_4_3_2_FeirongEnding", "Speech_0010L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_45_06', 1, , true, 0);
    Goal_Set(1, GOAL_Attack, 9, , 'PLAYER', 'PLAYER', , 'FeirStNmSh0', false, 3, , , );
    WaitForGoal(1, GOAL_Attack, );
    Goal_Set(1, GOAL_Action, 9, , , , , 'FeirStNmDk0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    Subtitle(Localize("P_4_3_2_FeirongEnding", "Speech_0011L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_45_07', 1, , true, 0);
    Close();
    Jump('FeirongBarks');
    End();
FeirongCycle:
    Log("Cycles a few anims after Feirong finishes talking");
    Goal_Set(1, GOAL_Action, 9, , 'PLAYER', 'PLAYER', , '4360fei6', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    Goal_Set(1, GOAL_Action, 9, , , , , '4360fei5', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    Jump('FeirongCycle');
    End();
FeirongOnTheKeyboard:
    Log("FeirongOnTheKeyboard");
    Sleep(5);
    SendUnrealEvent('ESam');
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).FeirongObjectiveDone, 1, PEDVMT_SetTo);
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).FeirongCanDie, 1, PEDVMT_SetTo);
    DisableMessages(true, true);
    KillNPC(1, false, false);
    Sleep(3);
    SendPatternEvent('LambertComms', 'FeirongFiles');
    End();
FeirongBarks:
    Log("FeirongBarks");
BarkA:
    Log("BarkA");
    CheckVariables(BarkA, PEDOT_Equal, 1, 'BarkB');
    Subtitle(Localize("P_4_3_2_FeirongEnding", "Speech_0012L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_45_08', 1, , true, 0);
    Close();
    ChangeVariableValue(BarkA, 1, PEDVMT_SetTo);
    End();
BarkB:
    Log("BarkB");
    CheckVariables(BarkB, PEDOT_Equal, 1, 'BarkC');
    Subtitle(Localize("P_4_3_2_FeirongEnding", "Speech_0013L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_45_09', 1, , true, 0);
    Close();
    ChangeVariableValue(BarkB, 1, PEDVMT_SetTo);
    End();
BarkC:
    Log("BarkC");
    CheckVariables(BarkC, PEDOT_Equal, 1, 'BarkD');
    Subtitle(Localize("P_4_3_2_FeirongEnding", "Speech_0014L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_45_10', 1, , true, 0);
    Close();
    ChangeVariableValue(BarkC, 1, PEDVMT_SetTo);
    End();
BarkD:
    Log("BarkD");
    CheckVariables(BarkD, PEDOT_Equal, 1, 'BarkE');
    Subtitle(Localize("P_4_3_2_FeirongEnding", "Speech_0015L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_45_11', 1, , true, 0);
    Close();
    ChangeVariableValue(BarkD, 1, PEDVMT_SetTo);
    End();
BarkE:
    Log("BarkE");
    CheckVariables(BarkE, PEDOT_Equal, 1, 'BarkF');
    Subtitle(Localize("P_4_3_2_FeirongEnding", "Speech_0016L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_45_12', 1, , true, 0);
    Close();
    ChangeVariableValue(BarkE, 1, PEDVMT_SetTo);
    End();
BarkF:
    Log("BarkF");
    Subtitle(Localize("P_4_3_2_FeirongEnding", "Speech_0017L", "Localization\\P_4_3_2ChineseEmbassy"));
    Talk(Sound'S4_3_2Voice.Play_43_45_13', 1, , true, 0);
    Close();
    Jump('FeirongCycle');
    End();
FeirongDied:
    Log("Check if Feirong can die, if not, Game over");
    CheckVariables(V4_3_2ChineseEmbassy(Level.VarObject).FeirongCanDie, PEDOT_Equal, 1, 'EndAll');
    SendPatternEvent('LambertComms', 'GenericFail');
EndAll:
    End();
}
