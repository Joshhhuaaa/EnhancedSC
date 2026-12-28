//=============================================================================
// P_3_2_1_NPP_CatwalkGuards
//=============================================================================
class P_3_2_1_NPP_CatwalkGuards extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_ALARM_ON_PRIMARY:
            EventJump('Spot');
            break;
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
        if (P.name == 'EFalseRussianSoldier18')
        {
            Characters[1] = P.controller;
            EAIController(Characters[1]).bWasFound = true; // cazzhmir - Sam can't reach his body to hide it, so it must not raise an alarm
        }
        if (P.name == 'EFalseRussianSoldier22')
        {
            Characters[2] = P.controller;
            EAIController(Characters[2]).bWasFound = true; // cazzhmir - Sam can't reach his body to hide it, so it must not raise an alarm
        }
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
Spot:
    Log("Spotlight has seen Sam.");
    // Joshua - Removed dialogue because the audio was never released
    // Speech(Localize("P_3_2_1_NPP_CatwalkGuards", "Speech_0001L", "Localization\\P_3_2_1_PowerPlant"), None, 1, 0, TR_NPCS, 0, false);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'Balcony1', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'Balcony2', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_Attack, 8, , 'PLAYER', 'PLAYER', , , false, , , , );
    Goal_Set(2, GOAL_Attack, 8, , 'PLAYER', 'PLAYER', , , false, , , , );
    Sleep(4);
    Close();
    End();
}
