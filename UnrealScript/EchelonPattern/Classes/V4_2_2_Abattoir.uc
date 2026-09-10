//=============================================================================
// V4_2_2_Abattoir
//=============================================================================
class V4_2_2_Abattoir extends EVariable;

var int DeadA1;
var int DeadA2;
var int DeadC1;
var int DeadC2;
var int DeadGrinko;
var int GDstopLambertGoal;
var int GrinkoCombatEnded;
var int HostageType;
var int Room1Pass1;
var int GrinkoObjectiveTriggered; // Joshua - Keep track if Grinko objective has been added
var int GrinkoSpeechTriggered; // Joshua - Keep track if Grinko already did his speech

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "DeadA1 =" @ DeadA1 $ "LINE_BREAK" ;
    strOutput = strOutput @ "DeadA2 =" @ DeadA2 $ "LINE_BREAK" ;
    strOutput = strOutput @ "DeadC1 =" @ DeadC1 $ "LINE_BREAK" ;
    strOutput = strOutput @ "DeadC2 =" @ DeadC2 $ "LINE_BREAK" ;
    strOutput = strOutput @ "DeadGrinko =" @ DeadGrinko $ "LINE_BREAK" ;
    strOutput = strOutput @ "GDstopLambertGoal =" @ GDstopLambertGoal $ "LINE_BREAK" ;
    strOutput = strOutput @ "GrinkoCombatEnded =" @ GrinkoCombatEnded $ "LINE_BREAK" ;
    strOutput = strOutput @ "HostageType =" @ HostageType $ "LINE_BREAK" ;
    strOutput = strOutput @ "Room1Pass1 =" @ Room1Pass1 $ "LINE_BREAK" ;
    strOutput = strOutput @ "GrinkoObjectiveTriggered =" @ GrinkoObjectiveTriggered $ "LINE_BREAK" ;
    strOutput = strOutput @ "GrinkoSpeechTriggered =" @ GrinkoSpeechTriggered $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    DeadA1 = 0;
    DeadA2 = 0;
    DeadC1 = 0;
    DeadC2 = 0;
    DeadGrinko = 0;
    GDstopLambertGoal = 0;
    GrinkoCombatEnded = 0;
    HostageType = 0;
    Room1Pass1 = 0;
    GrinkoObjectiveTriggered = 0;
    GrinkoSpeechTriggered = 0;
}
