//=============================================================================
// P_3_4_2_Sev_UPSandGenny
//=============================================================================
class P_3_4_2_Sev_UPSandGenny extends EPattern;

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
    ChangeVariableValue(V3_4_2Severonickel(Level.VarObject).GennyOn, 1, PEDVMT_SetTo);
    GoalCompleted('GENNY');
    Jump('DishCheck');
UPSSwitch:
    Log("The UPS has been disabled");
    ChangeVariableValue(V3_4_2Severonickel(Level.VarObject).UPSOff, 1, PEDVMT_SetTo);
    GoalCompleted('UPS');
    // Joshua - Alekseevich becomes active from the switch object instead of the volumes
    ToggleGroupAI(true, 'Alekseevich', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
    SendPatternEvent('LambertAI', 'AlexIsComing');
    Jump('DishCheck');
// cazzhmir - Vasilii explains how to disable the dish, so his interrogation counts alongside the two switches
DishCheck:
    Log("Checking if Vasilii, the generator and the UPS are all done.");
    CheckVariables(V3_4_2Severonickel(Level.VarObject).Interrogated, PEDOT_Equal, 0, 'DoNothing');
    CheckVariables(V3_4_2Severonickel(Level.VarObject).GennyOn, PEDOT_Equal, 0, 'DoNothing');
    CheckVariables(V3_4_2Severonickel(Level.VarObject).UPSOff, PEDOT_Equal, 0, 'DoNothing');
    CheckVariables(V3_4_2Severonickel(Level.VarObject).DishDone, PEDOT_Equal, 1, 'DoNothing');
DishCriteriaMet:
    Log("The criteria for disabling the dish have been met.");
    GoalCompleted('ALARM');
    EchelonLevelInfo(Level).bOneAlarmLevel = false;
    ChangeVariableValue(V3_4_2Severonickel(Level.VarObject).DishDone, 1, PEDVMT_SetTo);
    ChangeVariableValue(V3_4_2Severonickel(Level.VarObject).SafeAlarm, 1, PEDVMT_SetTo);
    End();
DoNothing:
    Log("Doing nothing");
    End();
}
