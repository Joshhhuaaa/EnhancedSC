//=============================================================================
// P_3_3_1_Mine_GhettoArrival
//=============================================================================
class P_3_3_1_Mine_GhettoArrival extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_SEE_PLAYER_ALERT:
            EventJump('Alerted');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('Alerted');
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
        if (P.name == 'spetsnaz5')
            Characters[1] = P.controller;
        if (P.name == 'spetsnaz6')
            Characters[2] = P.controller;
        if (P.name == 'spetsnaz27')
            Characters[3] = P.controller;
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
    Log("MilestoneGhettoArrival");
    Speech(Localize("P_3_3_1_Mine_GhettoArrival", "Speech_0001L", "Localization\\P_3_3_1MiningTown"), None, 2, 0, TR_NPCS, 0, false);
    Sleep(1);
    Speech(Localize("P_3_3_1_Mine_GhettoArrival", "Speech_0002L", "Localization\\P_3_3_1MiningTown"), None, 2, 0, TR_NPCS, 0, false);
    Sleep(1);
    Speech(Localize("P_3_3_1_Mine_GhettoArrival", "Speech_0003L", "Localization\\P_3_3_1MiningTown"), None, 2, 0, TR_NPCS, 0, false);
    Sleep(1);
    Close();
    ChangeGroupState('s_investigate');
    SetFlashLight(1, true);
    SetFlashLight(2, true);
    SetFlashLight(3, true);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'SpHomer_200', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(1, GOAL_Patrol, 8, , , , 'SpHomer_200', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'SpIvan_100', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(2, GOAL_Patrol, 8, , , , 'SpIvan_100', , false, , MOVE_Search, , MOVE_Search);
    CheckVariables(V3_3_1MiningTown(Level.VarObject).SecondPlazaAlerted, PEDOT_Equal, 1, 'WasNotStealthPlaza');
WasStealthPlaza:
    Log("WasStealthPlaza");
    Goal_Set(3, GOAL_MoveTo, 9, , , , 'SquadAA', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(3, GOAL_MoveTo, 8, , , , 'PostGhetPathD', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(3, GOAL_Guard, 7, , 'SpHomer_0', 'SpHomer_0', 'PostGhetPathD', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
WasNotStealthPlaza:
    Log("WasNotStealthPlaza");
    Goal_Set(3, GOAL_MoveTo, 9, , , , 'deadfocus', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(3, GOAL_Patrol, 8, , , , 'deadfocus', , false, , MOVE_Search, , MOVE_Search);
    End();
Alerted:
    Log("Alerted");
    ChangeVariableValue(V3_3_1MiningTown(Level.VarObject).GhettoAlerted, 1, PEDVMT_SetTo);
    End();
}
