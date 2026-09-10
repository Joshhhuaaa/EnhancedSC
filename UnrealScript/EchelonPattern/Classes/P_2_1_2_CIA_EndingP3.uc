//=============================================================================
// P_2_1_2_CIA_EndingP3
//=============================================================================
class P_2_1_2_CIA_EndingP3 extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int MitchThere;
var int Pass1;
var int RunningToIt;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_GRABBED:
            EventJump('GrabbedBarks');
            break;
        case AI_HEAR_RICOCHET:
            EventJump('StopConveration');
            break;
        case AI_HEAR_SOMETHING:
            EventJump('StopConveration');
            break;
        case AI_SEE_INTERROGATION:
            EventJump('Alerted');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('Alerted');
            break;
        case AI_SEE_PLAYER_INVESTIGATE:
            EventJump('StopConveration');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('Alerted');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('Alerted');
            break;
        case AI_UNCONSCIOUS:
            EventJump('CopDown');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "MitchThere =" @ MitchThere $ "LINE_BREAK" ;
    strOutput = strOutput @ "Pass1 =" @ Pass1 $ "LINE_BREAK" ;
    strOutput = strOutput @ "RunningToIt =" @ RunningToIt $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'ECIASecurity14')
        {
            Characters[1] = P.controller;
            EAIController(Characters[1]).bAllowKnockout = true;
        }
        if (P.name == 'EMitch7')
        {
            Characters[2] = P.controller;
            EAIController(Characters[2]).bAllowKnockout = true;
        }
    }

    if (!bInit)
    {
        bInit = true;
        MitchThere = 0;
        Pass1 = 0;
        RunningToIt = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Grabbed:
    Log("Grabbed");
    CheckVariables(V2_1_2CIA(Level.VarObject).SamThere, PEDOT_Equal, 0, 'JumpFin');
    CheckVariables(V2_1_2CIA(Level.VarObject).InWelcome, PEDOT_Equal, 1, 'JumpFin');
    SendPatternEvent('Van_conversation', 'CopGrabbed');
    End();
CopDown:
    Log("CopDown");
    GoalCompleted('GoalCop');
    ChangeVariableValue(V2_1_2CIA(Level.VarObject).CopOut, 1, PEDVMT_SetTo);
    CheckVariables(V2_1_2CIA(Level.VarObject).SamThere, PEDOT_Equal, 0, 'StopConv');
    CheckVariables(V2_1_2CIA(Level.VarObject).InWelcome, PEDOT_Equal, 1, 'StopConv');
    SendPatternEvent('Van_conversation', 'CopGrabbed');
    End();
StopConv:
    Log("Be sure to stop the conversation with the COP.");
    SendPatternEvent('Van_Conversation', 'JumpFin');
    Jump('JumpFin');
    End();
Alerted:
    Log("Alerted");
    CheckVariables(RunningToIt, PEDOT_Equal, 1, 'JumpFin');
    ChangeVariableValue(V2_1_2CIA(Level.VarObject).DickIsAlert, 1, PEDVMT_SetTo);
    SetExclusivity(true);
    SendPatternEvent('Van_conversation', 'IfHearBefore');
RunToIT:
    Log("RunToIT");
    ChangeVariableValue(RunningToIt, 1, PEDVMT_SetTo);
    ResetGoals(1);
    ChangeState(1, 's_alert');
    Goal_Set(1, GOAL_MoveAndAttack, 9, , , , 'PathNode67', , true, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_InteractWith, 8, , , , 'EAlarmPanel2', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(1, GOAL_Attack, 7, , 'targetfordick', 'PLAYER', , , false, , , , );
    End();
StopConveration:
    Log("StopConveration");
    CheckVariables(RunningToIt, PEDOT_Equal, 1, 'JumpFin');
    CheckVariables(V2_1_2CIA(Level.VarObject).CopOut, PEDOT_Equal, 1, 'JumpFin');
    SendPatternEvent('Van_conversation', 'CopAlerted');
    End();
SamNotThere:
    Log("SamNotThere");
    ChangeVariableValue(V2_1_2CIA(Level.VarObject).SamThere, 0, PEDVMT_SetTo);
    End();
SamBehind:
    Log("SamBehind");
    ChangeVariableValue(V2_1_2CIA(Level.VarObject).SamThere, 1, PEDVMT_SetTo);
    CheckVariables(V2_1_2CIA(Level.VarObject).WelcomeDone, PEDOT_Equal, 1, 'JumpFin');
    CheckVariables(V2_1_2CIA(Level.VarObject).InWelcome, PEDOT_Equal, 1, 'JumpFin');
    CheckVariables(V2_1_2CIA(Level.VarObject).CopOut, PEDOT_Equal, 1, 'with');
    CheckVariables(V2_1_2CIA(Level.VarObject).ConversationOver, PEDOT_Equal, 0, 'JumpFin');
with:
    Log("with");
    SendPatternEvent('Van_conversation', 'SamThere');
    End();
JumpFin:
    Log("JumpFin");
    End();
MitchThere:
    Log("MitchThere");
    ChangeVariableValue(V2_1_2CIA(Level.VarObject).MitchThere, 1, PEDVMT_SetTo);
    End();
MitchIN:
    Log("MitchIN");
    CheckVariables(V2_1_2CIA(Level.VarObject).CopOut, PEDOT_Equal, 0, 'JumpFin');
    SendPatternEvent('Van_conversation', 'FinalFin');
    End();
SamIN:
    Log("SamIN");
    CheckVariables(V2_1_2CIA(Level.VarObject).CopOut, PEDOT_Equal, 0, 'JumpFin');
    CheckVariables(V2_1_2CIA(Level.VarObject).InWelcome, PEDOT_Equal, 1, 'INafterWELCOME');
    SendPatternEvent('Van_conversation', 'DropMitch');
    End();
INafterWELCOME:
    Log("INafterWELCOME");
    ChangeVariableValue(V2_1_2CIA(Level.VarObject).PutINafterWelcome, 1, PEDVMT_SetTo);
    End();
DickTel:
    Log("DickTel");
    Teleport(1, 'CIAdickPos');
    ChangeVariableValue(V2_1_2CIA(Level.VarObject).DickIsTeled, 1, PEDVMT_SetTo);
    End();
GrabbedBarks:
    Log("GrabbedBarks");
    SendPatternEvent('Van_conversation', 'OnlyGrabbed');
    End();
}
