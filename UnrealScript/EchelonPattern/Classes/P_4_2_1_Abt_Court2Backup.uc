//=============================================================================
// P_4_2_1_Abt_Court2Backup
//=============================================================================
class P_4_2_1_Abt_Court2Backup extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int pass1;
var int pass2;
var int SpetzOnOff;

// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event,Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_ALARM_ON_PRIMARY:
            EventJump('Start');
            break;
        default:
            break;
        }
    }
}

function String GetVariableValueStrings()
{
    local String strOutput;

    strOutput = strOutput @ "pass1 =" @ pass1 $ "LINE_BREAK" ;
    strOutput = strOutput @ "pass2 =" @ pass2 $ "LINE_BREAK" ;
    strOutput = strOutput @ "SpetzOnOff =" @ SpetzOnOff $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EGeorgianSoldier10')
            Characters[1] = P.controller;
        if (P.name == 'EGeorgianSoldier13')
            Characters[2] = P.controller;
        if (P.name == 'spetsnaz5')
            Characters[3] = P.controller;
        if (P.name == 'EGeorgianSoldier11')
            Characters[4] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        pass1 = 0;
        pass2 = 0;
        SpetzOnOff = 1;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Start:
    Log("");
TowerGuard:
    Log("");
    CheckVariables(pass1, PEDOT_Equal, 1, 'BalconyGuard');
    CheckIfIsDead(1, 'TelepTower');
    CheckIfIsUnconscious(1, 'TelepTower');
    Jump('BalconyGuard');
BalconyGuard:
    Log("");
    CheckVariables(pass2, PEDOT_Equal, 1, 'JumpFin');
    CheckIfIsDead(2, 'TelepBalcony');
    CheckIfIsUnconscious(2, 'TelepBalcony');
JumpFin:
    Log("");
    CheckVariables(pass1, PEDOT_Equal, 1, 'AlarmTower');
A2:
    CheckVariables(pass2, PEDOT_Equal, 1, 'AlarmBalcony');
End:
    End();
AlarmTower:
    Log("");
    // Joshua - Disabled temporary alarm toggle due to bug causing alarms to stay off permanently
    // SendPatternEvent('ALStage', 'AlarmStageOFF');
    Sleep(0.5);
    StartAlarm('EAlarm3', 1);
    // SendPatternEvent('ALStage', 'AlarmStageON');
    Jump('A2');
AlarmBalcony:
    Log("");
    // Joshua - Disabled temporary alarm toggle due to bug causing alarms to stay off permanently
    // SendPatternEvent('ALStage', 'AlarmStageOFF');
    Sleep(0.5);
    StartAlarm('EAlarm1', 1);
    // SendPatternEvent('ALStage', 'AlarmStageON');
    Jump('End');
TelepTower:
    Log("");
    CheckVariables(SpetzOnOff, PEDOT_Equal, 0, 'BalconyGuard');
    ChangeVariableValue(pass1, 1, PEDVMT_SetTo);
    CheckVariables(V4_2_1_Abattoir(Level.VarObject).TowerTeleported, PEDOT_Equal, 1, 'SkipTeleport');
    ChangeVariableValue(V4_2_1_Abattoir(Level.VarObject).TowerTeleported, 1, PEDVMT_SetTo);
    Teleport(3, 'PathNode232');
SkipTeleport:
    Log("He has already been teleported, so it won't happen twice.");
    SendPatternEvent('EGroupAI34', 'Start');
    Jump('BalconyGuard');
TelepBalcony:
    Log("");
    ChangeVariableValue(pass2, 1, PEDVMT_SetTo);
    Teleport(4, 'PathNode83');
    Jump('JumpFin');
SpetzTowerOFF:
    Log("");
    ChangeVariableValue(SpetzOnOff, 0, PEDVMT_SetTo);
    End();
SpetzTowerON:
    Log("");
    ChangeVariableValue(SpetzOnOff, 1, PEDVMT_SetTo);
    End();
CantSpawn:
    Log("dont make guard two on far balcony spawn anymore");
    ChangeVariableValue(pass2, 1, PEDVMT_SetTo);
    End();
RemoveLiveOnes:
    Log("Removing any living guards on this balcony");
    CheckIfIsDead(4, 'DoNothing');
    CheckIfIsUnconscious(4, 'DoNothing');
    Teleport(4, 'BalcGuardTwoOut');
    KillNPC(4, false, true);
    CheckIfIsDead(2, 'DoNothing');
    CheckIfIsUnconscious(2, 'DoNothing');
    Teleport(2, 'BalcGuardOneOut');
    KillNPC(2, false, true);
    End();
DoNothing:
    Log("Doing nothing");
    End();
}
