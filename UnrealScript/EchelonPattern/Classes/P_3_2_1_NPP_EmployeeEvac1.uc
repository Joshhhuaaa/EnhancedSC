//=============================================================================
// P_3_2_1_NPP_EmployeeEvac1
//=============================================================================
class P_3_2_1_NPP_EmployeeEvac1 extends EPattern;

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
        if (P.name == 'EPowerPlantEmployee12')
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
Evacuate:
    Log("Beam out pattern 1.");
    CheckIfIsDead(1, 'Nada');
    CheckIfIsUnconscious(1, 'Nada');
    CheckIfGrabbed(1, 'Nada');
    SetExclusivity(true);
    // cazzhmir - Calms him down first, otherwise he stays stressed off-map and the music never stops
    ChangeState(1, 's_default');
    ResetGoals(1);
    Teleport(1, 'TeleOut1');
    Goal_Set(1, GOAL_Wait, 9, , , , , , false, , , , );
    ToggleGroupAI(false, 'HallWorker1AI', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
Nada:
    End();
Damage:
    Log("Power plant employee killed or messed with.");
    SendPatternEvent('LambertAI', 'EmployeeHurt');
    End();
}
