//=============================================================================
// P_3_2_1_NPP_Elevator
//=============================================================================
class P_3_2_1_NPP_Elevator extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\Door.uax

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

    ForEach AllActors(class'Actor', A)
    {
        if (A.name == 'Mover1')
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
StartElevator:
    Log("Start Elevator");
    Sleep(4.5);
    SendUnrealEvent('Elevator');
    SoundActors[0].PlaySound(Sound'Door.Play_ModernLiftRun', SLOT_SFX);
    End();
EndElevator:
    Log("End Elevator");
    SoundActors[0].PlaySound(Sound'Door.Stop_ModernLiftRun', SLOT_SFX);
    End();
}
