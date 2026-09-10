//=============================================================================
// V1_1_2Tbilisi
//=============================================================================
class V1_1_2Tbilisi extends EVariable;

var int BodyFound;
var int GateOpen;
var int GotTape;
var int OneCiviDead;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "BodyFound =" @ BodyFound $ "LINE_BREAK" ;
    strOutput = strOutput @ "GateOpen =" @ GateOpen $ "LINE_BREAK" ;
    strOutput = strOutput @ "GotTape =" @ GotTape $ "LINE_BREAK" ;
    strOutput = strOutput @ "OneCiviDead =" @ OneCiviDead $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    BodyFound = 0;
    GateOpen = 0;
    GotTape = 0;
    OneCiviDead = 0;
}
