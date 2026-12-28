//=============================================================================
// P_3_2_2_NPP_BathroomPiss
//=============================================================================
class P_3_2_2_NPP_BathroomPiss extends EPattern;

#exec OBJ LOAD FILE=..\Sounds\water.uax

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_ALARM_ON_PRIMARY:
            EventJump('StopPissSound');
            break;
        case AI_DEAD:
            EventJump('StopPissSound');
            break;
        case AI_GRABBED:
            EventJump('StopPissSound');
            break;
        case AI_HEAR_RICOCHET:
            EventJump('StopPissSound');
            break;
        case AI_HEAR_SOMETHING:
            EventJump('StopPissSound');
            break;
        case AI_SEE_CHANGED_ACTOR:
            EventJump('StopPissSound');
            break;
        case AI_SEE_INTERROGATION:
            EventJump('StopPissSound');
            break;
        case AI_SEE_PLAYER_ALERT:
            EventJump('StopPissSound');
            break;
        case AI_SEE_PLAYER_INVESTIGATE:
            EventJump('StopPissSound');
            break;
        case AI_SEE_PLAYER_SURPRISED:
            EventJump('StopPissSound');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('StopPissSound');
            break;
        case AI_UNCONSCIOUS:
            EventJump('StopPissSound');
            break;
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
    local Actor A;

    Super.InitPattern();

    ForEach AllActors(class'Actor', A)
    {
        if (A.name == 'EMercenaryTechnician2')
            SoundActors[0] = A;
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
StopPissSound:
    Log("Joshua - Technician disturbed, stop pissing");
    SoundActors[0].AmbientPlaySound = None; // Joshua - Otherwise the zone ambient restarts it when Sam re-enters the bathroom
    SoundActors[0].PlaySound(Sound'water.Stop_NpcPee', SLOT_SFX);
    End();
}
