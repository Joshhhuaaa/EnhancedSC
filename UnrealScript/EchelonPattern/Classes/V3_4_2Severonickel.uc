//=============================================================================
// V3_4_2Severonickel
//=============================================================================
class V3_4_2Severonickel extends EVariable;

var int DishDone;
var int GennyOn;
var int Interrogated;
var int OkToKOVasilii;
var int SafeAlarm;
var int UPSOff;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "DishDone =" @ DishDone $ "LINE_BREAK" ;
    strOutput = strOutput @ "GennyOn =" @ GennyOn $ "LINE_BREAK" ;
    strOutput = strOutput @ "Interrogated =" @ Interrogated $ "LINE_BREAK" ;
    strOutput = strOutput @ "OkToKOVasilii =" @ OkToKOVasilii $ "LINE_BREAK" ;
    strOutput = strOutput @ "SafeAlarm =" @ SafeAlarm $ "LINE_BREAK" ;
    strOutput = strOutput @ "UPSOff =" @ UPSOff $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    DishDone = 0;
    GennyOn = 0;
    Interrogated = 0;
    OkToKOVasilii = 0;
    SafeAlarm = 1;
    UPSOff = 0;
}
