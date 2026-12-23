//=============================================================================
// P_3_4_1Sev_4
//=============================================================================
class P_3_4_1Sev_4 extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_4_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int LambertSent;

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
        case AI_UNCONSCIOUS:
            EventJump('ManDown');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "LambertSent =" @ LambertSent $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'spetsnaz3')
            Characters[1] = P.controller;
        if (P.name == 'EMercenaryTechnician1')
        {
            Characters[2] = P.controller;
            EAIController(Characters[2]).bAllowKnockout = true;
        }
    }

    if (!bInit)
    {
        bInit = true;
        LambertSent = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
UPSChatGo:
    Log("Efrem tells Vasilii that the UPS cables are hooked up.");
    Goal_Default(1, GOAL_Guard, 0, , 'Vasilii', , 'EfremUPSChat', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Subtitle(Localize("P_3_4_1Sev_4", "Speech_0001L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_14_01', 1, , true, 0);
    Sleep(1);
    Goal_Set(2, GOAL_Guard, 9, , 'Efrem', , 'VasyaFocusChat', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Subtitle(Localize("P_3_4_1Sev_4", "Speech_0002L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_14_02', 2, , true, 0);
    Subtitle(Localize("P_3_4_1Sev_4", "Speech_0003L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_14_03', 1, , true, 0);
    Subtitle(Localize("P_3_4_1Sev_4", "Speech_0004L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_14_04', 2, , true, 0);
    Subtitle(Localize("P_3_4_1Sev_4", "Speech_0005L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_14_05', 1, , true, 0);
    Subtitle(Localize("P_3_4_1Sev_4", "Speech_0006L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_14_06', 2, , true, 0);
    Subtitle(Localize("P_3_4_1Sev_4", "Speech_0007L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_14_07', 1, , true, 0);
    Subtitle(Localize("P_3_4_1Sev_4", "Speech_0008L", "Localization\\P_3_4_2Severonickel"));
    Talk(Sound'S3_4_2Voice.Play_34_14_08', 2, , true, 0);
    Close();
    AddNote("", "P_3_4_1Sev_4", "Note_0001L", "Localization\\P_3_4_2Severonickel");
    ResetGoals(2);
    Goal_Default(2, GOAL_Guard, 0, , 'VEndConsole', , 'VasiliiEnd', 'WaitStNmFd0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(1, GOAL_Patrol, 0, , , , 'Efrem_0', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'VasiliiEnd', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'WayPoint10Efrem', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 8, , , , 'WayPoint20Efrem', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 7, , , , 'WayPoint30Efrem', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 6, , , , 'WayPoint40Efrem', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 5, , , , 'WayPoint50Efrem', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(1, GOAL_MoveTo, 4, , , , 'WayPoint60Efrem', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
ManDown:
    Log("Vasilii has been knocked out or killed");
    CheckIfIsDead(2, 'VasDown');
    CheckIfIsUnconscious(2, 'VasDown');
    End();
VasDown:
    Log("Vasilii is down, checking to see if its okay.");
    CheckVariables(V3_4_2Severonickel(Level.VarObject).OkToKOVasilii, PEDOT_Equal, 1, 'ToLambert');
    SetProfileDeletion();
    GameOver(false, 0);
    End();
ToLambert:
    Log("It is okay to KO Vasilii, so Lambert has a plan.");
    // cazzhmir - Every later death in the group resent it and cut Lambert's comms off mid-line
    CheckVariables(LambertSent, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(LambertSent, 1, PEDVMT_SetTo);
    SendPatternEvent('LambertAI', 'SatelliteMethod');
    End();
StartState:
    Log("This label comes from the Lambert pattern and changes Vasilli's initial goal");
    Goal_Set(2, GOAL_Wait, 8, , 'VStartConsole', , , 'KbrdStNmNt0', false, , MOVE_WalkNormal, , MOVE_WalkNormal);
DoNothing:
    Log("Doing nothing");
    End();
}
