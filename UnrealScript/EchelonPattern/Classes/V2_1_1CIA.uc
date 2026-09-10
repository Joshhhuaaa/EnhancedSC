//=============================================================================
// V2_1_1CIA
//=============================================================================
class V2_1_1CIA extends EVariable;

var int F2000get;
var int ServerDone;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "F2000get =" @ F2000get $ "LINE_BREAK" ;
    strOutput = strOutput @ "ServerDone =" @ ServerDone $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    F2000get = 0;
    ServerDone = 0;
}
