//=============================================================================
// P_4_3_1_ThermalKeypadA
//=============================================================================
class P_4_3_1_ThermalKeypadA extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S4_3_1Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int oneInert;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('KeypadACheckDead');
            break;
        case AI_HEAR_SOMETHING:
            EventJump('AISeePlayer');
            break;
        case AI_REVIVED:
            EventJump('revived');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('AISeePlayer');
            break;
        case AI_SEE_PLAYER_INVESTIGATE:
            EventJump('AISeePlayer');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('AISeePlayer');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('AISeePlayer');
            break;
        case AI_UNCONSCIOUS:
            EventJump('KeypadACheckDead');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "oneInert =" @ oneInert $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EAzeriColonel1')
            Characters[1] = P.controller;
        if (P.name == 'EChineseSoldier0')
            Characters[2] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        oneInert = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
ThermalKeypadA:
    Log("ThermalKeypadA Start");
    Teleport(1, 'ThermalKeypadATeleport01');
    Teleport(2, 'ThermalKeypadATeleport02');
    ResetGroupGoals();
    SendPatternEvent('SwitchDummyC', 'LoopKeypad');
    ChangeGroupState('s_default');
    Goal_Default(1, GOAL_Guard, 9, , 'ThermalKeypadAFocus03', , 'ThermalKeypadANode02', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Goal_Default(2, GOAL_Guard, 9, , 'ThermalKeypadAFocus02', , 'ThermalKeypadANode01', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    Speech(Localize("P_4_3_1_ThermalKeypadA", "Speech_0001L", "Localization\\P_4_3_1ChineseEmbassy"), Sound'S4_3_1Voice.Play_43_52_01', 1, 0, TR_NPCS, 0, false);
    Speech(Localize("P_4_3_1_ThermalKeypadA", "Speech_0002L", "Localization\\P_4_3_1ChineseEmbassy"), Sound'S4_3_1Voice.Play_43_52_02', 2, 0, TR_NPCS, 0, false);
    Close();
    Goal_Set(1, GOAL_InteractWith, 9, , 'HallKeypad', , 'HallKeypad', , false, , MOVE_WalkRelaxed, , MOVE_WalkRelaxed);
    WaitForGoal(1, GOAL_InteractWith, );
    SendPatternEvent('LambertComms', 'ThermalKeypadExplanationC');
    End();
AISeePlayer:
    Log("AISeePlayer");
    SetExclusivity(false);
    End();
KeypadACheckDead:
    Log("KeypadACheckDead");
    ChangeVariableValue(oneInert, 0, PEDVMT_SetTo);
    CheckIfIsDead(1, 'ColonelDied');
    CheckIfIsUnconscious(1, 'ColonelDied');
SolTest:
    CheckIfIsDead(2, 'SoldierDied');
    CheckIfIsUnconscious(2, 'SoldierDied');
    End();
SoldierDied:
    Log("SoldierDied");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).KeypadASoldierSwitch, 1, PEDVMT_SetTo);
    CheckVariables(oneInert, PEDOT_Equal, 1, 'BothDied');
    End();
ColonelDied:
    Log("ColonelDied");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).KeypadAColonelSwitch, 1, PEDVMT_SetTo);
    ChangeVariableValue(oneInert, 1, PEDVMT_SetTo);
    Jump('SolTest');
BothDied:
    Log("BothDied");
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).BothKeypadADied, 1, PEDVMT_SetTo);
    CheckVariables(V4_3_1ChineseEmbassy(Level.VarObject).KeypadWasUsed, PEDOT_Equal, 1, 'End');
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).KeypadExpiredToggle, 1, PEDVMT_SetTo);
    End();
revived:
    Log("");
    CheckIfIsDead(1, 'two');
    CheckIfIsUnconscious(1, 'two');
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).KeypadAColonelSwitch, 0, PEDVMT_SetTo);
two:
    CheckIfIsDead(2, 'End');
    CheckIfIsUnconscious(2, 'End');
    ChangeVariableValue(V4_3_1ChineseEmbassy(Level.VarObject).KeypadASoldierSwitch, 0, PEDVMT_SetTo);
End:
    End();
}
