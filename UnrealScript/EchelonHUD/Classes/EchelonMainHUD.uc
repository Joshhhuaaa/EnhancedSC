/******************************************************************************

 Class:         EchelonMainHUD

 Description:   EMainHUD interface implementation
                Separates the rendering stuff from Echelon Package


 Reference:     -

******************************************************************************/
class EchelonMainHUD extends EMainHUD
	config(Enhanced) // Joshua - Class, configurable in Enhanced config
	native;

/*-----------------------------------------------------------------------------
                                 E X E C ' S
-----------------------------------------------------------------------------*/
#exec OBJ LOAD FILE=..\textures\HUD.utx PACKAGE=HUD
#exec OBJ LOAD FILE=..\textures\MAPS.utx PACKAGE=MAPS
#exec OBJ LOAD FILE=..\Sounds\CommonMusic.uax

/*-----------------------------------------------------------------------------
                      T Y P E   D E F I N I T I O N S
-----------------------------------------------------------------------------*/

// LifeBar //
// (Yanick Mimee) June-27-2002
const   LIFEBAR_WIDTH        = 17;
const   LIFEBAR_HEIGHT       = 194;
const   INTER_OFFSET_X       = 50;
const   INTER_OFFSET_Y       = 10;
const   INTER_OPT_BOX_OFFSET_Y = 35;
const   MAX_INTER_NAME_LENGHT = 20;


//////////////////////////////
// Computer interface
//////////////////////////////
const SCREEN_WIDTH    = 640;
const SCREEN_HEIGHT   = 480;
const COMPUTER_WIDTH  = 510;
const COMPUTER_HEIGHT = 410;

const COMPUTER_X       = 65;
const COMPUTER_Y       = 35;

var float TimeElapsed;
var bool bIncreaseColor;
var int tmpColor;
const MAX_COLOR = 90;

// Interact icons //
const SPACE_BETWEEN_ICONS     = 5;

// Error msg box
const ERROR_BOX_WIDTH = 250;
const SPACING_ERROR_BOX = 50;

/*-----------------------------------------------------------------------------
                          M E M B E R   V A R I A B L E S
-----------------------------------------------------------------------------*/
// Menu //
var EQInvHUD			QuickInvAndCurrentItems;
var EMainMenuHUD        MainMenuHUD;
var EGameMenuHUD		GameMenuHUD;


var int					TimerCounter;
var int					OldTimeCounter;

var EPlayerController	Epc;

var	EchelonGameInfo	    eGame;
var EchelonLevelInfo    eLevel;

var bool bDrawMainHUD;          // Used in configuration menu to draw HUD //
var bool bErrorFound;
var bool bRestoreState;

var bool bStockInMemory;

//var bool bSubMap;
//var bool bDisplaySplash;

//=============================================================================
// Enhanced Variables
// Joshua - This is a native class. New variables must be added only after all original ones have been declared.
// Do NOT add variables if this class is inherited by another native class, it will shift memory and cause issues!
//=============================================================================
var bool bPreserveHudMaster; // Joshua - Workaround to preserve crosshair during inventory transition
var EPlayerStatsHUD     PlayerStatsHUD; // Joshua - Player statistics display

// Joshua - New HUD toggles
var(Enhanced) config bool bShowLifeBar;
var(Enhanced) config bool bShowInteractionBox;
var(Enhanced) config bool bShowCommunicationBox;
var(Enhanced) config bool bShowTimer;
var(Enhanced) config bool bLetterBoxCinematics;

// Joshua - Screen fade to black (backport of SCCT/SCDA FadeToBlack for scripted sequences)
var float ScreenFadeAlpha;     // Current black overlay alpha (0-255)
var float ScreenFadeElapsed;   // Seconds elapsed into the current fade (accumulated in Tick)
var float ScreenFadeDuration;  // Fade length in seconds
var bool  bScreenFadeToBlack;  // true = fading to black, false = fading back to clear
var bool  bScreenFadeActive;   // A fade is currently animating

// Joshua - PS2 HUD
const   PS2_LIFEBAR_WIDTH       = 18;
const   PS2_LIFEBAR_HEIGHT      = 212;
const   PS2_INTER_BOX_WIDTH     = 214;
const   PS2_INTER_BOX_HEIGHT    = 40;
const   PS2_LIFEBAR_EFFECT_LENGTH = 40;
const   PS2_LIFEBAR_EFFECT_RATE = 30.0; // Joshua - PS2 counted the damage flash in frames (30 fps)

var int          PS2LastHealth;
var array<float> PS2LifeBarEffectState;
var array<int>   PS2LifeBarEffectStart;
var array<int>   PS2LifeBarEffectLength;

exec function SaveEnhancedOptions()
{
	SaveConfig("Enhanced");
}

native(1757) final function CheckError(ECanvas Canvas, bool bGameWasPause);

//native(1740) final function BeginState_s_LoadingScreen();
//native(1741) final function PostRender_s_LoadingScreen(ECanvas Canvas);
//native(1742) final function bool KeyEvent_s_LoadingScreen(string Key, EInputAction Action, FLOAT Delta);

/*-----------------------------------------------------------------------------
                                M E T H O D S
-----------------------------------------------------------------------------*/
event UpdateProfile()
{
	//MainMenuHUD.UpdateProfile();
}

event LoadProfile(String PlayerName)
{
	//MainMenuHUD.LoadProfile(PlayerName);
}

event SaveTInfo(int tab)
{
	//MainMenuHUD.SaveTInfo(tab);
}

event LoadTInfo(int tab)
{
	//MainMenuHUD.LoadTInfo(tab);
}

event SetPause(bool bSet)
{
	Epc.SetPause(bSet);
}

event StopRender(bool bSet)
{
	Epc.bStopRenderWorld = bSet;
}

/*-----------------------------------------------------------------------------
 Function:      GotoStateSafe

 Description:   To be able to switch state in c++
-----------------------------------------------------------------------------*/
event GotoStateSafe(name State)
{
	GotoState(State);
}

/*-----------------------------------------------------------------------------
 Function:      PostBeginPlay

 Description:   -
-----------------------------------------------------------------------------*/
function PostBeginPlay()
{
	Epc = EPlayerController(Owner);
	if (Epc == None)
		Log("ERROR: invalid PlayerController for EchelonMainHud");

    QuickInvAndCurrentItems 	= spawn(class'EQInvHUD', self);
    GameMenuHUD             	= spawn(class'EGameMenuHUD', self);
    PlayerStatsHUD         		= spawn(class'EPlayerStatsHUD', self); // Joshua - Player statistics screen

/*
    MainMenuHUD            		= spawn(class'EMainMenuHUD', self);

	// (Yanick Mimee) June-13-2002
	// Var initialization
	GameMenuHUD.TitleSectionInv = -1;
	GameMenuHUD.TitleSectionMainMenu = -1;
	GameMenuHUD.InvMenuDepth    = 0;
    GameMenuHUD.ItemPos         = -1;
    GameMenuHUD.CurrentCategory = CAT_NONE;


	if (!EchelonGameInfo(Level.Game).bDemoMode)
	{
		GameMenuHUD.nLastMenuPage = 's_Inventory';
	}
	else
	{
		GameMenuHUD.nLastMenuPage = 's_GameInfo';
	}

	// (Yanick Mimee) June-13-2002
	GameMenuHUD.TitleSectionGameInfo  = -1;

	// (Yanick Mimee) June-13-2002
	GameMenuHUD.bGadgetVideoIsPlaying = false;
	GameMenuHUD.ReconDescScrollPos = 0;

	GameMenuHUD.iIndexReconScroll = 0;
	GameMenuHUD.iIndexCurRoom = 0;
	GameMenuHUD.iIndexRecon = 0;

	GameMenuHUD.bScrollUp   = true; // update the text the first time through
	GameMenuHUD.bScrollDown = false; // update the text the first time through

	GameMenuHUD.iStartPos = 0;
	GameMenuHUD.iOldStartPos = 0;
	GameMenuHUD.iEndPos = 0;
	GameMenuHUD.iOldEndPos = 0;
	GameMenuHUD.bReconSelected = false;

	GameMenuHUD.bGameIsFinished = false;

	MainMenuHUD.bInactVideoPlaying = false;
*/
	// Testing recons system
	/*
	Epc.AddRecon(class'EReconMapMinistry');
	Epc.AddRecon(class'EReconMapKalinatek');
	Epc.AddRecon(class'EReconMapTibilisi');
	Epc.AddRecon(class'EReconMapCIA1');
	Epc.AddRecon(class'EReconMapCIA2');
	Epc.AddRecon(class'EReconMap4_1');
	Epc.AddRecon(class'EReconMap3_2Cooling');


	Epc.AddRecon(class'EReconPicGrinko');
	Epc.AddRecon(class'EReconPicMasse');
	Epc.AddRecon(class'EReconPicJackBaxter');
	Epc.AddRecon(class'EReconPicMitDoughert');
	Epc.AddRecon(class'EReconPicAlekseevich');
	Epc.AddRecon(class'EReconPicCritavi');

	Epc.AddRecon(class'EReconFullText3_2AF_A');
	Epc.AddRecon(class'EReconFullText3_2AF_B');
	Epc.AddRecon(class'EReconFullText5_1AF_A');
	Epc.AddRecon(class'EReconFullText5_1AF_B');
	Epc.AddRecon(class'EReconFullTextGugen');
	Epc.AddRecon(class'EReconFullTextBlaust');
	Epc.AddRecon(class'EReconFullTextMasse');
	Epc.AddRecon(class'EReconFullTextMadison');
	Epc.AddRecon(class'EReconFullTextJackBaxter');
	Epc.AddRecon(class'EReconFullTextMitDoughert');
	Epc.AddRecon(class'EReconFullTextCall911');
	Epc.AddRecon(class'EReconFullTextGrinko');
	Epc.AddRecon(class'EReconFullTextUSAF');
	Epc.AddRecon(class'EReconFullTextAlek');
	Epc.AddRecon(class'EReconFullTextMissileDesc');
	Epc.AddRecon(class'EReconFullProgDesc');

	Epc.AddRecon(class'EReconInfWaterValve');
	Epc.AddRecon(class'EReconInfCrudeOilCircuit');
	Epc.AddRecon(class'EReconInfCrudeOilRegulator');
	Epc.AddRecon(class'EReconInfPetrolRes');
	*/

	bErrorFound = false;


    eGame  = EchelonGameInfo(Level.Game);
    eLevel = EchelonLevelInfo(Level);

    Super.PostBeginPlay();

	/*
	if (Level.bIsStartMenu)
	{
		if (Epc.iErrorMsg == -3)
		{
			Epc.iErrorMsg = -2;
		}
        GotoState('s_MainMenu');
	}
	else
	{
		Epc.iErrorMsg = 0;
	*/
        GotoState('MainHUD');
		//GotoState('s_LoadingScreen');
	//}
}

//------------------------------------------------------------------------
// Description
//
//------------------------------------------------------------------------
function bool KeyEvent(string Key, EInputAction Action, FLOAT Delta);

//clauzon 9/11/2002 To change key mapping in Menus
function RealKeyEvent(string RealKeyValue, EInputAction Action, FLOAT Delta)
{
	//log("RealKeyEvent received in EchelonMainHUD " $ RealKeyValue);

	//To receive the message in the various Huds just pass the message
	//to the MainMenuHUD or	GameMenuHUD classes as necessary.
	//GameMenuHUD.RealKeyEvent(RealKeyValue, Action, Delta);
}

function DrawSaveLoadBox(ECanvas Canvas)
{
	if (Epc.bSavingTraining)
	{
		if (Epc.bAutoSaveLoad)
		{
			if (Epc.bCheckpoint)
			{
				DrawErrorMsgBox(Canvas, Localize("Common", "Checkpoint", "Localization\\Enhanced"));
			}
			else
				DrawErrorMsgBox(Canvas, Localize("HUD", "AUTOSAVING", "Localization\\HUD"));
		}
		else
			DrawErrorMsgBox(Canvas, Localize("HUD", "QUICKSAVING", "Localization\\HUD"));
	}

	if (Epc.bLoadingTraining)
	{
		if (Epc.bAutoSaveLoad)
			DrawErrorMsgBox(Canvas, Localize("HUD", "AUTOLOADING", "Localization\\HUD"));
		else if (GameMenuHud.GetStateName() == 's_MissionFailed') // Joshua - Load last save from mission failed
			DrawErrorMsgBox(Canvas, Localize("HUD", "LOADING", "Localization\\HUD"));
		else
			DrawErrorMsgBox(Canvas, Localize("HUD", "QUICKLOADING", "Localization\\HUD"));
	}
}

/*-----------------------------------------------------------------------------
 Function:      DrawDebugModeIndicator

 Description:   Joshua - Displays an indicator that Debug Mode is enabled.
-----------------------------------------------------------------------------*/
function DrawDebugModeIndicator(ECanvas Canvas)
{
    local float xLen, yLen;

    if (Epc != None && Epc.bDebugMode)
    {
        Canvas.Font = Canvas.ETextFont;
        Canvas.TextSize("Debug Mode", xLen, yLen);
        Canvas.SetDrawColor(0, 255, 0, 255);
        Canvas.Style = ERenderStyle.STY_Normal;
		Canvas.SetPos(eGame.HUD_OFFSET_X + 16, 480 - eGame.HUD_OFFSET_Y - yLen - 60);
        Canvas.DrawText("Debug Mode");
    }
}

/*-----------------------------------------------------------------------------
 Function:      DrawDebugInfo

 Description:   -
-----------------------------------------------------------------------------*/
function DrawDebugInfo(ECanvas Canvas)
{
	local float YL, YPos; // Joshua - Temporary PlayerStats debug

	if (Epc.bDebugInput)
	{
		Canvas.Font = Font'SmallFont';
		Canvas.SetPos(0, 0);
		YPos = 0.0;

		// Joshua - Refactored for clearer formatting
		Epc.ShowDebugInput(Canvas, YL, YPos);
	}

	if (Epc.bDebugStealth)
	{
		if (Epc.ePawn != None)
		{
			Epc.ePawn.show_lighting_debug_info(Canvas);
		}
	}

	// Joshua - Temporary PlayerStats debug
	if (Epc.bDebugStats)
	{
		Canvas.Font = Font'SmallFont';
		Canvas.SetPos(0, 0);
		YPos = 0.0;

		Epc.ShowDebugStats(Canvas, YL, YPos);
	}

	// Joshua - View pattern variables with command for debugging
	if (Epc.bShowPatternStats)
	{
		Canvas.Font = Font'SmallFont';
		Canvas.SetPos(0, 0);
		YPos = 0.0;

		Epc.ShowDebugPattern(Canvas, YL, YPos);
	}
}

/*-----------------------------------------------------------------------------
 Function:      DrawLifeBar

 Description:   -
-----------------------------------------------------------------------------*/
function DrawLifeBar(ECanvas Canvas)
{
	local int LifeBarSize, xPos, yPos;
	local color Green;

	// Joshua - PS2 HUD
	if (Epc.bPS2HUD)
	{
		DrawLifeBarPS2(Canvas);
		return;
	}

	// Joshua - Optional horizontal health bar
	if (Epc.bHorizontalLifeBar)
	{
		DrawLifeBarHorizontal(Canvas);
		return;
	}

	Green.R = 98;
	Green.G = 113;
	Green.B = 79;
	Green.A = 255;

    xPos = 640 - eGame.HUD_OFFSET_X - LIFEBAR_WIDTH;
    yPos = eGame.HUD_OFFSET_Y;

    Canvas.SetDrawColor(128, 128, 128);

	Canvas.Style = ERenderStyle.STY_Alpha;
    // TOP LEFT CORNER //
    Canvas.SetPos(xPos, yPos);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin2, 8, 4, 8, 4, -8, -4);

    // BOTTOM LEFT CORNER //
    Canvas.SetPos(xPos, yPos + LIFEBAR_HEIGHT - 7);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin1, 8, 7, 0, 0, 8, 7);

    // TOP RIGHT CORNER //
    Canvas.SetPos(xPos + LIFEBAR_WIDTH - 8, yPos);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin2, 8, 4, 0, 4, 8, -4);

    // BOTTOM RIGHT CORNER //
    Canvas.SetPos(xPos + LIFEBAR_WIDTH - 8, yPos + LIFEBAR_HEIGHT - 7);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin1, 8, 7, 8, 0, -8, 7);

    // LEFT BORDER //
    Canvas.SetPos(xPos, yPos + 4);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_v, 5, LIFEBAR_HEIGHT - 11, 0, 0, 5, 1);

    // RIGHT //
    Canvas.SetPos(xPos + LIFEBAR_WIDTH - 5, yPos + 4);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_v, 5, LIFEBAR_HEIGHT - 11, 5, 0, -5, 1);

    // TOP //
    //Canvas.SetPos(xPos + 8, yPos);
    //eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_h2, LIFEBAR_WIDTH - 16, 4, 0, 0, 1, 4);
	// Joshua - Fixed life bar gap
	Canvas.SetPos(xPos + 8, yPos + 4);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_h2, LIFEBAR_WIDTH - 16, -4, 0, 0, 1, 4);

    // BOTTOM//
    Canvas.SetPos(xPos + 8, yPos + LIFEBAR_HEIGHT - 6);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_h, LIFEBAR_WIDTH - 16, 6, 0, 0, 1, 6);
	Canvas.Style = ERenderStyle.STY_Normal;

    // BACKGROUND //
	Canvas.SetPos(xPos + 5, yPos + 4);
	Canvas.DrawColor = Canvas.black;
	Canvas.DrawColor.A = 40;
	Canvas.Style = ERenderStyle.STY_Alpha;
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.lf_niv_plein, 8, LIFEBAR_HEIGHT - 10, 0, 0, 7, 1);


    // LIFE //
    if (Epc.Pawn != None && Epc.ePawn.Health > 0.0f)
    {
		// (Yanick Mimee) June-27-2002
		Canvas.SetDrawColor(128, 128 + (127 * (1 - (float(Epc.ePawn.Health) / Epc.ePawn.InitialHealth))), 128, 255);
		Canvas.Style = ERenderStyle.STY_Normal;
		// Joshua - Fixed life bar size to fit the vertically better
		//LifeBarSize = (LIFEBAR_HEIGHT - 10) * (float(Epc.ePawn.Health) / Epc.ePawn.InitialHealth);
		LifeBarSize = (LIFEBAR_HEIGHT - 8) * (float(Epc.ePawn.Health) / Epc.ePawn.InitialHealth);
        //Canvas.SetPos(xPos + 4, yPos + LIFEBAR_HEIGHT - LifeBarSize - 7);
		Canvas.SetPos(xPos + 4, yPos + LIFEBAR_HEIGHT - LifeBarSize - 5);
        eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.lf_niv_plein, 8, LifeBarSize, 0, 0, 7, 1);
	}
}

/*-----------------------------------------------------------------------------
 Function:      DrawLifeBarHorizontal

 Description:   Horizontal life bar similar to early Splinter Cell builds
-----------------------------------------------------------------------------*/
function DrawLifeBarHorizontal(ECanvas Canvas)
{
	local int LifeBarSize, xPos, yPos;
	local int HOR_WIDTH, HOR_HEIGHT;
	local float xLen, yLen;

	Canvas.Font = Canvas.ETextFont;
	Canvas.TextSize("T", xLen, yLen);

	// Joshua - When using the Xbox/GameCube font, set horizontal life bar width to match the interaction box width
	if (Epc.eGame.FontType == Font_Xbox || Epc.eGame.FontType == Font_GameCube)
		HOR_WIDTH = xLen * MAX_INTER_NAME_LENGHT + 3 + 3;
	else
		HOR_WIDTH = LIFEBAR_HEIGHT;
	HOR_HEIGHT = LIFEBAR_WIDTH;

	xPos = 640 - eGame.HUD_OFFSET_X - HOR_WIDTH;
	yPos = eGame.HUD_OFFSET_Y;

	Canvas.SetDrawColor(128, 128, 128);
	Canvas.Style = ERenderStyle.STY_Alpha;

	Canvas.SetPos(xPos + HOR_WIDTH - 4, yPos);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin2_hor, 4, 8, 4, 8, -4, -8);

	Canvas.SetPos(xPos, yPos);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin1_hor, 7, 8, 0, 0, 7, 8);

	Canvas.SetPos(xPos + HOR_WIDTH - 4, yPos + HOR_HEIGHT - 8);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin2_hor, 4, 8, 4, 0, -4, 8);

	Canvas.SetPos(xPos, yPos + HOR_HEIGHT - 8);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin1_hor, 7, 8, 0, 8, 7, -8);

	Canvas.SetPos(xPos + 7, yPos);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_v_hor, HOR_WIDTH - 11, 5, 0, 0, 1, 5);

	Canvas.SetPos(xPos + 7, yPos + HOR_HEIGHT - 5);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_v_hor, HOR_WIDTH - 11, 5, 0, 5, 1, -5);

	Canvas.SetPos(xPos, yPos + 8);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_h_hor, 6, HOR_HEIGHT - 16, 0, 0, 6, 1);

	Canvas.SetPos(xPos + HOR_WIDTH - 4, yPos + 8);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_h2_hor, 4, HOR_HEIGHT - 16, 4, 0, -4, 1);
	Canvas.Style = ERenderStyle.STY_Normal;

	// BACKGROUND //
	Canvas.SetPos(xPos + 4, yPos + 5);
	Canvas.DrawColor = Canvas.black;
	Canvas.DrawColor.A = 40;
	Canvas.Style = ERenderStyle.STY_Alpha;
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.lf_niv_plein_hor, HOR_WIDTH - 8, 8, 0, 0, 1, 7);

	// LIFE //
	if (Epc.Pawn != None && Epc.ePawn.Health > 0.0f)
	{
		// (Yanick Mimee) June-27-2002
		Canvas.SetDrawColor(128, 128 + (127 * (1 - (float(Epc.ePawn.Health) / Epc.ePawn.InitialHealth))), 128, 255);
		Canvas.Style = ERenderStyle.STY_Normal;
		// Health fills from right to left (left is max health)
		LifeBarSize = (HOR_WIDTH - 8) * (float(Epc.ePawn.Health) / Epc.ePawn.InitialHealth);
		Canvas.SetPos(xPos + 5, yPos + 4);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.lf_niv_plein_hor, LifeBarSize, 8, 0, 0, 1, 7);
	}
}

/*-----------------------------------------------------------------------------
 Function:      DrawLifeBarPS2

 Description:   Joshua - Life bar from the PS2 version
-----------------------------------------------------------------------------*/
function DrawLifeBarPS2(ECanvas Canvas)
{
	local int LifeBarSize, xPos, yPos, yEffect, i;

	if (Epc.bHorizontalLifeBar)
	{
		DrawLifeBarHorizontalPS2(Canvas);
		return;
	}

	xPos = 640 - eGame.HUD_OFFSET_X - PS2_LIFEBAR_WIDTH;
	yPos = eGame.HUD_OFFSET_Y;

	Canvas.SetDrawColor(128, 128, 128);
	Canvas.Style = ERenderStyle.STY_Alpha;
	Canvas.SetPos(xPos, yPos);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.lifebar_PS2, PS2_LIFEBAR_WIDTH, PS2_LIFEBAR_HEIGHT, 0, 0, PS2_LIFEBAR_WIDTH, PS2_LIFEBAR_HEIGHT);

	if (Epc.Pawn != None && Epc.ePawn.Health > 0)
	{
		UpdateLifeBarEffectPS2();

		Canvas.SetDrawColor(128, 128, 128);
		Canvas.Style = ERenderStyle.STY_Normal;
		for (i = 0; i < PS2LifeBarEffectState.Length; i++)
		{
			yEffect = yPos + PS2_LIFEBAR_HEIGHT - PS2LifeBarEffectStart[i] - 6;
			if (PS2LifeBarEffectState[i] < PS2_LIFEBAR_EFFECT_LENGTH / 2)
			{
				Canvas.SetPos(xPos + 5, yEffect + 2);
				Canvas.DrawColor.A = 255 - 255 * PS2LifeBarEffectState[i] / (PS2_LIFEBAR_EFFECT_LENGTH / 2);
				eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.lf_niv_plein_PS2, 8, PS2LifeBarEffectLength[i] - 2, 0, 4, 8, 5);
				Canvas.DrawColor.A = 255;
			}
			else
				Canvas.DrawColor.A = 255 - 255 * (PS2LifeBarEffectState[i] - PS2_LIFEBAR_EFFECT_LENGTH / 2) / PS2_LIFEBAR_EFFECT_LENGTH;

			Canvas.SetPos(xPos + 5, yEffect);
			eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.lf_niv_plein_PS2, 8, 2, 0, 0, 8, 1);
		}

		LifeBarSize = (PS2_LIFEBAR_HEIGHT - 12) * (float(Epc.ePawn.Health) / Epc.ePawn.InitialHealth);
		Canvas.DrawColor.A = 255;
		Canvas.SetPos(xPos + 5, yPos + PS2_LIFEBAR_HEIGHT - LifeBarSize - 6);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.lf_niv_plein_PS2, 8, LifeBarSize, 0, 0, 8, 1);
	}
}

/*-----------------------------------------------------------------------------
 Function:      DrawLifeBarHorizontalPS2

 Description:   Joshua - PS2 life bar laid on its side, filling from the left
-----------------------------------------------------------------------------*/
function DrawLifeBarHorizontalPS2(ECanvas Canvas)
{
	local int LifeBarSize, xPos, yPos, xEnd, x0, x1, i, k;

	xPos = 640 - eGame.HUD_OFFSET_X - PS2_LIFEBAR_HEIGHT;
	yPos = eGame.HUD_OFFSET_Y;

	// Joshua - The first 9 columns of the rotated entry are the unused bottom rows of the vertical one
	Canvas.SetDrawColor(128, 128, 128);
	Canvas.Style = ERenderStyle.STY_Alpha;
	Canvas.SetPos(xPos, yPos);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.lifebar_hor_PS2, PS2_LIFEBAR_HEIGHT, PS2_LIFEBAR_WIDTH, 9, 0, PS2_LIFEBAR_HEIGHT, PS2_LIFEBAR_WIDTH);

	if (Epc.Pawn != None && Epc.ePawn.Health > 0)
	{
		UpdateLifeBarEffectPS2();

		Canvas.SetDrawColor(128, 128, 128);
		Canvas.Style = ERenderStyle.STY_Normal;
		for (i = 0; i < PS2LifeBarEffectState.Length; i++)
		{
			xEnd = xPos + 6 + PS2LifeBarEffectStart[i];
			if (PS2LifeBarEffectState[i] < PS2_LIFEBAR_EFFECT_LENGTH / 2)
			{
				Canvas.DrawColor.A = 255 - 255 * PS2LifeBarEffectState[i] / (PS2_LIFEBAR_EFFECT_LENGTH / 2);
				// Joshua - The vertical flash fades through fill rows 8 to 4 along its length, so step through them in five bands
				for (k = 0; k < 5; k++)
				{
					x0 = xEnd - PS2LifeBarEffectLength[i] + (PS2LifeBarEffectLength[i] - 2) * k / 5;
					x1 = xEnd - PS2LifeBarEffectLength[i] + (PS2LifeBarEffectLength[i] - 2) * (k + 1) / 5;
					DrawFillHorizontalPS2(Canvas, x0, yPos + 5, x1 - x0, 8 - k);
				}
				Canvas.DrawColor.A = 255;
			}
			else
				Canvas.DrawColor.A = 255 - 255 * (PS2LifeBarEffectState[i] - PS2_LIFEBAR_EFFECT_LENGTH / 2) / PS2_LIFEBAR_EFFECT_LENGTH;

			DrawFillHorizontalPS2(Canvas, xEnd - 2, yPos + 5, 2, 0);
		}

		LifeBarSize = (PS2_LIFEBAR_HEIGHT - 12) * (float(Epc.ePawn.Health) / Epc.ePawn.InitialHealth);
		Canvas.DrawColor.A = 255;
		DrawFillHorizontalPS2(Canvas, xPos + 6, yPos + 5, LifeBarSize, 0);
	}
}

// Joshua - The fill's shading runs across its 8 columns, so lay it on its side one texel row at a time
function DrawFillHorizontalPS2(ECanvas Canvas, int xPos, int yPos, int Length, int V)
{
	local int i;

	if (Length <= 0)
		return;

	for (i = 0; i < 8; i++)
	{
		Canvas.SetPos(xPos, yPos + i);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.lf_niv_plein_PS2, Length, 1, i, V, 1, 1);
	}
}

// Joshua - PS2 flagged hits from its own player controller, detect the health drop instead.
// Start and length are measured along the bar so either orientation can draw the flash.
function UpdateLifeBarEffectPS2()
{
	local int i;

	if (Epc.ePawn.Health < PS2LastHealth)
	{
		i = PS2LifeBarEffectState.Length;
		PS2LifeBarEffectState[i] = 0;
		PS2LifeBarEffectStart[i] = PS2LastHealth * (PS2_LIFEBAR_HEIGHT - 12) / Epc.ePawn.InitialHealth;
		PS2LifeBarEffectLength[i] = (PS2LastHealth - Epc.ePawn.Health) * (PS2_LIFEBAR_HEIGHT - 12) / Epc.ePawn.InitialHealth;
	}
	PS2LastHealth = Epc.ePawn.Health;
}

// Joshua - Ages the PS2 life bar damage flashes and drops the finished ones
function TickLifeBarEffectPS2(float DeltaTime)
{
	local int i;

	for (i = PS2LifeBarEffectState.Length - 1; i >= 0; i--)
	{
		if (PS2LifeBarEffectState[i] < PS2_LIFEBAR_EFFECT_LENGTH)
			PS2LifeBarEffectState[i] += DeltaTime * PS2_LIFEBAR_EFFECT_RATE;
		else
		{
			PS2LifeBarEffectState.Remove(i, 1);
			PS2LifeBarEffectStart.Remove(i, 1);
			PS2LifeBarEffectLength.Remove(i, 1);
		}
	}
}

/*-----------------------------------------------------------------------------
 Function:      DisplayInteractBox

 Description:   -
-----------------------------------------------------------------------------*/
function DisplayInteractBox(ECanvas Canvas, int iNbrOfInter, int iCurrentInter)
{
    local int xPos, yPos, INTER_BOX_WIDTH, INTER_BOX_HEIGHT, INTER_OPT_BOX_HEIGHT, INTER_OPT_BOX_WIDTH;
	local float xLen, yLen;
    local EInteractObject	IO;


	Canvas.Font = Canvas.ETextFont;
    Canvas.SetDrawColor(128, 128, 128);
    Canvas.TextSize("T", xLen, yLen);

	// Find box width with the max number of characters in a description
	// Find the height of the option box with the number of interaction and the FONT height
	if (Epc.egi.bInteracting)
	{
		INTER_OPT_BOX_HEIGHT = (iNbrOfInter - 1) * yLen + 3 + 3;
	}
	else
	{
		INTER_OPT_BOX_HEIGHT = iNbrOfInter * yLen + 3 + 3;
	}

	INTER_OPT_BOX_WIDTH  = xLen * MAX_INTER_NAME_LENGHT + 3 + 3;
	INTER_BOX_WIDTH = INTER_OPT_BOX_WIDTH;
	INTER_BOX_HEIGHT = yLen + 5 + 5 + 12;

	// Joshua - Adjust anchor position for horizontal health bar
	if (Epc.bHorizontalLifeBar)
	{
		xPos = 640 - eGame.HUD_OFFSET_X - INTER_BOX_WIDTH;
		yPos = eGame.HUD_OFFSET_Y + LIFEBAR_WIDTH + INTER_BOX_HEIGHT + 1;
	}
	else
	{
		xPos = 640 - eGame.HUD_OFFSET_X - LIFEBAR_WIDTH - INTER_BOX_WIDTH;
		yPos = eGame.HUD_OFFSET_Y + INTER_BOX_HEIGHT + 1;
	}


	IO = Epc.IManager.Interactions[iCurrentInter];
	if (IO != None)
	{
		if (iCurrentInter == Epc.IManager.SelectedInteractions)
		{
			// Draw selector
			// When X is hold selector can go on BACK TO MAIN MENU
			if (Epc.egi.bInteracting && (iCurrentInter == 0))
			{
				// Joshua - Adjust anchor position for horizontal health bar
				if (Epc.bHorizontalLifeBar)
					Canvas.SetPos(640 - eGame.HUD_OFFSET_X - INTER_BOX_WIDTH + 4, eGame.HUD_OFFSET_Y + LIFEBAR_WIDTH + (INTER_BOX_HEIGHT / 2) - (yLen / 2) + 2);
				else
					Canvas.SetPos(640 - eGame.HUD_OFFSET_X - LIFEBAR_WIDTH - INTER_BOX_WIDTH + 4, eGame.HUD_OFFSET_Y + (INTER_BOX_HEIGHT / 2) - (yLen / 2) + 2);
				// Joshua - Fixing bug with Interaction Box selector not extending fully
				Canvas.Style = ERenderStyle.STY_Alpha;
				eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.int_selecteur, INTER_BOX_WIDTH - 8, yLen - 2, 0, 0, 1, 1);
			}
			else
			{
				// Joshua - Invert interaction list support
				if (Epc.bInvertInteractionList)
				{
					if (Epc.egi.bInteracting)
						Canvas.SetPos(xPos + 2, yPos + 2 + ((iCurrentInter - 1) * yLen) + 2);
					else
						Canvas.SetPos(xPos + 2, yPos + 2 + (iCurrentInter * yLen) + 2);
				}
				else
					Canvas.SetPos(xPos + 2, yPos + 2 + ((iNbrOfInter - 1) * yLen) - (iCurrentInter * yLen) + 2);
				// Joshua - Fixing bug with Interaction Box selector not extending fully
				Canvas.Style = ERenderStyle.STY_Alpha;
				eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.int_selecteur, INTER_OPT_BOX_WIDTH - 4, yLen - 2, 0, 0, 1, 1);
			}
			Canvas.Style = ERenderStyle.STY_Normal;

			// Color given by the interface artist (Veronique)
			Canvas.SetDrawColor(92, 109, 76);
		}
		else
		{
			// Color given by the interface artist (Veronique)
			Canvas.SetDrawColor(49, 56, 40);
		}

		if (Epc.egi.bInteracting && (iCurrentInter == 0))
		{
			//Canvas.SetDrawColor(92, 109, 76);
			// Joshua - Adjust anchor position for horizontal health bar
			if (Epc.bHorizontalLifeBar)
				Canvas.SetPos(640 - eGame.HUD_OFFSET_X - INTER_BOX_WIDTH + 5, eGame.HUD_OFFSET_Y + LIFEBAR_WIDTH + (INTER_BOX_HEIGHT / 2) - (yLen / 2));
			else
				Canvas.SetPos(640 - eGame.HUD_OFFSET_X - LIFEBAR_WIDTH - INTER_BOX_WIDTH + 5, eGame.HUD_OFFSET_Y + (INTER_BOX_HEIGHT / 2) - (yLen / 2));
			Canvas.DrawTextAligned(Caps(IO.GetDescription()));
		}
		else
		{
			// Joshua - Invert interaction list support
			if (Epc.bInvertInteractionList)
			{
				if (Epc.egi.bInteracting)
					Canvas.SetPos(xPos + 5, yPos + 2 + ((iCurrentInter - 1) * yLen));
				else
					Canvas.SetPos(xPos + 5, yPos + 2 + (iCurrentInter * yLen));
			}
			else
				Canvas.SetPos(xPos + 5, yPos + 2 + ((iNbrOfInter - 1) * yLen) - (iCurrentInter * yLen));
			Canvas.DrawTextAligned(Caps(IO.GetDescription()));
		}
	}
}



/*-----------------------------------------------------------------------------
 Function:      DisplayInteractIcons

 Description:   -
-----------------------------------------------------------------------------*/
function DisplayInteractIcons(ECanvas Canvas, bool bSetPos)
{
    local int i, xPos, yPos, icon, iNbrOfInter;
    local EInteractObject	IO;

	local int INTER_OPT_BOX_HEIGHT, INTER_OPT_BOX_WIDTH, INTER_BOX_WIDTH, INTER_BOX_HEIGHT;
	local float xLen, yLen;

	// Joshua - PS2 HUD
	if (Epc.bPS2HUD)
	{
		DisplayInteractIconsPS2(Canvas, bSetPos);
		return;
	}

    Canvas.SetDrawColor(128, 128, 128);
    Canvas.Font = Canvas.EHUDFont;

    yPos  = SCREEN_HEIGHT - eGame.HUD_OFFSET_Y;
    iNbrOfInter = Epc.IManager.GetNbInteractions();

	// Display the interaction boxes
	if ((iNbrOfInter > 0) || (bSetPos))
	{
		Canvas.Font = Canvas.ETextFont;
		Canvas.SetDrawColor(128, 128, 128);
		Canvas.TextSize("T", xLen, yLen);

		// Find box width with the max number of caracter in a description
		// Find the height of the option box with the number of interaction and the FONT height
		if (Epc.egi.bInteracting)
		{
			INTER_OPT_BOX_HEIGHT = (iNbrOfInter - 1) * yLen + 3 + 3;
		}
		else
		{
			INTER_OPT_BOX_HEIGHT = iNbrOfInter * yLen + 3 + 3;
		}

		INTER_OPT_BOX_WIDTH  = xLen * MAX_INTER_NAME_LENGHT + 3 + 3;
		INTER_BOX_WIDTH = INTER_OPT_BOX_WIDTH;
		INTER_BOX_HEIGHT = yLen + 5 + 5 + 12;

		// Joshua - Adjust anchor position for horizontal health bar
		if (Epc.bHorizontalLifeBar)
		{
			xPos = 640 - INTER_BOX_WIDTH - eGame.HUD_OFFSET_X;
			yPos = eGame.HUD_OFFSET_Y + LIFEBAR_WIDTH;
		}
		else
		{
			xPos = 640 - INTER_BOX_WIDTH - eGame.HUD_OFFSET_X - LIFEBAR_WIDTH;
			yPos = eGame.HUD_OFFSET_Y;
		}

		Canvas.Style = ERenderStyle.STY_Alpha;
		// Draw the top box with "INTERACT..." title
		// TOP LEFT CORNER
		Canvas.SetPos(xPos, yPos);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin2, 8, 4, 8, 4, -8, -4);

		// BOTTOM LEFT CORNER
		Canvas.SetPos(xPos, yPos + INTER_BOX_HEIGHT - 7);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin1, 8, 7, 0, 0, 8, 7);

		// TOP RIGHT CORNER
		Canvas.SetPos(xPos + INTER_BOX_WIDTH - 8, yPos);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin2, 8, 4, 0, 4, 8, -4);

		// BOTTOM RIGHT CORNER
		Canvas.SetPos(xPos + INTER_BOX_WIDTH - 8, yPos + INTER_BOX_HEIGHT - 7);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin1, 8, 7, 8, 0, -8, 7);

		// LEFT BORDER
		Canvas.SetPos(xPos, yPos + 4);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_v, 5, INTER_BOX_HEIGHT - 11, 0, 0, 5, 1);

		// RIGHT
		Canvas.SetPos(xPos + INTER_BOX_WIDTH - 5, yPos + 4);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_v, 5, INTER_BOX_HEIGHT - 11, 5, 0, -5, 1);

		// TOP
		Canvas.SetPos(xPos + 8, yPos);
		// Joshua - Fixed vertical flip of top border, it was flipped the wrong way
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_h2, INTER_BOX_WIDTH - 16, 4, 0, 4, 1, -4);


		// BOTTOM
		Canvas.SetPos(xPos + 8, yPos + INTER_BOX_HEIGHT - 6);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_h, INTER_BOX_WIDTH - 16, 6, 0, 0, 1, 6);

		// Fill the background
		Canvas.DrawLine(xPos + 4, yPos + 4, INTER_BOX_WIDTH - 8, INTER_BOX_HEIGHT - 8, Canvas.black, 200, eLevel.TGAME);

		// Reset color
		// (Yanick Mimee) June-27-2002
		Canvas.SetDrawColor(128, 128, 128, 255);
		Canvas.Style = ERenderStyle.STY_Normal;

		if (!Epc.egi.bInteracting)
		{
			// Display "INTERACT"
			// Color given by the interface artist (Veronique)
			Canvas.SetDrawColor(49, 56, 40);
			Canvas.SetPos(xPos + 5, yPos + (INTER_BOX_HEIGHT / 2) - (yLen / 2));
			Canvas.DrawTextAligned(Caps(Localize("HUD", "INTERACT", "Localization\\HUD"))); // Joshua - Added caps to be consistent with the other interaction text

			// Draw the X button
			// Color given by the interface artist (Veronique)
			if (eGame.bUseController && Epc.ControllerScheme != CS_User) // Joshua - A custom controller layout has no fixed button to show
			{
				// Joshua - Adjust anchor position for horizontal health bar
				if (Epc.bHorizontalLifeBar)
					Canvas.SetPos(640 - eGame.HUD_OFFSET_X - 30, eGame.HUD_OFFSET_Y + LIFEBAR_WIDTH + (INTER_BOX_HEIGHT / 2) - 11);
				else
					Canvas.SetPos(640 - eGame.HUD_OFFSET_X - LIFEBAR_WIDTH - 30, eGame.HUD_OFFSET_Y + (INTER_BOX_HEIGHT / 2) - 11);
				Canvas.SetDrawColor(92, 109, 76);
				switch (Epc.ControllerIcon)
				{
					case CI_Xbox:
						eLevel.Tmenu.DrawTileFromManager(Canvas, eLevel.TMENU.but_s_a, 22, 22, 0, 0, 22, 22);
						break;

					case CI_PlayStation:
						Canvas.DrawTile(Texture'HUD_Enhanced.ControllerIcons.PS2_Cross', 22, 22, 3, 3, 26, 26);
						break;

					case CI_GameCube:
						Canvas.DrawTile(Texture'HUD_Enhanced.ControllerIcons.GameCube_A', 22, 22, 3, 3, 26, 26);
						break;
				}
			}
		}

		// Reset color
		Canvas.SetDrawColor(128, 128, 128, 255);

		// Joshua - Adjust anchor position for horizontal health bar
		if (Epc.bHorizontalLifeBar)
		{
			xPos = 640 - eGame.HUD_OFFSET_X - INTER_BOX_WIDTH;
			yPos = eGame.HUD_OFFSET_Y + LIFEBAR_WIDTH + INTER_BOX_HEIGHT + 1;
		}
		else
		{
			xPos = 640 - eGame.HUD_OFFSET_X - INTER_BOX_WIDTH - LIFEBAR_WIDTH;
			yPos = eGame.HUD_OFFSET_Y + INTER_BOX_HEIGHT + 1;
		}

		Canvas.Style = ERenderStyle.STY_Alpha;

		// Draw the second box with the interaction messages
		// TOP LEFT CORNER
		Canvas.SetPos(xPos, yPos);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.int_coin, 3, 3, 0, 3, 3, -3);

		// BOTTOM LEFT CORNER
		Canvas.SetPos(xPos, yPos + INTER_OPT_BOX_HEIGHT - 3);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.int_coin, 3, 3, 0, 0, 3, 3);

		// TOP RIGHT CORNER
		Canvas.SetPos(xPos + INTER_OPT_BOX_WIDTH - 3, yPos);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.int_coin, 3, 3, 3, 3, -3, -3);

		// BOTTOM RIGHT CORNER
		Canvas.SetPos(xPos + INTER_OPT_BOX_WIDTH - 3, yPos + INTER_OPT_BOX_HEIGHT - 3);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.int_coin, 3, 3, 3, 0, -3, 3);

		// LEFT BORDER
		Canvas.SetPos(xPos, yPos + 3);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.int_bord_v, 2, INTER_OPT_BOX_HEIGHT - 3, 0, 0, 2, 1);

		// RIGHT
		Canvas.SetPos(xPos + INTER_OPT_BOX_WIDTH - 2, yPos + 3);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.int_bord_v, 2, INTER_OPT_BOX_HEIGHT - 3, 2, 1, -2, -1);

		// TOP
		Canvas.SetPos(xPos + 3, yPos);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.int_bord_h, INTER_OPT_BOX_WIDTH - 6, 2, 0, 0, 1, 2);

		// BOTTOM
		Canvas.SetPos(xPos + 3, yPos + INTER_OPT_BOX_HEIGHT - 2);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.int_bord_h, INTER_OPT_BOX_WIDTH - 6, 2, 0, 0, 1, 2);
		Canvas.Style = ERenderStyle.STY_Normal;

		// Fill the background
		Canvas.DrawLine(xPos + 2, yPos + 2, INTER_OPT_BOX_WIDTH - 4, INTER_OPT_BOX_HEIGHT - 4, Canvas.black, 200, eLevel.TMENU);
	}

	if (!bSetPos)
	{
		for (i = 0; i < iNbrOfInter; i++)
		{
			DisplayInteractBox(Canvas, iNbrOfInter, i);
		}
	}
}

/*-----------------------------------------------------------------------------
 Function:      DisplayInteractIconsPS2

 Description:   Joshua - Interaction box from the PS2 version
-----------------------------------------------------------------------------*/
function DisplayInteractIconsPS2(ECanvas Canvas, bool bSetPos)
{
	local int i, xPos, yPos, iNbrOfInter, INTER_OPT_BOX_HEIGHT;
	local float xLen, yLen;

	iNbrOfInter = Epc.IManager.GetNbInteractions();

	if ((iNbrOfInter > 0) || (bSetPos))
	{
		Canvas.Font = Canvas.ETextFont;
		Canvas.TextSize("T", xLen, yLen);

		if (Epc.egi.bInteracting)
			INTER_OPT_BOX_HEIGHT = (iNbrOfInter - 1) * yLen + 8 + 8;
		else
			INTER_OPT_BOX_HEIGHT = iNbrOfInter * yLen + 8 + 8;

		GetInteractBoxPosPS2(xPos, yPos);

		Canvas.SetDrawColor(128, 128, 128, 255);
		Canvas.Style = ERenderStyle.STY_Alpha;
		Canvas.SetPos(xPos, yPos);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.interact_main_bar_PS2, PS2_INTER_BOX_WIDTH, PS2_INTER_BOX_HEIGHT, 0, 0, PS2_INTER_BOX_WIDTH, PS2_INTER_BOX_HEIGHT);
		Canvas.Style = ERenderStyle.STY_Normal;

		if (!Epc.egi.bInteracting)
		{
			Canvas.SetDrawColor(49, 56, 40);
			Canvas.SetPos(xPos + 8, yPos + (PS2_INTER_BOX_HEIGHT / 2) - (yLen / 2));
			Canvas.DrawTextAligned(Caps(Localize("HUD", "INTERACT", "Localization\\HUD")));

			if (eGame.bUseController && Epc.ControllerScheme != CS_User) // Joshua - A custom controller layout has no fixed button to show
			{
				Canvas.SetPos(xPos + PS2_INTER_BOX_WIDTH - 32, yPos + (PS2_INTER_BOX_HEIGHT / 2) - 11);
				Canvas.SetDrawColor(92, 109, 76);
				switch (Epc.ControllerIcon)
				{
					case CI_Xbox:
						eLevel.Tmenu.DrawTileFromManager(Canvas, eLevel.TMENU.but_s_a, 22, 22, 0, 0, 22, 22);
						break;

					case CI_PlayStation:
						Canvas.DrawTile(Texture'HUD_Enhanced.ControllerIcons.PS2_Cross', 22, 22, 3, 3, 26, 26);
						break;

					case CI_GameCube:
						Canvas.DrawTile(Texture'HUD_Enhanced.ControllerIcons.GameCube_A', 22, 22, 3, 3, 26, 26);
						break;
				}
			}
		}

		yPos += PS2_INTER_BOX_HEIGHT + 1;

		Canvas.SetDrawColor(128, 128, 128, 255);
		Canvas.Style = ERenderStyle.STY_Alpha;
		Canvas.SetPos(xPos, yPos);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.interact_top_border_PS2, PS2_INTER_BOX_WIDTH, 8, 0, 0, PS2_INTER_BOX_WIDTH, 8);
		Canvas.SetPos(xPos, yPos + 8);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.interact_center_line_PS2, PS2_INTER_BOX_WIDTH, INTER_OPT_BOX_HEIGHT - 16, 0, 0, PS2_INTER_BOX_WIDTH, 1);
		Canvas.SetPos(xPos, yPos + INTER_OPT_BOX_HEIGHT - 8);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.interact_bottom_border_PS2, PS2_INTER_BOX_WIDTH, 8, 0, 0, PS2_INTER_BOX_WIDTH, 8);
		Canvas.Style = ERenderStyle.STY_Normal;
	}

	if (!bSetPos)
	{
		for (i = 0; i < iNbrOfInter; i++)
		{
			DisplayInteractBoxPS2(Canvas, iNbrOfInter, i);
		}
	}
}

// Joshua - PS2 interaction box sits left of the vertical life bar, or under the horizontal one
function GetInteractBoxPosPS2(out int xPos, out int yPos)
{
	if (Epc.bHorizontalLifeBar)
	{
		xPos = 640 - eGame.HUD_OFFSET_X - PS2_INTER_BOX_WIDTH;
		yPos = eGame.HUD_OFFSET_Y + PS2_LIFEBAR_WIDTH + 3;
	}
	else
	{
		xPos = 640 - eGame.HUD_OFFSET_X - PS2_LIFEBAR_WIDTH - 3 - PS2_INTER_BOX_WIDTH;
		yPos = eGame.HUD_OFFSET_Y;
	}
}

/*-----------------------------------------------------------------------------
 Function:      DisplayInteractBoxPS2

 Description:   Joshua - Interaction list entry from the PS2 version
-----------------------------------------------------------------------------*/
function DisplayInteractBoxPS2(ECanvas Canvas, int iNbrOfInter, int iCurrentInter)
{
	local int xPos, yPos, yTop, iRow;
	local float xLen, yLen;
	local EInteractObject IO;

	IO = Epc.IManager.Interactions[iCurrentInter];
	if (IO == None)
		return;

	Canvas.Font = Canvas.ETextFont;
	Canvas.TextSize("T", xLen, yLen);

	GetInteractBoxPosPS2(xPos, yTop);
	yPos = yTop + PS2_INTER_BOX_HEIGHT + 6;

	if (!Epc.bInvertInteractionList)
		iRow = iNbrOfInter - 1 - iCurrentInter;
	else if (Epc.egi.bInteracting)
		iRow = iCurrentInter - 1;
	else
		iRow = iCurrentInter;

	if (iCurrentInter == Epc.IManager.SelectedInteractions)
	{
		// Joshua - PS2 sized this from its font (206 wide), which left a 2px gap inside the 1px border at columns 5 and 208
		Canvas.SetDrawColor(128, 128, 128);
		if (Epc.egi.bInteracting && (iCurrentInter == 0))
			Canvas.SetPos(xPos + 8, yTop + (PS2_INTER_BOX_HEIGHT / 2) - (yLen / 2) + 1);
		else
			Canvas.SetPos(xPos + 8, yPos + 3 + iRow * yLen);
		Canvas.Style = ERenderStyle.STY_Alpha;
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.int_selecteur, PS2_INTER_BOX_WIDTH - 16, yLen, 0, 0, 1, 1);
		Canvas.Style = ERenderStyle.STY_Normal;

		Canvas.SetDrawColor(92, 109, 76);
	}
	else
	{
		Canvas.SetDrawColor(49, 56, 40);
	}

	if (Epc.egi.bInteracting && (iCurrentInter == 0))
		Canvas.SetPos(xPos + 8, yTop + (PS2_INTER_BOX_HEIGHT / 2) - (yLen / 2));
	else
		Canvas.SetPos(xPos + 8, yPos + 2 + iRow * yLen);
	Canvas.DrawTextAligned(Caps(IO.GetDescription()));
}


/*-----------------------------------------------------------------------------
 Function:      DrawMainHUD

 Description:   -
-----------------------------------------------------------------------------*/
function DrawMainHUD(ECanvas Canvas)
{
	Canvas.Style     = ERenderStyle.STY_Normal;

	if (Epc.bShowHUD)
	{
		if (bShowCommunicationBox)
		{
			// Transmissions
			CommunicationBox.Draw(Canvas);
		}

		if (bShowLifeBar)
		{
			// Life display
			DrawLifeBar(Canvas);
		}
	}

	// Quick Inventory
	if ((Epc.bShowHUD) || GetStateName() == 'QuickInventory')
	{
		QuickInvAndCurrentItems.PostRender(Canvas);
	}

	// Joshua - Don't draw interaction box if player is dead
	if (Epc.GetStateName() != 's_Dead' && ((Epc.bShowHUD && bShowInteractionBox) || (!Epc.egi.bInteracting && (Epc.IManager.GetNbInteractions() > 1)) || (Epc.egi.bInteracting && (Epc.IManager.GetNbInteractions() > 2))))
	{
		// Interaction manager
		DisplayInteractIcons(Canvas, false);
	}

	DrawDebugInfo(Canvas);
	DrawDebugModeIndicator(Canvas);

    // Timer //
	if (Epc.bShowHUD && bShowTimer)
	{
		if (TimerView != None)
			TimerView.PostRender(Canvas);
	}

	if (Epc.bShowHUD /*&& bShowSubtitles? */)
	{
		Epc.DrawSubtitle(Canvas);
	}

}

/*-----------------------------------------------------------------------------
 Function:      DrawInventoryItemInfo

 Description:   Draw any additionnal HUd info requested by InventoryItem
-----------------------------------------------------------------------------*/
function DrawInventoryItemInfo(ECanvas Canvas)
{
	// if item needs to add anything to the HUD, draw here
	if (EInventoryItem(Epc.ePawn.HandItem) != None && hud_master == None && Epc.GetStateName() != 's_Pickup')
		EInventoryItem(Epc.ePawn.HandItem).DrawAdditionalInfo(self, Canvas);
}

/*-----------------------------------------------------------------------------
 Function:      DrawConfigMainHUD

 Description:   -
-----------------------------------------------------------------------------*/
function DrawConfigMainHUD(ECanvas Canvas)
{
	// Communication Box
	CommunicationBox.DrawConfig(Canvas);

	// Life Bar
	DrawLifeBar(Canvas);

    // Quick Inventory
	QuickInvAndCurrentItems.PostRender(Canvas);

	// Interactions
	DisplayInteractIcons(Canvas, true);

	DrawDebugModeIndicator(Canvas);
}

event DrawErrorMsgBox(ECanvas Canvas, String sErrorMsg)
{
	local int xPos, yPos, iNbrOfLine, test, iErrorBoxHeight;
	local float xLen, yLen;

	// Compute usefull infos on text
	Canvas.Font = Canvas.ETextFont;
	Canvas.SetClip(ERROR_BOX_WIDTH - 100, yLen);
	Canvas.SetPos(0, 0);
	Canvas.TextSize(sErrorMsg, xLen, yLen);
	iNbrOfLine = Canvas.GetNbStringLines(sErrorMsg, 1.0f);
	Canvas.SetClip(640, 480);

	iErrorBoxHeight = (iNbrOfLine * yLen) + SPACING_ERROR_BOX;

	xPos = SCREEN_WIDTH / 2 - ERROR_BOX_WIDTH / 2;
	yPos = SCREEN_HEIGHT / 2 - iErrorBoxHeight / 2;

	Canvas.Style = ERenderStyle.STY_Alpha;

    // FILL BACKGROUND //
    Canvas.DrawLine((SCREEN_WIDTH / 2 - ERROR_BOX_WIDTH / 2) + 2,
		             (SCREEN_HEIGHT / 2 - iErrorBoxHeight / 2) + 2,
					 ERROR_BOX_WIDTH - 4,
					 iErrorBoxHeight - 4,
					 Canvas.white, -1, eLevel.TGAME);

    Canvas.SetDrawColor(128, 128, 128);

    // CORNERS //
    // TOP LEFT CORNER //
    Canvas.SetPos(xPos, yPos);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin1, 8, 7, 0, 7, 8, -7);

    // BOTTOM LEFT CORNER //
    Canvas.SetPos(xPos, yPos + iErrorBoxHeight - 7);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin1, 8, 7, 0, 0, 8, 7);

    // TOP RIGHT CORNER //
    Canvas.SetPos(xPos + ERROR_BOX_WIDTH - 8, yPos);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin1, 8, 7, 8, 7, -8, -7);

    // BOTTOM RIGHT CORNER //
    Canvas.SetPos(xPos + ERROR_BOX_WIDTH - 8, yPos + iErrorBoxHeight - 7);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin1, 8, 7, 8, 0, -8, 7);

    // OUTSIDE BORDERS //

    // TOP BORDER //
    Canvas.SetPos(xPos + 8, yPos);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_h, ERROR_BOX_WIDTH - 16, 6, 0, 6, 1, -6);

    // BOTTOM BORDER //
    Canvas.SetPos(xPos + 8, yPos + iErrorBoxHeight - 6);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_h, ERROR_BOX_WIDTH - 16, 6, 0, 0, 1, 6);

    // LEFT BORDER //
    Canvas.SetPos(xPos, yPos + 7);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_v, 5, iErrorBoxHeight - 14, 0, 0, 5, 1);

    // RIGHT BORDER //
    Canvas.SetPos(xPos + ERROR_BOX_WIDTH - 5, yPos + 7);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_v, 5, iErrorBoxHeight - 14, 5, 0, -5, 1);

    // INSIDE BORDERS //
    Canvas.DrawRectangle(xPos + 5, yPos + 6, ERROR_BOX_WIDTH - 10, iErrorBoxHeight - 12, 1, Canvas.black, 77, eLevel.TGAME);

	Canvas.SetDrawColor(64, 64, 64, 255);
    Canvas.Style = ERenderStyle.STY_Modulated;

    Canvas.SetPos(xPos + 5, yPos + 6);
    Canvas.DrawTile(Texture'HUD.HUD.ETMenuBar', ERROR_BOX_WIDTH - 10, iErrorBoxHeight - 12, 0, 0, 128, 2);


	// Draw error message text


	Canvas.SetDrawColor(128, 128, 128, 255);
	Canvas.DrawColor = Canvas.TextBlack;
	Canvas.SetClip(ERROR_BOX_WIDTH - 100, yLen);
	Canvas.SetPos(xPos + (ERROR_BOX_WIDTH / 2), yPos + (iErrorBoxHeight / 2) - ((yLen * iNbrOfLine) / 2));
	Canvas.DrawTextAligned(sErrorMsg, TXT_CENTER);


	Canvas.Style = ERenderStyle.STY_Normal;
}

// Joshua - Force exit the quick inventory when the player dies
function ForceExitQuickInventory()
{
	// Only exit if we're currently in the QuickInventory state
	if (IsInState('QuickInventory'))
	{
		QuickInvAndCurrentItems.ForceExitQuickInventory();
	}
}

// Joshua - Fades the player's screen to or from black for scripted sequences
function FadeToBlack(bool bFadeToBlack, optional float Duration)
{
	if (Duration <= 0.0f)
		Duration = 0.5f;

	bScreenFadeToBlack = bFadeToBlack;
	ScreenFadeDuration = Duration;
	ScreenFadeElapsed  = 0.0f;
	bScreenFadeActive  = true;
}

// Joshua - Advances the screen fade animation over time
function Tick(float DeltaTime)
{
	local float Progress;

	Super.Tick(DeltaTime);

	TickLifeBarEffectPS2(DeltaTime); // Joshua - PS2 HUD

	if (!bScreenFadeActive)
		return;

	ScreenFadeElapsed += DeltaTime;

	if (ScreenFadeDuration > 0.0f)
		Progress = ScreenFadeElapsed / ScreenFadeDuration;
	else
		Progress = 1.0f;

	if (Progress >= 1.0f)
	{
		Progress = 1.0f;
		bScreenFadeActive = false;
	}

	if (bScreenFadeToBlack)
		ScreenFadeAlpha = 255.0f * Progress;
	else
		ScreenFadeAlpha = 255.0f * (1.0f - Progress);
}

// Joshua - Draws the fullscreen fade overlay
function DrawScreenFade(ECanvas Canvas)
{
	if (eLevel == None || ScreenFadeAlpha <= 0.0f)
		return;

	Canvas.Style = ERenderStyle.STY_Alpha;
	Canvas.DrawLine(-Canvas.SizeX, -Canvas.SizeY, Canvas.SizeX * 3, Canvas.SizeY * 3, Canvas.black, int(ScreenFadeAlpha), eLevel.TMENU);
}

/*=============================================================================
 State:         MainHUD
=============================================================================*/
state MainHUD
{
	function BeginState()
	{
		// Start rendering world when level loaded
		Epc.bStopRenderWorld = false;
	}

	// Joshua - Part of Xbox version, but pointless for PC release
	/*
	function EndState()
	{
		// Dismiss the controller splash if changing state
		if (bShowCtrl)
		{
			bShowCtrl = false;
			Epc.SetPause(false);
			ResumeSound();
			StopRender(false);
		}
	}
	 */

	function bool KeyEvent(string Key, EInputAction Action, FLOAT Delta)
	{
		if (Action == IST_Press || Action == IST_Hold)
		{
			switch (Key)
			{
			case "QuickInventory":
				// Joshua - Input reaches the HUD before the main menu is created, and the inventory's fake mouse window would replace the menu
				if (Level.Pauser == None && Epc.CanAccessQuick() && !Epc.bStopInput && !Level.bIsStartMenu)
				{
					SaveState();
					GotoState('QuickInventory');
					return true;
				}
				break;
			case "PlayerStats":
				if (Level.Pauser == None && Epc.CanAccessPlayerStats() && Epc.PlayerStatsMode != SM_Disabled && !Epc.bStopInput)
				{
					SaveState();
					GotoState('PlayerStats');
					return true;
				}
				break;
			}
		}

		return false; // continue input processing
	}

	function PostRender(Canvas C)
	{
		local ECanvas Canvas;

		Canvas = ECanvas(C);


		DrawMainHUD(Canvas);

		// Draw item selected
		if (hud_master != None)
			hud_Master.DrawView(self, Canvas);

		DrawInventoryItemInfo(Canvas);

		DrawSaveLoadBox(Canvas);

		DrawDebugModeIndicator(Canvas);

		Super.PostRender(Canvas);

		// Joshua - Draw screen fade last so the HUD fades to black with the world
		DrawScreenFade(Canvas);
	}
}

/*=============================================================================
 State:         s_Slavery
=============================================================================*/
state s_Slavery
{
	function BeginState()
	{
		hud_master.HudView(true);
	}

	function EndState()
	{
		hud_master.HudView(false);

		// Joshua - Workaround to preserve crosshair during inventory transition
		if (!bPreserveHudMaster)
			hud_master = None;

		bPreserveHudMaster = false;
	}

	function Slave(EGameplayObject NewMaster)
	{
		hud_master = NewMaster;
		BeginState();
	}

	function PostRender(Canvas C)
	{
		local ECanvas Canvas;
		Canvas = ECanvas(C);

		if (hud_master != None)
			hud_master.DrawView(self, Canvas);

		// Joshua - Persistent HUD
		if (Epc.bPersistentHUD &&
			(Epc.GetStateName() == 's_OpticCable' ||
			Epc.GetStateName() == 's_Zooming' ||
			Epc.GetStateName() == 's_SplitZooming' ||
			Epc.GetStateName() == 's_Grab' || // Using a retinal scanner with a NPC
			Epc.GetStateName() == 's_RetinalScanner' ||
			Epc.GetStateName() == 's_LaserMicTargeting' ||
			Epc.GetStateName() == 's_UsingPalm'))
		{
			if (Epc.bShowHUD)
			{
				if (bShowCommunicationBox)
				{
					// Transmissions
					CommunicationBox.Draw(Canvas);
				}

				if (bShowLifeBar && Epc.GetStateName() != 's_RetinalScanner' && Epc.GetStateName() != 's_Grab')
				{
					// Life Bar
					DrawLifeBar(Canvas);
				}

				//Quick Inventory
				if (Epc.GetStateName() != 's_RetinalScanner' && Epc.GetStateName() != 's_Grab')
					QuickInvAndCurrentItems.PostRender(Canvas, true);
			}
		}

		if (!Epc.bLockedCamera || Epc.bPersistentHUD)
		{
			if (Epc.GetStateName() == 's_FirstPersonTargeting'	||
				Epc.GetStateName() == 's_CameraJammerTargeting'	||
				Epc.GetStateName() == 's_RappellingTargeting'	||
				Epc.GetStateName() == 's_PlayerBTWTargeting'	||
				Epc.GetStateName() == 's_HOHTargeting'			||
				Epc.GetStateName() == 's_HOHFUTargeting'		||
				Epc.GetStateName() == 's_SplitTargeting'		||
				Epc.GetStateName() == 's_GrabTargeting'			||
				Epc.GetStateName() == 's_PlayerSniping')
			{
				if (Epc.bShowHUD)
				{
					if (bShowCommunicationBox)
					{
						// Transmissions
						CommunicationBox.Draw(Canvas);
					}

					if (bShowLifeBar)
					{
						// Life Bar
						DrawLifeBar(Canvas);
					}
				}

				if (Epc.bShowHUD || GetStateName() == 'QuickInventory')
				{
					// Quick Inventory
					// Joshua - If persistent HUD, use minimal version while sniping or locked camera
					if (Epc.bPersistentHUD && (Epc.GetStateName() == 's_PlayerSniping' || Epc.bLockedCamera))
						QuickInvAndCurrentItems.PostRender(Canvas, true);
					else if (Epc.GetStateName() != 's_PlayerSniping')
						QuickInvAndCurrentItems.PostRender(Canvas);
				}
			}

			// Interactions
			// Joshua - Don't draw interaction box if player is dead
			if (Epc.GetStateName() != 's_Dead' && Epc.GetStateName() == 's_FirstPersonTargeting' && ((Epc.bShowHUD && bShowInteractionBox) || (!Epc.egi.bInteracting && (Epc.IManager.GetNbInteractions() > 1)) || (Epc.egi.bInteracting && (Epc.IManager.GetNbInteractions() > 2))))
				DisplayInteractIcons(Canvas, false);
		}

		// Timer //
		if (Epc.bShowHUD && bShowTimer)
		{
			if (TimerView != None)
				TimerView.PostRender(Canvas);
		}

		if (Epc.bShowHUD /*&& bShowSubtitles? */)
		{
			Epc.DrawSubtitle(Canvas);
		}

		DrawSaveLoadBox(Canvas);

        DrawDebugInfo(Canvas);
		DrawDebugModeIndicator(Canvas);

		CheckError(Canvas, Epc.GetPause());

		Super.PostRender(Canvas);
	}

	function bool KeyEvent(string Key, EInputAction Action, FLOAT Delta)
	{
		if (Action == IST_Press ||
			Action == IST_Hold)
		{
			switch (Key)
			{
			case "QuickInventory":
				if (Epc.CanAccessQuick() &&
					!Epc.bStopInput &&
					Level.Pauser == None &&
					(Epc.GetStateName() == 's_FirstPersonTargeting'	||
					 Epc.GetStateName() == 's_RappellingTargeting'	||
					 Epc.GetStateName() == 's_SplitTargeting'		||
					 Epc.GetStateName() == 's_CameraJammerTargeting')) // Joshua - Allow Camera Jammer to use inventory
				{
					SaveState();
					bPreserveHudMaster = true; // Joshua - Workaround to preserve crosshair during inventory transition
					GotoState('QuickInventory');
					return true;
				}
				break;
			case "PlayerStats":
				if (Epc.CanAccessPlayerStats() &&
					Epc.PlayerStatsMode != SM_Disabled &&
					!Epc.bStopInput &&
					Level.Pauser == None &&
					(Epc.GetStateName() == 's_FirstPersonTargeting'	||
					 Epc.GetStateName() == 's_GrabTargeting'		||
					 Epc.GetStateName() == 's_RappellingTargeting'	||
					 Epc.GetStateName() == 's_SplitTargeting'		||
					 Epc.GetStateName() == 's_CameraJammerTargeting' ||
					 Epc.GetStateName() == 's_HOHTargeting'			||
					 Epc.GetStateName() == 's_HOHFUTargeting'))
				{
					SaveState();
					bPreserveHudMaster = true; // Joshua - Preserve crosshair during PlayerStats transition
					GotoState('PlayerStats');
					return true;
				}
				break;
			}
		}

		return false; // continue input processing
	}
}

/*=============================================================================
 State:         s_MainMenu

 Description:   -
=============================================================================*/
state s_MainMenu
{
	Ignores FullInventory;

	function bool KeyEvent(string Key, EInputAction Action, FLOAT Delta)
	{
        MainMenuHUD.DemoTimer = 0.0f;
		return MainMenuHUD.KeyEvent(Key, Action, Delta);
	}

	function PostRender(Canvas C)
	{
		Local ECanvas Canvas;
		Canvas = ECanvas(C);

		Canvas.Style = ERenderStyle.STY_Normal;

        if (bDrawMainHUD)
            DrawConfigMainHUD(Canvas);

		MainMenuHUD.PostRender(Canvas);

        DrawDebugInfo(Canvas);
		DrawDebugModeIndicator(Canvas);

		CheckError(Canvas, Epc.GetPause());

		Super.PostRender(Canvas);

		Epc.bStopInput = false; // Joshua - Hack to prevent input before menu has rendered
	}

	function BeginState()
	{
		StopAllSounds();
        Epc.SetPause(true);
		Epc.bStopInput = true; // Joshua - Hack to prevent input before menu has rendered
		Epc.bStopRenderWorld = true;

		if (GameMenuHUD.bGameIsFinished)
		{
			GameMenuHUD.bGameIsFinished = false;
			MainMenuHUD.GotoState('s_StartGame');
		}
		else
		{
			if (!EPC.bQuickLoad)
			{
				MainMenuHUD.GotoState('s_StartGame');
			}
			else
			{
				MainMenuHUD.bFromStartMenu = true;
				MainMenuHUD.GotoState('s_LoadGame');
			}
		}
	}

    function EndState()
    {
        Epc.SetPause(false);
    }
}

/*=============================================================================
 State:         s_GameMenu

 Description:   -
=============================================================================*/
state s_GameMenu
{
	function bool KeyEvent(string Key, EInputAction Action, FLOAT Delta)
	{
        return GameMenuHUD.KeyEvent(Key, Action, Delta);
	}

	function PostRender(Canvas C)
	{
		Local ECanvas Canvas;
		Canvas = ECanvas(C);
		Canvas.Style = ERenderStyle.STY_Normal;

        if (bDrawMainHUD)
            DrawConfigMainHUD(Canvas);

        GameMenuHUD.PostRender(Canvas);

        // Transmissions //
	    CommunicationBox.DrawMenuSpeech(Canvas);

        DrawDebugInfo(Canvas);
		DrawDebugModeIndicator(Canvas);

		CheckError(Canvas, Epc.GetPause());

		Super.PostRender(Canvas);
	}

	function BeginState()
	{
		// Player just poped up game menu
        Epc.SetPause(true);

		// Joshua - Disable the FakeMouse in case its enabled
		Epc.FakeMouseToggle(false);

		// Joshua - Necessary to reset keybind if pausing in weapon mode
		Epc.SetKey("Joy1 Interaction", "");
		if (Epc.egi != None)
			Epc.egi.bControllerBindsValid = false;

		Epc.EPawn.PlaySound(Sound'Interface.Play_ActionChoice', SLOT_Interface);

		// (Yanick Mimee) June-17-2002
		// Go back to the last menu page access.
		if (Epc.bNewGoal || Epc.bNewNote || Epc.bNewRecon)
		{
			GameMenuHUD.bNbrOfSpotIsFound = false;
			GameMenuHUD.bScrollUp   = true;  // update the text the first time through
			GameMenuHUD.bScrollDown = false; // update the text the first time through
			GameMenuHUD.iStartPos    = 0;
			GameMenuHUD.iOldStartPos = 0;
			GameMenuHUD.iEndPos      = 0;
			GameMenuHUD.iOldEndPos   = 0;
			GameMenuHUD.iIndexRecon  = 0;
			GameMenuHUD.ReconDescScrollPos = 0;
			GameMenuHUD.iIndexReconScroll = 0;
			GameMenuHUD.iIndexCurRoom = 0;
			GameMenuHUD.bReconSelected = false;
			GameMenuHUD.bInsideSubMenu = false;
			GameMenuHUD.TitleSectionInv = -1;
			GameMenuHUD.InvMenuDepth = 0;
			GameMenuHUD.ItemPos = 0;


			GameMenuHUD.nLastMenuPage = 's_GameInfo';
			if (Epc.bNewGoal)
			{
				GameMenuHUD.TitleSectionGameInfo = 0;
			}
			else
			{
				if (Epc.bNewRecon)
				{
					GameMenuHUD.TitleSectionGameInfo = 2;
				}
				else
				{
					GameMenuHUD.TitleSectionGameInfo = 1;
				}
			}
		}

		GameMenuHUD.GoToState(GameMenuHUD.nLastMenuPage);
	}

    function EndState()
    {
		// Player leaving game menu
        Epc.SetPause(false);

        GameMenuHUD.GoToState('');
    }

	function FullInventory()
	{
		GameMenuHUD.bNbrOfSpotIsFound = false;
		ResumeSound();
		Epc.bStopRenderWorld = false;
		GotoState(RestoreState());
	}
}

/*=============================================================================
 State:         s_QuickSaveMenu

 Description:   -
=============================================================================*/
state s_QuickSaveMenu
{
	Ignores FullInventory;

	function bool KeyEvent(string Key, EInputAction Action, FLOAT Delta)
	{

		if (!EchelonGameInfo(Level.Game).bDemoMode)
			return MainMenuHUD.KeyEvent(Key, Action, Delta);
		else
			return GameMenuHUD.KeyEvent(Key, Action, Delta);
	}

	function PostRender(Canvas C)
	{
		Local ECanvas Canvas;
		Canvas = ECanvas(C);
		Canvas.Style = ERenderStyle.STY_Normal;

		if (!EchelonGameInfo(Level.Game).bDemoMode)
			MainMenuHUD.PostRender(Canvas);
		else
			GameMenuHUD.PostRender(Canvas);

		CheckError(Canvas, Epc.GetPause());

		Super.PostRender(Canvas);
	}

	function BeginState()
	{
        Epc.SetPause(true);
		Epc.EPawn.PlaySound(Sound'Interface.Play_ActionChoice', SLOT_Interface);

		if (!EchelonGameInfo(Level.Game).bDemoMode)
			MainMenuHUD.GoToState('s_SaveGame');
		else
			GameMenuHUD.GoToState('s_QuickSave');
	}

    function EndState()
    {
        Epc.SetPause(false);

		if (!EchelonGameInfo(Level.Game).bDemoMode)
			MainMenuHUD.GoToState('');
		else
			GameMenuHUD.GoToState('');
    }
}

/*=============================================================================
 State:         s_QuickLoadMenu

 Description:   -
=============================================================================*/
state s_QuickLoadMenu
{
	Ignores FullInventory;

	function bool KeyEvent(string Key, EInputAction Action, FLOAT Delta)
	{
		if (!EchelonGameInfo(Level.Game).bDemoMode)
			return MainMenuHUD.KeyEvent(Key, Action, Delta);
		else
			return GameMenuHUD.KeyEvent(Key, Action, Delta);
	}

	function PostRender(Canvas C)
	{
		Local ECanvas Canvas;
		Canvas = ECanvas(C);
		Canvas.Style = ERenderStyle.STY_Normal;

		if (!EchelonGameInfo(Level.Game).bDemoMode)
			MainMenuHUD.PostRender(Canvas);
		else
			GameMenuHUD.PostRender(Canvas);

		CheckError(Canvas, Epc.GetPause());

		Super.PostRender(Canvas);
	}

	function BeginState()
	{
        Epc.SetPause(true);
		Epc.EPawn.PlaySound(Sound'Interface.Play_ActionChoice', SLOT_Interface);

		if (!eGame.bDemoMode)
			MainMenuHUD.GoToState('s_LoadGame');
		else
			GameMenuHUD.GoToState('s_QuickLoad');
	}

    function EndState()
    {
        Epc.SetPause(false);

		if (!EchelonGameInfo(Level.Game).bDemoMode)
			MainMenuHUD.GoToState('');
		else
			GameMenuHUD.GoToState('');
    }
}



/*=============================================================================
 State:         QuickInventory
=============================================================================*/
state QuickInventory
{
	Ignores SaveState;

	function BeginState()
	{
		QuickInvAndCurrentItems.GotoState('s_QDisplay');
	}

	function EndState()
	{
		if (QuickInvAndCurrentItems.GetStateName() == 's_QDisplay')
			QuickInvAndCurrentItems.GotoState('');
	}

	function bool KeyEvent(string Key, EInputAction Action, FLOAT Delta)
	{
		return QuickInvAndCurrentItems.KeyEvent(Key, Action, Delta);
	}

       function PostRender(Canvas C)
       {
	       local ECanvas Canvas;
	       Canvas = ECanvas(C);

	       // Joshua - Keeps weapon crosshair active during inventory
	       if (hud_master != None)
		       hud_master.DrawView(self, Canvas);
	       DrawInventoryItemInfo(Canvas);

	       DrawMainHUD(Canvas);
	       CheckError(Canvas, Epc.GetPause());
		   DrawDebugModeIndicator(Canvas);
	       Super.PostRender(C);
       }
}

/*=============================================================================
 State:         s_Training

 Description:   -
=============================================================================*/
state s_Training
{
    function bool KeyEvent(string Key, EInputAction Action, FLOAT Delta)
	{
        return GameMenuHUD.KeyEvent(Key, Action, Delta);
	}

	function PostRender(Canvas C)
	{
		Local ECanvas Canvas;
		local string ProcessedText;
		local float xLen, yLen, xPos, yPos;

		Canvas = ECanvas(C);
		Canvas.Style = ERenderStyle.STY_Normal;

		// Joshua - EnhancedSC draws this in place of the hardcoded "Space bar to continue". The controller prompt needs a button icon, so it is drawn below instead.
		if (eGame.bUseController)
			eGame.TrainingContinueText = "";
		else
			eGame.TrainingContinueText = Epc.Player.Console.ProcessKeyBindingText(Localize("HUD", "TrainingForward", "Localization\\Enhanced"));

		GameMenuHUD.PostRender(Canvas);

		if (eGame.bUseController)
		{
			Canvas.Font = Canvas.ETextFont;
			Canvas.Style = ERenderStyle.STY_Normal;
			// Controller: Draw button icon + "to continue"
			// Don't use SetOrigin for controller, draw in screen space
			ProcessedText = Localize("HUD", "TrainingForwardController", "Localization\\Enhanced"); // "to continue"
			Canvas.TextSize(ProcessedText, xLen, yLen);

			xPos = int(320 - (xLen / 2) - 13);
			yPos = int(eGame.TrainingContinueY - 2);

			Canvas.SetDrawColor(92, 109, 76);
			Canvas.SetPos(xPos + xLen + 5, yPos - 3);
			switch (Epc.ControllerIcon)
			{
				case CI_Xbox:
				case CI_None:
					eLevel.Tmenu.DrawTileFromManager(Canvas, eLevel.TMENU.but_s_a, 22, 22, 0, 0, 22, 22);
					break;

				case CI_PlayStation:
					Canvas.Style = ERenderStyle.STY_Alpha;
					Canvas.DrawTile(Texture'HUD_Enhanced.HUD.PS2_Cross', 22, 22, 3, 3, 26, 26);
					Canvas.Style = ERenderStyle.STY_Normal;
					break;

				case CI_GameCube:
					Canvas.Style = ERenderStyle.STY_Alpha;
					Canvas.DrawTile(Texture'HUD_Enhanced.HUD.GameCube_A', 22, 22, 3, 3, 26, 26);
					Canvas.Style = ERenderStyle.STY_Normal;
					break;
			}

			// Joshua - Draw "Continue" text before button
			Canvas.DrawColor.R = 0;
			Canvas.DrawColor.G = 0;
			Canvas.DrawColor.B = 0;
			Canvas.DrawColor.A = 110;
			Canvas.SetPos(xPos, yPos);
			Canvas.DrawText(ProcessedText);
		}

		CheckError(Canvas, Epc.GetPause());

		DrawDebugInfo(Canvas);
		DrawDebugModeIndicator(Canvas);

		Super.PostRender(Canvas);
	}

	function BeginState()
	{
        Epc.SetPause(true);
		Epc.SetKey("Joy1 Interaction", ""); // Joshua - Necessary to reset keybind if pausing in weapon mode
		if (Epc.egi != None)
			Epc.egi.bControllerBindsValid = false;
        GameMenuHUD.GoToState('s_Training');
    }

    function EndState()
    {
        Epc.SetPause(false);
        GameMenuHUD.GoToState('');
    }
}

// TEMP TEMP TEMP //
/*=============================================================================
 State:         s_Loading
=============================================================================*/
state s_Loading
{
	Ignores FullInventory;

	function PostRender(Canvas C)
	{
		local ECanvas Canvas;
		Canvas = ECanvas(C);

		Canvas.Style = ERenderStyle.STY_Normal;

        MainMenuHUD.DrawLoading(Canvas);

		DrawDebugModeIndicator(Canvas);

		Super.PostRender(Canvas);
	}
}
// TEMP TEMP TEMP //

/*=============================================================================
 State:         s_Mission/Training Completed/Failed
=============================================================================*/
state s_Mission
{
	Ignores FullInventory, Slave, NormalView;

    function bool KeyEvent(string Key, EInputAction Action, FLOAT Delta)
	{
        return GameMenuHUD.KeyEvent(Key, Action, Delta);
	}

	function bool IsPlayerGameOver()
	{
		return GameMenuHUD.GetStateName() == 's_MissionFailed';
	}

    function PostRender(Canvas C)
	{
		local ECanvas Canvas;
		Canvas = ECanvas(C);

		Canvas.Style     = ERenderStyle.STY_Normal;

        GameMenuHUD.PostRender(Canvas);

		PlayerStatsHUD.PostRender(Canvas);

		CheckError(Canvas, Epc.GetPause());

        DrawDebugInfo(Canvas);
		DrawDebugModeIndicator(Canvas);

		if (IsPlayerGameOver())
			DrawSaveLoadBox(Canvas);

		Super.PostRender(Canvas);
	}

Failed:
	StartFadeOut(40.0f);
	PlaySound(Sound'CommonMusic.Play_theme_Missionfailure', SLOT_Fisher);
	StopRender(false);
    GameMenuHUD.GotoState('s_MissionFailed');
	Stop;

Complete:
	GameMenuHUD.CheckFinalMap();
	StartFadeOut(40.0f);
	StopRender(false);
	if (!GameMenuHUD.bFinalMap)
		PlaySound(Sound'CommonMusic.Play_theme_MissionSuccess', SLOT_Fisher);
	GameMenuHUD.GotoState('s_MissionComplete');
	Sleep(5);
	// Joshua - Player stats
	Sleep(1);
	PlayerStatsHUD.GoToState('s_MissionComplete');
	Stop;

// Joshua - Load last save from mission failed
BeginLoadLastSave:
	GameMenuHUD.GotoState('s_MissionFailed', 'LoadLastSave');
	Stop;
}

state s_TrainingFailed extends s_Mission
{
	Ignores KeyEvent;

    function EndState()
    {
        GameMenuHUD.GotoState('');
    }

Begin:
	GameMenuHUD.GotoState('s_TrainingFailed');
}

/*=============================================================================
 State:         Cinematic
=============================================================================*/
state s_Cinematic
{
	//Ignores FullInventory; // Joshua - Allows controller to pause game during cinematics

	function SaveState()
	{
		// Joshua - Don't overwrite in_game_state_name, it contains the pre-cinematic state
		// that EPlayerController.RestoreHUDStateAfterCinematic needs when the cinematic ends
	}

   	function PostRender(Canvas C)
	{
		local ECanvas Canvas;

		Canvas = ECanvas(C);

		if (Epc.bShowHUD && bLetterBoxCinematics)
		{
			// Draw Black Line //
			Canvas.DrawLine(0, 0, 640, 60, Canvas.black, -1, eLevel.TMENU);
			Canvas.DrawLine(0, 480 - 60, 640, 60, Canvas.black, -1, eLevel.TMENU);
		}

		DrawDebugInfo(Canvas);
		DrawDebugModeIndicator(Canvas);

		if (Epc.bShowHUD && bShowCommunicationBox)
		{
			// Transmissions
			CommunicationBox.Draw(Canvas);
		}

		CheckError(Canvas, Epc.GetPause());

		Super.PostRender(Canvas);

		if (Epc.bShowHUD /*&& bShowSubtitles? */)
		{
			Epc.DrawSubtitle(Canvas);
		}

		// Joshua - Draw screen fade last so the HUD fades to black with the world
		DrawScreenFade(Canvas);
	}

    function BeginState()
    {
        CommunicationBox.GotoState('s_Cinematic');
    }

    function EndState()
    {
        CommunicationBox.GotoState('Idle');
    }

	// If Player is drawing weapon while cinematic starts, it will pop here ..
	// saving as if he was in slavery before cinematic so that everything gets
	// restored properly when coming back form cinematic
	function Slave(EGameplayObject NewMaster)
	{
		in_game_state_name	= 's_Slavery';
		in_game_hud_master	= NewMaster;
	}
}

/*=============================================================================
 State:         PlayerStats

 Description:   Shows player statistics when PlayerStats key is pressed
=============================================================================*/
state PlayerStats
{
	Ignores FullInventory, SaveState;

	function BeginState()
	{
		PlayerStatsHUD.GotoState('s_StandardDisplay');
	}

	function EndState()
	{
		if (PlayerStatsHUD.GetStateName() == 's_StandardDisplay')
			PlayerStatsHUD.GotoState('');
	}
	function bool KeyEvent(string Key, EInputAction Action, FLOAT Delta)
	{
		return PlayerStatsHUD.KeyEvent(Key, Action, Delta);
	}

	function PostRender(Canvas C)
	{
		local ECanvas Canvas;
		Canvas = ECanvas(C);
		Canvas.Style = ERenderStyle.STY_Normal;

		// Only show lifebar when stats are up
		if (Epc.bShowHUD && bShowLifeBar)
		{
			DrawLifeBar(Canvas);
		}

		PlayerStatsHUD.PostRender(C);

		CheckError(Canvas, Epc.GetPause());

		DrawDebugModeIndicator(Canvas);

		Super.PostRender(C);
	}
}

/*=============================================================================
 State:         s_FinalMapStats

 Description:   Shows player statistics on final map before ending cutscene
=============================================================================*/
state s_FinalMapStats
{
    Ignores FullInventory, Slave, NormalView;

    function BeginState()
    {
        StopRender(false);
        PlayerStatsHUD.GotoState('s_FinalMapStats');
    }

    function bool KeyEvent(string Key, EInputAction Action, FLOAT Delta)
    {
        return PlayerStatsHUD.KeyEvent(Key, Action, Delta);
    }

    function PostRender(Canvas C)
    {
        local ECanvas Canvas;
        Canvas = ECanvas(C);

        Canvas.Style = ERenderStyle.STY_Normal;

        PlayerStatsHUD.PostRender(Canvas);

        CheckError(Canvas, Epc.GetPause());

        DrawDebugInfo(Canvas);
		DrawDebugModeIndicator(Canvas);

        Super.PostRender(Canvas);
    }
}

defaultproperties
{
    bAlwaysTick=True
	//=============================================================================
	// Enhanced Variables
	//=============================================================================
	bShowLifeBar=True
	bShowInteractionBox=True
	bShowCommunicationBox=True
	bShowTimer=True
	bLetterBoxCinematics=True
}