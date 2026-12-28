//=============================================================================
// P_3_2_1_NPP_PistonEmployee
//=============================================================================
class P_3_2_1_NPP_PistonEmployee extends EPattern;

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
        if (P.name == 'EPowerPlantEmployee3')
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
Connecting:
    Log("Whoop whoop, whoop.");
    Teleport(1, 'yeeshnode');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'yeeshnode', , false, , , , );
    Goal_Set(1, GOAL_MoveTo, 8, , 'WayneCampbell', 'WayneCampbell', 'DoorwaySynch1b', , false, , , , );
    Goal_Default(1, GOAL_Wait, 5, , 'WayneCampbell', 'WayneCampbell', , , false, , , , );
    End();
EmpDiaTwo:
    ResetGroupGoals();
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'MrRoboto_0', , false, , , , );
    Goal_Default(1, GOAL_Patrol, 8, , , , 'MrRoboto_0', , false, , , , );
    SetExclusivity(false);
    End();
Damage:
    Log("Power plant employee killed or messed with.");
    SendPatternEvent('LambertAI', 'EmployeeHurt');
    End();
Evacuate:
    Log("Beam out pattern 5.");
    CheckIfIsDead(1, 'Nada');
    CheckIfIsUnconscious(1, 'Nada');
    CheckIfGrabbed(1, 'Nada');
    SetExclusivity(true);
    // cazzhmir - Calms him down first, otherwise he stays stressed off-map and the music never stops
    ChangeState(1, 's_default');
    ResetGoals(1);
    Teleport(1, 'TeleOut9');
    Goal_Set(1, GOAL_Wait, 9, , , , , , false, , , , );
    ToggleGroupAI(false, 'PistonEmployee', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
Nada:
    End();
}
