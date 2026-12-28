//=============================================================================
// P_4_1_1_CEmb_ZetsGoToNextLevel
//=============================================================================
class P_4_1_1_CEmb_ZetsGoToNextLevel extends EPattern;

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
Milestone:
    Log("Milestone");
    Sleep(1);
    CheckVariables(V4_1_1ChineseEmbassy(Level.VarObject).GoalAgencyContact, PEDOT_Equal, 0, 'DoNothing');
    LevelChange("4_1_2ChineseEmbassy");
    End();
DoNothing:
    Log("Doing nothing");
    End();
}
