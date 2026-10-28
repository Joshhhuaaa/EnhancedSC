//=============================================================================
// P_3_4_4_Sev_DoNotDisturb
//=============================================================================
class P_3_4_4_Sev_DoNotDisturb extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_4_3Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int TriggeredAlready;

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

    strOutput = strOutput @ "TriggeredAlready =" @ TriggeredAlready $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'spetsnaz23')
            Characters[1] = P.controller;
        if (P.name == 'EMafiaMuscle8')
            Characters[2] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        TriggeredAlready = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
    Log("This is the pattern for the Mafioso who wishes to see Alekseevich.");
OnisimGo:
    Log("Onisim starts heading toward the spetznas");
    CheckVariables(TriggeredAlready, PEDOT_Equal, 1, 'DoNothing');
    ChangeVariableValue(TriggeredAlready, 1, PEDVMT_SetTo);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'Permission', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(2, GOAL_MoveTo, );
    Subtitle(Localize("P_3_4_4_Sev_DoNotDisturb", "Speech_0001L", "Localization\\P_3_4_4Severonickel"));
    Talk(Sound'S3_4_3Voice.Play_34_59_01', 2, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_4_4_Sev_DoNotDisturb", "Speech_0002L", "Localization\\P_3_4_4Severonickel"));
    Talk(Sound'S3_4_3Voice.Play_34_59_02', 1, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_4_4_Sev_DoNotDisturb", "Speech_0003L", "Localization\\P_3_4_4Severonickel"));
    Talk(Sound'S3_4_3Voice.Play_34_59_03', 2, , true, 0);
    Sleep(0.1);
    Subtitle(Localize("P_3_4_4_Sev_DoNotDisturb", "Speech_0004L", "Localization\\P_3_4_4Severonickel"));
    Talk(Sound'S3_4_3Voice.Play_34_59_04', 1, , true, 0);
    Sleep(0.1);
    Goal_Default(2, GOAL_Patrol, 0, , , , 'Onisim_500', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    End();
DoNothing:
    Log("Doing nothing");
    End();
}
