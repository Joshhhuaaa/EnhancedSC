//=============================================================================
// P_1_6_1_1_ServerAccessed
//=============================================================================
class P_1_6_1_1_ServerAccessed extends EPattern;

// FLAGS ///////////////////////////////////////////////////////////////////////

var int HallLightA;
var int HallLightB;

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

    strOutput = strOutput @ "HallLightA =" @ HallLightA $ "LINE_BREAK" ;
    strOutput = strOutput @ "HallLightB =" @ HallLightB $ "LINE_BREAK" ;

    return strOutput;
}

function InitPattern()
{
    local Pawn P;

    Super.InitPattern();

    if (!bInit)
    {
        bInit = true;
        HallLightA = 1;
        HallLightB = 1;
    }
}

// PATTERN /////////////////////////////////////////////////////////////////////

state Pattern
{
Begin:
MilestoneServerAccessed:
    Log("MilestoneServerAccessed");
    CheckVariables(V1_6_1_1KolaCell(Level.VarObject).BigDoorInOpen, PEDOT_Equal, 1, 'ServerCarry');
    SendUnrealEvent('BigDoorsTest');
    SendUnrealEvent('InDoorLight');
    ChangeVariableValue(V1_6_1_1KolaCell(Level.VarObject).BigDoorInOpen, 1, PEDVMT_SetTo);
ServerCarry:
    Log("ServerCarry");
    CheckVariables(V1_6_1_1KolaCell(Level.VarObject).FirstLazer, PEDOT_Equal, 0, 'ServerCarryB');
    SendUnrealEvent('FirstLazerz');
    ChangeVariableValue(V1_6_1_1KolaCell(Level.VarObject).FirstLazer, 0, PEDVMT_SetTo);
ServerCarryB:
    Log("ServerCarryB");
    CheckVariables(V1_6_1_1KolaCell(Level.VarObject).PreServerLazer, PEDOT_Equal, 0, 'ServerCarryC');
    SendUnrealEvent('Vanish');
    ChangeVariableValue(V1_6_1_1KolaCell(Level.VarObject).PreServerLazer, 0, PEDVMT_SetTo);
ServerCarryC:
    Log("ServerCarryC");
    SendUnrealEvent('SaveVolOne');
    SendUnrealEvent('LambertCallVol');
    AddRecon(class 'EReconPicAlekseevich');
    AddRecon(class 'EReconFullTextAlek');
    GoalCompleted('Server');
    AddGoal('Retinal', "", 4, "", "P_1_6_1_1_ServerAccessed", "Goal_0001L", "Localization\\P_1_6_1_1KolaCell", "P_1_6_1_1_ServerAccessed", "Goal_0002L", "Localization\\P_1_6_1_1KolaCell");
    AddNote("", "P_1_6_1_1_ServerAccessed", "Note_0003L", "Localization\\P_1_6_1_1KolaCell");
    SendPatternEvent('GroupRadioFirst', 'Tel');
    SendPatternEvent('Flashers', 'LightsOff');
    SendPatternEvent('GroupLoneForSplit', 'Tel');
    SendPatternEvent('GroupBasementAmbush', 'Tel');
    SendPatternEvent('GroupExtincteur', 'Tel');
    SendPatternEvent('Lockerz', 'TelOut');
    SendPatternEvent('GroupAlek', 'HeadOnASpike');
    SendUnrealEvent('Vanish');
    Sleep(0.5);
    CheckVariables(HallLightA, PEDOT_Equal, 0, 'MakeLightAOn');
    CheckVariables(HallLightB, PEDOT_Equal, 0, 'MakeLightBOn');
    End();
HallLightA:
    Log("HallLightA");
    CheckVariables(HallLightA, PEDOT_Equal, 1, 'HallLightAOff');
HallLightAOn:
    Log("HallLightAOn");
    ChangeVariableValue(HallLightA, 1, PEDVMT_SetTo);
    End();
HallLightAOff:
    Log("HallLightAOff");
    ChangeVariableValue(HallLightA, 0, PEDVMT_SetTo);
    End();
HallLightB:
    Log("HallLightB");
    CheckVariables(HallLightB, PEDOT_Equal, 1, 'HallLightBOff');
HallLightBOn:
    Log("HallLightBOn");
    ChangeVariableValue(HallLightB, 1, PEDVMT_SetTo);
HallLightBOff:
    Log("HallLightBOff");
    ChangeVariableValue(HallLightB, 0, PEDVMT_SetTo);
    End();
MakeLightAOn:
    Log("MakeLightAOn");
    SendUnrealEvent('halllightswitchA');
    CheckVariables(HallLightB, PEDOT_Equal, 0, 'MakeLightBOn');
    End();
MakeLightBOn:
    Log("MakeLightBOn");
    SendUnrealEvent('halllightswitchB');
    End();
}
