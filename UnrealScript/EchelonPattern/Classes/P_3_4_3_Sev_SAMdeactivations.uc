//=============================================================================
// P_3_4_3_Sev_SAMdeactivations
//=============================================================================
class P_3_4_3_Sev_SAMdeactivations extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\Electronic.uax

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
    local Actor A;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'ELambert0')
            Characters[1] = P.controller;
    }

    ForEach AllActors(class'Actor', A)
    {
        if (A.name == 'ESam0')
            SoundActors[0] = A;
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
    CheckVariables(V3_4_3Severonickel(Level.VarObject).AllSAMActive, PEDOT_Equal, 1, 'FirstSAMDown');
    CheckVariables(V3_4_3Severonickel(Level.VarObject).TwoSAMActive, PEDOT_Equal, 1, 'SecondSAMDown');
    CheckVariables(V3_4_3Severonickel(Level.VarObject).OneSAMActive, PEDOT_Equal, 1, 'ThirdSAMDown');
    Jump('StopKeyboard');
    End();
FirstSAMDown:
    Log("The first of the SAMs in deactivated.");
    ChangeVariableValue(V3_4_3Severonickel(Level.VarObject).AllSAMActive, 0, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'SAMA');
    Jump('StopKeyboard');
    End();
SecondSAMDown:
    Log("The second SAM is deactivated");
    ChangeVariableValue(V3_4_3Severonickel(Level.VarObject).TwoSAMActive, 0, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'SAMB');
    Jump('StopKeyboard');
    End();
ThirdSAMDown:
    Log("The third SAM is deactivated.");
    ChangeVariableValue(V3_4_3Severonickel(Level.VarObject).OneSAMActive, 0, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'SAMC');
    GoalCompleted('SAMS');
    Jump('StopKeyboard');
    End();
StopKeyboard:
    Log("Make sure the keypad typing loop on Sam stops once the interaction is over.");
    // cazzhmir - the stop in EComputerInteraction.PostInteract is skipped if Sam's keypad sequence is cut short, it normally plays 1.5 seconds in
    Sleep(1.6);
    SoundActors[0].PlaySound(Sound'Electronic.Stop_Sq_ComputerKeyBoard', SLOT_SFX);
    End();
}
