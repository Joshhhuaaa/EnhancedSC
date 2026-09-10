//=============================================================================
// P_0_0_2_Training_T2_Desc
//=============================================================================
class P_0_0_2_Training_T2_Desc extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int BackToWallPlayed;
var int CrouchPlayed;
var int FenceClimbingPlayed;
var int JumpAndLedgePlayed;
var int LadderPlayed;
var int PipeHangCrouchPlayed;
var int PipeHangPlayed;
var int PipePlayed;
var int speedplayed;
var int SplitJumpPlayed;
var int WallJumpPlayed;
var int ZipLinePlayed;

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

    strOutput = strOutput @ "BackToWallPlayed =" @ BackToWallPlayed $ "LINE_BREAK" ;
    strOutput = strOutput @ "CrouchPlayed =" @ CrouchPlayed $ "LINE_BREAK" ;
    strOutput = strOutput @ "FenceClimbingPlayed =" @ FenceClimbingPlayed $ "LINE_BREAK" ;
    strOutput = strOutput @ "JumpAndLedgePlayed =" @ JumpAndLedgePlayed $ "LINE_BREAK" ;
    strOutput = strOutput @ "LadderPlayed =" @ LadderPlayed $ "LINE_BREAK" ;
    strOutput = strOutput @ "PipeHangCrouchPlayed =" @ PipeHangCrouchPlayed $ "LINE_BREAK" ;
    strOutput = strOutput @ "PipeHangPlayed =" @ PipeHangPlayed $ "LINE_BREAK" ;
    strOutput = strOutput @ "PipePlayed =" @ PipePlayed $ "LINE_BREAK" ;
    strOutput = strOutput @ "speedplayed =" @ speedplayed $ "LINE_BREAK" ;
    strOutput = strOutput @ "SplitJumpPlayed =" @ SplitJumpPlayed $ "LINE_BREAK" ;
    strOutput = strOutput @ "WallJumpPlayed =" @ WallJumpPlayed $ "LINE_BREAK" ;
    strOutput = strOutput @ "ZipLinePlayed =" @ ZipLinePlayed $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    SetPatternAlwaysTick();

    if (!bInit)
    {
        bInit = true;
        BackToWallPlayed = 0;
        CrouchPlayed = 0;
        FenceClimbingPlayed = 0;
        JumpAndLedgePlayed = 0;
        LadderPlayed = 0;
        PipeHangCrouchPlayed = 0;
        PipeHangPlayed = 0;
        PipePlayed = 0;
        speedplayed = 0;
        SplitJumpPlayed = 0;
        WallJumpPlayed = 0;
        ZipLinePlayed = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
PlayerLook:
    Log("");
    AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0033L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK | KEY_LOOK_UP_MASK | KEY_LOOK_DOWN_MASK | KEY_LOOK_LEFT_MASK | KEY_LOOK_RIGHT_MASK, false);
    AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0035L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK | KEY_RESETCAMERA_MASK, false);
    End();
PlayerMove:
    Log("");
    AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0036L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK | KEY_MOVE_UP_MASK | KEY_MOVE_DOWN_MASK | KEY_MOVE_LEFT_MASK | KEY_MOVE_RIGHT_MASK, false);
    End();
JumpAndLedge:
    Log("");
    CheckVariables(JumpAndLedgePlayed, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(JumpAndLedgePlayed, 0, PEDVMT_SetTo);
    AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0001L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK | KEY_MOVE_LEFT_MASK | KEY_MOVE_RIGHT_MASK | KEY_JUMP_MASK, false);
    End();
speed:
    // Joshua - Unused tip for keyboard variable speeds
    Log("");
    CheckVariables(speedplayed, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(speedplayed, 1, PEDVMT_SetTo);
    AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0041L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK, true);
    End();
Ladder:
    Log("");
    CheckVariables(LadderPlayed, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(LadderPlayed, 1, PEDVMT_SetTo);
    if (EPlayerController(Characters[0]).bCrouchDrop)
        AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0005L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK, true);
    else
        AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0006L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK, true);
    End();
ZipLine:
    Log("");
    CheckVariables(ZipLinePlayed, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(ZipLinePlayed, 1, PEDVMT_SetTo);
    if (EPlayerController(Characters[0]).bCrouchDrop)
    {
        AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0009L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK | KEY_JUMP_MASK, FALSE);
        AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_1000L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK | KEY_JUMP_MASK, FALSE);
    }
    else
    {
        AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0010L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK | KEY_JUMP_MASK, FALSE);
        AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_1001L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK | KEY_JUMP_MASK, FALSE);
    }
    End();
Pipe:
    Log("");
    CheckVariables(PipePlayed, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(PipePlayed, 1, PEDVMT_SetTo);
    AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0012L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK, true);
    End();
SplitJump:
    Log("");
    CheckVariables(SplitJumpPlayed, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(SplitJumpPlayed, 1, PEDVMT_SetTo);
    AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0039L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK, true);
    AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0040L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK, true);
    End();
PipeHang:
    Log("");
    CheckVariables(PipeHangPlayed, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(PipeHangPlayed, 1, PEDVMT_SetTo);
    AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0014L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK | KEY_JUMP_MASK, false);
    End();
Crouch:
    Log("");
    CheckVariables(CrouchPlayed, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(CrouchPlayed, 1, PEDVMT_SetTo);
    AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0025L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK | KEY_DUCK_MASK, false);
    End();
PipeHangCrouch:
    Log("");
    CheckVariables(PipeHangCrouchPlayed, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(PipeHangCrouchPlayed, 1, PEDVMT_SetTo);
    if (EPlayerController(Characters[0]).bCrouchDrop)
        AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0017L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK | KEY_DUCK_MASK, false);
    else
        AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0018L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK | KEY_DUCK_MASK, false);
    End();
BackToWall:
    Log("");
    CheckVariables(BackToWallPlayed, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(BackToWallPlayed, 1, PEDVMT_SetTo);
    AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0032L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK, true);
    End();
WallJump:
    Log("");
    CheckVariables(WallJumpPlayed, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(WallJumpPlayed, 1, PEDVMT_SetTo);
    AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0023L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK, true);
    AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0024L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK | KEY_JUMP_MASK, false);
    End();
FenceClimbing:
    Log("");
    CheckVariables(FenceClimbingPlayed, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(FenceClimbingPlayed, 1, PEDVMT_SetTo);
    AddTrainingData(Localize("P_0_0_2_Training_T2_Desc", "Training_0028L", "Localization\\P_0_0_2_Training"), KEY_NONE_MASK, true);
    End();
SwitchJumpAndLedge:
    Log("");
    CheckVariables(V0_0_2_Training(Level.VarObject).BoxTipPlayed, PEDOT_Equal, 1, 'GoJumpAndLedge');
    SendPatternEvent('DescLatent', 'LatentDesc');
GoJumpAndLedge:
    ChangeVariableValue(JumpAndLedgePlayed, 0, PEDVMT_SetTo);
    Jump('JumpAndLedge');
    End();
SwitchLadder:
    Log("");
    CheckVariables(V0_0_2_Training(Level.VarObject).BoxTipPlayed, PEDOT_Equal, 1, 'GoLadder');
    SendPatternEvent('DescLatent', 'LatentDesc');
GoLadder:
    ChangeVariableValue(LadderPlayed, 0, PEDVMT_SetTo);
    Jump('Ladder');
    End();
SwitchZipLine:
    Log("");
    CheckVariables(V0_0_2_Training(Level.VarObject).BoxTipPlayed, PEDOT_Equal, 1, 'GoZipLine');
    SendPatternEvent('DescLatent', 'LatentDesc');
GoZipLine:
    ChangeVariableValue(ZipLinePlayed, 0, PEDVMT_SetTo);
    Jump('ZipLine');
    End();
SwitchPipe:
    Log("");
    CheckVariables(V0_0_2_Training(Level.VarObject).BoxTipPlayed, PEDOT_Equal, 1, 'GoPipe');
    SendPatternEvent('DescLatent', 'LatentDesc');
GoPipe:
    ChangeVariableValue(PipePlayed, 0, PEDVMT_SetTo);
    Jump('Pipe');
    End();
SwitchSplitJump:
    Log("testing split jump trigger.");
    CheckVariables(V0_0_2_Training(Level.VarObject).BoxTipPlayed, PEDOT_Equal, 1, 'GoSplitJump');
    SendPatternEvent('DescLatent', 'LatentDesc');
GoSplitJump:
    ChangeVariableValue(SplitJumpPlayed, 0, PEDVMT_SetTo);
    Jump('SplitJump');
    End();
SwitchPipeHang:
    Log("");
    CheckVariables(V0_0_2_Training(Level.VarObject).BoxTipPlayed, PEDOT_Equal, 1, 'GoPipeHang');
    SendPatternEvent('DescLatent', 'LatentDesc');
GoPipeHang:
    ChangeVariableValue(PipeHangPlayed, 0, PEDVMT_SetTo);
    Jump('PipeHang');
    End();
SwitchCrouch:
    Log("");
    CheckVariables(V0_0_2_Training(Level.VarObject).BoxTipPlayed, PEDOT_Equal, 1, 'GoCrouch');
    SendPatternEvent('DescLatent', 'LatentDesc');
GoCrouch:
    ChangeVariableValue(CrouchPlayed, 0, PEDVMT_SetTo);
    Jump('Crouch');
    End();
SwitchPipeHangCrouch:
    Log("");
    CheckVariables(V0_0_2_Training(Level.VarObject).BoxTipPlayed, PEDOT_Equal, 1, 'GoPipeHangCrouch');
    SendPatternEvent('DescLatent', 'LatentDesc');
GoPipeHangCrouch:
    ChangeVariableValue(PipeHangCrouchPlayed, 0, PEDVMT_SetTo);
    Jump('PipeHangCrouch');
    End();
SwitchBackToWall:
    Log("");
    CheckVariables(V0_0_2_Training(Level.VarObject).BoxTipPlayed, PEDOT_Equal, 1, 'GoBackToWall');
    SendPatternEvent('DescLatent', 'LatentDesc');
GoBackToWall:
    ChangeVariableValue(BackToWallPlayed, 0, PEDVMT_SetTo);
    Jump('BackToWall');
    End();
SwitchWallJump:
    Log("");
    CheckVariables(V0_0_2_Training(Level.VarObject).BoxTipPlayed, PEDOT_Equal, 1, 'GoWallJump');
    SendPatternEvent('DescLatent', 'LatentDesc');
GoWallJump:
    ChangeVariableValue(WallJumpPlayed, 0, PEDVMT_SetTo);
    Jump('WallJump');
    End();
SwitchFenceClimbing:
    Log("");
    CheckVariables(V0_0_2_Training(Level.VarObject).BoxTipPlayed, PEDOT_Equal, 1, 'GoFenceClimbing');
    SendPatternEvent('DescLatent', 'LatentDesc');
GoFenceClimbing:
    ChangeVariableValue(FenceClimbingPlayed, 0, PEDVMT_SetTo);
    Jump('FenceClimbing');
    End();
DoNothing:
    End();
}
