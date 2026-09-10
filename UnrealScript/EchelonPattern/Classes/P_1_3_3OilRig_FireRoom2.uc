//=============================================================================
// P_1_3_3OilRig_FireRoom2
//=============================================================================
class P_1_3_3OilRig_FireRoom2 extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Fire2Out;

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

    strOutput = strOutput @ "Fire2Out =" @ Fire2Out $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    if (!bInit)
    {
        bInit = true;
        Fire2Out = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
FlameOn:
    Log("Seriously, we didn't do it.");
    SendUnrealEvent('Fire2');
    End();
Faucet2:
    Log("");
    CheckVariables(Fire2Out, PEDOT_Equal, 1, 'Nada');
    ChangeVariableValue(Fire2Out, 1, PEDVMT_SetTo);
    SendUnrealEvent('Smoke2');
    Sleep(3.3);
    SendUnrealEvent('Fire2');
    End();
OilCircOneFire:
    Log("Oil Circulator one is burning");
    SendUnrealEvent('CircOilOneRad');
    Sleep(13);
    SendUnrealEvent('CircOilOneRad');
    End();
OilCircTwoFire:
    Log("Oil Circulator two is on fire");
    SendUnrealEvent('CircOilTwoRad');
    Sleep(13);
    SendUnrealEvent('CircOilTwoRad');
    End();
Nada:
    End();
}
