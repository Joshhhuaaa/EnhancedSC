//=============================================================================
// V4_1_2ChineseEmbassy
//=============================================================================
class V4_1_2ChineseEmbassy extends EVariable;

var int GateGuardInPosition;
var int GatePosition;
var int LaserMicCompleted;
var int LastMikDone;
var int LimoAtFrontGate;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "GateGuardInPosition =" @ GateGuardInPosition $ "LINE_BREAK" ;
    strOutput = strOutput @ "GatePosition =" @ GatePosition $ "LINE_BREAK" ;
    strOutput = strOutput @ "LaserMicCompleted =" @ LaserMicCompleted $ "LINE_BREAK" ;
    strOutput = strOutput @ "LastMikDone =" @ LastMikDone $ "LINE_BREAK" ;
    strOutput = strOutput @ "LimoAtFrontGate =" @ LimoAtFrontGate $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    GateGuardInPosition = 0;
    GatePosition = 0;
    LaserMicCompleted = 0;
    LastMikDone = 0;
    LimoAtFrontGate = 0;
}
