//=============================================================================
// P_1_1_1_Tbilisi_LambertComms
//=============================================================================
class P_1_1_1_Tbilisi_LambertComms extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S1_1_1Voice.uax
#exec OBJ LOAD FILE=..\Sounds\S1_1_Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Civil01Dead;
var int Civil02Dead;
var int Civil03Dead;
var int WindowBroken;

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

    strOutput = strOutput @ "Civil01Dead =" @ Civil01Dead $ "LINE_BREAK" ;
    strOutput = strOutput @ "Civil02Dead =" @ Civil02Dead $ "LINE_BREAK" ;
    strOutput = strOutput @ "Civil03Dead =" @ Civil03Dead $ "LINE_BREAK" ;
    strOutput = strOutput @ "WindowBroken =" @ WindowBroken $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;
    local Light L;
    local EEventTrigger EventTrigger;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'ELambert0')
            Characters[1] = P.controller;
        if (P.name == 'EAnna0')
            Characters[2] = P.controller;
    }

    if (!bInit)
    {
        // Joshua - No longer necessary to jam this door, will fail mission when reaching streets without black box instead
        EDoorMover(GetMatchingActor('BlausteinsBalcony')).SetUsable(True);

        // Joshua - Removing HeatRadius from all light actors
        ForEach AllActors(Class'Light', L)
        {
            if (L.name == 'Light105' || L.name == 'Light140' || L.name == 'Light165' ||
                L.name == 'Light170' || L.name == 'ELight61')
            {
                L.HeatRadius = 0;
            }
        }

        // Joshua - Fixes bug where you can repeatedly restart the civilian patrols
        ForEach AllActors(class'EEventTrigger', EventTrigger)
        {
            if (EventTrigger.name == 'EEventTrigger0')
                EventTrigger.bTriggerOnlyOnce = true;
        }
    }

    if (!bInit)
    {
        bInit = true;
        Civil01Dead = 0;
        Civil02Dead = 0;
        Civil03Dead = 0;
        WindowBroken = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
    Log("This pattern deals with all of the Lambert Communications for the level.");
FindBox:
    Log("Lambert tells Sam to locate Blausteins apartment and find the black box.");
    Speech(Localize("P_1_1_1_Tbilisi_LambertComms", "Speech_0026L", "Localization\\P_1_1_1Tbilisi"), Sound'S1_1_1Voice.Play_11_11_01', 1, 0, TR_HEADQUARTER, 0, false);
    Speech(Localize("P_1_1_1_Tbilisi_LambertComms", "Speech_0027L", "Localization\\P_1_1_1Tbilisi"), Sound'S1_1_1Voice.Play_11_11_02', 0, 0, TR_HEADQUARTER, 0, false);
    Speech(Localize("P_1_1_1_Tbilisi_LambertComms", "Speech_0028L", "Localization\\P_1_1_1Tbilisi"), Sound'S1_1_1Voice.Play_11_11_03', 1, 2, TR_HEADQUARTER, 0, false);
    Close();
    End();
BoxFound:
    Log("Sam finds Blausteins black box");
    Sleep(3);
    // Joshua - No longer necessary to jam this door, will fail mission when reaching streets without black box instead
    // LockDoor('BlausteinsBalcony', false, true);
    GoalCompleted('BLACKBOX');
    ChangeVariableValue(V1_1_1Tbilisi(Level.VarObject).GoalBlackBox, 1, PEDVMT_SetTo);
    AddGoal('DEADDROP', "", 6, "", "P_1_1_1_Tbilisi_LambertComms", "Goal_0079L", "Localization\\P_1_1_1Tbilisi", "P_1_1_1_Tbilisi_LambertComms", "Goal_0092L", "Localization\\P_1_1_1Tbilisi");
    Speech(Localize("P_1_1_1_Tbilisi_LambertComms", "Speech_0036L", "Localization\\P_1_1_1Tbilisi"), Sound'S1_1_1Voice.Play_11_25_01', 1, 2, TR_HEADQUARTER, 0, false);
    Speech(Localize("P_1_1_1_Tbilisi_LambertComms", "Speech_0038L", "Localization\\P_1_1_1Tbilisi"), Sound'S1_1_1Voice.Play_11_25_02', 0, 0, TR_HEADQUARTER, 0, false);
    Speech(Localize("P_1_1_1_Tbilisi_LambertComms", "Speech_0039L", "Localization\\P_1_1_1Tbilisi"), Sound'S1_1_1Voice.Play_11_25_03', 1, 0, TR_HEADQUARTER, 0, false);
    Speech(Localize("P_1_1_1_Tbilisi_LambertComms", "Speech_0067L", "Localization\\P_1_1_1Tbilisi"), Sound'S1_1_1Voice.Play_11_25_04', 0, 0, TR_HEADQUARTER, 0, false);
    Speech(Localize("P_1_1_1_Tbilisi_LambertComms", "Speech_0068L", "Localization\\P_1_1_1Tbilisi"), Sound'S1_1_1Voice.Play_11_25_05', 1, 0, TR_HEADQUARTER, 0, false);
    Speech(Localize("P_1_1_1_Tbilisi_LambertComms", "Speech_0069L", "Localization\\P_1_1_1Tbilisi"), Sound'S1_1_1Voice.Play_11_25_06', 0, 0, TR_HEADQUARTER, 0, false);
    Speech(Localize("P_1_1_1_Tbilisi_LambertComms", "Speech_0070L", "Localization\\P_1_1_1Tbilisi"), Sound'S1_1_1Voice.Play_11_25_07', 1, 0, TR_HEADQUARTER, 0, false);
    Close();
    End();
SafeStreets:
    Log("Lambert tells Sam its okay to go down to street level.");
    // Joshua - Player hasn't gotten black box, so the streets are still restricted
    CheckVariables(V1_1_1Tbilisi(Level.VarObject).GoalBlackBox, PEDOT_Equal, 0, 'SamOnStreets');
    ChangeVariableValue(V1_1_1Tbilisi(Level.VarObject).GoalStreets, 1, PEDVMT_SetTo);
    GoalCompleted('STREETS');
    SendUnrealEvent('BackStreetColWall');
    Speech(Localize("P_1_1_1_Tbilisi_LambertComms", "Speech_0040L", "Localization\\P_1_1_1Tbilisi"), Sound'S1_1_1Voice.Play_11_12_01', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Close();
    End();
SamOnStreets:
    Log("Lambert pulls the plug because Sam went down to the streets.");
    CheckVariables(V1_1_1Tbilisi(Level.VarObject).GoalStreets, PEDOT_Equal, 1, 'DoNothing');
    SetProfileDeletion();
    DisableMessages(true, true);
    SetExclusivity(true);
    PlayerMove(false);
    Speech(Localize("P_1_1_1_Tbilisi_LambertComms", "Speech_0045L", "Localization\\P_1_1_1Tbilisi"), Sound'S1_1_Voice.Play_11_99_01', 1, 0, TR_HEADQUARTER, 0, false);
    Close();
    GameOver(false, 0);
    End();
DeadDrop:
    Log("Sam has found Gurgenidze's Dead Drop.");
    GoalCompleted('DEADDROP');
    AddGoal('PRECINCT', "", 5, "", "P_1_1_1_Tbilisi_LambertComms", "Goal_0082L", "Localization\\P_1_1_1Tbilisi", "P_1_1_1_Tbilisi_LambertComms", "Goal_0093L", "Localization\\P_1_1_1Tbilisi");
    End();
BloodyMurder:
    Log("Sam is killing non-hostile civilians");
    SetExclusivity(true);
    CheckVariables(VGame(EchelonGameInfo(Level.Game).VarObject).GameVar1, PEDOT_Equal, 1, 'StrikeTwo');
    ChangeVariableValue(VGame(EchelonGameInfo(Level.Game).VarObject).GameVar1, 1, PEDVMT_SetTo);
    Speech(Localize("P_1_1_1_Tbilisi_LambertComms", "Speech_0083L", "Localization\\P_1_1_1Tbilisi"), Sound'S1_1_Voice.Play_11_90_01', 1, 0, TR_HEADQUARTER, 0, false);
    Close();
    SetExclusivity(false);
    End();
StrikeTwo:
    Log("Sam has killed two civilians. Launching Game Over");
    SetProfileDeletion();
    SetExclusivity(true);
    DisableMessages(true, true);
    PlayerMove(false);
    Speech(Localize("P_1_1_1_Tbilisi_LambertComms", "Speech_0084L", "Localization\\P_1_1_1Tbilisi"), Sound'S1_1_Voice.Play_11_90_02', 1, 0, TR_HEADQUARTER, 0, false);
    Close();
    GameOver(false, 2);
    End();
DoNothing:
    Log("Doing nothing");
    End();
LevelChange:
    Log("Going to 1_1_2");
    CheckVariables(V1_1_1Tbilisi(Level.VarObject).GoalBlackBox, PEDOT_Equal, 0, 'DoNothing');
    CheckVariables(V1_1_1Tbilisi(Level.VarObject).GoalStreets, PEDOT_Equal, 0, 'DoNothing');
    LevelChange("1_1_2Tbilisi");
    End();
}
