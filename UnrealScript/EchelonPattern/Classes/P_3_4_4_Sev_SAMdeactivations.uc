//=============================================================================
// P_3_4_4_Sev_SAMdeactivations
//=============================================================================
class P_3_4_4_Sev_SAMdeactivations extends EPattern;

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
        if (P.name == 'ELambert0')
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
    Log("This pattern tracks the states of the three SAM units, and ultimately destroys them.");
aSAMisDown:
    Log("One of the three SAMs is switched off.");
    CheckVariables(V3_4_4Severonickel(Level.VarObject).AllSAMActive, PEDOT_Equal, 1, 'FirstSAMDown');
    CheckVariables(V3_4_4Severonickel(Level.VarObject).TwoSAMActive, PEDOT_Equal, 1, 'SecondSAMDown');
    CheckVariables(V3_4_4Severonickel(Level.VarObject).OneSAMActive, PEDOT_Equal, 1, 'ThirdSAMDown');
    End();
FirstSAMDown:
    Log("The first of the SAMs in deactivated.");
    ChangeVariableValue(V3_4_4Severonickel(Level.VarObject).AllSAMActive, 0, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'SAMA');
    End();
SecondSAMDown:
    Log("The second SAM is deactivated");
    ChangeVariableValue(V3_4_4Severonickel(Level.VarObject).TwoSAMActive, 0, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'SAMB');
    End();
ThirdSAMDown:
    Log("The third SAM is deactivated.");
    ChangeVariableValue(V3_4_4Severonickel(Level.VarObject).OneSAMActive, 0, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'SAMC');
    GoalCompleted('SAMS');
    End();
}
