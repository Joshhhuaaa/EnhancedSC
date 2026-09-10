//=============================================================================
// V2_1_0CIA
//=============================================================================
class V2_1_0CIA extends EVariable;

var int LambertIntroDone;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "LambertIntroDone =" @ LambertIntroDone $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    LambertIntroDone = 0;
}
