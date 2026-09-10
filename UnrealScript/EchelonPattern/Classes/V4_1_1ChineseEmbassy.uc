//=============================================================================
// V4_1_1ChineseEmbassy
//=============================================================================
class V4_1_1ChineseEmbassy extends EVariable;

var int GoalAgencyContact; // Joshua - Keep track if the player completed this objective before proceeding to the second part

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "GoalAgencyContact =" @ GoalAgencyContact $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    GoalAgencyContact = 0;
}
