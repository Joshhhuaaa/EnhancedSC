//=============================================================================
// P_3_2_1_NPP_MeltdownRoomEmp
//=============================================================================
class P_3_2_1_NPP_MeltdownRoomEmp extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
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
        if (P.name == 'EPowerPlantEmployee4')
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
Broadway:
    Log("Sam is dangerously close to Broadway, release the winged monkeys.");
    ToggleGroupAI(true, 'MeltdownRoomEmployeeAI', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
    // cazzhmir - As his default, he goes back to this patrol after any search
    Goal_Default(1, GOAL_Patrol, 0, , , , 'Maynard_500', , false, , , , );
    End();
Damage:
    Log("Power plant employee killed.");
    SendPatternEvent('LambertAI', 'EmployeeHurt');
    End();
Evacuate:
    Log("Beam out the meltdown room employee, unless Sam has dealt with him.");
    CheckIfIsDead(1, 'Nada');
    CheckIfIsUnconscious(1, 'Nada');
    CheckIfGrabbed(1, 'Nada');
    SetExclusivity(true);
    // cazzhmir - Calms him down first, otherwise he stays stressed off-map and the music never stops
    ChangeState(1, 's_default');
    ResetGoals(1);
    Teleport(1, 'TeleOut10');
    Goal_Set(1, GOAL_Wait, 9, , , , , , false, , , , );
    ToggleGroupAI(false, 'MeltdownRoomEmployeeAI', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
Nada:
    End();
}
