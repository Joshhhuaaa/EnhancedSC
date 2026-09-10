//=============================================================================
// V3_1_2_Shipyard
//=============================================================================
class V3_1_2_Shipyard extends EVariable;

var int CRtrapPass1;
var int ElevCamDanger;
var int ElevGuard;
var int HNGpsrlPass1;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "CRtrapPass1 =" @ CRtrapPass1 $ "LINE_BREAK" ;
    strOutput = strOutput @ "ElevCamDanger =" @ ElevCamDanger $ "LINE_BREAK" ;
    strOutput = strOutput @ "ElevGuard =" @ ElevGuard $ "LINE_BREAK" ;
    strOutput = strOutput @ "HNGpsrlPass1 =" @ HNGpsrlPass1 $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    CRtrapPass1 = 0;
    ElevCamDanger = 0;
    ElevGuard = 0;
    HNGpsrlPass1 = 0;
}
