//=============================================================================
// P_1_3_3OilRig_FireRoom
//=============================================================================
class P_1_3_3OilRig_FireRoom extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\FireSound.uax
#exec OBJ LOAD FILE=..\Sounds\water.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Fire1Out;
var int Fire2Out;
var int Flame2;
var int FootDoor;
var int Ignition;
var int Set;
var int Shot;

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

    strOutput = strOutput @ "Fire1Out =" @ Fire1Out $ "LINE_BREAK" ;
    strOutput = strOutput @ "Fire2Out =" @ Fire2Out $ "LINE_BREAK" ;
    strOutput = strOutput @ "Flame2 =" @ Flame2 $ "LINE_BREAK" ;
    strOutput = strOutput @ "FootDoor =" @ FootDoor $ "LINE_BREAK" ;
    strOutput = strOutput @ "Ignition =" @ Ignition $ "LINE_BREAK" ;
    strOutput = strOutput @ "Set =" @ Set $ "LINE_BREAK" ;
    strOutput = strOutput @ "Shot =" @ Shot $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;
    local Actor A;

    Super.InitPattern();

    ForEach AllActors(class'Actor', A)
    {
        if (A.name == 'ESoundTrigger20')
            SoundActors[0] = A;
        if (A.name == 'ESoundTrigger21')
            SoundActors[1] = A;
        if (A.name == 'ESoundTrigger22')
            SoundActors[2] = A;
    }

    if (!bInit)
    {
        bInit = true;
        Fire1Out = 0;
        Fire2Out = 0;
        Flame2 = 0;
        FootDoor = 0;
        Ignition = 0;
        Set = 0;
        Shot = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
FlameOn:
    Log("We didn't start this fire.");
    CheckVariables(Set, PEDOT_Equal, 0, 'Nada');
    CheckVariables(Ignition, PEDOT_Equal, 1, 'Nada');
    ChangeVariableValue(Ignition, 1, PEDVMT_SetTo);
    SendPatternEvent('Merctech2AI', 'FireComplete');
    JumpRandom('SOne', 0.33, 'STwo', 0.67, 'SThree', 1.00, , , , );
SOne:
    Sleep(0.1667);
    Jump('SleepDone');
STwo:
    Sleep(0.325);
    Jump('SleepDone');
SThree:
    Sleep(0.5);
SleepDone:
    SendPatternEvent('Fire2AI', 'FlameOn');
    ShakeCamera(1400, 13000, 3000);
    SendUnrealEvent('Fire1');
	SoundActors[0].PlaySound(Sound'FireSound.Play_BigFire2', SLOT_SFX);
	SoundActors[1].PlaySound(Sound'FireSound.Play_BigFire1', SLOT_SFX);
    SendUnrealEvent('FP1');
    SendUnrealEvent('FP2');
    SendPatternEvent('TopDudes', 'JerkOff');
    SendPatternEvent('escort2v2AI', 'JerkOff');
    SendPatternEvent('LastHurdleAI', 'JerkOff');
    CheckVariables(Shot, PEDOT_Equal, 1, 'PutItOut');
    End();
Faucet1:
    Log("Seeing this?");
    CheckVariables(Shot, PEDOT_Equal, 1, 'Nada');
    ChangeVariableValue(Shot, 1, PEDVMT_SetTo);
    SendUnrealEvent('SupahSpray');
	SoundActors[2].PlaySound(Sound'water.Play_waterPump', SLOT_SFX);
    CheckVariables(Ignition, PEDOT_Equal, 1, 'PutItOut');
    End();
PutItOut:
    SendUnrealEvent('Smoke1');
	SoundActors[0].PlaySound(Sound'FireSound.Stop_BigFire2', SLOT_SFX);
	SoundActors[1].PlaySound(Sound'FireSound.Stop_BigFire1', SLOT_SFX);
    Sleep(3.3);
    SendUnrealEvent('Fire1');
    End();
Flame2:
    Log("");
    CheckVariables(Flame2, PEDOT_Equal, 1, 'Nada');
    ChangeVariableValue(Flame2, 1, PEDVMT_SetTo);
    SendUnrealEvent('Fire3');
    ChangeVariableValue(Set, 1, PEDVMT_SetTo);
    End();
Faucet3:
    Log("");
    CheckVariables(Flame2, PEDOT_Equal, 0, 'Nada');
    SendUnrealEvent('Smoke3');
    Sleep(3.3);
    SendUnrealEvent('Fire3');
    End();
Nada:
    End();
ActivateFireRoom:
    Log("Um, fire room activated.");
    ChangeVariableValue(Set, 1, PEDVMT_SetTo);
    End();
OpenSesame:
    Log("Magically opens the door when Sam hits this trigger, provided the chopper has exploded.");
    CheckVariables(Set, PEDOT_Equal, 0, 'Nada');
    CheckVariables(FootDoor, PEDOT_Equal, 1, 'Nada');
    ChangeVariableValue(FootDoor, 1, PEDVMT_SetTo);
    SendUnrealEvent('FP1');
    SendPatternEvent('Merctech2AI', 'Tease');
    End();
LeetDoor:
    Log("Door");
    CheckVariables(Ignition, PEDOT_Equal, 0, 'Nada');
    SendPatternEvent('Merctech2AI', 'LeetDoor');
    End();
}
