//=============================================================================
// P_1_3_3OilRig_DispatcherHacker
//=============================================================================
class P_1_3_3OilRig_DispatcherHacker extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Check1;
var int Check2;
var int Check3;
var int Check4;
var int Check5;
var int Check6;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "Check1 =" @ Check1 $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check2 =" @ Check2 $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check3 =" @ Check3 $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check4 =" @ Check4 $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check5 =" @ Check5 $ "LINE_BREAK" ;
    strOutput = strOutput @ "Check6 =" @ Check6 $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    if (!bInit)
    {
        bInit = true;
        Check1 = 0;
        Check2 = 0;
        Check3 = 0;
        Check4 = 0;
        Check5 = 0;
        Check6 = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
    Log("This pattern is designed to stop the Dispatcher bug.");
CheckPointRouter:
    Log("Routes to the appropriate checkpoint.");
    Sleep(0.5);
    CheckVariables(Check6, PEDOT_Equal, 1, 'Routed6');
    CheckVariables(Check5, PEDOT_Equal, 1, 'Routed5');
    CheckVariables(Check4, PEDOT_Equal, 1, 'Routed4');
    CheckVariables(Check3, PEDOT_Equal, 1, 'Routed3');
    CheckVariables(Check2, PEDOT_Equal, 1, 'Routed2');
    CheckVariables(Check1, PEDOT_Equal, 1, 'Routed1');
    End();
Routed1:
    Log("Dispatcher hacker- only NPC checkpoint 1 completed.");
    SendUnrealEvent('Check1');
    End();
Routed2:
    Log("Dispatcher hacker- only NPC checkpoint 2 completed.");
    SendUnrealEvent('Check2');
    End();
Routed3:
    Log("Dispatcher hacker- only NPC checkpoint 3 completed.");
    SendUnrealEvent('Check3');
    End();
Routed4:
    Log("Dispatcher hacker- only NPC checkpoint 4 completed.");
    SendUnrealEvent('Check4');
    End();
Routed5:
    Log("Dispatcher hacker- NPC checkpoint 5 completed.");
    SendUnrealEvent('Check5');
    End();
Routed6:
    Log("Dispatcher hacker- NPC checkpoint 6 completed.");
    SendUnrealEvent('Check6');
    End();
Nada:
    End();
Check1:
    Log("NPC checkpoint 1 reached.");
    ChangeVariableValue(Check1, 1, PEDVMT_SetTo);
    End();
Check2:
    Log("NPC checkpoint 2 reached.");
    ChangeVariableValue(Check2, 1, PEDVMT_SetTo);
    End();
Check3:
    Log("NPC checkpoint 3 reached.");
    ChangeVariableValue(Check3, 1, PEDVMT_SetTo);
    End();
Check4:
    Log("NPC checkpoint 4 reached.");
    ChangeVariableValue(Check4, 1, PEDVMT_SetTo);
    End();
Check5:
    Log("NPC checkpoint 5 reached.");
    ChangeVariableValue(Check5, 1, PEDVMT_SetTo);
    End();
Check6:
    Log("NPC checkpoint 6 reached.");
    ChangeVariableValue(Check6, 1, PEDVMT_SetTo);
    End();
}
