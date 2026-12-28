//=============================================================================
// P_1_2_1DefMin_LaserSecurity
//=============================================================================
class P_1_2_1DefMin_LaserSecurity extends EPattern;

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
Milestone:
    Log("MilestoneTHEALARM");
    CheckVariables(V1_2_1DefenseMinistry(Level.VarObject).LaserDown, PEDOT_Equal, 1, 'End');
    StartAlarm('Newalarm', 1);
End:
    End();
}
