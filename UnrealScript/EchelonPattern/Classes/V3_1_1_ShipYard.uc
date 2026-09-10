//=============================================================================
// V3_1_1_Shipyard
//=============================================================================
class V3_1_1_Shipyard extends EVariable;

var int BobrovHadTalk;
var int DropGGpass1;
var int TVactifYN;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "BobrovHadTalk =" @ BobrovHadTalk $ "LINE_BREAK" ;
    strOutput = strOutput @ "DropGGpass1 =" @ DropGGpass1 $ "LINE_BREAK" ;
    strOutput = strOutput @ "TVactifYN =" @ TVactifYN $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    BobrovHadTalk = 0;
    DropGGpass1 = 0;
    TVactifYN = 0;
}
