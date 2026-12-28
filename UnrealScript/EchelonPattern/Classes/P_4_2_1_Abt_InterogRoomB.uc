//=============================================================================
// P_4_2_1_Abt_InterogRoomB
//=============================================================================
class P_4_2_1_Abt_InterogRoomB extends EPattern;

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
    Log("This is no longer an interrogation pattern...it strictly governs the states and operations of the antenna on the roof.");
ENABLEswitch:
    Log("Enabling the antenna switch");
    CheckVariables(V4_2_1_Abattoir(Level.VarObject).AlreadySwitched, PEDOT_Equal, 1, 'DoNothing');
    CheckVariables(V4_2_1_Abattoir(Level.VarObject).SwitchActive, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(V4_2_1_Abattoir(Level.VarObject).SwitchActive, 1, PEDVMT_SetTo);
    SendUnrealEvent('AntennaSwitch');
    End();
DISABLEswitch:
    Log("Disabling the antenna switch");
    CheckVariables(V4_2_1_Abattoir(Level.VarObject).AlreadySwitched, PEDOT_Equal, 1, 'DoNothing');
    CheckVariables(V4_2_1_Abattoir(Level.VarObject).SwitchActive, PEDOT_Equal, 0, 'DoNothing');
    ChangeVariableValue(V4_2_1_Abattoir(Level.VarObject).SwitchActive, 0, PEDVMT_SetTo);
    SendUnrealEvent('AntennaSwitch');
    End();
SWITCHED:
    Log("The switch has been activated.");
    CheckVariables(V4_2_1_Abattoir(Level.VarObject).AlreadySwitched, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(V4_2_1_Abattoir(Level.VarObject).AlreadySwitched, 1, PEDVMT_SetTo);
    SendPatternEvent('EGroupAI27', 'NikoladzeOut');
    SendPatternEvent('EGroupAI1', 'TeleportSafe');
    End();
DoNothing:
    Log("Antenna Doing Nothing");
    End();
}
