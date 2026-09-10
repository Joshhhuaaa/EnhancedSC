//=============================================================================
// V0_0_2_Training
//=============================================================================
class V0_0_2_Training extends EVariable;

var int BoxTipPlayed;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "BoxTipPlayed =" @ BoxTipPlayed $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    BoxTipPlayed = 0;
}
