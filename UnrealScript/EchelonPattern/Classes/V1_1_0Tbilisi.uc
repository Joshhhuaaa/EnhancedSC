//=============================================================================
// V1_1_0Tbilisi
//=============================================================================
class V1_1_0Tbilisi extends EVariable;

var int GoalContact;
var int GurgCanDie;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "GoalContact =" @ GoalContact $ "LINE_BREAK" ;
    strOutput = strOutput @ "GurgCanDie =" @ GurgCanDie $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    GoalContact = 0;
    GurgCanDie = 0;
}
