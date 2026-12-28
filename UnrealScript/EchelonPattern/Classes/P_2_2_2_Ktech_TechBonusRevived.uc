//=============================================================================
// P_2_2_2_Ktech_TechBonusRevived
//=============================================================================
class P_2_2_2_Ktech_TechBonusRevived extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////


// EVENTS //////////////////////////////////////////////////////////////////////

function EventCallBack(EAIEvent Event, Actor TriggerActor)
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


    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EMercenaryTechnician7')
            Characters[1] = P.controller;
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
RevivingTech:
    Log("RevivingTech");
    ResetNPC(1, true);
    ResetGoals(1);
    Goal_Set(1, GOAL_Action, 9, , , , , 'TalkDnAlBg0', false, , , , );
    WaitForGoal(1, GOAL_Action, );
    Goal_Default(1, GOAL_Wait, 9, , , , , 'TalkDnAlNt0', false, , , , );
    EchelonGameInfo(Level.Game).pPlayer.AchievementObj.UnlockAchievement(Achievement_Bronze_UnsungHero); // Joshua - Achievement support
    End();
}
