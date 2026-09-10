//=============================================================================
// V4_3_0ChineseEmbassy
//=============================================================================
class V4_3_0ChineseEmbassy extends EVariable;

// Joshua - New variables to prevent Lambert communication from getting interrupted
var int LambertIntroDone;
var int LambertKeypadReady;
var int LambertKeypadStarted;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "LambertIntroDone =" @ LambertIntroDone $ "LINE_BREAK" ;
    strOutput = strOutput @ "LambertKeypadReady =" @ LambertKeypadReady $ "LINE_BREAK" ;
    strOutput = strOutput @ "LambertKeypadStarted =" @ LambertKeypadStarted $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    LambertIntroDone = 0;
    LambertKeypadReady = 0;
    LambertKeypadStarted = 0;
}
