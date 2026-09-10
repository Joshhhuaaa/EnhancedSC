//=============================================================================
// V2_1_2CIA
//=============================================================================
class V2_1_2CIA extends EVariable;

var int ChattyDone;
var int ConversationOver;
var int CopOut;
var int DickIsAlert;
var int DickIsTeled;
var int InWelcome;
var int LambertTalks;
var int MichWentHiding;
var int mitchcomp;
var int MitchReachSmoke;
var int MitchThere;
var int ordertokidnap;
var int PutINafterWelcome;
var int SamThere;
var int WelcomeDone;

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "ChattyDone =" @ ChattyDone $ "LINE_BREAK" ;
    strOutput = strOutput @ "ConversationOver =" @ ConversationOver $ "LINE_BREAK" ;
    strOutput = strOutput @ "CopOut =" @ CopOut $ "LINE_BREAK" ;
    strOutput = strOutput @ "DickIsAlert =" @ DickIsAlert $ "LINE_BREAK" ;
    strOutput = strOutput @ "DickIsTeled =" @ DickIsTeled $ "LINE_BREAK" ;
    strOutput = strOutput @ "InWelcome =" @ InWelcome $ "LINE_BREAK" ;
    strOutput = strOutput @ "LambertTalks =" @ LambertTalks $ "LINE_BREAK" ;
    strOutput = strOutput @ "MichWentHiding =" @ MichWentHiding $ "LINE_BREAK" ;
    strOutput = strOutput @ "mitchcomp =" @ mitchcomp $ "LINE_BREAK" ;
    strOutput = strOutput @ "MitchReachSmoke =" @ MitchReachSmoke $ "LINE_BREAK" ;
    strOutput = strOutput @ "MitchThere =" @ MitchThere $ "LINE_BREAK" ;
    strOutput = strOutput @ "ordertokidnap =" @ ordertokidnap $ "LINE_BREAK" ;
    strOutput = strOutput @ "PutINafterWelcome =" @ PutINafterWelcome $ "LINE_BREAK" ;
    strOutput = strOutput @ "SamThere =" @ SamThere $ "LINE_BREAK" ;
    strOutput = strOutput @ "WelcomeDone =" @ WelcomeDone $ "LINE_BREAK" ;

    return strOutput;
}

function PostBeginPlay()
{
    ChattyDone = 0;
    ConversationOver = 0;
    CopOut = 0;
    DickIsAlert = 0;
    DickIsTeled = 0;
    InWelcome = 0;
    LambertTalks = 0;
    MichWentHiding = 0;
    mitchcomp = 0;
    MitchReachSmoke = 0;
    MitchThere = 0;
    ordertokidnap = 0;
    PutINafterWelcome = 0;
    SamThere = 0;
    WelcomeDone = 0;
}
