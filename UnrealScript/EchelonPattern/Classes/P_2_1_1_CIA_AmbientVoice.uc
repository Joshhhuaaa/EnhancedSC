//=============================================================================
// P_2_1_1_CIA_AmbientVoice
//=============================================================================
class P_2_1_1_CIA_AmbientVoice extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\S2_1_Voice.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Pass1;
var int Pass2;
var int Pass3;
var int Position1;
var int Position2;
var int Position3;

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

    strOutput = strOutput @ "Pass1 =" @ Pass1 $ "LINE_BREAK" ;
    strOutput = strOutput @ "Pass2 =" @ Pass2 $ "LINE_BREAK" ;
    strOutput = strOutput @ "Pass3 =" @ Pass3 $ "LINE_BREAK" ;
    strOutput = strOutput @ "Position1 =" @ Position1 $ "LINE_BREAK" ;
    strOutput = strOutput @ "Position2 =" @ Position2 $ "LINE_BREAK" ;
    strOutput = strOutput @ "Position3 =" @ Position3 $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;
    local Actor A;

    Super.InitPattern();

    ForEach AllActors(class'Actor', A)
    {
        if (A.name == 'StaticMeshActor653')
            SoundActors[0] = A;
        if (A.name == 'StaticMeshActor420')
            SoundActors[1] = A;
        if (A.name == 'StaticMeshActor654')
            SoundActors[2] = A;
    }

    if (!bInit)
    {
        bInit = true;
        Pass1 = 0;
        Pass2 = 0;
        Pass3 = 0;
        Position1 = 0;
        Position2 = 0;
        Position3 = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Pos1:
    Log("");
    ChangeVariableValue(Position1, 1, PEDVMT_SetTo);
    ChangeVariableValue(Position2, 0, PEDVMT_SetTo);
    ChangeVariableValue(Position3, 0, PEDVMT_SetTo);
    Jump('Start');
Pos2:
    Log("");
    ChangeVariableValue(Position1, 0, PEDVMT_SetTo);
    ChangeVariableValue(Position2, 1, PEDVMT_SetTo);
    ChangeVariableValue(Position3, 0, PEDVMT_SetTo);
    Jump('Start');
Pos3:
    Log("");
    ChangeVariableValue(Position1, 0, PEDVMT_SetTo);
    ChangeVariableValue(Position2, 0, PEDVMT_SetTo);
    ChangeVariableValue(Position3, 1, PEDVMT_SetTo);
Start:
    Log("");
    JumpRandom('Occurrence1', 0.34, 'Occurrence2', 0.67, 'Occurrence3', 1.00, , , , );
    End();
Occurrence1:
    Log("");
    CheckVariables(Pass1, PEDOT_Equal, 1, 'Start');
    ChangeVariableValue(Pass1, 1, PEDVMT_SetTo);
    CheckVariables(Position3, PEDOT_Equal, 1, 'o1p3');
    CheckVariables(Position2, PEDOT_Equal, 1, 'o1p2');
o1p1:
    AddOneVoice();
	SoundActors[0].PlaySound(Sound'S2_1_Voice.Play_21_71_01', SLOT_Voice);
    End();
o1p2:
    AddOneVoice();
	SoundActors[1].PlaySound(Sound'S2_1_Voice.Play_21_71_01', SLOT_Voice);
    End();
o1p3:
    AddOneVoice();
	SoundActors[2].PlaySound(Sound'S2_1_Voice.Play_21_71_01', SLOT_Voice);
    End();
Occurrence2:
    Log("");
    CheckVariables(Pass2, PEDOT_Equal, 1, 'Start');
    ChangeVariableValue(Pass2, 1, PEDVMT_SetTo);
    CheckVariables(Position3, PEDOT_Equal, 1, 'o2p3');
    CheckVariables(Position2, PEDOT_Equal, 1, 'o2p2');
o2p1:
    AddOneVoice();
	SoundActors[0].PlaySound(Sound'S2_1_Voice.Play_21_71_02', SLOT_Voice);
    End();
o2p2:
    AddOneVoice();
	SoundActors[1].PlaySound(Sound'S2_1_Voice.Play_21_71_02', SLOT_Voice);
    End();
o2p3:
    AddOneVoice();
	SoundActors[2].PlaySound(Sound'S2_1_Voice.Play_21_71_02', SLOT_Voice);
    End();
Occurrence3:
    Log("");
    CheckVariables(Pass3, PEDOT_Equal, 1, 'Start');
    ChangeVariableValue(Pass3, 1, PEDVMT_SetTo);
    CheckVariables(Position3, PEDOT_Equal, 1, 'o3p3');
    CheckVariables(Position2, PEDOT_Equal, 1, 'o3p2');
o3p1:
    AddOneVoice();
	SoundActors[0].PlaySound(Sound'S2_1_Voice.Play_21_71_03', SLOT_Voice);
    End();
o3p2:
    AddOneVoice();
	SoundActors[1].PlaySound(Sound'S2_1_Voice.Play_21_71_03', SLOT_Voice);
    End();
o3p3:
    AddOneVoice();
	SoundActors[2].PlaySound(Sound'S2_1_Voice.Play_21_71_03', SLOT_Voice);
    End();
}
