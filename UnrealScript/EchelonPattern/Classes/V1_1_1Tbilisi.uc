//=============================================================================
// V1_1_1Tbilisi
//=============================================================================
class V1_1_1Tbilisi extends EVariable;

var int GoalBlackBox;
var int GoalFollow;
var int GoalStreets;
var int OKtoKODrunk;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "GoalBlackBox =" @ GoalBlackBox $ "LINE_BREAK" ;
    strOutput = strOutput @ "GoalFollow =" @ GoalFollow $ "LINE_BREAK" ;
    strOutput = strOutput @ "GoalStreets =" @ GoalStreets $ "LINE_BREAK" ;
    strOutput = strOutput @ "OKtoKODrunk =" @ OKtoKODrunk $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    GoalBlackBox = 0;
    GoalFollow = 0;
    GoalStreets = 0;
    OKtoKODrunk = 0;
}
