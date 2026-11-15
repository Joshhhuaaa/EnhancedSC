//=============================================================================
// P_3_4_3_Sev_SewerSleep
//=============================================================================
class P_3_4_3_Sev_SewerSleep extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\SoundEvent.uax

// FLAGS ///////////////////////////////////////////////////////////////////////

var int GuardAInBed;
var int GuardBInBed;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('GuardWakeUp');
            break;
        case AI_HEAR_SOMETHING:
            EventJump('GuardWakeUp');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('GuardWakeUp');
            break;
        case AI_ALARM_ON_PRIMARY:
            EventJump('GuardWakeUp');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "GuardAInBed =" @ GuardAInBed $ "LINE_BREAK" ;
    strOutput = strOutput @ "GuardBInBed =" @ GuardBInBed $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;
    local Actor A;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'spetsnaz3')
            Characters[1] = P.controller;
        if (P.name == 'spetsnaz5')
            Characters[2] = P.controller;
    }

    ForEach AllActors(class'Actor', A)
    {
        if (A.name == 'spetsnaz3')
            SoundActors[0] = A;
        if (A.name == 'spetsnaz5')
            SoundActors[1] = A;
    }

    if (!bInit)
    {
        bInit = true;
        GuardAInBed = 1;
        GuardBInBed = 1;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
    Log("The two sewer guards are asleep in their beds, start their snoring");
    // cazzhmir - the snore is started by the pattern instead of through AmbientPlaySound on the pawns, so the pattern's stop sounds can actually silence it
    Sleep(0.5);
    Jump('SnoreStart');
SnoreStart:
    Log("Start the snoring of every guard who is still asleep in his bed");
    // cazzhmir - also fired by the player-proximity EEventTriggers at the zone 36 entrances, because a snore started out of earshot is never heard
    // cazzhmir - this label can be cut off and run again at any time (both bed triggers fire in the same frame at level start), it always rebuilds the snoring from scratch
    SoundActors[0].PlaySound(Sound'SoundEvent.Stop_Sq_HumanSnore', SLOT_SFX);
    SoundActors[1].PlaySound(Sound'SoundEvent.Stop_Sq_HumanSnore', SLOT_SFX);
    // cazzhmir - a stop and a play sent in the same frame cancel each other
    Sleep(0.1);
    CheckVariables(GuardAInBed, PEDOT_Equal, 0, 'SnoreStartB');
    CheckIfIsDead(1, 'SnoreStartB');
    CheckIfIsUnconscious(1, 'SnoreStartB');
    SoundActors[0].PlaySound(Sound'SoundEvent.Play_Sq_HumanSnore', SLOT_SFX);
SnoreStartB:
    CheckVariables(GuardBInBed, PEDOT_Equal, 0, 'SnoreCheck');
    CheckIfIsDead(2, 'SnoreCheck');
    CheckIfIsUnconscious(2, 'SnoreCheck');
    SoundActors[1].PlaySound(Sound'SoundEvent.Play_Sq_HumanSnore', SLOT_SFX);
    Jump('SnoreCheck');
GuardWakeUp:
    Log("A sewer guard was disturbed, stop the snoring and hand both guards back to their default AI");
    SoundActors[0].PlaySound(Sound'SoundEvent.Stop_Sq_HumanSnore', SLOT_SFX);
    SoundActors[1].PlaySound(Sound'SoundEvent.Stop_Sq_HumanSnore', SLOT_SFX);
    ChangeVariableValue(GuardAInBed, 0, PEDVMT_SetTo);
    ChangeVariableValue(GuardBInBed, 0, PEDVMT_SetTo);
    SetExclusivity(false);
    Jump('SnoreCheck');
GuardABackInBed:
    Log("Someone touched spetsnaz3's bed trigger, only count him as back in bed if he is still alive and conscious");
    // cazzhmir - the trigger fires for any conscious NPC, so a dead or knocked-out spetsnaz3 must not start snoring again
    CheckIfIsDead(1, 'SnoreStart');
    CheckIfIsUnconscious(1, 'SnoreStart');
    ChangeVariableValue(GuardAInBed, 1, PEDVMT_SetTo);
    CheckIfIsDead(2, 'BothAsleep');
    CheckIfIsUnconscious(2, 'BothAsleep');
    CheckVariables(GuardBInBed, PEDOT_Equal, 1, 'BothAsleep');
    Jump('SnoreStart');
GuardBBackInBed:
    Log("Someone touched spetsnaz5's bed trigger, only count him as back in bed if he is still alive and conscious");
    // cazzhmir - the trigger fires for any conscious NPC, so a dead or knocked-out spetsnaz5 must not start snoring again
    CheckIfIsDead(2, 'SnoreStart');
    CheckIfIsUnconscious(2, 'SnoreStart');
    ChangeVariableValue(GuardBInBed, 1, PEDVMT_SetTo);
    CheckIfIsDead(1, 'BothAsleep');
    CheckIfIsUnconscious(1, 'BothAsleep');
    CheckVariables(GuardAInBed, PEDOT_Equal, 1, 'BothAsleep');
    Jump('SnoreStart');
BothAsleep:
    Log("Every guard still standing is back in bed, the pattern takes their events again so they stay asleep");
    SetExclusivity(true);
    Jump('SnoreStart');
SnoreCheck:
    Log("Keep any guard who is out of bed, dead or knocked out silent");
    // cazzhmir - re-send the stop every half second so a lost stop can't leave a snore running
    CheckVariables(GuardAInBed, PEDOT_Equal, 1, 'SnoreCheckB');
    SoundActors[0].PlaySound(Sound'SoundEvent.Stop_Sq_HumanSnore', SLOT_SFX);
SnoreCheckB:
    CheckVariables(GuardBInBed, PEDOT_Equal, 1, 'SnoreWait');
    SoundActors[1].PlaySound(Sound'SoundEvent.Stop_Sq_HumanSnore', SLOT_SFX);
SnoreWait:
    Sleep(0.5);
    Jump('SnoreCheck');
}
