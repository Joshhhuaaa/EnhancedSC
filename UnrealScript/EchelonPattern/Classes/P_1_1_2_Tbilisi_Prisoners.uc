//=============================================================================
// P_1_1_2_Tbilisi_Prisoners
//=============================================================================
class P_1_1_2_Tbilisi_Prisoners extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S1_1_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Heard;
var int Seen;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_HEAR_RICOCHET:
            EventJump('Exclusive');
            break;
        case AI_HEAR_SOMETHING:
            EventJump('HeardSomething');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('SeenSam');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('SeenSam');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('Exclusive');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "Heard =" @ Heard $ "LINE_BREAK" ;
    strOutput = strOutput @ "Seen =" @ Seen $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EAINonHostile0')
            Characters[1] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        Heard = 0;
        Seen = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
    Log("This is the pattern for the prisoners in the basement");
HeardSomething:
    Log("One of the prisoners heard something.");
    CheckVariables(Heard, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(Heard, 1, PEDVMT_SetTo);
    DisableMessages(true, true);
    Goal_Default(1, GOAL_Wait, 0, , 'Alexei_0', , 'BlaisBars', 'JailStNmNt0', true, , MOVE_WalkNormal, , MOVE_WalkNormal);
    DisableMessages(false, false);
    End();
SeenSam:
    Log("The prisoners saw sam");
    CheckVariables(Seen, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(Seen, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_1_1_2_Tbilisi_Prisoners", "Speech_0001L", "Localization\\P_1_1_2Tbilisi"));
    Talk(Sound'S1_1_2Voice.Play_11_28_09', 1, , true, 0);
    Sleep(1);
    Subtitle(Localize("P_1_1_2_Tbilisi_Prisoners", "Speech_0002L", "Localization\\P_1_1_2Tbilisi"));
    Talk(Sound'S1_1_2Voice.Play_11_28_10', 1, , true, 0);
    Sleep(1);
    Subtitle(Localize("P_1_1_2_Tbilisi_Prisoners", "Speech_0003L", "Localization\\P_1_1_2Tbilisi"));
    Talk(Sound'S1_1_2Voice.Play_11_28_11', 1, , true, 0);
    Sleep(1);
    Close();
    End();
Exclusive:
    Log("Setting exclusivity to False");
    SetExclusivity(false);
    End();
DoNothing:
    Log("Doing nothing");
    End();
}
