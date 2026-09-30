//=============================================================================
// P_3_2_2_NPP_LambertComm
//=============================================================================
class P_3_2_2_NPP_LambertComm extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_2_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int CommCenterDialog;
var int HoboDialog;
var int HoboVolume; // Joshua
var int Inventory;
var int LeadLiningDialog;
var int Relay;
var int SmarglDialog;
var int WhatWeNeedDialog;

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

    strOutput = strOutput @ "CommCenterDialog =" @ CommCenterDialog $ "LINE_BREAK" ;
    strOutput = strOutput @ "HoboDialog =" @ HoboDialog $ "LINE_BREAK" ;
    strOutput = strOutput @ "HoboVolume =" @ HoboVolume $ "LINE_BREAK" ;
    strOutput = strOutput @ "Inventory =" @ Inventory $ "LINE_BREAK" ;
    strOutput = strOutput @ "LeadLiningDialog =" @ LeadLiningDialog $ "LINE_BREAK" ;
    strOutput = strOutput @ "Relay =" @ Relay $ "LINE_BREAK" ;
    strOutput = strOutput @ "SmarglDialog =" @ SmarglDialog $ "LINE_BREAK" ;
    strOutput = strOutput @ "WhatWeNeedDialog =" @ WhatWeNeedDialog $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;
    local EGameplayObject EGO;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'ELambert0')
            Characters[1] = P.controller;
        if (P.name == 'ECIABureaucratF0')
            Characters[2] = P.controller;
        if (P.name == 'EMercenaryTechnician0')
        {
            Characters[3] = P.controller;
            EAIController(Characters[3]).bAllowKnockout = true;
        }
        if (P.name == 'EMercenaryTechnician1')
        {
            Characters[4] = P.controller;
            EAIController(Characters[4]).bAllowKnockout = true;
        }
    }

    if (!bInit)
    {
        bInit = true;
        CommCenterDialog = 0;
        HoboDialog = 0;
        HoboVolume = 0;
        Inventory = 0;
        LeadLiningDialog = 0;
        Relay = 0;
        SmarglDialog = 0;
        WhatWeNeedDialog = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
FalseRelay:
    Log("Communicator 32_44 -  Lambert Comm for the Communications Center.");
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0001L", "Localization\\P_3_2_2_PowerPlant"), None, 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(10);
    Close();
    End();
Radioactive:
    Log("Commmunicator 32_30 - Non-radioactive.");
    IgnoreAlarmStage(true);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0002L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_30_01', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0003L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_30_02', 2, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0004L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_30_03', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Close();
    AddGoal('2', "", 5, "", "P_3_2_2_NPP_LambertComm", "Goal_0005L", "Localization\\P_3_2_2_PowerPlant", "P_3_2_2_NPP_LambertComm", "Goal_0036L", "Localization\\P_3_2_2_PowerPlant");
    AddGoal('3', "", 8, "", "P_3_2_2_NPP_LambertComm", "Goal_0012L", "Localization\\P_3_2_2_PowerPlant", "P_3_2_2_NPP_LambertComm", "Goal_0037L", "Localization\\P_3_2_2_PowerPlant");
    AddGoal('4', "", 9, "", "P_3_2_2_NPP_LambertComm", "Goal_0013L", "Localization\\P_3_2_2_PowerPlant", "P_3_2_2_NPP_LambertComm", "Goal_0038L", "Localization\\P_3_2_2_PowerPlant");
    AddRecon(class 'EReconFullText3_2AF_B');
    Sleep(11);
    Jump('WayOut');
    End();
WayOut:
    Log("Communicator 32_33 - Another Way Out");
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0006L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_33_01', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Close();
    End();
Americium:
    Log("Communicator 32_40 - Americium");
    // Joshua - Everything that must not be lost goes before the comms: an EVolume
    // trigger jumps the pattern immediately and discards the rest of this block.
    ChangeVariableValue(Inventory, 1, PEDVMT_SetTo);
    AddRecon(class 'EReconFullText3_2AF_A');
    GoalCompleted('2');
    SendUnrealEvent('LeadLining_Volume'); // Joshua - Activate the EVolume for LeadLining
    CheckVariables(Relay, PEDOT_Equal, 1, 'HoboVolumeFromAmericium'); // Joshua - Activate Hobo_Volume if Relay is also done
AmericiumComms:
    Sleep(3);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0007L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_40_01', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Close();
    End();
LeadLining:
    Log("Communicator 32_46 - Lead Lining");
    CheckVariables(Inventory, PEDOT_Equal, 0, 'Nada');
    CheckVariables(LeadLiningDialog, PEDOT_Equal, 1, 'Nada');
    ChangeVariableValue(LeadLiningDialog, 1, PEDVMT_SetTo);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0008L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_46_01', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0009L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_46_02', 0, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0010L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_46_03', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Close();
    End();
CommCenter:
    Log("Communicator 32_47 - Comm Center");
    CheckVariables(Inventory, PEDOT_Equal, 0, 'Nada');
    CheckVariables(CommCenterDialog, PEDOT_Equal, 1, 'Nada');
    ChangeVariableValue(CommCenterDialog, 1, PEDVMT_SetTo);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0011L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_49_01', 1, 0, TR_HEADQUARTER, 0, false);
    AddNote("", "P_3_2_2_NPP_LambertComm", "Note_0023L", "Localization\\P_3_2_2_PowerPlant");
    Sleep(0.1);
    Close();
    End();
RelayFound:
    Log("Find relay goal completed.");
    GoalCompleted('3');
    End();
Relay:
    Log("THE relay cinematic.");
    // Joshua - Change state before the comms, see the note in Americium
    ChangeVariableValue(Relay, 1, PEDVMT_SetTo);
    GoalCompleted('4');
    LockDoor('FinalDoor', false, true);
    SendUnrealEvent('WhatWeNeed_Volume'); // Joshua - Activate the EVolume for WhatWeNeed
    CheckVariables(Inventory, PEDOT_Equal, 1, 'HoboVolumeFromRelay'); // Joshua - Activate Hobo_Volume if Inventory is also done
RelayComms:
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0015L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_45_01', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0016L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_45_02', 2, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0017L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_45_03', 0, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0018L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_45_04', 2, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0019L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_45_05', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Close();
    End();
Nada:
    End();
HoboVolumeFromAmericium:
    Log("Joshua - Inventory and Relay done, activating Hobo_Volume");
    CheckVariables(HoboVolume, PEDOT_Equal, 1, 'AmericiumComms');
    ChangeVariableValue(HoboVolume, 1, PEDVMT_SetTo);
    SendUnrealEvent('Hobo_Volume'); // Joshua - Activate the EVolume for Hobo
    Jump('AmericiumComms');
    End();
HoboVolumeFromRelay:
    Log("Joshua - Inventory and Relay done, activating Hobo_Volume");
    CheckVariables(HoboVolume, PEDOT_Equal, 1, 'RelayComms');
    ChangeVariableValue(HoboVolume, 1, PEDVMT_SetTo);
    SendUnrealEvent('Hobo_Volume'); // Joshua - Activate the EVolume for Hobo
    Jump('RelayComms');
    End();
WhatWeNeed:
    Log("Communicator 32_46 -  What we need");
    CheckVariables(Relay, PEDOT_Equal, 0, 'Nada');
    CheckVariables(WhatWeNeedDialog, PEDOT_Equal, 1, 'Nada');
    ChangeVariableValue(WhatWeNeedDialog, 1, PEDVMT_SetTo);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0024L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_46_10', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Close();
    End();
Hobo:
    Log("Communicator 32_47 -  Hobo");
    CheckVariables(Inventory, PEDOT_Equal, 0, 'Nada');
    CheckVariables(Relay, PEDOT_Equal, 0, 'Nada');
    CheckVariables(HoboDialog, PEDOT_Equal, 1, 'Nada');
    ChangeVariableValue(HoboDialog, 1, PEDVMT_SetTo);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0025L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_47_01', 0, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0026L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_47_02', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0027L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_47_03', 0, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0028L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_47_04', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0029L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_47_05', 2, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    AddGoal('5', "", 1, "", "P_3_2_2_NPP_LambertComm", "Goal_0035L", "Localization\\P_3_2_2_PowerPlant", "P_3_2_2_NPP_LambertComm", "Goal_0039L", "Localization\\P_3_2_2_PowerPlant");
    AddNote("", "P_3_2_2_NPP_LambertComm", "Note_0030L", "Localization\\P_3_2_2_PowerPlant");
    Close();
    End();
SimarglBound:
    Log("Communicator 32_51 -  Simargl Bound");
    CheckVariables(Inventory, PEDOT_Equal, 0, 'Nada');
    CheckVariables(Relay, PEDOT_Equal, 0, 'Nada');
    CheckVariables(SmarglDialog, PEDOT_Equal, 1, 'Nada');
    ChangeVariableValue(SmarglDialog, 1, PEDVMT_SetTo);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0031L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_51_01', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0032L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_51_02', 2, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0033L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_51_03', 0, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Speech(Localize("P_3_2_2_NPP_LambertComm", "Speech_0034L", "Localization\\P_3_2_2_PowerPlant"), Sound'S3_2_2Voice.Play_32_51_04', 1, 0, TR_HEADQUARTER, 0, false);
    Sleep(0.1);
    Close();
    End();
Load323:
    Log("Loads 3.2.3.");
    LevelChange("3_2_3_PowerPlant");
    End();
InventoryAcquired:
    Log("Memory stick has been read.");
    GoalCompleted('2');
    ChangeVariableValue(Inventory, 1, PEDVMT_SetTo);
    Jump('Americium');
    End();
TheEnd:
    Log("");
    GameOver(true, 0);
    End();
}
