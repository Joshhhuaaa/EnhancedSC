//=============================================================================
// P_3_4_2_Sev_AlekseevichGuards
//=============================================================================
class P_3_4_2_Sev_AlekseevichGuards extends EPattern;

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
        if (P.name == 'spetsnaz22')
            Characters[1] = P.controller;
        if (P.name == 'spetsnaz23')
            Characters[2] = P.controller;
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
    Log("This pattern keeps Adam and Boris on their script during Alekseevich's arrival.");
Hold:
    Log("Adam and Boris ignore everything until the arrival cutaway is over.");
    // cazzhmir - Their group has no other pattern, so without this they react to bodies and noises mid-cutaway
    SetExclusivity(true);
    End();
Release:
    Log("The cutaway is over, Adam and Boris react normally again.");
    SetExclusivity(false);
    End();
}
