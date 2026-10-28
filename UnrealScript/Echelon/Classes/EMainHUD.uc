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
	local String	sMsg, sRows[3];
	local int		iLines, iFirst, iRows, i;
	local float		xLen, yLen, yPos;

	Canvas.Font = Canvas.SubtitleFont;
	Canvas.SetOrigin(20, 400);
	Canvas.SetPos(0, 0);
	Canvas.SetClip(600, 480);
	Canvas.TextSize("T", xLen, yLen);

	sMsg = EPlayerController(Owner).SubtitleString;
	iLines = Canvas.GetNbStringLines(sMsg, 1.0f);

	// Joshua - Only text longer than three rows pages, in three row chunks
	iFirst = 1;
	if (iLines > 3)
		iFirst += 3 * Min((iLines - 1) / 3, int(EPlayerController(Owner).SubtitleTimer / EPlayerController(Owner).SubtitleTotalTime * ((iLines + 2) / 3)));
	iRows = Min(3, iLines - iFirst + 1);

	for (i = 0; i < iRows; i++)
	{
		Canvas.SetPos(0, 0);
		sRows[i] = Canvas.GetStringAtPos(sMsg, iFirst + i, 1.0f);
	}

	for (i = 0; i < iRows; i++)
	{
		// Joshua - A third row hangs below 440 instead of pushing the block up out of the letterbox bar
		yPos = 440 - (Min(iRows, 2) - 1 - i) * yLen;

		// Joshua - Drop shadow so the text stays readable over bright backgrounds
		Canvas.DrawColor = Canvas.black;
		Canvas.SetPos(321, yPos + 1);
		Canvas.DrawTextAligned(sRows[i], TXT_CENTER);
		Canvas.DrawColor = Canvas.White;
		Canvas.SetPos(320, yPos);
		Canvas.DrawTextAligned(sRows[i], TXT_CENTER);
	}

	Canvas.SetOrigin(0, 0);
	Canvas.SetPos(0, 0);
	Canvas.SetClip(640, 480);
}

function ForceExitQuickInventory(); // Joshua - Implemented in EchelonMainHUD, needs to be called by EPlayerController
function QueueAchievementNotify(string Name); // Joshua - Implemented in EchelonMainHUD, needs to be called by EAchievement
function FadeToBlack(bool bFadeToBlack, optional float Duration); // Joshua - Implemented in EchelonMainHUD, needs to be called by EPattern