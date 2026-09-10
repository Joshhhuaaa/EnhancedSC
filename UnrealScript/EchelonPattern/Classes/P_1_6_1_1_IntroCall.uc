//=============================================================================
// P_1_6_1_1_IntroCall
//=============================================================================
class P_1_6_1_1_IntroCall extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_4_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////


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


    return strOutput;
}

function InitPattern()
{
    local Pawn P;
    local StaticMeshActor SM;
    local ELaptop Laptop;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EMasse0')
        {
            Characters[1] = P.controller;
            EAIController(Characters[1]).bAllowKnockout = true;
            EAIController(Characters[1]).bAllowKill = true;
            EAIController(Characters[1]).bWasFound = true;
        }
        if (P.name == 'EAleksee0')
        {
            Characters[2] = P.controller;
            EAIController(Characters[2]).bAllowKnockout = true;
        }
    }

    if (!bInit)
    {
        // Joshua - Fixing collision on some pipes that were not set correctly
        ForEach AllActors(class'StaticMeshActor', SM)
        {
            if (SM.name == 'StaticMeshActor128')
                SM.SetCollisionPrim(StaticMesh(DynamicLoadObject("6_1_1KolaMesh.Collision.pipes_sk2_COL", class'StaticMesh')));
            if (SM.name == 'StaticMeshActor180')
                SM.SetCollisionPrim(StaticMesh(DynamicLoadObject("6_1_1KolaMesh.Collision.pipes_sk2_COL", class'StaticMesh')));
        }

        // Joshua - Laptops should have 400 hitpoints
        ForEach AllActors(class'ELaptop', Laptop)
        {

            if (Laptop.name == 'ELaptop0')
            {
                Laptop.InitialHitPoints = 400;
                Laptop.HitPoints = 400;
            }
        }
    }

    if (!bInit)
    {
    bInit=TRUE;
    }

}


// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
MilestoneIntroCall:
    Log("MilestoneIntroCall");
    Speech(Localize("P_1_6_1_1_IntroCall", "Speech_0007L", "Localization\\P_1_6_1_1KolaCell"), Sound'S3_4_2Voice.Play_34_34_01', 2, 0, TR_HEADQUARTER, 0, false);
    Speech(Localize("P_1_6_1_1_IntroCall", "Speech_0008L", "Localization\\P_1_6_1_1KolaCell"), Sound'S3_4_2Voice.Play_34_34_02', 0, 0, TR_HEADQUARTER, 0, false);
    Speech(Localize("P_1_6_1_1_IntroCall", "Speech_0009L", "Localization\\P_1_6_1_1KolaCell"), Sound'S3_4_2Voice.Play_34_34_03', 2, 0, TR_HEADQUARTER, 0, false);
    Close();
    AddRecon(class 'EReconPicMasse');
    AddRecon(class 'EReconFullTextMasse');
    AddGoal('Server', "", 5, "", "P_1_6_1_1_IntroCall", "Goal_0003L", "Localization\\P_1_6_1_1KolaCell", "P_1_6_1_1_IntroCall", "Goal_0004L", "Localization\\P_1_6_1_1KolaCell");
    AddGoal('PC', "", 6, "", "P_1_6_1_1_IntroCall", "Goal_0010L", "Localization\\P_1_6_1_1KolaCell", "P_1_6_1_1_IntroCall", "Goal_0011L", "Localization\\P_1_6_1_1KolaCell");
    AddGoal('Kill', "", 7, "", "P_1_6_1_1_IntroCall", "Goal_0012L", "Localization\\P_1_6_1_1KolaCell", "P_1_6_1_1_IntroCall", "Goal_0013L", "Localization\\P_1_6_1_1KolaCell");
    AddNote("", "P_1_6_1_1_IntroCall", "Note_0014L", "Localization\\P_1_6_1_1KolaCell");
    Sleep(5);
    SendPatternEvent('GroupServerSweep', 'IntroOn');
    End();
FunkLights:
    Log("FunkLights");
    SendUnrealEvent('FunkA');
    Sleep(0.25);
    SendUnrealEvent('FunkB');
    Sleep(0.25);
    SendUnrealEvent('FunkC');
    Sleep(0.25);
    SendUnrealEvent('FunkD');
    Sleep(0.25);
    SendUnrealEvent('FunkE');
    Sleep(0.25);
    SendUnrealEvent('FunkF');
    Sleep(0.25);
    SendUnrealEvent('FunkG');
    Sleep(0.25);
    SendUnrealEvent('FunkH');
    End();
RetinalDone:
    Log("RetinalDone");
    GoalCompleted('Retinal');
    ChangeVariableValue(V1_6_1_1KolaCell(Level.VarObject).RetinalObj, 1, PEDVMT_SetTo);
    End();
CodeDone:
    Log("CodeDone");
    CheckIfGrabbed(1, 'CodeReallyDone');
nobugthere:
    Log("nobugthere");
    Sleep(2);
    SendUnrealEvent('ESam');
    End();
CodeReallyDone:
    Log("CodeReallyDone");
    CheckVariables(V1_6_1_1KolaCell(Level.VarObject).PCObj, PEDOT_Equal, 1, 'nobugthere');
    ChangeVariableValue(V1_6_1_1KolaCell(Level.VarObject).PCObj, 1, PEDVMT_SetTo);
    SendPatternEvent('MasseGroup', 'Bark');
    GoalCompleted('PC');
    SendPatternEvent('BallroomFight', 'MilestoneBallroom');
    Sleep(2);
    SendPatternEvent('MasseGroup', 'NikolaiAttack');
    SendUnrealEvent('ESam');
    End();
ExtractionGoal:
    Log("ExtractionGoal");
    AddGoal('Exit', "", 1, "", "P_1_6_1_1_IntroCall", "Goal_0005L", "Localization\\P_1_6_1_1KolaCell", "P_1_6_1_1_IntroCall", "Goal_0006L", "Localization\\P_1_6_1_1KolaCell");
    IgnoreAlarmStage(true);
    SendUnrealEvent('extractmover');
    SendPatternEvent('Last', 'MilestoneLast');
    SendPatternEvent('BeforeLast', 'MilestoneBeforeLast');
    End();
YouMadeIt:
    Log("YouMadeIt");
    GameOver(true, 0);
    End();
PreServerAlarmFromLaser:
    Log("PreServerAlarmFromLaser");
    SendUnrealEvent('Vanish');
    ChangeVariableValue(V1_6_1_1KolaCell(Level.VarObject).PreServerLazer, 0, PEDVMT_SetTo);
    CheckVariables(V1_6_1_1KolaCell(Level.VarObject).ServerObj, PEDOT_Equal, 1, 'End');
    StartAlarm('thealarm', 1);
    CheckVariables(V1_6_1_1KolaCell(Level.VarObject).ServerDoorClosed, PEDOT_Equal, 1, 'End');
    SendUnrealEvent('servertrapdoor');
    ChangeVariableValue(V1_6_1_1KolaCell(Level.VarObject).ServerDoorClosed, 1, PEDVMT_SetTo);
    End();
LazerzDoor:
    Log("LazerzDoor");
    SendUnrealEvent('FirstLazerz');
    ChangeVariableValue(V1_6_1_1KolaCell(Level.VarObject).FirstLazer, 0, PEDVMT_SetTo);
    Sleep(1);
    SendUnrealEvent('BigDoorsTest');
    SendUnrealEvent('InDoorLight');
    ChangeVariableValue(V1_6_1_1KolaCell(Level.VarObject).BigDoorInOpen, 0, PEDVMT_SetTo);
    SendPatternEvent('Last', 'BigDoorInSound');
    End();
Lazerz:
    Log("Lazerz");
    ChangeVariableValue(V1_6_1_1KolaCell(Level.VarObject).Lazerz, 0, PEDVMT_SetTo);
    SendUnrealEvent('ImpossibleLazerz');
    SendPatternEvent('GroupBasementAmbush', 'MilestoneBasementAmbush');
    End();
OutDoorKbrd:
    Log("OutDoorKbrd");
    CheckVariables(V1_6_1_1KolaCell(Level.VarObject).BigDoorOutOpen, PEDOT_Equal, 1, 'End');
    ChangeVariableValue(V1_6_1_1KolaCell(Level.VarObject).BigDoorOutOpen, 1, PEDVMT_SetTo);
    SendUnrealEvent('BigDoorsTestOut');
    SendUnrealEvent('OutDoorLight');
    SendPatternEvent('BeforeLast', 'BigDoorOutSound');
    End();
PreServerAlarm:
    Log("PreServerAlarm");
    CheckVariables(V1_6_1_1KolaCell(Level.VarObject).ServerDoorClosed, PEDOT_Equal, 1, 'End');
    SendUnrealEvent('servertrapdoor');
    ChangeVariableValue(V1_6_1_1KolaCell(Level.VarObject).ServerDoorClosed, 1, PEDVMT_SetTo);
End:
    End();
}
