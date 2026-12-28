//=============================================================================
// P_1_2_2DefMin_WilkesTalking
//=============================================================================
class P_1_2_2DefMin_WilkesTalking extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S1_2_2Voice.uax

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
        if (P.name == 'EWilkes0')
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
Milestone:
    Log("Milestone");
    CheckVariables(V1_2_2DefenseMinistry(Level.VarObject).LastParkingGuyState, PEDOT_Equal, 0, 'End');
    SendPatternEvent('OutroAI', 'TalkToMe');
    SendPatternEvent('NikoOfficeWow', 'NoPlayIntComm');
    Sleep(0.50);
    Subtitle(Localize("P_1_2_2DefMin_WilkesTalking", "Speech_0001L", "Localization\\P_1_2_2DefenseMinistry"));
    Talk(Sound'S1_2_2Voice.Play_12_60_01', 1, , true, 0);
    Subtitle(Localize("P_1_2_2DefMin_WilkesTalking", "Speech_0002L", "Localization\\P_1_2_2DefenseMinistry"));
    Talk(Sound'S1_2_2Voice.Play_12_60_02', 0, , true, 0);
    Subtitle(Localize("P_1_2_2DefMin_WilkesTalking", "Speech_0003L", "Localization\\P_1_2_2DefenseMinistry"));
    Talk(Sound'S1_2_2Voice.Play_12_60_03', 1, , true, 0);
    Close();
    EndConversation();
    GameOver(true, 0);
End:
    End();
}
