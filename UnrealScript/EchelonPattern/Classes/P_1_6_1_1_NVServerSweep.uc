//=============================================================================
// P_1_6_1_1_NVServerSweep
//=============================================================================
class P_1_6_1_1_NVServerSweep extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int SweepStarted;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_HEAR_RICOCHET:
            EventJump('GoFalse');
            break;
        case AI_HEAR_SOMETHING:
            EventJump('GoFalse');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('GoFalse');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('GoFalse');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('GoFalse');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "SweepStarted =" @ SweepStarted $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;
    local Actor A;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'spetsnaz3')
            Characters[1] = P.controller;
        if (P.name == 'spetsnaz7')
            Characters[2] = P.controller;
        if (P.name == 'spetsnaz8')
            Characters[3] = P.controller;
    }

    ForEach AllActors(class'Actor', A)
    {
        if (A.name == 'StaticMeshActor449')
            SoundActors[0] = A;
    }

    if (!bInit)
    {
        bInit = true;
        SweepStarted = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
MilestoneNVServerSweep:
    Log("MilestoneNVServerSweep");
    ToggleGroupAI(true, 'GroupServerSweep', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
    Sleep(8);
    Goal_Set(1, GOAL_InteractWith, 9, , , , 'ServerSwitch', , false, , , , );
    WaitForGoal(1, GOAL_InteractWith, );
    Sleep(2);
    Teleport(1, 'TelNVThree');
    Teleport(2, 'TestTelP');
    Teleport(3, 'TelNVThree');
    ResetGoals(1);
    ResetGoals(2);
    ResetGoals(3);
    ChangeGroupState('s_alert');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'ServerPreSweepOne', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(1, GOAL_Guard, 8, , 'FocusForSeverStanby', , 'ServerPreSweepOne', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'ServerPreSweepTwo', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(2, GOAL_Guard, 8, , 'FocusForSeverStanby', , 'ServerPreSweepTwo', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(3, GOAL_MoveTo, 9, , , , 'MiningBleh', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Set(3, GOAL_PlaceWallMine, 8, , , , 'WallMinePlace', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Set(3, GOAL_MoveTo, 7, , , , 'ServerPreSweepThree', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(3, GOAL_Guard, 6, , 'FocusForSeverStanby', , 'ServerPreSweepThree', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    End();
GoFalse:
    Log("GoFalse");
    CheckVariables(V1_6_1_1KolaCell(Level.VarObject).ServerDoorClosed, PEDOT_Equal, 0, 'SkipDoorOpen');
    SendUnrealEvent('servertrapdoor');
    ChangeVariableValue(V1_6_1_1KolaCell(Level.VarObject).ServerDoorClosed, 0, PEDVMT_SetTo);
SkipDoorOpen:
    Log("SkipDoorOpen");
    DisableMessages(true, false);
    SetExclusivity(false);
    ChangeVariableValue(V1_6_1_1KolaCell(Level.VarObject).SweepCancel, 1, PEDVMT_SetTo);
    End();
SweepIt:
    Log("SweepIt");
    CheckVariables(V1_6_1_1KolaCell(Level.VarObject).SweepCancel, PEDOT_Equal, 1, 'End');
    ChangeVariableValue(SweepStarted, 1, PEDVMT_SetTo);
    SendUnrealEvent('servertrapdoor');
    ChangeVariableValue(V1_6_1_1KolaCell(Level.VarObject).ServerDoorClosed, 0, PEDVMT_SetTo);
    Goal_Set(3, GOAL_Action, 9, , , , , 'SignStAlLt0', false, , , , );
    WaitForGoal(3, GOAL_Action, );
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'LServerOne', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(1, GOAL_MoveTo, 8, , , , 'LServerBOne', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(1, GOAL_Guard, 7, , 'FocusForSeverStanby', , 'LServerBOne', , false, , MOVE_Search, , MOVE_Search);
    Sleep(2.5);
    Goal_Set(3, GOAL_Action, 9, , , , , 'SignStAlRt0', false, , , , );
    WaitForGoal(3, GOAL_Action, );
    ResetGoals(2);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'RServerOne', , false, , MOVE_Search, , MOVE_Search);
    Goal_Set(2, GOAL_MoveTo, 8, , , , 'RServerBOne', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(2, GOAL_Guard, 7, , 'FocusForSeverStanby', , 'RServerBOne', , false, , MOVE_Search, , MOVE_Search);
    Sleep(4);
    ResetGoals(3);
    Goal_Set(3, GOAL_MoveTo, 9, , , , 'LastSweepPoint', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(3, GOAL_Guard, 8, , 'serverdirectfocus', , 'LastSweepPoint', , false, , MOVE_Search, , MOVE_Search);
    Sleep(22);
    ResetGoals(1);
    ResetGoals(2);
    ResetGoals(3);
    ChangeGroupState('s_default');
    ChangeGroupState('s_investigate');
    ePawn(Characters[3].Pawn).Bark_Type = BARK_SearchFailedPlayer;
    Talk(ePawn(Characters[3].Pawn).Sounds_Barks, 3, 0, false);
    Goal_Default(1, GOAL_Search, 9, , , , 'NVsrchC', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(2, GOAL_Search, 9, , , , 'NVsrchB', , false, , MOVE_Search, , MOVE_Search);
    Goal_Default(3, GOAL_Search, 9, , , , 'NVsrchA', , false, , MOVE_Search, , MOVE_Search);
    End();
IntroOn:
    Log("IntroOn");
    Goal_Set(1, GOAL_InteractWith, 9, , , , 'ServerSwitch', , false, , , , );
    WaitForGoal(1, GOAL_InteractWith, );
    ToggleGroupAI(false, 'GroupServerSweep', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
    End();
Tel:
    Log("Tel");
    CheckIfIsUnconscious(1, 'TelB');
    Teleport(1, 'NVOutC');
    KillNPC(1, false, true);
TelB:
    Log("TelB");
    CheckIfIsUnconscious(2, 'TelC');
    Teleport(2, 'NVOutB');
    KillNPC(2, false, true);
TelC:
    Log("TelC");
    CheckIfIsUnconscious(3, 'End');
    Teleport(3, 'NVOutA');
    KillNPC(3, false, true);
End:
    End();
}
