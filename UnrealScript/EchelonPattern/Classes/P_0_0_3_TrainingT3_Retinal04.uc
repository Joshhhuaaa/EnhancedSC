//=============================================================================
// P_0_0_3_TrainingT3_Retinal04
//=============================================================================
class P_0_0_3_TrainingT3_Retinal04 extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S0_0_3Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int ReachedDoor;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('ManDown');
            break;
        case AI_HEAR_SOMETHING:
            EventJump('OffHeard');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('OffSaw');
            break;
        case AI_SEE_PLAYER_INVESTIGATE:
            EventJump('OffSaw');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('OffSaw');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('OffDamage');
            break;
        case AI_UNCONSCIOUS:
            EventJump('CheckIfValid');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "ReachedDoor =" @ ReachedDoor $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'ECIARookie4')
        {
            Characters[1] = P.controller;
            EAIController(Characters[1]).bAllowKnockout = true;
        }
        if (P.name == 'ELambert0')
            Characters[2] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        ReachedDoor = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Setup:
    Log("Setup - Retinal04");
    ResetNPC(1, false);
    DisableMessages(false, false);
    End();
CheckIfValid:
    Log("CheckIfValid - Retinal04");
    CheckVariables(ReachedDoor, PEDOT_Equal, 0, 'OffDamage');
    End();
Completed:
    Log("Completed - Retinal04");
    ChangeVariableValue(ReachedDoor, 1, PEDVMT_SetTo);
    GoalCompleted('Retinal04');
    End();
OffHeard:
    Log("Off - Retinal04");
    DisableMessages(true, true);
    PlayerMove(false);
    Subtitle(Localize("P_0_0_3_TrainingT3_Retinal04", "Speech_0003L", "Localization\\P_0_0_3_Training"));
    Talk(Sound'S0_0_3Voice.Play_00_25_09', 1, , true, 0);
    Sleep(3);
    Jump('Failed');
OffSaw:
    Log("");
    DisableMessages(true, true);
    PlayerMove(false);
    Subtitle(Localize("P_0_0_3_TrainingT3_Retinal04", "Speech_0004L", "Localization\\P_0_0_3_Training"));
    Talk(Sound'S0_0_3Voice.Play_00_25_10', 1, , true, 0);
    Sleep(3);
    Jump('Failed');
OffDamage:
    Log("");
    DisableMessages(true, true);
    PlayerMove(false);
    Jump('Failed');
Failed:
    Log("Failed - Retinal04");
    DisableMessages(true, true);
    Sleep(2);
    Speech(Localize("P_0_0_3_TrainingT3_Retinal04", "Speech_0001L", "Localization\\P_0_0_3_Training"), Sound'S0_0_3Voice.Play_00_99_14', 2, 0, TR_HEADQUARTER, 0, false);
    Sleep(3);
    Close();
    Sleep(2);
Reset:
    Log("Reset - Retinal04");
    QuickSaveLoad(false, true);
    End();
Disable:
    Log("Disable - Retinal04");
    DisableMessages(true, false);
    End();
ManDown:
    Log("A member has been killed");
    CheckIfIsDead(1, 'Murder');
    End();
Murder:
    SendPatternEvent('T3CommsGroup', 'BloodyMurder');
DoNothing:
    Log("Doing nothing");
    End();
}
