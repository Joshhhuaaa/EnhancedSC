//=============================================================================
// P_2_1_1_CIA_PowerTech
//=============================================================================
class P_2_1_1_CIA_PowerTech extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S2_1_1Voice.uax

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
        if (P.name == 'ECIAMaintenance2')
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
MilestoneNumbers:
    Log("MilestoneNumbers");
    Subtitle(Localize("P_2_1_1_CIA_PowerTech", "Speech_0001L", "Localization\\P_2_1_1CIA"));
    Talk(Sound'S2_1_1Voice.Play_21_11_01', 1, , true, 0);
    Close();
    End();
}
