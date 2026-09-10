//=============================================================================
// V3_3_1MiningTown
//=============================================================================
class V3_3_1MiningTown extends EVariable;

var int BridgeAlerted;
var int DormitoryAlerted;
var int FirstHousesAlerted;
var int GhettoAlerted;
var int InsideHQAlerted;
var int InterroAlerted;
var int LeadTechDone;
var int OneNoKillDone;
var int OutsideHQAlerted;
var int PowerHouseAlerted;
var int SecondPlazaAlerted;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "BridgeAlerted =" @ BridgeAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "DormitoryAlerted =" @ DormitoryAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "FirstHousesAlerted =" @ FirstHousesAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "GhettoAlerted =" @ GhettoAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "InsideHQAlerted =" @ InsideHQAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "InterroAlerted =" @ InterroAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "LeadTechDone =" @ LeadTechDone $ "LINE_BREAK" ;
    strOutput = strOutput @ "OneNoKillDone =" @ OneNoKillDone $ "LINE_BREAK" ;
    strOutput = strOutput @ "OutsideHQAlerted =" @ OutsideHQAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "PowerHouseAlerted =" @ PowerHouseAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "SecondPlazaAlerted =" @ SecondPlazaAlerted $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    BridgeAlerted = 0;
    DormitoryAlerted = 0;
    FirstHousesAlerted = 0;
    GhettoAlerted = 0;
    InsideHQAlerted = 0;
    InterroAlerted = 0;
    LeadTechDone = 0;
    OneNoKillDone = 0;
    OutsideHQAlerted = 0;
    PowerHouseAlerted = 0;
    SecondPlazaAlerted = 0;
}
