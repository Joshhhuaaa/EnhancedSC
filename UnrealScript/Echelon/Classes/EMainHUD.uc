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
	//Log("SAVESTATE" @ in_game_state_name @ in_game_hud_master);
}

final function name RestoreState()
{
	hud_master			= in_game_hud_master;
	in_game_hud_master	= None;
	//Log("RESTORESTATE" @ in_game_state_name @ hud_master);
	return in_game_state_name;
}

// Joshua - Ported from Korea version
event DrawSubtitle(ECanvas Canvas)
{
	local String	sMsg, sRows[3], sPages[8], sRest;
	local int		iLines, iFirst, iRows, i, iChars, iTotalChars, iPages, iPage;
	local float		xLen, yLen, yPos, fSpokenChars, fStarts[8], fTimer, fTotal, fBottom, fWidth;

	// Joshua - Wrap short of the item box, which moves toward the center as the screen narrows
	fWidth = 600;
	if (EPlayerController(Owner).SubtitleMaxX > 0)
		fWidth = FMin(fWidth, 2 * (EPlayerController(Owner).SubtitleMaxX - 4 - 320));

	Canvas.Font = Canvas.SubtitleFont;
	Canvas.SetOrigin(320 - fWidth / 2, 400);
	Canvas.SetPos(0, 0);
	Canvas.SetClip(fWidth, 480);
	Canvas.TextSize("T", xLen, yLen);

	// Joshua - | separates subtitle pages, |1| sets the next page to start
	// after 1 second, while || splits the remaining time based on text length.
	sRest = EPlayerController(Owner).SubtitleString;
	fTotal = EPlayerController(Owner).SubtitleTotalTime;
	while (true)
	{
		i = InStr(sRest, "|");
		if (i < 0 || iPages == 7)
			break;
		sPages[iPages] = Left(sRest, i);
		sRest = Mid(sRest, i + 1);
		i = InStr(sRest, "|");
		if (i < 0)
		{
			sRest = sPages[iPages] $ "|" $ sRest;
			break;
		}
		fStarts[iPages + 1] = -1.0;
		if (i > 0)
			fStarts[iPages + 1] = float(Left(sRest, i));
		sRest = Mid(sRest, i + 1);
		iPages++;
	}
	sPages[iPages] = sRest;
	iPages++;

	for (i = 0; i < iPages; i++)
		iTotalChars += Len(sPages[i]);
	for (i = 1; i < iPages; i++)
	{
		iChars += Len(sPages[i - 1]);
		if (fStarts[i] < 0.0)
			fStarts[i] = fTotal * iChars / Max(iTotalChars, 1);
	}

	fTimer = EPlayerController(Owner).SubtitleTimer;
	for (iPage = iPages - 1; iPage > 0; iPage--)
	{
		if (fTimer >= fStarts[iPage])
			break;
	}
	if (iPage + 1 < iPages)
		fTotal = fStarts[iPage + 1];
	fTotal = FMax(fTotal - fStarts[iPage], 0.1);
	fTimer -= fStarts[iPage];
	sMsg = sPages[iPage];

	iChars = 0;
	iTotalChars = 0;
	iLines = Canvas.GetNbStringLines(sMsg, 1.0f);

	// Joshua - Only text longer than three rows pages, in three row chunks timed by their share of the characters
	iFirst = 1;
	if (iLines > 3)
	{
		for (i = 1; i <= iLines; i++)
		{
			Canvas.SetPos(0, 0);
			iTotalChars += Len(Canvas.GetStringAtPos(sMsg, i, 1.0f));
		}
		fSpokenChars = iTotalChars * fTimer / fTotal;
		for (i = 1; i < iLines; i++)
		{
			Canvas.SetPos(0, 0);
			iChars += Len(Canvas.GetStringAtPos(sMsg, i, 1.0f));
			if (fSpokenChars < iChars)
				break;
		}
		iFirst = ((i - 1) / 3) * 3 + 1;
	}
	iRows = Min(3, iLines - iFirst + 1);

	for (i = 0; i < iRows; i++)
	{
		Canvas.SetPos(0, 0);
		sRows[i] = Canvas.GetStringAtPos(sMsg, iFirst + i, 1.0f);
	}

	// Joshua - A third row hangs below 440 instead of pushing the block up out of the letterbox bar,
	// but the whole block rises above the current goal box when one is shown
	fBottom = 440 + Max(iRows - 2, 0) * yLen;
	if (EPlayerController(Owner).SubtitleMaxY > 0)
		fBottom = FMin(fBottom, EPlayerController(Owner).SubtitleMaxY - yLen - 2);
	EPlayerController(Owner).SubtitleMaxY = 0;
	EPlayerController(Owner).SubtitleMaxX = 0;

	for (i = 0; i < iRows; i++)
	{
		yPos = fBottom - (iRows - 1 - i) * yLen;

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