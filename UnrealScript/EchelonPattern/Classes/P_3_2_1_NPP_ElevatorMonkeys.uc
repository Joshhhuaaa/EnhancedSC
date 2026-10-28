//=============================================================================
// P_3_2_1_NPP_ElevatorMonkeys
//=============================================================================
class P_3_2_1_NPP_ElevatorMonkeys extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_2_1Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('Damage');
            break;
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
        if (P.name == 'EPowerPlantEmployee0')
            Characters[1] = P.controller;
        if (P.name == 'EPowerPlantEmployee1')
            Characters[2] = P.controller;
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
Perch:
    Log("Sam is on top of the elevator.");
    SendUnrealEvent('TopDoor');
    Sleep(2);
    Goal_Set(1, GOAL_MoveTo, 9, , 'Billy', 'Billy', 'InElevatorTop1', , false, , , , );
    Goal_Set(2, GOAL_MoveTo, 9, , 'Bubba', 'Bubba', 'InElevatorTop2', , false, , , , );
    WaitForGoal(1, GOAL_MoveTo, );
    Goal_Set(1, GOAL_Wait, 8, , 'Billy', 'Billy', , , false, , , , );
    Goal_Set(2, GOAL_Wait, 8, , 'Bubba', 'Bubba', , , false, , , , );
    Goal_Set(1, GOAL_Action, 9, , 'Billy', 'Billy', , 'TalkStNmBB0', false, , , , );
    Subtitle(Localize("P_3_2_1_NPP_ElevatorMonkeys", "Speech_0001L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_21_01', 1, , true, 0);
    Sleep(0.1);
    Goal_Set(2, GOAL_Action, 9, , 'Bubba', 'Bubba', , 'ReacStNmAA0', false, , , , );
    Subtitle(Localize("P_3_2_1_NPP_ElevatorMonkeys", "Speech_0002L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_21_02', 2, , true, 0);
    Sleep(0.1);
    Goal_Set(1, GOAL_Action, 9, , 'Billy', 'Billy', , 'TalkStNmCC0', false, , , , );
    Subtitle(Localize("P_3_2_1_NPP_ElevatorMonkeys", "Speech_0003L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_21_03', 1, , true, 0);
    Sleep(0.1);
    Goal_Set(2, GOAL_Action, 9, , 'Bubba', 'Bubba', , 'TalkStNmDD0', false, , , , );
    Subtitle(Localize("P_3_2_1_NPP_ElevatorMonkeys", "Speech_0004L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_21_04', 2, , true, 0);
    Sleep(0.1);
    Goal_Set(1, GOAL_Action, 9, , 'Billy', 'Billy', , 'ReacStNmAA0', false, , , , );
    Subtitle(Localize("P_3_2_1_NPP_ElevatorMonkeys", "Speech_0005L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_21_05', 1, , true, 0);
    Sleep(0.1);
    Goal_Set(2, GOAL_Action, 9, , 'Bubba', 'Bubba', , 'TalkStNmAA0', false, , , , );
    Subtitle(Localize("P_3_2_1_NPP_ElevatorMonkeys", "Speech_0006L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_21_06', 2, , true, 0);
    Sleep(0.1);
    Close();
    End();
GoingDown:
    Log("The elevator has reached the bottom floor.");
    Sleep(1.5);
    SendPatternEvent('EmployeeElevator', 'EndElevator');
    SendUnrealEvent('BottomDoor');
    Sleep(1.5);
    ResetGroupGoals();
    Goal_Set(2, GOAL_MoveTo, 9, , 'Billy', 'Billy', 'LobbyNode2', , false, , , , );
    Goal_Set(2, GOAL_Wait, 8, , 'Billy', 'Billy', , , false, , , , );
    Goal_Set(1, GOAL_MoveTo, 9, , 'Bubba', 'Bubba', 'LobbyMidwayNode', , false, , , , );
    WaitForGoal(1, GOAL_MoveTo, );
    Goal_Set(1, GOAL_MoveTo, 8, , 'Bubba', 'Bubba', 'LobbyNode1', , false, , , , );
    WaitForGoal(1, GOAL_MoveTo, );
Synched:
    Log("Power plant employees are synched.");
    ResetGroupGoals();
    SetExclusivity(false);
    Goal_Set(1, GOAL_MoveTo, 9, , 'Billy', 'Billy', 'BathroomNode1', , false, , , , );
    Goal_Set(2, GOAL_MoveTo, 9, , 'Bubba', 'Bubba', 'BathroomNode2', , false, , , , );
    WaitForGoal(1, GOAL_MoveTo, );
    WaitForGoal(2, GOAL_MoveTo, );
    Goal_Set(1, GOAL_Stop, 8, , 'Billy', 'Billy', , , false, 6, , , );
    Goal_Set(2, GOAL_Stop, 8, , 'Bubba', 'Bubba', , , false, 6, , , );
    Subtitle(Localize("P_3_2_1_NPP_ElevatorMonkeys", "Speech_0007L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_21_07', 2, , true, 0);
    Sleep(0.1);
    Goal_Set(1, GOAL_Action, 9, , 'Bubba', 'Bubba', , 'ReacStNmAA0', false, , , , );
    Subtitle(Localize("P_3_2_1_NPP_ElevatorMonkeys", "Speech_0008L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_21_08', 1, , true, 0);
    Sleep(2);
    Close();
    Goal_Default(1, GOAL_MoveTo, 7, , , , 'TeleportOutNode', , false, , , , );
    Goal_Set(2, GOAL_MoveTo, 7, , 'THEUrinal', 'THEUrinal', 'Pissnode', , false, , , , );
    Goal_Set(2, GOAL_Stop, 6, , 'THEUrinal', 'THEUrinal', , , false, 69, , , );
    Goal_Set(2, GOAL_Wait, 5, , , , 'SinkNode', , false, , , , );
    WaitForGoal(1, GOAL_MoveTo, );
    Sleep(2);
    Goal_Default(1, GOAL_Guard, 6, , , , 'TeleportOutNode', , false, 3, , , );
    End();
Evacuate:
    Log("Two elevator monkeys to beam up.");
    Teleport(1, 'TeleOut15');
    Teleport(2, 'TeleOut16');
    ResetGroupGoals();
    Goal_Set(1, GOAL_Wait, 9, , , , , , false, , , , );
    Goal_Set(2, GOAL_Wait, 9, , , , , , false, , , , );
    End();
Damage:
    Log("Power plant employee killed or messed with.");
    SendPatternEvent('LambertAI', 'EmployeeHurt');
    End();
}
