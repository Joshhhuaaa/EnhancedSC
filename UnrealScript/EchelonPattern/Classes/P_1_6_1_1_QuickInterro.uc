//=============================================================================
// P_1_6_1_1_QuickInterro
//=============================================================================
class P_1_6_1_1_QuickInterro extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_4_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int One;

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

    strOutput = strOutput @ "One =" @ One $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'spetsnaz10')
            Characters[1] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        One = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
MilestoneQuickInterro:
    Log("MilestoneQuickInterro");
    CheckVariables(One, PEDOT_Equal, 1, 'LastLine');
    ChangeVariableValue(One, 1, PEDVMT_SetTo);
    Talk(Sound'S3_4_2Voice.Play_34_33_03', 1, , true, 0);
    Talk(Sound'S3_4_2Voice.Play_34_33_01', 0, , true, 0);
    Talk(Sound'S3_4_2Voice.Play_34_33_02', 1, , true, 0);
    Talk(Sound'S3_4_2Voice.Play_34_33_04', 0, , true, 0);
    Talk(Sound'S3_4_2Voice.Play_34_33_07', 1, , true, 0);
    End();
LastLine:
    Log("LastLine");
    Talk(Sound'S3_4_2Voice.Play_34_33_12', 1, , true, 0);
    EndConversation();
    End();
}
