//=============================================================================
// V5_1_1_PresidentialPalace
//=============================================================================
class V5_1_1_PresidentialPalace extends EVariable;

var int AlarmOneActivated;
var int AlarmThreeActivated;
var int AlarmTwoActivated;
var int LaptopAccessed;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "AlarmOneActivated =" @ AlarmOneActivated $ "LINE_BREAK" ;
    strOutput = strOutput @ "AlarmThreeActivated =" @ AlarmThreeActivated $ "LINE_BREAK" ;
    strOutput = strOutput @ "AlarmTwoActivated =" @ AlarmTwoActivated $ "LINE_BREAK" ;
    strOutput = strOutput @ "LaptopAccessed =" @ LaptopAccessed $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    AlarmOneActivated = 0;
    AlarmThreeActivated = 0;
    AlarmTwoActivated = 0;
    LaptopAccessed = 0;
}
