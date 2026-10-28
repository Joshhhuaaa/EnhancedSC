//=============================================================================
// P_2_2_2_Ktech_IvanIsSafe
//=============================================================================
class P_2_2_2_Ktech_IvanIsSafe extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S2_2_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int BarkA;
var int BarkB;
var int BarkC;
var int BarkD;
var int ConversationA;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('IvanDied');
            break;
        case AI_UNCONSCIOUS:
            EventJump('IvanKnocked');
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
    strOutput = strOutput @ "ConversationA =" @ ConversationA $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EIvan0')
            Characters[1] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        BarkA = 0;
        BarkB = 0;
        BarkC = 0;
        BarkD = 0;
        ConversationA = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
IvanIsSafe:
    Log("If the player kills the mafioso (conversation between sam and Ivan)");
    CheckVariables(ConversationA, PEDOT_Equal, 1, 'BarkA');
    ChangeVariableValue(ConversationA, 1, PEDVMT_SetTo);
    Goal_Default(1, GOAL_Wait, 9, , 'PLAYER', , , 'IvanStAlNtA', false, , MOVE_JogAlert, , MOVE_JogAlert);
    Subtitle(Localize("P_2_2_2_Ktech_IvanIsSafe", "Speech_0001L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_16', 0, , true, 0);
    Goal_Set(1, GOAL_Action, 9, , , , , 'IvanStAlPrA', false, , MOVE_JogAlert, , MOVE_JogAlert);
    Subtitle(Localize("P_2_2_2_Ktech_IvanIsSafe", "Speech_0002L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_17', 1, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_IvanIsSafe", "Speech_0003L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_18', 0, , true, 0);
    Goal_Set(1, GOAL_Action, 9, , , , , 'IvanStAlPrA', false, , MOVE_JogAlert, , MOVE_JogAlert);
    Subtitle(Localize("P_2_2_2_Ktech_IvanIsSafe", "Speech_0004L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_19', 1, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_IvanIsSafe", "Speech_0005L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_20', 0, , true, 0);
    Goal_Set(1, GOAL_Action, 9, , , , , 'IvanStAlAA0', false, , MOVE_JogAlert, , MOVE_JogAlert);
    Subtitle(Localize("P_2_2_2_Ktech_IvanIsSafe", "Speech_0006L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_21', 1, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_IvanIsSafe", "Speech_0007L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_22', 0, , true, 0);
    Goal_Set(1, GOAL_Action, 9, , , , , 'IvanStAlAA0', false, , MOVE_JogAlert, , MOVE_JogAlert);
    Subtitle(Localize("P_2_2_2_Ktech_IvanIsSafe", "Speech_0008L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_23', 1, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_IvanIsSafe", "Speech_0009L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_24', 0, , true, 0);
    Goal_Default(1, GOAL_Wait, 9, , , , , 'IvanStAlNtB', false, , MOVE_JogAlert, , MOVE_JogAlert);
    Subtitle(Localize("P_2_2_2_Ktech_IvanIsSafe", "Speech_0010L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_25', 1, , true, 0);
    Goal_Set(1, GOAL_Action, 9, , , , , 'IvanStAlPrB', false, , MOVE_WalkAlert, , MOVE_JogAlert);
    Subtitle(Localize("P_2_2_2_Ktech_IvanIsSafe", "Speech_0011L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_26', 0, , true, 0);
    Goal_Set(1, GOAL_Action, 9, , , , , 'IvanStAlBB0', false, , MOVE_JogAlert, , MOVE_JogAlert);
    Subtitle(Localize("P_2_2_2_Ktech_IvanIsSafe", "Speech_0012L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_27', 1, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_IvanIsSafe", "Speech_0013L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_28', 0, , true, 0);
    Goal_Set(1, GOAL_Action, 9, , , , , 'IvanStAlCC0', false, , MOVE_JogAlert, , MOVE_JogAlert);
    Subtitle(Localize("P_2_2_2_Ktech_IvanIsSafe", "Speech_0014L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_29', 1, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_IvanIsSafe", "Speech_0015L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_30', 0, , true, 0);
    Subtitle(Localize("P_2_2_2_Ktech_IvanIsSafe", "Speech_0016L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_50_31', 1, , true, 0);
    Close();
    ChangeVariableValue(V2_2_2_Kalinatek(Level.VarObject).FindIvanDone, 1, PEDVMT_SetTo);
    SendPatternEvent('LambertComms', 'IvanSuccess');
    ResetGoals(1);
    Goal_Default(1, GOAL_Guard, 9, , 'IvanIsSafeFocus02', , 'IvanGoHideNode01', , false, , MOVE_WalkAlert, , MOVE_CrouchWalk);
TryAgain:
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'IvanGoHideNode01', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    WaitForGoal(1, GOAL_MoveTo, 'TryAgain');
    End();
BarkA:
    Log("");
    CheckVariables(BarkA, PEDOT_Equal, 1, 'BarkB');
    Subtitle(Localize("P_2_2_2_Ktech_IvanIsSafe", "Speech_0017L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_51_01', 1, , true, 0);
    ChangeVariableValue(BarkA, 1, PEDVMT_SetTo);
    Close();
    End();
BarkB:
    Log("");
    CheckVariables(BarkB, PEDOT_Equal, 1, 'BarkC');
    Subtitle(Localize("P_2_2_2_Ktech_IvanIsSafe", "Speech_0018L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_51_02', 1, , true, 0);
    Close();
    ChangeVariableValue(BarkB, 1, PEDVMT_SetTo);
    End();
BarkC:
    Log("");
    Subtitle(Localize("P_2_2_2_Ktech_IvanIsSafe", "Speech_0019L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_51_03', 1, , true, 0);
    Close();
    End();
IvanDied:
    Log("If Sam Kills Ivan");
    Sleep(2);
    SendPatternEvent('LambertComms', 'IvanIsDead');
    End();
IvanKnocked:
    Log("If Ivan is knocked");
    CheckVariables(V2_2_2_Kalinatek(Level.VarObject).FindIvanDone, PEDOT_Equal, 1, 'MafiosoKilledIvan');
    Sleep(2);
    SendPatternEvent('LambertComms', 'IvanIsDead');
    End();
MafiosoKilledIvan:
    End();
}
