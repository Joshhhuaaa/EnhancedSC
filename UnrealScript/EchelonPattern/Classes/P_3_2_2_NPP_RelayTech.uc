//=============================================================================
// P_3_2_2_NPP_RelayTech
//=============================================================================
class P_3_2_2_NPP_RelayTech extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_2_2Voice.uax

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
        if (P.name == 'EMercenaryTechnician1')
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
Relay:
    Log("Mojo");
    Subtitle(Localize("P_3_2_2_NPP_RelayTech", "Speech_0001L", "Localization\\P_3_2_2_PowerPlant"));
    Talk(Sound'S3_2_2Voice.Play_32_42_01', 1, , true, 0);
    Sleep(8);
    Close();
    End();
}
