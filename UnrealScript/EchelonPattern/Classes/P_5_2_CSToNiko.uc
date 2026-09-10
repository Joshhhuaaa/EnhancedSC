//=============================================================================
// P_5_2_CSToNiko
//=============================================================================
class P_5_2_CSToNiko extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int Done;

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

    strOutput = strOutput @ "Done =" @ Done $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    ForEach DynamicActors(class'Pawn', P)
    {
        if (P.name == 'EEliteForceCristavi6')
            Characters[1] = P.controller;
        if (P.name == 'ENikoladze0')
            Characters[2] = P.controller;
        if (P.name == 'EEliteForceCristavi5')
            Characters[3] = P.controller;
    }

    if (!bInit)
    {
        bInit = true;
        Done = 0;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
Milestone:
    Log("Milestone");
    CheckVariables(V5_1_2_PresidentialPalace(Level.VarObject).ArkObtained, PEDOT_Equal, 0, 'End');
    CheckVariables(Done, PEDOT_Equal, 1, 'End');
    ChangeVariableValue(Done, 1, PEDVMT_SetTo);
    DisableMessages(true, true);
    Goal_Set(1, GOAL_MoveTo, 9, , , , 'CSNodeOne', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(1, GOAL_Guard, 8, , , , 'CSNodeOne', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Set(2, GOAL_MoveTo, 9, , , , 'CSNodeThree', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Default(2, GOAL_Guard, 8, , , , 'CSNodeThree', , false, , MOVE_WalkNormal, , MOVE_WalkNormal);
    Goal_Set(3, GOAL_MoveTo, 9, , , , 'CSNodeTwo', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    Goal_Default(3, GOAL_Guard, 8, , , , 'CSNodeTwo', , false, , MOVE_WalkAlert, , MOVE_WalkAlert);
    CinCamera(0, 'CameraAOneP', 'CameraAOneF', );
    Sleep(9);
    CinCamera(1, , , );
    WaitForGoal(3, GOAL_MoveTo, );
    Teleport(1, 'TelPoint2');
    Teleport(2, 'NikoFakedDeath');
    Teleport(3, 'TelPointOne');
End:
    End();
}
