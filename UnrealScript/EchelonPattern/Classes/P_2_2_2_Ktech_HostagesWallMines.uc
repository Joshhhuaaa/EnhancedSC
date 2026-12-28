//=============================================================================
// P_2_2_2_Ktech_HostagesWallMines
//=============================================================================
class P_2_2_2_Ktech_HostagesWallMines extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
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


    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    if (!bInit)
    {
        bInit = true;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
FirstWallMine:
    Log("FirstWallMine");
    ChangeVariableValue(V2_2_2_Kalinatek(Level.VarObject).FirstWallMine, 1, PEDVMT_SetTo);
    CheckVariables(V2_2_2_Kalinatek(Level.VarObject).SecondWallMine, PEDOT_Equal, 1, 'WallMinesOff');
    End();
SecondWallMine:
    Log("SecondWallMine");
    ChangeVariableValue(V2_2_2_Kalinatek(Level.VarObject).SecondWallMine, 1, PEDVMT_SetTo);
    CheckVariables(V2_2_2_Kalinatek(Level.VarObject).FirstWallMine, PEDOT_Equal, 1, 'WallMinesOff');
    End();
WallMinesOff:
    Log("WallMinesOff");
    ChangeVariableValue(V2_2_2_Kalinatek(Level.VarObject).WallMinesOff, 1, PEDVMT_SetTo);
    PlayerMove(false);
    Sleep(1.5); // Joshua - Reduced from 5, seem unnecessarily long
    SendUnrealEvent('HostagesSaveGame');
    Sleep(1);
    SendUnrealEvent('WallMineTech03');
    PlayerMove(true);
    End();
AbortComms:
    Log("AbortComms");
    DisableMessages(true, true);
    End();
}
