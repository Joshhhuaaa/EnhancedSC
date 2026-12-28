//=============================================================================
// P_2_2_2_Ktech_RoomCleanUp
//=============================================================================
class P_2_2_2_Ktech_RoomCleanUp extends EPattern;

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
        if (P.name == 'EMafiaMuscle10')
            Characters[1] = P.controller;
        if (P.name == 'EMafiaMuscle9')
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
RoomCleanUp:
    Log("Start");
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'RoomCleanUpNode06', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'RoomCleanUpSwitchInteractionNode', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(2, GOAL_InteractWith, 8, , , , 'RoomCleanUpSwitch', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    WaitForGoal(2, GOAL_InteractWith, );
StartCleanUp:
    Log("StartCleanUp");
    Goal_Default(1, GOAL_Guard, 9, , 'VendingMachineFocus', , 'RoomCleanUpNode11', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(2, GOAL_Guard, 9, , 'RoomCleanUpFocus01', , 'RoomCleanUpNode10', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(1, GOAL_Attack, 9, , , '3rdFloorCleaningRoom5Group', 'RoomCleanUpNode06', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_Attack, 8, , , '3rdFloorCleaningRoom4Group', 'RoomCleanUpNode05', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(2, GOAL_Attack, 9, , , '3rdFloorCleaningRoom2Group', 'RoomCleanUpNode03', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_Attack, 7, , , '3rdFloorCleaningRoom1Group', 'RoomCleanUpNode09', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(2, GOAL_Attack, 8, , , '3rdFloorCleaningRoom3Group', 'RoomCleanUpNode04', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    WaitForGoal(2, GOAL_Attack, );
    ChangeGroupState('s_default');
    Goal_Set(2, GOAL_MoveTo, 7, , 'VendingMachineFocus', , 'RoomCleanUpVendingMachine', , true, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(2, GOAL_Action, 6, , , , 'VendingMachineFocus', 'DispStNmBg0', false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(2, GOAL_Action, 5, , , , 'VendingMachineFocus', 'DispStNmOn0', false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(2, GOAL_Action, 4, , , , 'VendingMachineFocus', 'DispStNmNt0', false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(2, GOAL_Action, 3, , , , 'VendingMachineFocus', 'DispStNmBB0', false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Set(2, GOAL_Action, 2, , , , 'VendingMachineFocus', 'DispStNmEd0', false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    End();
}
