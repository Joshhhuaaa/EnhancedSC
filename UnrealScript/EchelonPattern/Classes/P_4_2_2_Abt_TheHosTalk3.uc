//=============================================================================
// P_4_2_2_Abt_TheHosTalk3
//=============================================================================
class P_4_2_2_Abt_TheHosTalk3 extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S4_2_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int pass1;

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

    strOutput = strOutput @ "pass1 =" @ pass1 $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EUSPrisoner4')
            Characters[1] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        pass1 = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
UShostage2:
    Log("");
    CheckVariables(pass1, PEDOT_Equal, 0, 'Talk1');
    JumpRandom('Talk2', 0.50, 'Talk3', 1.00, , , , , , );
Talk1:
    Log("");
    ChangeVariableValue(pass1, 1, PEDVMT_SetTo);
    Talk(Sound'S4_2_2Voice.Play_42_51_07', 1, , true, 0);
    Talk(Sound'S4_2_2Voice.Play_42_51_08', 0, , true, 0);
    Talk(Sound'S4_2_2Voice.Play_42_51_09', 1, , true, 0);
    Close();
    End();
Talk2:
    Log("");
    Talk(Sound'S4_2_2Voice.Play_42_51_10', 1, , true, 0);
    Close();
    End();
Talk3:
    Log("");
    Talk(Sound'S4_2_2Voice.Play_42_51_11', 1, , true, 0);
    Close();
    End();
}
