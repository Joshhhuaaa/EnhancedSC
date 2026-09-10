//=============================================================================
// P_4_2_2_Abt_Studio
//=============================================================================
class P_4_2_2_Abt_Studio extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S4_2_2Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int GdeadPass1;
var int OnBoard;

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

    strOutput = strOutput @ "GdeadPass1 =" @ GdeadPass1 $ "LINE_BREAK" ;
    strOutput = strOutput @ "OnBoard =" @ OnBoard $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'ENikoladze0')
            Characters[1] = P.controller;
        if (P.name == 'EGrinko1')
            Characters[2] = P.controller;
        if (P.name == 'EEliteForce0')
            Characters[3] = P.controller;
        if (P.name == 'EEliteForce1')
            Characters[4] = P.controller;
        if (P.name == 'EGeorgianSoldier35')
            Characters[5] = P.controller;
        if (P.name == 'EAzeriColonel4')
            Characters[6] = P.controller;
        if (P.name == 'EMercenaryTechnician0')
            Characters[7] = P.controller;
        if (P.name == 'EGeorgianSoldier38')
            Characters[8] = P.controller;
        if (P.name == 'EGeorgianSoldier37')
            Characters[9] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        GdeadPass1 = 0;
        OnBoard = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
NikoladzeOut:
    Log("Get Nikoladze out of here");
JumpFin:
    Log("");
    End();
GrinkoSpeach1:
    Log("");
    Sleep(0.5);
    AddGoal('ProtectHostages', "", 2, "", "P_4_2_2_Abt_Studio", "Goal_0008L", "Localization\\P_4_2_2_Abattoir", "P_4_2_2_Abt_Studio", "Goal_0018L", "Localization\\P_4_2_2_Abattoir");
    Speech(Localize("P_4_2_2_Abt_Studio", "Speech_0009L", "Localization\\P_4_2_2_Abattoir"), Sound'S4_2_2Voice.Play_42_55_01', 2, 0, TR_NPCS, 0, false);
    Close();
    End();
GrinkoSpeach2:
    Log("");
    ChangeVariableValue(V4_2_2_Abattoir(Level.VarObject).GrinkoSpeechTriggered, 1, PEDVMT_SetTo); // Joshua - Keep track if Grinko already did his speech
    CheckVariables(V4_2_2_Abattoir(Level.VarObject).GDstopLambertGoal, PEDOT_Equal, 1, 'GrinkoGO');
    EVolume(GetMatchingActor('EVolume9')).SetCollision(false, false, false); // Joshua - Prevent triggering this event twice
    Speech(Localize("P_4_2_2_Abt_Studio", "Speech_0010L", "Localization\\P_4_2_2_Abattoir"), Sound'S4_2_2Voice.Play_42_60_01', 2, 0, TR_NPCS, 0, false);
    Close();
    Sleep(1);
    Speech(Localize("P_4_2_2_Abt_Studio", "Speech_0011L", "Localization\\P_4_2_2_Abattoir"), Sound'S4_2_2Voice.Play_42_60_02', 2, 0, TR_NPCS, 0, false);
    Close();
GrinkoGO:
    SendPatternEvent('EGroupAI21', 'Main');
    End();
GrinkoDead:
    Log("");
    DisableMessages(true, true);
    Sleep(0.5);
    CheckVariables(V4_2_2_Abattoir(Level.VarObject).GrinkoCombatEnded, PEDOT_Equal, 1, 'GDa');
    Jump('GDb');
GDa:
    Log("GDa");
    // PlayerMove(false); // Joshua - Removing the player movement lock after completing the objective
GDb:
    Log("GDb");
    CheckVariables(GdeadPass1, PEDOT_Equal, 1, 'GDc');
    ChangeVariableValue(V4_2_2_Abattoir(Level.VarObject).GDstopLambertGoal, 1, PEDVMT_SetTo);
    GoalCompleted('KillGrinko');
    // Joshua - Do not mark this speech as an Objective
    Speech(Localize("P_4_2_2_Abt_Studio", "Speech_0013L", "Localization\\P_4_2_2_Abattoir"), Sound'S4_2_2Voice.Play_42_70_01', 1, 0, TR_NPCS, 0, false);
    Speech(Localize("P_4_2_2_Abt_Studio", "Speech_0014L", "Localization\\P_4_2_2_Abattoir"), Sound'S4_2_2Voice.Play_42_70_02', 1, 0, TR_NPCS, 0, false);
    Speech(Localize("P_4_2_2_Abt_Studio", "Speech_0015L", "Localization\\P_4_2_2_Abattoir"), Sound'S4_2_2Voice.Play_42_70_03', 1, 0, TR_NPCS, 0, false);
    Close();
    ChangeVariableValue(GdeadPass1, 1, PEDVMT_SetTo);
GDc:
    CheckVariables(V4_2_2_Abattoir(Level.VarObject).GrinkoCombatEnded, PEDOT_Equal, 0, 'GDend');
    SendPatternEvent('EGroupAI28', 'LambertLastCall');
    End();
GDend:
    Log("GDend");
    DisableMessages(false, false);
    SendPatternEvent('EGroupAI2', 'Start');
    End();
}
