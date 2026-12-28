//=============================================================================
// P_1_7_1_1_InterroMeat
//=============================================================================
class P_1_7_1_1_InterroMeat extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_1_1Voice.uax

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
        if (P.name == 'EFalseRussianSoldier2')
            Characters[1] = P.controller;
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
MilestoneInterroMeat:
    Log("MilestoneInterroMeat");
    Subtitle(Localize("P_1_7_1_1_InterroMeat", "Speech_0001L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_12_01', 0, , true, 0);
    Subtitle(Localize("P_1_7_1_1_InterroMeat", "Speech_0002L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_12_02', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_1_InterroMeat", "Speech_0003L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_12_03', 0, , true, 0);
    Subtitle(Localize("P_1_7_1_1_InterroMeat", "Speech_0004L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_12_04', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_1_InterroMeat", "Speech_0005L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_12_05', 0, , true, 0);
    Subtitle(Localize("P_1_7_1_1_InterroMeat", "Speech_0006L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_12_06', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_1_InterroMeat", "Speech_0007L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_12_07', 0, , true, 0);
    Subtitle(Localize("P_1_7_1_1_InterroMeat", "Speech_0008L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_12_08', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_1_InterroMeat", "Speech_0009L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_12_11', 0, , true, 0);
    Subtitle(Localize("P_1_7_1_1_InterroMeat", "Speech_0010L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_12_12', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_1_InterroMeat", "Speech_0011L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_12_13', 0, , true, 0);
    Subtitle(Localize("P_1_7_1_1_InterroMeat", "Speech_0012L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_12_14', 1, , true, 0);
    Subtitle(Localize("P_1_7_1_1_InterroMeat", "Speech_0013L", "Localization\\P_1_7_1_1VselkaInfiltration"));
    Talk(Sound'S3_1_1Voice.Play_31_12_15', 0, , true, 0);
    EndConversation();
    End();
}
