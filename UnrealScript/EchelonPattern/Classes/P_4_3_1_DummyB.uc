//=============================================================================
// P_4_3_1_DummyB
//=============================================================================
class P_4_3_1_DummyB extends EPattern;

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
        if (P.name == 'EAzeriColonel0')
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
SoldierTriggerOFF:
    Log("SoldierTriggerOFF");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).RetinalSoldierSwitch, 0, PEDVMT_SetTo);
    End();
SoldierTriggerON:
    Log("SoldierTriggerON");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).RetinalSoldierSwitch, 1, PEDVMT_SetTo);
    End();
ColonelTriggerOFF:
    Log("ColonelTriggerOFF");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).RetinalColonelSwitch, 0, PEDVMT_SetTo);
    End();
DoorOK:
    Log("DoorOK");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).DoorPassed, 1, PEDVMT_SetTo);
    End();
DoorNotOK:
    Log("DoorNotOK");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).DoorPassed, 0, PEDVMT_SetTo);
    End();
ColonelTriggerON:
    Log("ColonelTriggerON");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).RetinalColonelSwitch, 1, PEDVMT_SetTo);
    End();
ColonelRetinalForced:
    Log("ColonelRetinalForced");
    CheckIfGrabbed(1, 'ReallyTheColonel');
    End();
ReallyTheColonel:
    Log("It's really the colonel who is forced into using the scanner and not a simple soldier.");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).ColonelOnRetinal, 1, PEDVMT_SetTo);
    End();
SamTriggerON:
    Log("SamTriggerON");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).SamSwitch, 1, PEDVMT_SetTo);
    End();
SamTriggerOFF:
    Log("SamTriggerOFF");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).SamSwitch, 0, PEDVMT_SetTo);
    End();
KeypadExpired:
    Log("KeypadExpired");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).KeypadExpiredToggle, 1, PEDVMT_SetTo);
    End();
DoorOpen:
    Log("DoorOpen");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).ThermalKeypadADoorClosed, 0, PEDVMT_SetTo);
    End();
DoorClosed:
    Log("DoorClosed");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).ThermalKeypadADoorClosed, 1, PEDVMT_SetTo);
    End();
KeypadAColonelTriggerOFF:
    Log("KeypadAColonelTriggerOFF");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).KeypadAColonelSwitch, 0, PEDVMT_SetTo);
    End();
KeypadAColonelTriggerON:
    Log("KeypadAColonelTriggerON");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).KeypadAColonelSwitch, 1, PEDVMT_SetTo);
    End();
KeypadASoldierTriggerOFF:
    Log("KeypadASoldierTriggerOFF");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).KeypadASoldierSwitch, 0, PEDVMT_SetTo);
    End();
KeypadASoldierTriggerON:
    Log("KeypadASoldierTriggerON");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).KeypadASoldierSwitch, 1, PEDVMT_SetTo);
    End();
DisableLoop:
    Log("DissableLoop");
    SendPatternEvent('SwitchDummyC', 'EndLoop');
    End();
KeypadUsed:
    Log("KeypadUsed");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).KeypadWasUsed, 1, PEDVMT_SetTo);
    End();
}
