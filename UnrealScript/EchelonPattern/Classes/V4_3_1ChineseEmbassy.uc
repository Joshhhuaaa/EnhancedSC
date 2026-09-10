//=============================================================================
// V4_3_1ChineseEmbassy
//=============================================================================
class V4_3_1ChineseEmbassy extends EVariable;

var int BasementDataDone;
var int BothKeypadADied;
var int ColonelOnRetinal;
var int DestroyFeirongComputer;
var int DoorPassed;
var int FeirongSawSam;
var int KeypadAColonelSwitch;
var int KeypadASoldierSwitch;
var int KeypadExpiredToggle;
var int KeypadWasUsed;
var int RetinalColonelSwitch;
var int RetinalSoldierSwitch;
var int SamSwitch;
var int ThermalKeypadADoorClosed;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "BasementDataDone =" @ BasementDataDone $ "LINE_BREAK" ;
    strOutput = strOutput @ "BothKeypadADied =" @ BothKeypadADied $ "LINE_BREAK" ;
    strOutput = strOutput @ "ColonelOnRetinal =" @ ColonelOnRetinal $ "LINE_BREAK" ;
    strOutput = strOutput @ "DestroyFeirongComputer =" @ DestroyFeirongComputer $ "LINE_BREAK" ;
    strOutput = strOutput @ "DoorPassed =" @ DoorPassed $ "LINE_BREAK" ;
    strOutput = strOutput @ "FeirongSawSam =" @ FeirongSawSam $ "LINE_BREAK" ;
    strOutput = strOutput @ "KeypadAColonelSwitch =" @ KeypadAColonelSwitch $ "LINE_BREAK" ;
    strOutput = strOutput @ "KeypadASoldierSwitch =" @ KeypadASoldierSwitch $ "LINE_BREAK" ;
    strOutput = strOutput @ "KeypadExpiredToggle =" @ KeypadExpiredToggle $ "LINE_BREAK" ;
    strOutput = strOutput @ "KeypadWasUsed =" @ KeypadWasUsed $ "LINE_BREAK" ;
    strOutput = strOutput @ "RetinalColonelSwitch =" @ RetinalColonelSwitch $ "LINE_BREAK" ;
    strOutput = strOutput @ "RetinalSoldierSwitch =" @ RetinalSoldierSwitch $ "LINE_BREAK" ;
    strOutput = strOutput @ "SamSwitch =" @ SamSwitch $ "LINE_BREAK" ;
    strOutput = strOutput @ "ThermalKeypadADoorClosed =" @ ThermalKeypadADoorClosed $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    BasementDataDone = 0;
    BothKeypadADied = 0;
    ColonelOnRetinal = 0;
    DestroyFeirongComputer = 0;
    DoorPassed = 0;
    FeirongSawSam = 0;
    KeypadAColonelSwitch = 0;
    KeypadASoldierSwitch = 0;
    KeypadExpiredToggle = 0;
    KeypadWasUsed = 0;
    RetinalColonelSwitch = 0;
    RetinalSoldierSwitch = 0;
    SamSwitch = 0;
    ThermalKeypadADoorClosed = 1;
}
