//=============================================================================
// V5_1_2_PresidentialPalace
//=============================================================================
class V5_1_2_PresidentialPalace extends EVariable;

var int ArkObtained;
var int DarknessVault;
var int NikoDEAD;
var int NowSurrounded;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "ArkObtained =" @ ArkObtained $ "LINE_BREAK" ;
    strOutput = strOutput @ "DarknessVault =" @ DarknessVault $ "LINE_BREAK" ;
    strOutput = strOutput @ "NikoDEAD =" @ NikoDEAD $ "LINE_BREAK" ;
    strOutput = strOutput @ "NowSurrounded =" @ NowSurrounded $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    ArkObtained = 0;
    DarknessVault = 0;
    NikoDEAD = 0;
    NowSurrounded = 0;
}
