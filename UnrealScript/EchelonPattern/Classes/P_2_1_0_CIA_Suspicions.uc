//=============================================================================
// P_2_1_0_CIA_Suspicions
//=============================================================================
class P_2_1_0_CIA_Suspicions extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S2_1_0Voice.uax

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

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'ECIABureaucrat8')
            Characters[1] = P.controller;
        if (P.name == 'ECIASecurity2')
            Characters[2] = P.controller;
        if (P.name == 'ECIASecurity8')
            Characters[3] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
start_suspicions:
    Log("Start cops profiling");
    Subtitle(Localize("P_2_1_0_CIA_Suspicions", "Speech_0001L", "Localization\\P_2_1_0CIA"));
    Talk(Sound'S2_1_0Voice.Play_21_21_01', 2, , true, 0);
    Close();
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'FouilleVictim', , true, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(1, GOAL_Guard, 7, , 'FouillePainLook', 'FouillePainLook', 'FouilleVictim', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Sleep(4);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'FouilleCriminal', , true, , MOVE_WalkNormal, , MOVE_WalkNormal);
    WaitForGoal(2, GOAL_MoveTo, );
    Goal_Set(1, GOAL_Action, 8, , , , 'FouillePainLook', 'SrchStNmFd0', false, , , , );
    Goal_Set(2, GOAL_Action, 8, , , , 'FouillePainLook', 'SrchStNmBk0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    ResetGoals(1);
    Goal_Default(1, GOAL_Guard, 9, , 'FouilleCriminal', 'FouilleCriminal', 'FouilleVictim', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Subtitle(Localize("P_2_1_0_CIA_Suspicions", "Speech_0002L", "Localization\\P_2_1_0CIA"));
    Talk(Sound'S2_1_0Voice.Play_21_21_02', 1, , true, 0);
    Subtitle(Localize("P_2_1_0_CIA_Suspicions", "Speech_0013L", "Localization\\P_2_1_0CIA"));
    Talk(Sound'S2_1_0Voice.Play_21_21_03', 3, , true, 0);
    Subtitle(Localize("P_2_1_0_CIA_Suspicions", "Speech_0014L", "Localization\\P_2_1_0CIA"));
    Talk(Sound'S2_1_0Voice.Play_21_21_04', 1, , true, 0);
    Subtitle(Localize("P_2_1_0_CIA_Suspicions", "Speech_0015L", "Localization\\P_2_1_0CIA"));
    Talk(Sound'S2_1_0Voice.Play_21_21_05', 2, , true, 0);
    Subtitle(Localize("P_2_1_0_CIA_Suspicions", "Speech_0016L", "Localization\\P_2_1_0CIA"));
    Talk(Sound'S2_1_0Voice.Play_21_21_06', 1, , true, 0);
    Subtitle(Localize("P_2_1_0_CIA_Suspicions", "Speech_0017L", "Localization\\P_2_1_0CIA"));
    Talk(Sound'S2_1_0Voice.Play_21_21_07', 3, , true, 0);
    Subtitle(Localize("P_2_1_0_CIA_Suspicions", "Speech_0018L", "Localization\\P_2_1_0CIA"));
    Talk(Sound'S2_1_0Voice.Play_21_21_08', 1, , true, 0);
    Subtitle(Localize("P_2_1_0_CIA_Suspicions", "Speech_0019L", "Localization\\P_2_1_0CIA"));
    Talk(Sound'S2_1_0Voice.Play_21_21_09', 2, , true, 0);
    Subtitle(Localize("P_2_1_0_CIA_Suspicions", "Speech_0020L", "Localization\\P_2_1_0CIA"));
    Talk(Sound'S2_1_0Voice.Play_21_21_10', 1, , true, 0);
    Subtitle(Localize("P_2_1_0_CIA_Suspicions", "Speech_0021L", "Localization\\P_2_1_0CIA"));
    Talk(Sound'S2_1_0Voice.Play_21_21_11', 3, , true, 0);
    Subtitle(Localize("P_2_1_0_CIA_Suspicions", "Speech_0022L", "Localization\\P_2_1_0CIA"));
    Talk(Sound'S2_1_0Voice.Play_21_21_12', 1, , true, 0);
    Close();
    End();
}
