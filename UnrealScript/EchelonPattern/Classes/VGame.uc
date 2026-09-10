//=============================================================================
// VGame
//=============================================================================
class VGame extends EVariable;

var int GameVar1;
var int GameVar2;
var int GameVar3;
var int GameVar4;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "GameVar1 =" @ GameVar1 $ "LINE_BREAK" ;
    strOutput = strOutput @ "GameVar2 =" @ GameVar2 $ "LINE_BREAK" ;
    strOutput = strOutput @ "GameVar3 =" @ GameVar3 $ "LINE_BREAK" ;
    strOutput = strOutput @ "GameVar4 =" @ GameVar4 $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    GameVar1 = 0;
    GameVar2 = 0;
    GameVar3 = 0;
    GameVar4 = 0;
}
