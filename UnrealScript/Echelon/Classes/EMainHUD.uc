/******************************************************************************

 Class:         EMainHUD

 Description:   -


 Reference:     -

******************************************************************************/
class EMainHUD extends HUD native;

/*-----------------------------------------------------------------------------
                                 E X E C ' S
-----------------------------------------------------------------------------*/
#exec OBJ LOAD FILE=..\textures\HUD.utx PACKAGE=HUD
#exec OBJ LOAD FILE=..\textures\MAPS.utx PACKAGE=MAPS

/*-----------------------------------------------------------------------------
                         M E M B E R   V A R I A B L E S
-----------------------------------------------------------------------------*/
var ECommunicationBox	CommunicationBox;       // Cannot move cause referenced directly in script
                                                // Could move if used virtual Get/Set Function
                                                // BUT class ECommunicationBox definition needs to stay in Echelon Package

var EGameplayObject		hud_master;             // Cannot move cause referenced directly in script;
                                                // Could move if used virtual Get/Set Function

var ETimer              TimerView;

// Because EPattern automatically change the state of the hud, we need to backup ans restore certain things to be sure
// there's no mess when coming back into in-game state
var name				in_game_state_name;
var EGameplayObject		in_game_hud_master;
var bool                bShowCtrl; // Display controller help splash


/*-----------------------------------------------------------------------------
                              M E T H O D S
-----------------------------------------------------------------------------*/
// "Pure virtual" functions of "abstract" class
function SetRenderState(ECanvas Canvas);
event SetInitialState();
event UpdateProfile();
event LoadProfile(String PlayerName);
event SaveTInfo(int tab);
event LoadTInfo(int tab);

/*-----------------------------------------------------------------------------
 Function :     PostBeginPlay

 Description :  -
-----------------------------------------------------------------------------*/
function PostBeginPlay()
{
	CommunicationBox		= spawn(class'ECommunicationBox', self);

	Super.PostBeginPlay();
}

function Slave(EGameplayObject NewMaster)
{
	hud_master = NewMaster;
	GotoState('s_Slavery');
}

function NormalView()
{
	// Joshua - If normal view is called during a cinematic, go to s_Cinematic instead
	if (EPlayerController(Owner).bInCinematic)
		GotoState('s_Cinematic');
	else
		GotoState('MainHUD');
}

//------------------------------------------------------------------------
// Description
//		FullInventory in any state will get in .. in s_GameMenu, will get out. Look for oeverride and Ignores.
//------------------------------------------------------------------------
function FullInventory()
{
	return;
	/*
	// Don't process the START button if we are displaying controller help splash
	if ((!bShowCtrl) && (EPlayerController(Owner).EPawn.Health > 0) && (!IsGameOver()))
	{
		// Joshua - Blocking Xbox pause menu if on keyboard
		if (!EPlayerController(Owner).eGame.bUseController)
		{
			return;
		}

		EPlayerController(Owner).bStopRenderWorld = true;
		PauseSound();
		SaveState();
		GotoState('s_GameMenu');
    }
	*/
}

function SaveState()
{
	in_game_state_name	= GetStateName();
	in_game_hud_master	= hud_master;
	//Log("SAVESTATE"@in_game_state_name@in_game_hud_master);
}

final function name RestoreState()
{
	hud_master			= in_game_hud_master;
	in_game_hud_master	= None;
	//Log("RESTORESTATE"@in_game_state_name@hud_master);
	return in_game_state_name;
}

// Joshua - Ported from Korea version
event DrawSubtitle(ECanvas Canvas)
{
	local String	sTempMsg;
	local int		iCurrentLine,iLines;
	local float		fTimePerLine;

	Canvas.Font = Canvas.SubtitleFont;
	Canvas.DrawColor = Canvas.White; //TextGreen;
	Canvas.SetOrigin(80, 400);
	Canvas.SetPos(0, 0);
	Canvas.SetClip(480, 480);

	iLines = Canvas.GetNbStringLines(EPlayerController(Owner).SubtitleString, 1.0f);
	fTimePerLine = EPlayerController(Owner).SubtitleTotalTime / iLines;
	iCurrentLine = EPlayerController(Owner).SubtitleTimer / fTimePerLine + 1;

	sTempMsg = Canvas.GetStringAtPos(EPlayerController(Owner).SubtitleString, iCurrentLine, 1.0f);

	//Canvas.SetPos( 320, 400 );
	Canvas.SetPos( 320, 440 );

	Canvas.DrawTextAligned( sTempMsg,TXT_CENTER );

	//log("iLines=" $ iLines $ " iCurrentLine=" $ iCurrentLine);
	//log("SubTitileTotoalTime=" $ EPlayerController(Owner).SubtitleTotalTime $ " SubtitleTimer=" $ EPlayerController(Owner).SubtitleTimer);

	Canvas.SetOrigin(0, 0);
	Canvas.SetPos(0, 0);
	Canvas.SetClip(640, 480);
}

function ForceExitQuickInventory(); // Joshua - Implemented in EchelonMainHUD, needs to be called by EPlayerController
function QueueAchievementNotify(string Name); // Joshua - Implemented in EchelonMainHUD, needs to be called by EAchievement
function FadeToBlack(bool bFadeToBlack, optional float Duration); // Joshua - Implemented in EchelonMainHUD, needs to be called by EPattern