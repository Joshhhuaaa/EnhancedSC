//=============================================================================
// P_1_7_1_1_LambertGoals
//=============================================================================
class P_1_7_1_1_LambertGoals extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_1_1Voice.uax
#exec OBJ LOAD FILE=..\Sounds\S3_1_2Voice.uax
#exec OBJ LOAD FILE=..\Sounds\S4_3_2Voice.uax
#exec OBJ LOAD FILE=..\Sounds\Electronic.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int SurfacedDone;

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

    strOutput = strOutput @ "SurfacedDone =" @ SurfacedDone $ "LINE_BREAK" ;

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
        SurfacedDone = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
MilestoneLambertGoals:
    Log("MilestoneLambertGoals");
    Sleep(1);
    SendUnrealEvent('ControlRoomDoors');
    AddGoal('BOB', "", 10, "", "P_1_7_1_1_LambertGoals", "Goal_0001L", "Localization\\P_1_7_1_1VselkaInfiltration", "P_1_7_1_1_LambertGoals", "Goal_0002L", "Localization\\P_1_7_1_1VselkaInfiltration");
    Speech(Localize("P_1_7_1_1_LambertGoals", "Speech_0003L", "Localization\\P_1_7_1_1VselkaInfiltration"), Sound'S3_1_1Voice.Play_31_05_01', 1, 0, TR_HEADQUARTER, 0, false);
    Speech(Localize("P_1_7_1_1_LambertGoals", "Speech_0004L", "Localization\\P_1_7_1_1VselkaInfiltration"), Sound'S3_1_1Voice.Play_31_05_02', 0, 0, TR_HEADQUARTER, 0, false);
    Speech(Localize("P_1_7_1_1_LambertGoals", "Speech_0005L", "Localization\\P_1_7_1_1VselkaInfiltration"), Sound'S3_1_1Voice.Play_31_05_03', 1, 0, TR_HEADQUARTER, 0, false);
    Close();
    Sleep(4.5);
    SendUnrealEvent('SubWareDoors');
    End();
SubmarineInfiltrateLambertGoals:
    Log("SubmarineInfiltrateLambertGoals");
    SendUnrealEvent('SaveOne');
    GoalCompleted('BOB');
    AddGoal('SUB', "", 9, "", "P_1_7_1_1_LambertGoals", "Goal_0006L", "Localization\\P_1_7_1_1VselkaInfiltration", "P_1_7_1_1_LambertGoals", "Goal_0007L", "Localization\\P_1_7_1_1VselkaInfiltration");
    Sleep(1.5);
    Speech(Localize("P_1_7_1_1_LambertGoals", "Speech_0008L", "Localization\\P_1_7_1_1VselkaInfiltration"), Sound'S3_1_1Voice.Play_31_34_01', 1, 0, TR_HEADQUARTER, 0, false);
    Speech(Localize("P_1_7_1_1_LambertGoals", "Speech_0009L", "Localization\\P_1_7_1_1VselkaInfiltration"), Sound'S3_1_1Voice.Play_31_34_02', 0, 0, TR_HEADQUARTER, 0, false);
    Speech(Localize("P_1_7_1_1_LambertGoals", "Speech_0010L", "Localization\\P_1_7_1_1VselkaInfiltration"), Sound'S3_1_1Voice.Play_31_34_03', 1, 0, TR_HEADQUARTER, 0, false);
    Close();
    Sleep(12);
    AddGoal('CONTROL', "", 8, "", "P_1_7_1_1_LambertGoals", "Goal_0011L", "Localization\\P_1_7_1_1VselkaInfiltration", "P_1_7_1_1_LambertGoals", "Goal_0012L", "Localization\\P_1_7_1_1VselkaInfiltration");
    Speech(Localize("P_1_7_1_1_LambertGoals", "Speech_0013L", "Localization\\P_1_7_1_1VselkaInfiltration"), Sound'S3_1_1Voice.Play_31_25_01', 1, 0, TR_HEADQUARTER, 0, false);
    Speech(Localize("P_1_7_1_1_LambertGoals", "Speech_0030L", "Localization\\P_1_7_1_1VselkaInfiltration"), Sound'S3_1_2Voice.Play_31_41_04', 0, 0, TR_CONVERSATION, 0, false);
    Close();
    SendUnrealEvent('GPSvol');
    SendUnrealEvent('DecompressorBlock');
    End();
PreSurfacedLambertGoals:
    Log("PreSurfacedLambertGoals");
    Speech(Localize("P_1_7_1_1_LambertGoals", "Speech_0014L", "Localization\\P_1_7_1_1VselkaInfiltration"), Sound'S3_1_1Voice.Play_31_38_01', 1, 0, TR_HEADQUARTER, 0, false);
    Speech(Localize("P_1_7_1_1_LambertGoals", "Speech_0015L", "Localization\\P_1_7_1_1VselkaInfiltration"), Sound'S3_1_1Voice.Play_31_38_02', 0, 0, TR_HEADQUARTER, 0, false);
    Speech(Localize("P_1_7_1_1_LambertGoals", "Speech_0016L", "Localization\\P_1_7_1_1VselkaInfiltration"), Sound'S3_1_1Voice.Play_31_38_03', 1, 0, TR_HEADQUARTER, 0, false);
    Close();
    End();
SurfacedLambertGoals:
    Log("SurfacedLambertGoals");
    CheckVariables(V1_7_1_1VselkaInfiltration(Level.VarObject).BobDone, PEDOT_Equal, 0, 'End');
    CheckVariables(SurfacedDone, PEDOT_Equal, 1, 'End');
    ChangeVariableValue(SurfacedDone, 1, PEDVMT_SetTo);
    DisableMessages(true, true);
    Sleep(2);
    SendUnrealEvent('UpstairsTrigger');
    SendUnrealEvent('LastGameVol');
    SendPatternEvent('WindowLone', 'TelWindowLone');
    SendPatternEvent('IntroDocks', 'TelDocksIntro');
    SendPatternEvent('walking', 'TelWalking');
    SendPatternEvent('Downstairs', 'TelDownstairs');
    SendPatternEvent('Follow', 'TelFollow');
    SendPatternEvent('Captain', 'TelCaptain');
    SendPatternEvent('Dormitory', 'TelDormitory');
    SendPatternEvent('HellsKitchen', 'TelHellsKitchen');
    SendPatternEvent('NVCRoom', 'CSNVCRoom');
    SendUnrealEvent('DisableFirst');
    CinCamera(0, 'CScamPos', 'CScamFoc', );
    Sleep(10);
    CinCamera(1, , , );
    SendPatternEvent('NVCRoom', 'MilestoneNVCRoom');
    GoalCompleted('CONTROL');
    DisableMessages(false, false);
    Sleep(0.75);
    SendUnrealEvent('SaveTwo');
    Speech(Localize("P_1_7_1_1_LambertGoals", "Speech_0017L", "Localization\\P_1_7_1_1VselkaInfiltration"), Sound'S3_1_1Voice.Play_31_32_01', 1, 0, TR_NPCS, 0, false);
    Close();
    End();
CompleteLambertGoals:
    Log("CompleteLambertGoals");
    Close();
    PlayerMove(false);
    // Joshua - Vselka Infiltration now transitions into Vselka Submarine as a second part
    // Speech(Localize("P_1_7_1_1_LambertGoals", "Speech_0031L", "Localization\\P_1_7_1_1VselkaInfiltration"), Sound'S4_3_2Voice.Play_43_50_01', 1, 0, TR_HEADQUARTER, 0, true);
    // Speech(Localize("P_1_7_1_1_LambertGoals", "Speech_0032L", "Localization\\P_1_7_1_1VselkaInfiltration"), Sound'S4_3_2Voice.Play_43_55_04', 0, 0, TR_NPCS, 0, true);
    Close();
    GoalCompleted('SUB');
    LevelChange("1_7_1_2Vselka");
    End();
End:
    End();
}
