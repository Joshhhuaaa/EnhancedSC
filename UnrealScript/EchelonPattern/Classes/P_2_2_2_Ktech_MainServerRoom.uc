//=============================================================================
// P_2_2_2_Ktech_MainServerRoom
//=============================================================================
class P_2_2_2_Ktech_MainServerRoom extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S2_2_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int FireDoorsHaveBeenOpened;
var int PatrolAlreadyTriggered;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('IdleComputer');
            break;
        case AI_UNCONSCIOUS:
            EventJump('IdleComputer');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "FireDoorsHaveBeenOpened =" @ FireDoorsHaveBeenOpened $ "LINE_BREAK" ;
    strOutput = strOutput @ "PatrolAlreadyTriggered =" @ PatrolAlreadyTriggered $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EMafiaMuscle14')
            Characters[1] = P.controller;
        if (P.name == 'EMafiaMuscle13')
            Characters[2] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        FireDoorsHaveBeenOpened = 0;
        PatrolAlreadyTriggered = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
MainServerRoom:
    Log("Main Server Room Script Starts");
    SendUnrealEvent('FireDoorServer');
    Goal_Set(1, GOAL_Action, 9, , 'ServerRoomFocus01', , 'ServerRoomFocus01', 'KbrdStNmBg0', false, -1, , , );
    WaitForGoal(1, GOAL_Action, );
    Goal_Set(1, GOAL_Action, 9, , 'ServerRoomFocus01', , 'ServerRoomFocus01', 'RdioStNmNt0', false, , , , );
    Subtitle(Localize("P_2_2_2_Ktech_MainServerRoom", "Speech_0003L", "Localization\\P_2_2_2_Kalinatek"));
    Talk(Sound'S2_2_2Voice.Play_22_33_01', 1, , true, 0);
    Sleep(7);
    Close();
    WaitForGoal(1, GOAL_Action, );
    Goal_Set(1, GOAL_Action, 9, , , , 'ServerRoomFocus01', 'RdioStNmEd0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    Goal_Set(1, GOAL_Action, 9, , , , 'ServerRoomFocus01', 'KbrdStNmBg0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    Goal_Set(1, GOAL_Wait, 9, , , , 'ServerRoomFocus01', 'KbrdStNmNt0', false, , , , );
    End();
ServerInteraction:
    Log("Server Interaction");
    CheckVariables(V2_2_2_Kalinatek(Level.VarObject).FuseBoxDone, PEDOT_Equal, 0, 'ComputerNotWorking');
    CheckVariables(FireDoorsHaveBeenOpened, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(FireDoorsHaveBeenOpened, 1, PEDVMT_SetTo);
    CinCamera(0, 'FireDoorOpenPosition01', 'FireDoorOpenTarget01', );
    Sleep(2);
    LockDoor('FireDoorA', false, true);
    SendUnrealEvent('FireDoorA');
    Sleep(3);
    CinCamera(1, , , );
    Sleep(1);
    SendPatternEvent('LambertComms', 'FireDoorOpen');
ComputerNotWorking:
    End();
ServerRoomPatrol:
    Log("Start Patrol");
    CheckVariables(PatrolAlreadyTriggered, PEDOT_Equal, 1, 'JumpToComputerGuard');
    ChangeVariableValue(PatrolAlreadyTriggered, 1, PEDVMT_SetTo);
    Goal_Default(2, GOAL_Patrol, 9, , , , 'ServerRoomPatrol_0', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
JumpToComputerGuard:
    Log("JumpToComputerGuard");
    CheckVariables(V2_2_2_Kalinatek(Level.VarObject).FuseBoxDone, PEDOT_Equal, 0, 'ComputerNotWorking');
    SendUnrealEvent('ServerRoomVolume');
    Teleport(1, 'MainServerRoomNode01');
    ResetGoals(1);
    Goal_Default(1, GOAL_Wait, 9, , 'ServerRoomFocus01', , , 'KbrdStNmNt0', false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    End();
IdleComputer:
    Log("If Sam kills the Mafioso, the computer will turn to Idle state");
    CheckIfIsDead(1, 'CloseComputer');
    CheckIfIsUnconscious(1, 'CloseComputer');
    End();
CloseComputer:
    Log("CloseComputer");
    SendUnrealEvent('FireDoorServer');
    End();
ComputerDestroyed:
    Log("If the Server is destroyed");
    SetProfileDeletion();
    DisableMessages(true, true);
    Sleep(2);
    GameOver(false, 6);
    End();
DoNothing:
    Log("Doing nothing");
    End();
}
