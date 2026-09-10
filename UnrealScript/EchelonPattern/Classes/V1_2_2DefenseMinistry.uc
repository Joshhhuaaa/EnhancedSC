//=============================================================================
// V1_2_2DefenseMinistry
//=============================================================================
class V1_2_2DefenseMinistry extends EVariable;

var int AlarmSentByWindow;
var int CPUaccessOnce;
var int CPUbeingAccessedFirst;
var int ElevatorAlerted;
var int FilesDownloadDone;
var int GangWayAlerted;
var int LastAlarmFlag;
var int LastParkingGuyState;
var int NikoLight;
var int ThreesomeAlerted;
var int WilkesKikinAss;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "AlarmSentByWindow =" @ AlarmSentByWindow $ "LINE_BREAK" ;
    strOutput = strOutput @ "CPUaccessOnce =" @ CPUaccessOnce $ "LINE_BREAK" ;
    strOutput = strOutput @ "CPUbeingAccessedFirst =" @ CPUbeingAccessedFirst $ "LINE_BREAK" ;
    strOutput = strOutput @ "ElevatorAlerted =" @ ElevatorAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "FilesDownloadDone =" @ FilesDownloadDone $ "LINE_BREAK" ;
    strOutput = strOutput @ "GangWayAlerted =" @ GangWayAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "LastAlarmFlag =" @ LastAlarmFlag $ "LINE_BREAK" ;
    strOutput = strOutput @ "LastParkingGuyState =" @ LastParkingGuyState $ "LINE_BREAK" ;
    strOutput = strOutput @ "NikoLight =" @ NikoLight $ "LINE_BREAK" ;
    strOutput = strOutput @ "ThreesomeAlerted =" @ ThreesomeAlerted $ "LINE_BREAK" ;
    strOutput = strOutput @ "WilkesKikinAss =" @ WilkesKikinAss $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    AlarmSentByWindow = 0;
    CPUaccessOnce = 0;
    CPUbeingAccessedFirst = 0;
    ElevatorAlerted = 0;
    FilesDownloadDone = 0;
    GangWayAlerted = 0;
    LastAlarmFlag = 0;
    LastParkingGuyState = 0;
    NikoLight = 1;
    ThreesomeAlerted = 0;
    WilkesKikinAss = 0;
}
