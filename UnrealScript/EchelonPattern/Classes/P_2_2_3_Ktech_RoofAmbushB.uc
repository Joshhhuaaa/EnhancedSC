//=============================================================================
// P_2_2_3_Ktech_RoofAmbushB
//=============================================================================
class P_2_2_3_Ktech_RoofAmbushB extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
{
    if (!bDisableMessages)
    {
        switch (Event.EventType)
        {
        case AI_DEAD:
            EventJump('FireLikeMad');
            break;
        case AI_TAKE_DAMAGE:
            EventJump('FireLikeMad');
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
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EMafiaMuscle5')
        {
            Characters[1] = P.controller;
            EAIController(Characters[1]).bAllowKnockout = true;
            EAIController(Characters[1]).bWasFound = true;
            EAIController(Characters[1]).bBlockDetection = true;
        }
        if (P.name == 'EMafiaMuscle6')
        {
            Characters[2] = P.controller;
            EAIController(Characters[2]).bAllowKnockout = true;
            EAIController(Characters[2]).bWasFound = true;
            EAIController(Characters[2]).bBlockDetection = true;
        }
        if (P.name == 'EMafiaMuscle7')
        {
            Characters[3] = P.controller;
            EAIController(Characters[3]).bAllowKnockout = true;
            EAIController(Characters[3]).bWasFound = true;
            EAIController(Characters[3]).bBlockDetection = true;
        }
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
RoofAmbushB:
    Log("Ambush with the guy climbing the ladder");
    DisableMessages(true, false);
    Goal_Set(1, GOAL_MoveTo, 9, , 'PLAYER', 'PLAYER', 'AI303LadderNode09', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(1, GOAL_Action, 8, , , , 'RoofAmbushBGrenade1', 'SignStAlFd0', false, , MOVE_JogAlert, , MOVE_JogAlert);
    WaitForGoal(1, GOAL_Action, );
    Goal_Set(2, GOAL_MoveAndAttack, 9, , 'PLAYER', 'PLAYER', 'RoofAmbushBNode01', , false, , MOVE_JogAlert, , MOVE_CrouchJog);
    Goal_Set(3, GOAL_MoveAndAttack, 9, , 'PLAYER', 'PLAYER', 'AI303LadderNode05', , false, , MOVE_JogAlert, , MOVE_CrouchJog);
    Goal_Set(1, GOAL_MoveAndAttack, 9, , , 'PLAYER', 'RoofAmbushBNode02', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Set(1, GOAL_Attack, 8, , , 'PLAYER', 'RoofAmbushBNode03', , false, , MOVE_JogAlert, , MOVE_JogAlert);
    Goal_Set(2, GOAL_Attack, 8, , , 'PLAYER', 'RoofAmbushBNode01', , false, , MOVE_CrouchJog, , MOVE_CrouchJog);
    Goal_Set(3, GOAL_Attack, 8, , , 'PLAYER', 'AI303LadderNode05', , false, , MOVE_JogAlert, , MOVE_CrouchJog);
    WaitForGoal(3, GOAL_MoveAndAttack, );
    DisableMessages(false, false);
    End();
FireLikeMad:
    Log("Fire Like Mad on the player");
    SetExclusivity(false);
    End();
}
