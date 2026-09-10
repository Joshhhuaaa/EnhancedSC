//=============================================================================
// V1_7_1_1VselkaInfiltration
//=============================================================================
class V1_7_1_1VselkaInfiltration extends EVariable;

var int BobDone;
var int ContDoorsOpen;
var int DisableDoor;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "BobDone =" @ BobDone $ "LINE_BREAK" ;
    strOutput = strOutput @ "ContDoorsOpen =" @ ContDoorsOpen $ "LINE_BREAK" ;
    strOutput = strOutput @ "DisableDoor =" @ DisableDoor $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    BobDone = 0;
    ContDoorsOpen = 1;
    DisableDoor = 0;
}
