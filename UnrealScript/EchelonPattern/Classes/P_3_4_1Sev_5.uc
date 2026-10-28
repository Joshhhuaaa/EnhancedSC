//=============================================================================
// P_3_4_1Sev_5
//=============================================================================
class P_3_4_1Sev_5 extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_4_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int TalkDone;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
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

    strOutput = strOutput @ "TalkDone =" @ TalkDone $ "LINE_BREAK" ;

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
        TalkDone = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
    Log("This is the interrogation pattern for the merc tech named Vasilii");
Grabbed:
    Log("Vasilii has been grabbed.");
    CheckVariables(TalkDone, PEDOT_Equal, 1, 'DoNothing');
    Subtitle(Localize("P_3_4_1Sev_5", "Speech_0001L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_16_01', 0, , true, 0);
    Subtitle(Localize("P_3_4_1Sev_5", "Speech_0002L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_16_02', 1, , true, 0);
    Subtitle(Localize("P_3_4_1Sev_5", "Speech_0003L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_16_03', 0, , true, 0);
    Subtitle(Localize("P_3_4_1Sev_5", "Speech_0004L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_16_04', 1, , true, 0);
    Subtitle(Localize("P_3_4_1Sev_5", "Speech_0005L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_16_05', 0, , true, 0);
    Subtitle(Localize("P_3_4_1Sev_5", "Speech_0006L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_16_06', 1, , true, 0);
    Subtitle(Localize("P_3_4_1Sev_5", "Speech_0008L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_16_07', 0, , true, 0);
    Subtitle(Localize("P_3_4_1Sev_5", "Speech_0009L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_16_08', 1, , true, 0);
    // cazzhmir - Only counts once Vasilii has given his last line, knocking him out earlier fails the mission
    ChangeVariableValue(TalkDone, 1, PEDVMT_SetTo);
    GoalCompleted('INTTECH');
    ChangeVariableValue(V3_4_2Severonickel(Level.VarObject).OkToKOVasilii, 1, PEDVMT_SetTo);
    ChangeVariableValue(V3_4_2Severonickel(Level.VarObject).Interrogated, 1, PEDVMT_SetTo);
    SendPatternEvent('OnOffAI', 'DishCheck');
    Subtitle(Localize("P_3_4_1Sev_5", "Speech_0016L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_16_17', 0, , true, 0);
    Close();
    EndConversation();
DoNothing:
    End();
}
