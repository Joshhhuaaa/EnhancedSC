//=============================================================================
// V3_3_2MiningTown
//=============================================================================
class V3_3_2MiningTown extends EVariable;

var int GameplayJunkyardAlerted;
var int GameplayMaintenanceAlerted;
var int GameplayMineFirstAlerted;
var int GameplayOreBottomAlerted;
var int GameplayServersAlerted;
var int NoKillOneDone;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "GameplayJunkyardAlerted =" @ GameplayJunkyardAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "GameplayMaintenanceAlerted =" @ GameplayMaintenanceAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "GameplayMineFirstAlerted =" @ GameplayMineFirstAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "GameplayOreBottomAlerted =" @ GameplayOreBottomAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "GameplayServersAlerted =" @ GameplayServersAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "NoKillOneDone =" @ NoKillOneDone $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    GameplayJunkyardAlerted = 0;
    GameplayMaintenanceAlerted = 0;
    GameplayMineFirstAlerted = 0;
    GameplayOreBottomAlerted = 0;
    GameplayServersAlerted = 0;
    NoKillOneDone = 0;
}
