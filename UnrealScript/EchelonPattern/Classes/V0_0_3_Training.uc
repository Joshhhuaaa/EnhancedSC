//=============================================================================
// V0_0_3_Training
//=============================================================================
class V0_0_3_Training extends EVariable;

var int ShootBurstActive;
var int ShootFinished;
var int ShootGenActive;
var int ShootNormalActive;
var int ShootSnipeActive;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "ShootBurstActive =" @ ShootBurstActive $ "LINE_BREAK" ;
    strOutput = strOutput @ "ShootFinished =" @ ShootFinished $ "LINE_BREAK" ;
    strOutput = strOutput @ "ShootGenActive =" @ ShootGenActive $ "LINE_BREAK" ;
    strOutput = strOutput @ "ShootNormalActive =" @ ShootNormalActive $ "LINE_BREAK" ;
    strOutput = strOutput @ "ShootSnipeActive =" @ ShootSnipeActive $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    ShootBurstActive = 0;
    ShootFinished = 0;
    ShootGenActive = 1;
    ShootNormalActive = 0;
    ShootSnipeActive = 0;
}
