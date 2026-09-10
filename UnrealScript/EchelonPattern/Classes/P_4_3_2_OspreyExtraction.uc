//=============================================================================
// P_4_3_2_OspreyExtraction
//=============================================================================
class P_4_3_2_OspreyExtraction extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\FireSound.uax
#exec OBJ LOAD FILE=..\Sounds\Gun.uax
#exec OBJ LOAD FILE=..\Sounds\DestroyableObjet.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int FireTrapAAlreadyTriggered;
var int FireTrapBAlreadyTriggered;
var int FireTrapCAlreadyTriggered;
var int FireTrapDAlreadyTriggered;
var int FireTrapEAlreadyTriggered;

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

    strOutput = strOutput @ "FireTrapAAlreadyTriggered =" @ FireTrapAAlreadyTriggered $ "LINE_BREAK" ;
    strOutput = strOutput @ "FireTrapBAlreadyTriggered =" @ FireTrapBAlreadyTriggered $ "LINE_BREAK" ;
    strOutput = strOutput @ "FireTrapCAlreadyTriggered =" @ FireTrapCAlreadyTriggered $ "LINE_BREAK" ;
    strOutput = strOutput @ "FireTrapDAlreadyTriggered =" @ FireTrapDAlreadyTriggered $ "LINE_BREAK" ;
    strOutput = strOutput @ "FireTrapEAlreadyTriggered =" @ FireTrapEAlreadyTriggered $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;
    local Actor A;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EFeirong0')
            Characters[1] = P.controller;
    }

    ForEach AllActors(class'Actor', A)
    {
        if (A.name == 'Emitter72')
            SoundActors[0] = A;
        if (A.name == 'ESwingingDoor39')
            SoundActors[1] = A;
        if (A.name == 'ESoundTrigger18')
            SoundActors[2] = A;
    }

    if (!bInit)
    {
        bInit = true;
        FireTrapAAlreadyTriggered = 0;
        FireTrapBAlreadyTriggered = 0;
        FireTrapCAlreadyTriggered = 0;
        FireTrapDAlreadyTriggered = 0;
        FireTrapEAlreadyTriggered = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
FireTrapATrigger:
    Log("Triggers FireTrapA");
    CheckVariables(V4_3_2ChineseEmbassy(Level.VarObject).FeirongObjectiveDone, PEDOT_Equal, 0, 'DoNotTrigger');
    SendUnrealEvent('FireTrapA1');
    Sleep(0.5);
    SendUnrealEvent('FireTrapA2');
	SoundActors[2].PlaySound(Sound'FireSound.Play_BigFire2', SLOT_SFX);
    ChangeVariableValue(FireTrapAAlreadyTriggered, 1, PEDVMT_SetTo);
    SendUnrealEvent('FireTrapAFireVolume');
    SendUnrealEvent('AaaaaaaaaaB');
    SendUnrealEvent('AaaaaaaaaaC');
    Sleep(2);
    SendPatternEvent('Icomms', 'DocumentFire');
DoNotTrigger:
    End();
FireTrapBTrigger:
    Log("Triggers FireTrapB");
    CheckVariables(V4_3_2ChineseEmbassy(Level.VarObject).FeirongObjectiveDone, PEDOT_Equal, 0, 'FeirongObjectiveNotDone');
    CheckVariables(FireTrapBAlreadyTriggered, PEDOT_Equal, 1, 'DoNotTrigger');
    Sleep(0.5);
    SendUnrealEvent('FireTrapB');
    ChangeVariableValue(FireTrapBAlreadyTriggered, 1, PEDVMT_SetTo);
    End();
FeirongObjectiveNotDone:
    Log("FeirongObjectiveNotDone");
    SetProfileDeletion();
    DisableMessages(true, true);
	SoundActors[1].PlaySound(Sound'Gun.Play_MAKASingleShot', SLOT_SFX);
    Sleep(1);
    GameOver(false, 6);
    End();
FireTrapCTrigger:
    Log("Trigger FireTrapC");
    Sleep(0.5);
    SendUnrealEvent('FireTrapC');
    End();
FireTrapDTrigger:
    Log("Triggers FireTrapD");
    CheckVariables(FireTrapDAlreadyTriggered, PEDOT_Equal, 1, 'DoNotTrigger');
    SendUnrealEvent('FireTrapD');
    Sleep(0.5);
    SendUnrealEvent('Window_Plank');
    ChangeVariableValue(FireTrapDAlreadyTriggered, 1, PEDVMT_SetTo);
    End();
FireTrapETrigger:
    Log("Triggers FireTrapE");
    CheckVariables(FireTrapEAlreadyTriggered, PEDOT_Equal, 1, 'DoNotTrigger');
    ChangeVariableValue(FireTrapEAlreadyTriggered, 1, PEDVMT_SetTo);
    SendUnrealEvent('FireTrapE');
	SoundActors[0].PlaySound(Sound'DestroyableObjet.Play_Explosion3Wood', SLOT_SFX);
    End();
OspreyExtraction:
    Log("Osprey Extraction");
    GameOver(true, 0);
    End();
}
