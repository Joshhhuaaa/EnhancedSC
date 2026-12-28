//=============================================================================
// P_4_3_2_ThermalKeypadCSetFlags
//=============================================================================
class P_4_3_2_ThermalKeypadCSetFlags extends EPattern;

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
KeypadCDoorOpen:
    Log("KeypadCDoorOpen");
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).KeypadBDoorClosed, 0, PEDVMT_SetTo);
    End();
KeypadCDoorClosed:
    Log("KeypadCDoorClosed");
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).KeypadCDoorClosed, 1, PEDVMT_SetTo);
    End();
SamTriggerON:
    Log("SamTriggerON");
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).SamSwitchC, 1, PEDVMT_SetTo);
    End();
SamTriggerOFF:
    Log("SamTriggerOFF");
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).SamSwitchC, 0, PEDVMT_SetTo);
    End();
KeypadCExpiredToggle:
    Log("KeypadCExpiredToggle");
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).KeypadCExpiredToggle, 1, PEDVMT_SetTo);
    End();
KeypadCColonelTriggerON:
    Log("KeypadCColonelTriggerON");
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).KeypadCColonelSwitch, 1, PEDVMT_SetTo);
    End();
KeypadCColonelTriggerOFF:
    Log("KeypadCColonelTriggerOFF");
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).KeypadCColonelSwitch, 0, PEDVMT_SetTo);
    End();
DisableLoop:
    Log("DisableLoop");
    End();
SamInElevator:
    Log("SamInElevator");
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).SamInElevator, 1, PEDVMT_SetTo);
    CheckVariables(V4_3_2ChineseEmbassy(Level.VarObject).NPCwentInElev, PEDOT_Equal, 0, 'JumpEarlyRanPast');
    End();
KeypadCLastDoorOK:
    Log("KeypadCLastDoorPassed");
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).KeypadCLastDoorCrossed, 1, PEDVMT_SetTo);
    End();
KeypadCLastDoorNOTOK:
    Log("KeypadCLastDoorNOTOK");
    ChangeVariableValue(V4_3_2ChineseEmbassy(Level.VarObject).KeypadCLastDoorCrossed, 0, PEDVMT_SetTo);
    End();
JumpEarlyRanPast:
    Log("JumpEarlyRanPast");
    SendPatternEvent('LambertComms', 'KeypadFailedA');
    End();
}
