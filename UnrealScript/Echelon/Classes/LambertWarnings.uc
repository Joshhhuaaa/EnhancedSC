//=============================================================================
// LambertWarnings
//=============================================================================
class LambertWarnings extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\Lambert.uax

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

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.tag == 'ELambert')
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
AlarmStageA:
    Log("First Alarm Stage");
    DisableMessages(true, true);
	Sleep(5);                                               //temporary fix for xboxmag demo
    ClearNPCTransmissions(); // Joshua - Clear NPC transmissions before Lambert speaks to prevent visual bug
    Speech(Localize("LambertWarnings", "Speech_0001L", "Localization\\Hint"), Sound'Lambert.Play_AlarmStage1Opt1', 1, 0, TR_MENUSPEECH, 0, false);
	Close();
    DisableMessages(false, false);
    End();
AlarmStageB:
    Log("Second Alarm Stage");
    DisableMessages(true, true);
	Sleep(5);
    ClearNPCTransmissions(); // Joshua - Clear NPC transmissions before Lambert speaks to prevent visual bug
    Speech(Localize("LambertWarnings", "Speech_0002L", "Localization\\Hint"), Sound'Lambert.Play_AlarmStage1Opt1', 1, 0, TR_MENUSPEECH, 0, false);
	Close();
    DisableMessages(false, false);
    End();
AlarmStageC:
    Log("Third Alarm Stage");
    DisableMessages(true, true);
	Sleep(5);
    ClearNPCTransmissions(); // Joshua - Clear NPC transmissions before Lambert speaks to prevent visual bug
    Speech(Localize("LambertWarnings", "Speech_0003L", "Localization\\Hint"), Sound'Lambert.Play_AlarmStage1Opt2', 1, 0, TR_MENUSPEECH, 0, false);
	Close();
    DisableMessages(false, false);
    End();
AlarmStageD:
    Log("Last Alarm Stage");
    SetProfileDeletion();
    DisableMessages(true, true);
	ClearNPCTransmissions(); // Joshua - Clear NPC transmissions before Lambert speaks to prevent visual bug
    PlayerMove(false);
    Speech(Localize("LambertWarnings", "Speech_0004L", "Localization\\Hint"), Sound'Lambert.Play_AlarmStage1Opt3', 1, 0, TR_MENUSPEECH, 0, true);
	Close();
    Sleep(1);
    GameOver(false, 1);
    DisableMessages(false, false);
    End();

}

