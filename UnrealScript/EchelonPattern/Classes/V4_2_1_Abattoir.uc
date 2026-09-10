//=============================================================================
// V4_2_1_Abattoir
//=============================================================================
class V4_2_1_Abattoir extends EVariable;

var int AlreadySwitched;
var int RoofLightPass;
var int Room1Pass1;
var int SpetzOnRoof;
var int SwitchActive;
var int TowerTeleported;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "AlreadySwitched =" @ AlreadySwitched $ "LINE_BREAK" ;
    strOutput = strOutput @ "RoofLightPass =" @ RoofLightPass $ "LINE_BREAK" ;
    strOutput = strOutput @ "Room1Pass1 =" @ Room1Pass1 $ "LINE_BREAK" ;
    strOutput = strOutput @ "SpetzOnRoof =" @ SpetzOnRoof $ "LINE_BREAK" ;
    strOutput = strOutput @ "SwitchActive =" @ SwitchActive $ "LINE_BREAK" ;
    strOutput = strOutput @ "TowerTeleported =" @ TowerTeleported $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    AlreadySwitched = 0;
    RoofLightPass = 0;
    Room1Pass1 = 0;
    SpetzOnRoof = 0;
    SwitchActive = 1;
    TowerTeleported = 0;
}
