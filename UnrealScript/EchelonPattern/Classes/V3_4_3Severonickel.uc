//=============================================================================
// V3_4_3Severonickel
//=============================================================================
class V3_4_3Severonickel extends EVariable;

var int AlarmStarted;
var int AllSAMActive;
var int OneSAMActive;
var int SafeToKillMasse;
var int ServerActive;
var int TwoSAMActive;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "AlarmStarted =" @ AlarmStarted $ "LINE_BREAK" ;
    strOutput = strOutput @ "AllSAMActive =" @ AllSAMActive $ "LINE_BREAK" ;
    strOutput = strOutput @ "OneSAMActive =" @ OneSAMActive $ "LINE_BREAK" ;
    strOutput = strOutput @ "SafeToKillMasse =" @ SafeToKillMasse $ "LINE_BREAK" ;
    strOutput = strOutput @ "ServerActive =" @ ServerActive $ "LINE_BREAK" ;
    strOutput = strOutput @ "TwoSAMActive =" @ TwoSAMActive $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    AlarmStarted = 0;
    AllSAMActive = 1;
    OneSAMActive = 1;
    SafeToKillMasse = 0;
    ServerActive = 1;
    TwoSAMActive = 1;
}
