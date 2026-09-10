//=============================================================================
// P_3_3_2_Mine_MinerFirst
//=============================================================================
class P_3_3_2_Mine_MinerFirst extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Underway;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('Milestone');
            break;
        case AI_HEAR_RICOCHET:
            EventJump('SpottedAlarmBound');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('SpottedAlarmBound');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('SpottedAlarmBound');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "Underway =" @ Underway $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'ERussianMiner0')
            Characters[1] = P.controller;
        if (P.name == 'ELambert1')
            Characters[2] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        Underway = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Milestone:
    Log("Milestone");
    CheckVariables(V3_3_2MiningTown(Level.VarObject).NoKillOneDone, PEDOT_Equal, 1, 'LastKill');
    ChangeVariableValue(V3_3_2MiningTown(Level.VarObject).NoKillOneDone, 1, PEDVMT_SetTo);
    Speech(Localize("P_3_3_2_Mine_MinerFirst", "Speech_0001L", "Localization\\P_3_3_2MiningTown"), None, 2, 0, TR_HEADQUARTER, 0, false);
    Sleep(4);
    Close();
    End();
LastKill:
    Log("LastKill");
    SetProfileDeletion();
    Speech(Localize("P_3_3_2_Mine_MinerFirst", "Speech_0002L", "Localization\\P_3_3_2MiningTown"), None, 2, 0, TR_HEADQUARTER, 0, false);
    Sleep(4);
    Close();
    GameOver(false, 0);
    End();
SpottedAlarmBound:
    Log("SpottedAlarmBound");
    ChangeVariableValue(V3_3_2MiningTown(Level.VarObject).GameplayServersAlerted, 1, PEDVMT_SetTo);
    CheckVariables(Underway, PEDOT_Equal, 1, 'End');
    ChangeVariableValue(Underway, 1, PEDVMT_SetTo);
    SendPatternEvent('Ore', 'Milestone');
    DisableMessages(true, false);
    Goal_Set(1, GOAL_Action, 9, , , , , '3335min2', true, , , , );
    WaitForGoal(1, GOAL_Action, );
    DisableMessages(false, false);
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'Mineralarm', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_InteractWith, 8, , , , 'EAlarmPanelForMiners', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    WaitForGoal(1, GOAL_InteractWith, );
    SetExclusivity(false);
End:
    End();
}
