//=============================================================================
// P_3_4_1_Sev_UPSandGenny
//=============================================================================
class P_3_4_1_Sev_UPSandGenny extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_ALARM_ON_PRIMARY:
            EventJump('AlarmCheck');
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

    if (!bInit)
    {
        bInit = true;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
    Log("This pattern tracks the generator and UPS states");
GennySwitch:
    Log("The generator switch has been flipped");
    ChangeVariableValue(V3_4_1Severonickel(Level.VarObject).GennyOn, 1, PEDVMT_SetTo);
    GoalCompleted('GENNY');
    CheckVariables(V3_4_1Severonickel(Level.VarObject).UPSOff, PEDOT_Equal, 1, 'DishCriteriaMet');
    End();
UPSSwitch:
    Log("The UPS has been disabled");
    ChangeVariableValue(V3_4_1Severonickel(Level.VarObject).UPSOff, 1, PEDVMT_SetTo);
    GoalCompleted('UPS');
    CheckVariables(V3_4_1Severonickel(Level.VarObject).GennyOn, PEDOT_Equal, 1, 'DishCriteriaMet');
    End();
DishCriteriaMet:
    Log("The criteria for disabling the dish have been met.");
    GoalCompleted('ALARM');
    LockDoor('ChokeDoor', false, true);
    ChangeVariableValue(V3_4_1Severonickel(Level.VarObject).DishDone, 1, PEDVMT_SetTo);
    ChangeVariableValue(V3_4_1Severonickel(Level.VarObject).SafeAlarm, 1, PEDVMT_SetTo);
    End();
AlarmCheck:
    Log("Checking to see if it is safe to have an alarm go off.");
    CheckVariables(V3_4_1Severonickel(Level.VarObject).SafeAlarm, PEDOT_Equal, 1, 'DoNothing');
    SetProfileDeletion();
    GameOver(false, 0);
    End();
DoNothing:
    Log("Doing nothing");
    End();
}
