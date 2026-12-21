//=============================================================================
// P_3_2_1_NPP_Piston
//=============================================================================
class P_3_2_1_NPP_Piston extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S3_2_1Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int CodeAcquired;
var int Foursies;
var int Once;
var int Thrice;
var int Twice;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('TechOut');
            break;
        case AI_UNCONSCIOUS:
            EventJump('TechOut');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "CodeAcquired =" @ CodeAcquired $ "LINE_BREAK" ;
    strOutput = strOutput @ "Foursies =" @ Foursies $ "LINE_BREAK" ;
    strOutput = strOutput @ "Once =" @ Once $ "LINE_BREAK" ;
    strOutput = strOutput @ "Thrice =" @ Thrice $ "LINE_BREAK" ;
    strOutput = strOutput @ "Twice =" @ Twice $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EMercenaryTechnician0')
        {
            Characters[1] = P.controller;
            EAIController(Characters[1]).bAllowKnockout = true;
        }
        if (P.name == 'EPowerPlantEmployee3')
            Characters[2] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        CodeAcquired = 0;
        Foursies = 0;
        Once = 0;
        Thrice = 0;
        Twice = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Synch:
    Log("Activates the synch of the 2 dudes.");
    // cazzhmir - Both start with their AI off, and it only runs properly once it's switched on
    ToggleGroupAI(true, 'PistonTech', 'PistonEmployee', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
    SendPatternEvent('PistonEmployee', 'Connecting');
    Teleport(1, 'CornerNode');
    // cazzhmir - Without this he heads for his off-map spawn, and typing faces where he stands, so the spot is the focus
    Goal_Default(1, GOAL_Wait, 0, , 'MachineFocus', 'MachineFocus', 'MachineFocus', 'HackStNmNt0', false, , , , );
    Goal_Set(1, GOAL_Wait, 1, , , , , , false, , , , );
    Sleep(9);
    CinCamera(0, 'Focii2', 'Focus2', );
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'DoorwaySynch2', , false, , , , );
    WaitForGoal(1, GOAL_MoveTo, );
    Goal_Set(1, GOAL_MoveTo, 8, , 'GarthAlgar', 'GarthAlgar', 'DoorwaySynch2b', , false, , , , );
    Goal_Set(1, GOAL_Stop, 7, , 'GarthAlgar', 'GarthAlgar', , , false, 0.1, , , );
    WaitForGoal(1, GOAL_Stop, );
    Goal_Set(1, GOAL_Wait, 1, , 'GarthAlgar', 'GarthAlgar', , , false, , , , );
    ResetGoals(2);
    // cazzhmir - No node here, otherwise he shuffles back onto it between his lines
    Goal_Default(2, GOAL_Wait, 8, , 'WayneCampbell', 'WayneCampbell', , , false, , , , );
    Goal_Set(2, GOAL_Action, 9, , 'WayneCampbell', 'WayneCampbell', , 'TalkStNmCC0', false, , , , );
    Goal_Set(2, GOAL_Action, 9, , 'WayneCampbell', 'WayneCampbell', , 'TalkStNmCC0', false, , , , );
    Subtitle(Localize("P_3_2_1_NPP_Piston", "Speech_0028L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_24_01', 2, , true, 0);
TechDiaOne:
    Log("Esfir answers the employee.");
    Goal_Set(2, GOAL_Action, 8, , 'WayneCampbell', 'WayneCampbell', , 'LstnStNmBB0', false, , , , );
    Goal_Set(1, GOAL_Action, 9, , 'GarthAlgar', 'GarthAlgar', , 'TalkStNmCC0', false, , , , );
    Subtitle(Localize("P_3_2_1_NPP_Piston", "Speech_0003L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_24_02', 1, , true, 0);
    Goal_Set(2, GOAL_Action, 9, , 'WayneCampbell', 'WayneCampbell', , 'TalkStNmBB0', false, , , , );
    Subtitle(Localize("P_3_2_1_NPP_Piston", "Speech_0029L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_24_03', 2, , true, 0);
TechDiaTwo:
    Log("Esfir agrees to destroy the FlashRAM.");
    Goal_Set(2, GOAL_Action, 8, , 'WayneCampbell', 'WayneCampbell', , 'LstnStNmBB0', false, , , , );
    Goal_Set(1, GOAL_Action, 9, , 'GarthAlgar', 'GarthAlgar', , 'ReacStNmAA0', false, , , , );
    Subtitle(Localize("P_3_2_1_NPP_Piston", "Speech_0005L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_24_04', 1, , true, 0);
    CinCamera(1, , , );
    Close();
    Log("Conversation over, Esfir heads to the pistons.");
    SendPatternEvent('PistonEmployee', 'EmpDiaTwo');
    ResetGoals(1);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'MachineDestination', , false, , , , );
    // cazzhmir - Gameplay is back, so he reacts to Sam even if he never reaches the trigger on his way
    SetExclusivity(false);
    AddGoal('5', "", 2, "", "P_3_2_1_NPP_Piston", "Goal_0006L", "Localization\\P_3_2_1_PowerPlant", "P_3_2_1_NPP_Piston", "Goal_0023L", "Localization\\P_3_2_1_PowerPlant");
    End();
Tag:
    Log("Ends sequence?");
    SetExclusivity(false);
    End();
TechOut:
    Log("The tech has been killed or knocked out, checking to see if he's spilled the info.");
    CheckVariables(CodeAcquired, PEDOT_Equal, 1, 'Nada');
    SendPatternEvent('LambertAI', 'Screwed');
Nada:
    End();
CodeAcquired:
    Log("Sets the CodeAcquired flag to TRUE.");
    ChangeVariableValue(CodeAcquired, 1, PEDVMT_SetTo);
    End();
}
