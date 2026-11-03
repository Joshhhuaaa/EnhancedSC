//=============================================================================
// P_1_2_1DefMin_HamletIntel
//=============================================================================
class P_1_2_1DefMin_HamletIntel extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S1_2_1Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int First;
var int Last;
var int Second;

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

    strOutput = strOutput @ "First =" @ First $ "LINE_BREAK" ;
    strOutput = strOutput @ "Last =" @ Last $ "LINE_BREAK" ;
    strOutput = strOutput @ "Second =" @ Second $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EHamlet0')
        {
            Characters[1] = P.controller;
            EAIController(Characters[1]).bAllowKnockout = true;
        }
    }

    if (!bInit)
    {
        bInit = true;
        First = 0;
        Last = 0;
        Second = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Milestone:
    Log("MilestoneHamletIntel");
    CheckIfGrabbed(1, 'InterroStart');
    End();
InterroStart:
    Log("InterroStartHamletIntel");
    CheckVariables(First, PEDOT_Equal, 1, 'InterroSecond');
    ChangeVariableValue(First, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0001L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_01', 1, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0002L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_02', 0, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0003L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_03', 1, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0004L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_04', 0, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0005L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_05', 1, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0006L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_06', 0, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0007L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_07', 1, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0008L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_08', 0, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0009L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_09', 1, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0010L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_10', 0, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0011L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_11', 1, , true, 0);
    ChangeVariableValue(V1_2_1DefenseMinistry(Level.VarObject).InterroDone, 1, PEDVMT_SetTo);
    GoalCompleted('1_2_2');
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0012L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_12', 0, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0013L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_13', 1, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0014L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_14', 0, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0015L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_15', 1, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0016L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_16', 0, , true, 0);
    Close();
    End();
InterroSecond:
    Log("InterroSecond");
    CheckVariables(Second, PEDOT_Equal, 1, 'InterroLast');
    ChangeVariableValue(Second, 1, PEDVMT_SetTo);
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0019L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_17', 0, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0020L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_18', 1, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0021L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_19', 0, , true, 0);
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0022L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_20', 1, , true, 0);
    Close();
    End();
InterroLast:
    Log("InterroLast");
    JumpRandom('RandomBarkFinalOne', 0.50, 'RandomBarkFinalTwo', 1.00, , , , , , );
    End();
RandomBarkFinalOne:
    Log("RandomOne");
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0023L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_21', 1, , true, 0);
    Close();
    End();
RandomBarkFinalTwo:
    Log("RandomTwo");
    Subtitle(Localize("P_1_2_1DefMin_HamletIntel", "Speech_0027L", "Localization\\P_1_2_1DefenseMinistry"));
    Talk(Sound'S1_2_1Voice.Play_12_15_22', 1, , true, 0);
    Close();
End:
    End();
}
