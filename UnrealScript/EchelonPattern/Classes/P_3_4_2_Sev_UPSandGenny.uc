//=============================================================================
// P_3_4_2_Sev_UPSandGenny
//=============================================================================
class P_3_4_2_Sev_UPSandGenny extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\Machine.uax
#exec OBJ LOAD FILE=..\Sounds\DestroyableObjet.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int DishSounds;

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

    strOutput = strOutput @ "DishSounds =" @ DishSounds $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;
    local Actor A;

    Super.InitPattern();

    ForEach AllActors(class'Actor', A)
    {
        if (A.name == 'ESwitchObject1')
            SoundActors[0] = A;
        if (A.name == 'EGameplayObjectPattern0')
            SoundActors[1] = A;
    }

    if (!bInit)
    {
        bInit = true;
        DishSounds = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
    Log("This pattern tracks the generator and UPS states");
GennySwitch:
    Log("The generator switch has been flipped");
    ChangeVariableValue(V3_4_2Severonickel(Level.VarObject).GennyOn, 1, PEDVMT_SetTo);
    GoalCompleted('GENNY');
    // cazzhmir - Switches on the generator's checkpoint volume, so it saves now and not on the way in
    SendUnrealEvent('GennyCheckpoint');
    // cazzhmir - The generator only runs once Sam starts it, on the SFX slot so it plays from the generator
    SoundActors[0].PlaySound(Sound'Machine.Play_KitchenMachine', SLOT_SFX);
    Jump('DishCheck');
UPSSwitch:
    Log("The UPS has been disabled");
    ChangeVariableValue(V3_4_2Severonickel(Level.VarObject).UPSOff, 1, PEDVMT_SetTo);
    GoalCompleted('UPS');
    // cazzhmir - Switches on the UPS checkpoint volume, so it saves now and not on the way in
    SendUnrealEvent('UPSCheckpoint');
    Jump('DishCheck');
// cazzhmir - Vasilii explains how to disable the dish, so his interrogation counts alongside the two switches
DishCheck:
    Log("Checking if Vasilii, the generator and the UPS are all done.");
    CheckVariables(V3_4_2Severonickel(Level.VarObject).GennyOn, PEDOT_Equal, 0, 'DoNothing');
    CheckVariables(V3_4_2Severonickel(Level.VarObject).UPSOff, PEDOT_Equal, 0, 'DoNothing');
    // cazzhmir - The dish's sounds follow the two switches, even if Vasilii hasn't been interrogated yet
    CheckVariables(DishSounds, PEDOT_Equal, 1, 'InterrogationCheck');
    ChangeVariableValue(DishSounds, 1, PEDVMT_SetTo);
    // cazzhmir - Triggering the dish zeroes its hit points, so its hum can't restart
    SendUnrealEvent('DishHum');
    SoundActors[1].PlaySound(Sound'DestroyableObjet.Play_ComputerDestroyed', SLOT_SFX);
InterrogationCheck:
    Log("Both switches are done, checking if Vasilii has been interrogated.");
    CheckVariables(V3_4_2Severonickel(Level.VarObject).Interrogated, PEDOT_Equal, 0, 'DoNothing');
    CheckVariables(V3_4_2Severonickel(Level.VarObject).DishDone, PEDOT_Equal, 1, 'DoNothing');
DishCriteriaMet:
    Log("The criteria for disabling the dish have been met.");
    GoalCompleted('ALARM');
    EchelonLevelInfo(Level).bOneAlarmLevel = false;
    ChangeVariableValue(V3_4_2Severonickel(Level.VarObject).DishDone, 1, PEDVMT_SetTo);
    ChangeVariableValue(V3_4_2Severonickel(Level.VarObject).SafeAlarm, 1, PEDVMT_SetTo);
    // cazzhmir - Whichever of the three parts is done last brings in Alekseevich, the UPS alone no longer does
    // cazzhmir - Adam and Boris are held to their script before they wake, so nothing distracts them before the cutaway
    SendPatternEvent('AlekseevichGuards', 'Hold');
    // Joshua - Alekseevich becomes active from the switch object instead of the volumes
    ToggleGroupAI(true, 'Alekseevich', 'AlekseevichGuards', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__', 'UNUSED_GROUP_TAG__');
    SendPatternEvent('LambertAI', 'AlexIsComing');
    // cazzhmir - The furnace room keypad door unjams together with Alekseevich's entry, so the UPS laptop's code can't skip either
    LockDoor('FurnaceKeypadDoor', false, true);
    End();
DoNothing:
    Log("Doing nothing");
    End();
}
