//=============================================================================
// P_4_3_2_ThermalKeypadBSetFlags
//=============================================================================
class P_4_3_2_ThermalKeypadBSetFlags extends EPattern;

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

    if (!bInit)
    {
        bInit = true;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
KeypadBDoorOpen:
    Log("KeypadBDoorOpen");
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).KeypadBDoorClosed, 0, PEDVMT_SetTo);
    End();
KeypadBDoorClosed:
    Log("KeypadBDoorClosed");
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).KeypadBDoorClosed, 1, PEDVMT_SetTo);
    End();
SamSwitchON:
    Log("SamTriggerON");
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).SamSwitch, 1, PEDVMT_SetTo);
    End();
SamSwitchOFF:
    Log("SamTriggerOFF");
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).SamSwitch, 0, PEDVMT_SetTo);
    End();
KeypadBExpiredToggle:
    Log("KeypadBExpiredToggle");
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).KeypadBExpiredToggle, 1, PEDVMT_SetTo);
    End();
KeypadBColonelTriggerON:
    Log("KeypadBColonelTriggerON");
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).KeypadBColonelSwitch, 1, PEDVMT_SetTo);
    End();
KeypadBColonelTriggerOFF:
    Log("KeypadBColonelTriggerOFF");
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).KeypadBColonelSwitch, 0, PEDVMT_SetTo);
    End();
DisableLoop:
    Log("DisableLoop");
    End();
KeypadBCanKillColonel:
    Log("KeypadBCanKillColonel");
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).KeypadBColonelSwitch, 1, PEDVMT_SetTo);
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).CanKillKeypadB, 1, PEDVMT_SetTo);
    End();
}
