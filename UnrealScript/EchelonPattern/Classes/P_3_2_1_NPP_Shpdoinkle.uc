//=============================================================================
// P_3_2_1_NPP_Shpdoinkle
//=============================================================================
class P_3_2_1_NPP_Shpdoinkle extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////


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

function String GetVariableValueStrings()
{
    local String strOutput;


    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EPowerPlantEmployee6')
            Characters[1] = P.controller;
        if (P.name == 'EPowerPlantEmployee7')
            Characters[2] = P.controller;
        if (P.name == 'EPowerPlantEmployee8')
            Characters[3] = P.controller;
        if (P.name == 'EPowerPlantEmployee9')
            Characters[4] = P.controller;
        if (P.name == 'EPowerPlantEmployee10')
            Characters[5] = P.controller;
        if (P.name == 'EPowerPlantEmployee11')
            Characters[6] = P.controller;
        if (P.name == 'EPowerPlantEmployee2')
            Characters[7] = P.controller;
        if (P.name == 'EPowerPlantEmployee5')
            Characters[8] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Cannibal:
    Log("The air's as pure as a baked potato.");
    SendPatternEvent('HallWorker1AI', 'Evacuate');
    SendPatternEvent('HallWorker2AI', 'Evacuate');
    SendPatternEvent('HallWorker4AI', 'Evacuate');
    SendPatternEvent('HallWorker5AI', 'Evacuate');
    SendPatternEvent('HallWorker6AI', 'Evacuate');
    SendPatternEvent('HallWorker7AI', 'Evacuate');
    SendPatternEvent('HallWorker8AI', 'Evacuate');
    SendPatternEvent('HallWorker9AI', 'Evacuate');
    SendPatternEvent('WhySoldiers', 'Evacuate');
    SendPatternEvent('PistonEmployee', 'Evacuate');
    // cazzhmir - Their AI is off until they are seen, so they would not start running before the cut
    ToggleGroupAI(true, 'Evac1AI', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
    // cazzhmir - Staggered so nobody overlaps, they no longer block each other (set on the pawns in the map)
    Goal_Set(1, GOAL_Patrol, 9, , , , 'Evac1_100', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Sleep(0.4);
    Goal_Set(2, GOAL_Patrol, 9, , , , 'Evac2_0', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Sleep(0.4);
    Goal_Set(3, GOAL_Patrol, 9, , , , 'Evac3_0', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Sleep(0.4);
    CinCamera(0, 'EvacLocus', 'EvacTarget', );
    // cazzhmir - Sent after the cut so Sam doesn't hear the cameras go silent
    SendUnrealEvent('CameraDestruct');
    SendUnrealEvent('ECeilingCamera');
    SendPatternEvent('MeltdownRoomEmployeeAI', 'Evacuate');
    Goal_Set(4, GOAL_Patrol, 9, , , , 'Evac4_0', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Sleep(0.4);
    Goal_Set(5, GOAL_Patrol, 9, , , , 'Evac5_0', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Sleep(0.4);
    Goal_Set(6, GOAL_Patrol, 9, , , , 'Evac6_0', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Sleep(0.4);
    Goal_Set(7, GOAL_Patrol, 9, , , , 'Evac7_0', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Sleep(0.4);
    Goal_Set(8, GOAL_Patrol, 9, , , , 'Evac8_0', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    // cazzhmir - Was 12, the runners no longer hold each other up
    Sleep(8.2);
    SendUnrealEvent('EvacBlastDoor');
    Sleep(5);
    CinCamera(1, , , );
    ResetGroup();
    // cazzhmir - His Event is TheLights. Switched off by his death, guards don't react to the lights as they would if Sam did it
    KillNPC(8, false, false);
    CinCamera(0, 'Evac2Locus', 'Evac2Target', );
    SendUnrealEvent('BlastDoor');
    // cazzhmir - Was 5. The door takes 5 seconds, its stop sound is out of range if the shot ends with it
    Sleep(7);
    CinCamera(1, , , );
    GoalCompleted('1');
    SendPatternEvent('LambertAI', 'AlertCompleted');
    Sleep(1);
    KillNPC(1, false, false);
    KillNPC(2, false, false);
    KillNPC(3, false, false);
    KillNPC(4, false, false);
    KillNPC(5, false, false);
    KillNPC(6, false, false);
    KillNPC(7, false, false);
    End();
}
