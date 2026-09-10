//=============================================================================
// V1_2_1DefenseMinistry
//=============================================================================
class V1_2_1DefenseMinistry extends EVariable;

var int CookOneDead;
var int CooksAlerted;
var int CookTwoDead;
var int FirstNPCAlerted;
var int HallwayAlerted;
var int HamletAlerted;
var int InterroDone;
var int LambertPostLaserSpoken;
var int LaserDown;
var int LaserMicDone;
var int TooFastLaserMic;
var int WestWingFastDone;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "CookOneDead =" @ CookOneDead $ "LINE_BREAK" ;
    strOutput = strOutput @ "CooksAlerted =" @ CooksAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "CookTwoDead =" @ CookTwoDead $ "LINE_BREAK" ;
    strOutput = strOutput @ "FirstNPCAlerted =" @ FirstNPCAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "HallwayAlerted =" @ HallwayAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "HamletAlerted =" @ HamletAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "InterroDone =" @ InterroDone $ "LINE_BREAK" ;
    strOutput = strOutput @ "LambertPostLaserSpoken =" @ LambertPostLaserSpoken $ "LINE_BREAK" ;
    strOutput = strOutput @ "LaserDown =" @ LaserDown $ "LINE_BREAK" ;
    strOutput = strOutput @ "LaserMicDone =" @ LaserMicDone $ "LINE_BREAK" ;
    strOutput = strOutput @ "TooFastLaserMic =" @ TooFastLaserMic $ "LINE_BREAK" ;
    strOutput = strOutput @ "WestWingFastDone =" @ WestWingFastDone $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    CookOneDead = 0;
    CooksAlerted = 0;
    CookTwoDead = 0;
    FirstNPCAlerted = 0;
    HallwayAlerted = 0;
    HamletAlerted = 0;
    InterroDone = 0;
    LambertPostLaserSpoken = 0;
    LaserDown = 0;
    LaserMicDone = 0;
    TooFastLaserMic = 0;
    WestWingFastDone = 0;
}
