//=============================================================================
// P_3_2_1_NPP_LambertComms
//=============================================================================
class P_3_2_1_NPP_LambertComms extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_2_1Voice.uax
#exec OBJ LOAD FILE=..\Sounds\S3_2_Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Code;
var int Molestered;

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

    strOutput = strOutput @ "Code =" @ Code $ "LINE_BREAK" ;
    strOutput = strOutput @ "Molestered =" @ Molestered $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'ELambert0')
            Characters[1] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        Code = 0;
        Molestered = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Comm1:
    Log("Communicator 32_20- Russian Soldiers");
    Speech(Localize("P_3_2_1_NPP_LambertComms", "Speech_0001L", "Localization\\P_3_2_1_PowerPlant"), Sound'S3_2_1Voice.Play_32_20_01', 0, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_1_NPP_LambertComms", "Speech_0002L", "Localization\\P_3_2_1_PowerPlant"), Sound'S3_2_1Voice.Play_32_20_02', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_1_NPP_LambertComms", "Speech_0003L", "Localization\\P_3_2_1_PowerPlant"), Sound'S3_2_1Voice.Play_32_20_03', 0, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_1_NPP_LambertComms", "Speech_0004L", "Localization\\P_3_2_1_PowerPlant"), Sound'S3_2_1Voice.Play_32_20_04', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Close();
    End();
Init:
    Log("Communicator 32_10 -  Trigger meltdown alarm");
    Speech(Localize("P_3_2_1_NPP_LambertComms", "Speech_0027L", "Localization\\P_3_2_1_PowerPlant"), Sound'S3_2_1Voice.Play_32_10_01', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    AddGoal('1', "", 3, "", "P_3_2_1_NPP_LambertComms", "Goal_0020L", "Localization\\P_3_2_1_PowerPlant", "P_3_2_1_NPP_LambertComms", "Goal_0024L", "Localization\\P_3_2_1_PowerPlant");
    AddGoal('3', "", 8, "", "P_3_2_1_NPP_LambertComms", "Goal_0021L", "Localization\\P_3_2_1_PowerPlant", "P_3_2_1_NPP_LambertComms", "Goal_0025L", "Localization\\P_3_2_1_PowerPlant");
    AddGoal('4', "", 9, "", "P_3_2_1_NPP_LambertComms", "Goal_0022L", "Localization\\P_3_2_1_PowerPlant", "P_3_2_1_NPP_LambertComms", "Goal_0026L", "Localization\\P_3_2_1_PowerPlant");
    AddNote("", "P_3_2_1_NPP_LambertComms", "Note_0023L", "Localization\\P_3_2_1_PowerPlant");
    AddRecon(class 'EReconFullText3_2AF_B');
    // cazzhmir - Restores the cut cooling room map recon
    AddRecon(class 'EReconMap3_2Cooling');
    Close();
    End();
Collaterals:
    Log("Communicator 32_12- No Collateral");
    Speech(Localize("P_3_2_1_NPP_LambertComms", "Speech_0007L", "Localization\\P_3_2_1_PowerPlant"), Sound'S3_2_1Voice.Play_32_12_01', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_1_NPP_LambertComms", "Speech_0008L", "Localization\\P_3_2_1_PowerPlant"), Sound'S3_2_1Voice.Play_32_12_02', 0, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_1_NPP_LambertComms", "Speech_0009L", "Localization\\P_3_2_1_PowerPlant"), Sound'S3_2_1Voice.Play_32_12_03', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Close();
    AddNote("", "P_3_2_1_NPP_LambertComms", "Note_0011L", "Localization\\P_3_2_1_PowerPlant");
    End();
EmployeeHurt:
    Log("Sam has killed a power plant employee.");
    CheckVariables(Molestered, PEDOT_Equal, 1, 'SecondTime');
    ChangeVariableValue(Molestered, 1, PEDVMT_SetTo);
    Speech(Localize("P_3_2_1_NPP_LambertComms", "Speech_0006L", "Localization\\P_3_2_1_PowerPlant"), Sound'S3_2_1Voice.Play_32_90_01', 1, 0, TR_HEADQUARTER, 0, false);
    Close();
    End();
SecondTime:
    Log("2 strikes, you're out Sam.");
    DisableMessages(true, true);
    PlayerMove(false);
    SetProfileDeletion();
    Speech(Localize("P_3_2_1_NPP_LambertComms", "Speech_0005L", "Localization\\P_3_2_1_PowerPlant"), Sound'S3_2_1Voice.Play_32_90_03', 1, 0, TR_HEADQUARTER, 0, false);
    Close();
    Sleep(0.5);
    GameOver(false, 0);
    End();
AlertCompleted:
    Log("Communicator 32_26: Alert Completed");
    // cazzhmir - TheLights is now set off during the cutaway, see P_3_2_1_NPP_Shpdoinkle
    SendUnrealEvent('MeltdownLights');
    Sleep(3);
    // cazzhmir - Not in Pattern Editor. Stops the alarm text overlapping Lambert
    ClearNPCTransmissions();
    Speech(Localize("P_3_2_1_NPP_LambertComms", "Speech_0014L", "Localization\\P_3_2_1_PowerPlant"), Sound'S3_2_1Voice.Play_32_26_01', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Close();
    Sleep(2);
RussiansRemain:
    Log("Communicator 32_27- Russians Remain");
    Speech(Localize("P_3_2_1_NPP_LambertComms", "Speech_0015L", "Localization\\P_3_2_1_PowerPlant"), Sound'S3_2_1Voice.Play_32_27_01', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_1_NPP_LambertComms", "Speech_0016L", "Localization\\P_3_2_1_PowerPlant"), Sound'S3_2_1Voice.Play_32_27_02', 0, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_1_NPP_LambertComms", "Speech_0017L", "Localization\\P_3_2_1_PowerPlant"), Sound'S3_2_1Voice.Play_32_27_03', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Close();
    End();
Load322:
    Log("Loads 3.2.2.");
    LevelChange("3_2_2_PowerPlant");
    End();
Screwed:
    Log("Generic Mission Over.");
    DisableMessages(true, true);
    PlayerMove(false);
    SetProfileDeletion();
    Speech(Localize("P_3_2_1_NPP_LambertComms", "Speech_0018L", "Localization\\P_3_2_1_PowerPlant"), Sound'S3_2_Voice.Play_32_95_01', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.5);
    Close();
    GameOver(false, 6); // Joshua - Added Objective Opportunity Missed
    End();
Coded:
    Log("Code has been aquired.");
    ChangeVariableValue(Code, 1, PEDVMT_SetTo);
    End();
CodeCheck:
    Log("If code is acquired, do nothing.  If the player has cheated to get the door code or already knows it, set the goal accomplished.");
    CheckVariables(Code, PEDOT_Equal, 1, 'Nada');
    Log("CHEATER!!!  :P  :P  :P");
    GoalCompleted('5');
Nada:
    End();
}
