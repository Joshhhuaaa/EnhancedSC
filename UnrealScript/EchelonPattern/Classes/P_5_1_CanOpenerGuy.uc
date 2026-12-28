//=============================================================================
// P_5_1_CanOpenerGuy
//=============================================================================
class P_5_1_CanOpenerGuy extends EPattern;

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
        if (P.name == 'EGeorgianPalaceGuard0')
            Characters[1] = P.controller;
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
Milestone:
    Log("MilestoneCan");
    CheckVariables(V5_1_1_PresidentialPalace(Level.VarObject).LaptopAccessed, PEDOT_Equal, 0, 'End');
    DisableMessages(true, true);
    LockDoor('ESwingingDoorKeyPadLockedA', false, true);
    LockDoor('ESwingingDoorKeyPadLockedB', false, true);
    Sleep(0.10);
    SetExclusivity(false);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'GuardStairsCanny', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(1, GOAL_Guard, 8, , 'LookHereCanny', 'LookHereCanny', 'GuardStairsCanny', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
End:
    End();
}
