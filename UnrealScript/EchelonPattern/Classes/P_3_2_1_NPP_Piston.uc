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
    SendPatternEvent('PistonEmployee', 'Connecting');
    Teleport(1, 'CornerNode');
    Sleep(9);
    CinCamera(0, 'Focii2', 'Focus2', );
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'DoorwaySynch2', , false, , , , );
    WaitForGoal(1, GOAL_MoveTo, );
    Goal_Set(1, GOAL_MoveTo, 8, , 'GarthAlgar', 'GarthAlgar', 'DoorwaySynch2b', , false, , , , );
    Goal_Set(1, GOAL_Stop, 7, , 'GarthAlgar', 'GarthAlgar', , , false, 0.1, , , );
    WaitForGoal(1, GOAL_Stop, );
    SendPatternEvent('PistonEmployee', 's2');
    Goal_Set(1, GOAL_Wait, 1, , 'GarthAlgar', 'GarthAlgar', , , false, , , , );
    End();
TechDiaOne:
    Goal_Set(1, GOAL_Action, 9, , 'GarthAlgar', 'GarthAlgar', , 'TalkStNmCC0', false, , , , );
    Subtitle(Localize("P_3_2_1_NPP_Piston", "Speech_0003L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_24_02', 1, , false, 0);
    Sleep(3);
    SendPatternEvent('PistonEmployee', 'EmpDiaOne');
    CinCamera(1, , , );
    End();
TechDiaTwo:
    Goal_Set(1, GOAL_Action, 9, , 'GarthAlgar', 'GarthAlgar', , 'ReacStNmAA0', false, , , , );
    Subtitle(Localize("P_3_2_1_NPP_Piston", "Speech_0005L", "Localization\\P_3_2_1_PowerPlant"));
    Talk(Sound'S3_2_1Voice.Play_32_24_04', 1, , false, 0);
    Sleep(1.25);
    SendPatternEvent('PistonEmployee', 'EmpDiaTwo');
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'BythePistons', , false, , , , );
    AddGoal('5', "", 2, "", "P_3_2_1_NPP_Piston", "Goal_0006L", "Localization\\P_3_2_1_PowerPlant", "P_3_2_1_NPP_Piston", "Goal_0023L", "Localization\\P_3_2_1_PowerPlant");
    Goal_Set(1, GOAL_MoveTo, 8, , , , 'CornerNode2', , false, , , , );
    End();
Tag:
    Log("Ends sequence?");
    SetExclusivity(false);
    Goal_Set(1, GOAL_MoveTo, 7, , , , 'MachineDestination', , false, , , , );
    Goal_Default(1, GOAL_Stop, 6, , 'MachineFocus', 'MachineFocus', 'MachineDestination', 'kpadStNmNt0', false, , , , );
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
