/******************************************************************************

 Class:         EQInvHUD

 Description:   Quick Inventory HUD


 Reference:     -

******************************************************************************/
class EQInvHUD extends Actor;

#exec OBJ LOAD FILE=..\Textures\HUD_Enhanced.utx PACKAGE=HUD_Enhanced

var int			CurrentCategory,
				CurrentItem,
				Gap;

var EPlayerController Epc;
var	EInventory	PCInventory;

var color		TextColor,
                TextSelectedColor,
                TextDisabledColor,
				HUDColor;

var	EchelonGameInfo	 eGame;
var EchelonLevelInfo eLevel;

var bool		bPreviousConfig;
var bool        bStopDrawing;
var int         iCurrentPos;
var FLOAT       fCurrentPosAccum; // Joshua - Accumulates fractional progress for smooth animation at all framerates
var FLOAT       fTimerValue;
var bool        bStartTimer;
var string      szAlarmText;
var int         iAlarmIndex;
var FLOAT       fTime;
var bool        bBlink;
var FLOAT       fBlinkTime;
var bool        bStopBlinkRecon;
var bool        bStopBlinkGoal;
var bool        bStopBlinkNote;
var FLOAT       fNbrReconBlink;
var FLOAT       fNbrGoalBlink;
var FLOAT       fNbrNoteBlink;

var string      sCurrentGoal;

// Joshua - Alarm
var bool		bAlarmBlink;
var bool		bHasCurrentGoal;
var int			iAlarmFlashCount;
var int 		iMaxAlarmFlashNbr;
var FLOAT		fAlarmFlashTime;
var FLOAT 		fAlarmFlashMaxTimePer;

// Joshua - Briefly displays the gadget name after selection (GameCube feature)
var bool  bDisplayGadget;
var FLOAT fGadgetNameTimer;
var bool  bGoalAnimInitialized; // Joshua - Tracks if the goal display animation has been initialized at least once

// Joshua - Sheath support
var bool bNeedSheath;
var bool bIsFirstPerson;
var EInventoryItem MyItem;

var bool bWasUsingController;	// Joshua - Track previous controller state
var bool bForceExited;			// Joshua - Force exit the quick inventory when the player dies

/*-----------------------------------------------------------------------------
                      T Y P E   D E F I N I T I O N S
-----------------------------------------------------------------------------*/

const SCREEN_END_X   = 640;
const SCREEN_END_Y   = 480;

const ITEMBOX_WIDTH_L  = 96;      // Width of little box
const ITEMBOX_WIDTH_B  = 122;     // Width of big box
const ITEMBOX_HEIGHT_L = 25;      // Height of little box
const ITEMBOX_HEIGHT_B = 49;      // Height of big box
const CURRENT_GOAL_WIDTH = 475;   // Width of current goal
const CG_EXTRA_SPACE = 2;
const CG_BORDER_WIDTH = 2;
const CG_CORNER_WIDTH = 3;
const CG_CORNER_HEIGHT = 3;

const fHIDE_TIME = 1.0f;



const TEXTBOX_HIGHT    = 15;      // Height of text box
const SEC_AMMO_WIDTH   = 26;

const STEALTH_METER_BREAK = 25;
const SEPARATOR           = 8;

const SPACE_BETWEEN_BOX   = 2;
const SPACE_EXTRA_GOAL    = 4;

const TEXTBOX_HEIGHT = 23;
const FIRSTCAT_OFFSET    = 135;
const SPACE_BETWEEN_CAT = 9;

const ITEMBOX_HEIGHT_CAT = 40;
const SEPARATOR_HEIGTHT  = 1;

// Stealth Meter //
const FULLY_VISIBLE_VALUE = 255.0f;
const STEALTH_METER_WIDTH = 76;
const STEALTH_METER_HEIGHT = 9;
const NB_STEALTH_STATUS   = 5;

const INSIDE_BORDER_ALPHA = 77;     // 70%
const BLACK_BORDER_ALPHA = 153;     // 40%

const ALARM_TEXT_ROT_TIME       = 0.1f;     // Set the speed of animated text
const ICON_HEIGHT               = 30;
const ICON_SPACING              = 20;
const FBLINKINGTIME	            = 0.45f;
const MAX_BLINK_TIME	        = 120.0f;

// Fake Window
// Joshua - Adjusted category selection to use eGame.HUD_OFFSET_X to support multiple HUD offsets
const CAT0_X		= 409; // 385
const CAT1_X		= 304; // 280
const CAT2_X		= 199; // 175

const ALLCAT_Y		= 387;

// Joshua - PS2 HUD
const PS2_ITEMBOX_WIDTH       = 98;
const PS2_ITEMBOX_WIDTH_B     = 125;
const PS2_ITEMBOX_HEIGHT_B    = 71;
const PS2_STEALTH_METER_WIDTH = 79;


function bool KeyEvent(string Key, EInputAction Action, FLOAT Delta);

function Tick(float Delta)
{
	fTime += Delta;

	if (bStartTimer)
	{
		fTimerValue += Delta;
	}

	if (bStopDrawing)
	{
		if (iCurrentPos < 100)
		{
			// Joshua - Accumulates fractional progress for smooth animation at all framerates
			fCurrentPosAccum += Delta * 100;
			if (fCurrentPosAccum >= 1.0)
			{
				iCurrentPos += int(fCurrentPosAccum);
				fCurrentPosAccum -= int(fCurrentPosAccum);
			}
		}
		else
		{
			if (!bStartTimer)
			{
				bStartTimer = true;
				fTimerValue = 0.0;
			}
		}
	}
	else
	{
		// Joshua - Accumulates fractional progress for smooth animation at all framerates
		fCurrentPosAccum += Delta * 100;
		if (fCurrentPosAccum >= 1.0)
		{
			iCurrentPos -= int(fCurrentPosAccum);
			fCurrentPosAccum -= int(fCurrentPosAccum);
		}
		if (iCurrentPos < 0) iCurrentPos = 0;
	}

	//Manage the blinking state
	fBlinkTime += Delta;

	if (fBlinkTime >= FBLINKINGTIME)
	{
		fBlinkTime = fBlinkTime - FBLINKINGTIME;
		if (bBlink)
			bBlink = false;
		else
			bBlink = true;
	}

	// Joshua - Alarm blinking
	if (eLevel.bAlarmStageChanged)
	{
		if (iAlarmFlashCount == 0 && fAlarmFlashTime == 0)
		{
			// Start with the alarm visible
			bAlarmBlink = true;
		}

		fAlarmFlashTime += Delta;
		if (fAlarmFlashTime > fAlarmFlashMaxTimePer)
		{
			fAlarmFlashTime = 0;

			bAlarmBlink = !bAlarmBlink;

			iAlarmFlashCount++;
			if (iAlarmFlashCount > iMaxAlarmFlashNbr)
			{
				eLevel.bAlarmStageChanged = false;
				iAlarmFlashCount = 0;
			}
		}
	}
	else
	{
		bAlarmBlink = false;
    	iAlarmFlashCount = 0;
    	fAlarmFlashTime = 0;
	}

	// Joshua - Briefly displays the gadget name after selection (GameCube feature)
	if (bDisplayGadget)
    {
        fGadgetNameTimer += Delta;
        if (fGadgetNameTimer > 3.0)
        {
            fGadgetNameTimer = 0;
            bDisplayGadget = false;
            bStopDrawing = true;
        }
    }

	CheckPreviousWeapon();
	CheckNextWeapon();
}

// Joshua - Added bMinimal flag
function PostRender(Canvas C, optional bool bMinimal)
{
	local ECanvas Canvas;
	Canvas = ECanvas(C);

	Epc.SubtitleMaxY = 0; // Joshua - Set again by DisplayCurrentGoal if the goal box is drawn this frame
	Epc.SubtitleMaxX = 0;

	if (Epc.bShowInventory && Epc.bShowHUD && !bMinimal)
	{
		Epc.SubtitleMaxX = SCREEN_END_X - eGame.HUD_OFFSET_X - PS2_ITEMBOX_WIDTH_B;

		// Joshua - PS2 HUD shows the rate of fire inside the item box
		if (Epc.bPS2HUD)
			DrawHandItemPS2(Canvas, SCREEN_END_Y - eGame.HUD_OFFSET_Y - PS2_ITEMBOX_HEIGHT_B - SPACE_EXTRA_GOAL, false);
		else
		{
    		DrawHandItem(Canvas, SCREEN_END_Y - eGame.HUD_OFFSET_Y - ITEMBOX_HEIGHT_L - ITEMBOX_HEIGHT_B - SPACE_BETWEEN_BOX - SPACE_EXTRA_GOAL, false);
    		DrawRateOfFire(Canvas);
		}
	}

	if (Epc.bShowStealthMeter && Epc.bShowHUD)
		DrawStealthMeter(Canvas);

	// Display current goal
	/*if (Epc.CurrentGoal != "" && (Epc.CurrentGoalSection != "") && (Epc.CurrentGoalKey != "") && (Epc.CurrentGoalPackage != ""))
	{
		sCurrentGoal = Localize(Epc.CurrentGoalSection, Epc.CurrentGoalKey, Epc.CurrentGoalPackage);

		if (sCurrentGoal != "(null)" && Epc.bShowCurrentGoal && Epc.bShowHUD)
		DisplayCurrentGoal(Canvas);
	}*/

	// Display current goal
	if (Epc.bShowCurrentGoal && Epc.bShowHUD && !bMinimal)
	{
		bHasCurrentGoal = false;

		if (Epc.bShowKeyNum && Epc.bShowKeyPadGoal) // Joshua - Show keypad as goal
		{
			sCurrentGoal = Epc.CurrentGoal;
			DisplayCurrentGoal(Canvas);
			bHasCurrentGoal = true;
		}
		else if (Epc.bShowCurrentGadget && bDisplayGadget) // Joshua - Briefly displays the gadget name after selection (GameCube feature)
		{
			// Joshua - Only update sCurrentGoal when actually displaying a new gadget
			if (Epc.ePawn.WeaponStance > 0 &&
				Epc.ePawn.FullInventory.GetSelectedItem(1) != None &&
				Epc.ePawn.FullInventory.GetSelectedItem().IsA('EMainGun') &&
				Epc.ePawn.FullInventory.GetSelectedItem() == PCInventory.GetSelectedItem())
				sCurrentGoal = Localize("InventoryItem", Epc.ePawn.FullInventory.GetSelectedItem(1).ItemName, "Localization\\HUD");
			else if (Epc.ePawn.FullInventory.GetSelectedItem() != None)
				sCurrentGoal = Localize("InventoryItem", Epc.ePawn.FullInventory.GetSelectedItem().ItemName, "Localization\\HUD");

			// Joshua - Only display if we got a valid gadget name
			if (sCurrentGoal != "(null)")
			{
				DisplayCurrentGoal(Canvas);
				bHasCurrentGoal = true;
			}
		}
		else if (Epc.bShowCurrentGadget && !bDisplayGadget && iCurrentPos > 0 && iCurrentPos < 100) // Joshua - Keep rendering during slide-down animation
		{
			// Joshua - Only display if we got a valid gadget name
			if (sCurrentGoal != "(null)")
			{
				DisplayCurrentGoal(Canvas);
				bHasCurrentGoal = true;
			}
		}
		else if (Epc.CurrentGoal != "" &&
				Epc.CurrentGoalSection != "" &&
				Epc.CurrentGoalKey != "" &&
				Epc.CurrentGoalPackage != "")
		{
			sCurrentGoal = Localize(Epc.CurrentGoalSection, Epc.CurrentGoalKey, Epc.CurrentGoalPackage);
			if (sCurrentGoal != "(null)")
			{
				// Joshua - Initialize animation on first goal
				if (!bGoalAnimInitialized)
				{
					iCurrentPos = 100;
					fCurrentPosAccum = 0.0;
					bGoalAnimInitialized = true;
				}
				DisplayCurrentGoal(Canvas);
				bHasCurrentGoal = true;
			}
		}
	}

	// Display icon
	if ((Epc.bNewGoal || Epc.bNewNote || Epc.bNewRecon) && Epc.bShowMissionInformation && Epc.bShowHUD && !bMinimal)
	{
		DisplayIconsGoalNoteRecon(Canvas);
	}

	// Joshua - Display alarms
	if (Epc.bShowHUD && Epc.bShowAlarms && !eLevel.bIgnoreAlarmStage && !bMinimal)
		DrawAlarmBox(Canvas);
}

// Joshua - Alarm stages like the Shanghai version
function DrawAlarmBox(ECanvas Canvas)
{
    local int xPos, yPos;
    local float xLen, yLen;
    local string szText, sMaxAlarm;
    local int AlarmAlpha;

    if (eGame.bWidescreenMode > 0)
        xPos = eGame.HUD_OFFSET_X + 16; // Aligned with ETimer.TIMER_X_OFFSET
    else
        xPos = SCREEN_END_X - eGame.HUD_OFFSET_X - ITEMBOX_WIDTH_L - CURRENT_GOAL_WIDTH - 5;
	yPos = SCREEN_END_Y - eGame.HUD_OFFSET_Y + 1 - ITEMBOX_HEIGHT_L - SPACE_EXTRA_GOAL;

    yPos += 2; // 6 pixels from top of goal box

	if (eLevel.bOneAlarmLevel)
		sMaxAlarm = "1";
    else if (Epc.eGame.bEliteMode)
        sMaxAlarm = "3";
    else
        sMaxAlarm = "4";

    szText = string(eLevel.AlarmStage) $ "/" $ sMaxAlarm;

    //if (eLevel.bIgnoreAlarmStage)
    //    szText = "-/--";

    // In widescreen mode, alarm should always be visible
    if (eGame.bWidescreenMode > 0)
    {
        AlarmAlpha = 255;
    }
    else if (!Epc.bShowCurrentGoal || !bHasCurrentGoal)
    {
		// Show Current Goal is disabled - always show alarm
        AlarmAlpha = 255;
    }
	else
	{
		// Show Current Goal is sliding up - fade alarm out
		AlarmAlpha = (iCurrentPos * 255) / 100;
    	AlarmAlpha = Clamp(AlarmAlpha, 0, 255);
	}

	// Joshua - PS2 HUD, aligned with the corner of its wider goal box
	/*if (Epc.bPS2HUD)
	{
		DrawAlarmBoxPS2(Canvas, xPos - 2, yPos - 2, szText, AlarmAlpha);
		return;
	}*/

    Canvas.Style = ERenderStyle.STY_Alpha;

    // Draw background texture
    Canvas.DrawColor = TextColor;
    Canvas.DrawColor.A = AlarmAlpha;
    Canvas.SetPos(xPos - 6, yPos);

    // Use narrower background for PC/GameCube fonts
    if (eGame.FontType == Font_PC || eGame.FontType == Font_GameCube)
        Canvas.DrawTile(Texture'HUD_Enhanced.HUD.AlarmBackground', 59, 32, 0, 0, 64, 32);
    else
        Canvas.DrawTile(Texture'HUD_Enhanced.HUD.AlarmBackground', 64, 32, 0, 0, 64, 32);

	// Draw alarm icon
	Canvas.DrawColor = TextColor;
	if (eLevel.bAlarmStageChanged)
	{
		if (bAlarmBlink)
		{
			Canvas.DrawColor.A = AlarmAlpha;
			Canvas.SetPos(xPos + 2, yPos + 8);
			Canvas.DrawTile(Texture'HUD_Enhanced.HUD.Alarm', 16, 16, 0, 0, 16, 16);
		}
	}
	else
	{
		// No alarm change - always show the icon
		Canvas.DrawColor.A = AlarmAlpha;
		Canvas.SetPos(xPos + 2, yPos + 8);
		Canvas.DrawTile(Texture'HUD_Enhanced.HUD.Alarm', 16, 16, 0, 0, 16, 16);
	}

    // Draw the text
    Canvas.DrawColor = TextColor;
    Canvas.DrawColor.A = AlarmAlpha;
    Canvas.Font = Canvas.ETextFont;
    Canvas.TextSize(szText, xLen, yLen);
	if (eGame.FontType == Font_PC || eGame.FontType == Font_GameCube)
		Canvas.SetPos(xPos + 24, yPos + 8);
	else
		Canvas.SetPos(xPos + 23, yPos + 8); // 22
    Canvas.DrawTextAligned(szText, TXT_LEFT);

    Canvas.Style = ERenderStyle.STY_Normal;
}

//-------------------------------------------------------------------------------
// Joshua - Function to handle item selection with sheath logic
//-------------------------------------------------------------------------------
function bool HandleItemSelection(EInventoryItem Item, optional bool bFromTick, optional EInventoryItem PreviousItem)
{
	// Sheath support
	// If PreviousItem is provided (bPreviousConfig), use it
	if (PreviousItem != None)
		MyItem = PreviousItem;
	else
		MyItem = PCInventory.GetSelectedItem(); // Get current item

	bIsFirstPerson = (Epc.GetStateName() == 's_FirstPersonTargeting' ||
					  Epc.GetStateName() == 's_PlayerSniping' ||
					  Epc.GetStateName() == 's_Throw' ||
					  Epc.GetStateName() == 's_HOHTargeting' ||
					  Epc.GetStateName() == 's_SplitTargeting' ||
					  Epc.GetStateName() == 's_SplitSniping' ||
					  Epc.GetStateName() == 's_RappellingTargeting' ||
					  Epc.GetStateName() == 's_RappellingSniping' ||
					  Epc.GetStateName() == 's_CameraJammerTargeting');

	bNeedSheath = false;
	Epc.bSwitchingGuns = false;

	if (bIsFirstPerson)
	{
		if (MyItem.Category != Item.Category)
			bNeedSheath = true;
		else
		{
			if ((MyItem.IsA('ESecondaryAmmo') && Item.IsA('EMainGun')) || (Item.IsA('ESecondaryAmmo') && MyItem.IsA('EMainGun')))
				bNeedSheath = false;
			else
			{
				if (!PCInventory.IsSelected(Item) && !MyItem.IsA('EMainGun'))
					bNeedSheath = true;
				else
					bNeedSheath = false;
			}
		}
	}

	if ((Epc.GetStateName() == 's_FirstPersonTargeting' || Epc.GetStateName() == 's_SplitTargeting' || Epc.GetStateName() == 's_RappellingTargeting') &&
		(((MyItem.IsA('EMainGun') || MyItem.IsA('ESecondaryAmmo')) && Item.IsA('EHandGun')) ||
		 (Item.IsA('EMainGun') || Item.IsA('ESecondaryAmmo')) && MyItem.IsA('EHandGun')))
		Epc.bSwitchingGuns = true;

	if (bNeedSheath)
	{
		if (Epc.GetStateName() == 's_CameraJammerTargeting')
		{
			Epc.ePawn.HandItem.Scope();
		}
		else
		{
			Epc.DoSheath();
			Epc.ProcessScope();
		}
		Owner.GotoState('MainHUD');
	}

	if (MyItem != Item)
	{
		PCInventory.SetSelectedItem(Item);
		// Briefly displays the gadget name after selection (GameCube feature)
		bDisplayGadget = true;
		fGadgetNameTimer = 0;
	}
	/*if (!PCInventory.IsSelected(Item))
		PCInventory.SetSelectedItem(Item);*/
	else if (!Item.IsA('EMainGun') && !Item.IsA('EOneHandedWeapon'))
		PCInventory.UnEquipItem(Item);

	// Special handling for Tick function - clear the fake mouse clicked flag
	if (bFromTick)
		Epc.m_FakeMouseClicked = false;

	return bNeedSheath;
}

//-------------------------------------------------------------------------------
//-------------------------------------------------------------------------------
state s_QDisplay
{
	function BeginState()
	{
		bPreviousConfig = true;
		SetTimer(0.15f, false);

		CurrentCategory	= -1;
		CurrentItem		= -1;
		Gap				= 17;
	}

	function EndState()
	{
		// Joshua - Don't play sound or do item handling if force exited
		if (bForceExited)
		{
			bForceExited = false;
		}
		else
		{
			// Quick tap to get back to previous item
			if (!bPreviousConfig)
				Epc.EPawn.PlaySound(Sound'Interface.Play_ClosePackSac', SLOT_Interface);
		}

		Epc.FakeMouseToggle(false);

		if (Epc.bInteractionPause) // Joshua - Adding interaction pause option
		{
			Epc.SetPause(false);
			Epc.ResumeSound();
		}
		else
			Epc.PlayerInput.bStopInputAlternate = false;

		CurrentItem		= -1;
		CurrentCategory = -1;
		Gap				= 0;
	}

	//
	// Do the Fake Mouse thing (PC/Mouse only)
	//
	function Tick(float DeltaTime)
	{
		local int nbItems, HoldCategory, HoldItem;
		local EInventoryItem Item;

		if (Epc.bStopInput)
		{
			GotoState('');
			Owner.GotoState(EchelonMainHud(Owner).RestoreState());
		}

		// Don't process input during timer period
		if (bPreviousConfig)
			return;

		// Joshua - Detect controller state changes and toggle fake mouse
		if (eGame.bUseController != bWasUsingController)
		{
			bWasUsingController = eGame.bUseController;

			if (bWasUsingController)
			{
				// Switched to controller
				Epc.FakeMouseToggle(false);
			}
			else
			{
				// Switched to keyboard
				Epc.FakeMouseToggle(true);
			}
		}

		// Don't process mouse input if using controller
		if (eGame.bUseController)
			return;

		HoldCategory = CurrentCategory;
		HoldItem = CurrentItem;

		// Abort any selection
		CurrentCategory = -1;
		CurrentItem = -1;

		//
		// Crappy category selection
		//
		// Joshua - Adjusted category selection to use eGame.HUD_OFFSET_X to support multiple HUD offsets
		if (Epc.m_FakeMouseX > (CAT2_X - eGame.HUD_OFFSET_X) && Epc.m_FakeMouseX < (CAT2_X - eGame.HUD_OFFSET_X) + ITEMBOX_WIDTH_L)
			CurrentCategory = 2;
		else if (Epc.m_FakeMouseX > (CAT1_X - eGame.HUD_OFFSET_X) && Epc.m_FakeMouseX < (CAT1_X - eGame.HUD_OFFSET_X) + ITEMBOX_WIDTH_L)
			CurrentCategory = 1;
		else if (Epc.m_FakeMouseX > (CAT0_X - eGame.HUD_OFFSET_X) && Epc.m_FakeMouseX < (CAT0_X - eGame.HUD_OFFSET_X) + ITEMBOX_WIDTH_L)
			CurrentCategory = 0;

		// Make sure chosen category is available
		if (!IsCategoryAvailable(GetCategory(CurrentCategory)))
			CurrentCategory = -1;

		//
		// Could-be-worst item selection
		//
		if (CurrentCategory != -1 && Epc.m_FakeMouseY < ALLCAT_Y)
		{
			CurrentItem = int(abs((Epc.m_FakeMouseY - ALLCAT_Y) / (ITEMBOX_HEIGHT_CAT + SEPARATOR_HEIGTHT)));
			if (CurrentItem >= PCInventory.GetNbItemInCategory(GetCategory(CurrentCategory)))
				CurrentItem = -1;
		}

		//
		// If there was no item selection, cancel selection
		//
		if (CurrentCategory == -1 || CurrentItem == -1)
		{
			CurrentCategory = -1;
			CurrentItem = -1;
		}

		// If selection has changed, play sound
		if (HoldCategory != -1 && HoldCategory != CurrentCategory || HoldItem != CurrentItem)
			Epc.Pawn.PlaySound(Sound'Interface.Play_NavigatePackSac', SLOT_Interface);

		//
		// Manage Mouse click
		//
		if (Epc.m_FakeMouseClicked)
		{
			// On valid exit, check for any selected item
			if (CurrentCategory != -1 && CurrentItem != -1)
			{
				Item = PCInventory.GetItemInCategory(GetCategory(CurrentCategory), CurrentItem + 1);
				HandleItemSelection(Item, true); // Joshua - true = from tick
			}
			else
			{
				bNeedSheath = false; // Joshua - Reset bNeedSheath when no item is selected
			}
			/*else if (bPreviousConfig)
			{
				PCInventory.SetPreviousConfig();
			}*/

			GotoState('');
			if (!bNeedSheath)
				Owner.GotoState(EchelonMainHud(Owner).RestoreState());
		}

		Epc.m_FakeMouseClicked = false;
	}

function bool KeyEvent(string Key, EInputAction Action, float Delta)
{
	local EInventoryItem Item; // Joshua - Allows the player to press Interaction to select an inventory item in ToggleInventory mode
	local EInventoryItem PreviousItem; // Joshua - Check if gadget changed during bPreviousConfig
	local int HoldCategory, HoldItem;

	if (Action == IST_Press)
	{
		// ignore Timer, reset it now.
		if (bPreviousConfig)
			Timer();

		// Joshua - Controller directional input
		if (eGame.bUseController)
		{
			HoldCategory = CurrentCategory;
			HoldItem = CurrentItem;

			switch (Key)
			{
			case "DPadUp":
			case "AnalogUp":
			case "MoveForward":
				// if over category name and not last item .. move to above item
				// Joshua - Wrap to bottom (0) if at top
				if (CurrentCategory != -1)
				{
					CurrentItem++;
					if (CurrentItem >= PCInventory.GetNbItemInCategory(GetCategory(CurrentCategory)))
						CurrentItem = 0; // Wrap to first item
				}
				break;

			case "DPadDown":
			case "AnalogDown":
			case "MoveBackward":
				// Joshua - Wrap to top if at bottom (first item)
				if (CurrentCategory != -1)
				{
					CurrentItem--;
					if (CurrentItem < 0)
						CurrentItem = PCInventory.GetNbItemInCategory(GetCategory(CurrentCategory)) - 1; // Wrap to last item
				}
				break;

			case "DPadRight":
            case "AnalogRight":
			case "StrafeRight":
				// Joshua - Move right (lower category index), wrap to backpack (-1) if at leftmost category
                CurrentCategory--;

				// Joshua - Skip unavailable categories (but not backpack -1)
                while (CurrentCategory > -1 && !IsCategoryAvailable(GetCategory(CurrentCategory)))
	    			CurrentCategory--;

				// Joshua - If we went past the backpack, wrap to the rightmost available category
				if (CurrentCategory < -1)
				{
					CurrentCategory = PCInventory.GetNumberOfCategories() - 1;
					while (!IsCategoryAvailable(GetCategory(CurrentCategory)) && CurrentCategory > -1)
						CurrentCategory--;
				}

				// Joshua - Always select first item (0) when changing category, or maintain position if it exists
				if (HoldItem == -1)
					CurrentItem = 0;
				else if (CurrentCategory != -1)
					CurrentItem = Min(HoldItem, PCInventory.GetNbItemInCategory(GetCategory(CurrentCategory)) - 1);
				else
					CurrentItem = -1;

				break;

			case "DPadLeft":
            case "AnalogLeft":
			case "StrafeLeft":
				// Joshua -  Move left (higher category index), wrap to backpack (-1) if at rightmost
				CurrentCategory++;

				// Joshua - Find next available category
				while (CurrentCategory < PCInventory.GetNumberOfCategories() && !IsCategoryAvailable(GetCategory(CurrentCategory)))
					CurrentCategory++;

				// Joshua - If we went past the rightmost category, wrap to the backpack (-1)
				if (CurrentCategory >= PCInventory.GetNumberOfCategories())
				{
					CurrentCategory = -1;
				}

				// Joshua - Always select first item (0) when changing category, or maintain position if it exists
				if (HoldItem == -1)
					CurrentItem = 0;
				else if (CurrentCategory != -1)
					CurrentItem = Min(HoldItem, PCInventory.GetNbItemInCategory(GetCategory(CurrentCategory)) - 1);
				else
					CurrentItem = -1;

				break;

			case "FullInventory":
			//case "BackButton":

				// Exit when selecting Fullinventory or ghost
				GotoState('');
				Owner.GotoState(EchelonMainHud(Owner).RestoreState());

				break;
			}

			// If selection has changed, play sound
			if (HoldCategory != CurrentCategory || HoldItem != CurrentItem)
				Epc.Pawn.PlaySound(Sound'Interface.Play_NavigatePackSac', SLOT_Interface);
		}
	}

	if (Key == "QuickInventory")
	{
		// Joshua - Toggle inventory option
		if ((Epc.bToggleInventory && Action == IST_Press) ||
			(!Epc.bToggleInventory && Action == IST_Release))
		{
			// On valid exit, check for any selected item
			if (CurrentCategory != -1 && CurrentItem != -1)
			{
				Item = PCInventory.GetItemInCategory(GetCategory(CurrentCategory), CurrentItem + 1);
				HandleItemSelection(Item);
			}
			else if (bPreviousConfig)
			{
				PreviousItem = PCInventory.GetSelectedItem();
				Item = PCInventory.PreviousEquipedItem;

				if (Item != None)
				{
					// Joshua - Disable crosshair once normal view begins
					EchelonMainHUD(Owner).hud_master = none;
					HandleItemSelection(Item, false, PreviousItem);
				}
			}
			else
			{
				bNeedSheath = false; // Joshua - Reset bNeedSheath when no item is selected
			}

			GotoState('');
			if (!bNeedSheath) // Joshua - Sheath support
				Owner.GotoState(EchelonMainHud(Owner).RestoreState());
		}
	}
	// Joshua - Allows the player to press Interaction to select an inventory item in ToggleInventory mode
	else if (Key == "Interaction" && Epc.bToggleInventory && Action == IST_Press)
	{
		// On valid exit, check for any selected item
		if (CurrentCategory != -1 && CurrentItem != -1)
		{
			Item = PCInventory.GetItemInCategory(GetCategory(CurrentCategory), CurrentItem + 1);
			HandleItemSelection(Item);

			// Exit inventory mode
			GotoState('');
			if (!bNeedSheath) // Joshua - Sheath support
				Owner.GotoState(EchelonMainHud(Owner).RestoreState());
		}
	}

	return false;
}

	function Timer()
	{
		//Log("QUICK" @ Epc.CanAccessQuick() @ !Epc.bStopInput);

		// Get out!
		if (!Epc.CanAccessQuick() || Epc.bStopInput)
		{
			GotoState('');
			Owner.GotoState(EchelonMainHud(Owner).RestoreState());
			return;
		}

        if (Epc.bInteractionPause) // Joshua - Adding interaction pause option
        {
			Epc.SetPause(true);
            Epc.PauseSound(); // Joshua - Pausing sounds here to prevent looping ones from constantly playing when opening inventory, like in Pandora Tomorrow
        }
		else
			Epc.PlayerInput.bStopInputAlternate = true;

		bPreviousConfig = false;

		// Joshua - Track initial controller state and enable fake mouse for keyboard/mouse
		bWasUsingController = eGame.bUseController;
		if (!eGame.bUseController)
			Epc.FakeMouseToggle(true);

		if (!Epc.EPawn.IsPlaying(Sound'Interface.Play_OpenPackSac'))
			Epc.EPawn.PlaySound(Sound'Interface.Play_OpenPackSac', SLOT_Interface);
	}

	// Joshua - Added bMinimal flag
    function PostRender(Canvas C, optional bool bMinimal)
	{
        local ECanvas Canvas;

		// draw normal view until timer expired
		if (bPreviousConfig)
		{
			Global.PostRender(C);
			return;
		}

		// Joshua - Disable crosshair once normal view begins
		EchelonMainHUD(Owner).hud_master = none;

        Canvas = ECanvas(C);

		// Joshua - PS2 HUD
		if (Epc.bPS2HUD)
			DrawHandItemPS2(Canvas, SCREEN_END_Y - eGame.HUD_OFFSET_Y - ITEMBOX_HEIGHT_L - TEXTBOX_HEIGHT - SEPARATOR - PS2_ITEMBOX_HEIGHT_B - SPACE_BETWEEN_BOX - SPACE_EXTRA_GOAL, true);
		else
        	DrawHandItem(Canvas, SCREEN_END_Y - eGame.HUD_OFFSET_Y - ITEMBOX_HEIGHT_L  - TEXTBOX_HEIGHT - ITEMBOX_HEIGHT_B - SPACE_BETWEEN_BOX - SPACE_EXTRA_GOAL, true);
        DrawInfoBar(Canvas);
        DrawNavigationText(Canvas);
        DrawCategory(Canvas);

		// Joshua - Display alarms in widescreen mode even during inventory
		if (eGame.bWidescreenMode > 0 && Epc.bShowHUD && Epc.bShowAlarms && !eLevel.bIgnoreAlarmStage)
			DrawAlarmBox(Canvas);
    }

/*	function Timer()
	{
		Epc.SetPause(true);
		bPreviousConfig = false;

		Epc.FakeMouseToggle(true);

		if (!Epc.EPawn.IsPlaying(Sound'Interface.Play_OpenPackSac'))
		Epc.EPawn.PlaySound(Sound'Interface.Play_OpenPackSac', SLOT_Interface);
	}*/
}

/*-----------------------------------------------------------------------------
                            F U N C T I O N S
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
 Function:      PostBeginPlay

 Description:   -
-----------------------------------------------------------------------------*/
function PostBeginPlay()
{
	Epc = EPlayerController(Owner.Owner);
	if (Epc == None)
		Log("ERROR: Getting PlayerController in quick inv");

	PCInventory = Epc.ePawn.FullInventory;
	if (PCInventory == None)
		Log("Problem to get player inventory in Quick inv. HUD");

    eGame  = EchelonGameInfo(Level.Game);
    eLevel = EchelonLevelInfo(Level);
	bStopDrawing = false;
	iCurrentPos = 0;
	fCurrentPosAccum = 0.0; // Joshua - Accumulates fractional progress for smooth animation at all framerates
	bGoalAnimInitialized = false; // Joshua - Tracks if the goal display animation has been initialized at least once
	fTimerValue = 0.0f;
	bStartTimer = false;
	iAlarmIndex = 0;
	fTime = 0.0f;
	fBlinkTime = 0.0f;
	bStopBlinkRecon = false;
	bStopBlinkGoal = false;
	bStopBlinkNote = false;
	fNbrReconBlink = 0;
	fNbrGoalBlink = 0;
	fNbrNoteBlink = 0;
}

// CRAP CRAP CRAP CRAP CRAP
/*-----------------------------------------------------------------------------
 Function:      GetCategory

 Description:   -
-----------------------------------------------------------------------------*/
function eInvCategory GetCategory(int c)
{
	switch (c)
	{
		case 0: return CAT_MAINGUN;
		case 1: return CAT_GADGETS;
		case 2: return CAT_ITEMS;
		case 3: return CAT_INFO;
	}
}
// CRAP CRAP CRAP CRAP CRAP

/*-----------------------------------------------------------------------------
 Function:      IsCategoryAvailable

 Description:   -
------------------------------------------------------------------------------*/
function bool IsCategoryAvailable(eInvCategory cat)
{
    if (PCInventory.GetNbItemInCategory(cat) == 0)
        return false;

	// Joshua - Sheath support
    /*if (cat != CAT_MAINGUN && (Epc.GetStateName() == 's_FirstPersonTargeting' ||
							   Epc.GetStateName() == 's_RappellingTargeting' ||
							   Epc.GetStateName() == 's_SplitTargeting'))
        return false;
	*/

    return true;
}

/*-----------------------------------------------------------------------------
 Function:      WriteText

 Description:   -
-----------------------------------------------------------------------------*/
function WriteText(ECanvas Canvas, float X, float Y, coerce string t, Color c)
{
	Canvas.DrawColor = c;
	Canvas.SetPos(X, Y);
	Canvas.DrawText(t, false);
	Canvas.DrawColor = HUDColor;
}

// Joshua - PS2 ECanvas defines TextBlack as 20 against the PC's 51, which is why its inventory text is darker
function color GetTextBlack(ECanvas Canvas)
{
	local color C;

	C = Canvas.TextBlack;
	if (Epc.bPS2HUD)
	{
		C.R = 20;
		C.G = 20;
		C.B = 20;
	}
	return C;
}

/*-----------------------------------------------------------------------------
 Function:      DrawStealthMeter

 Description:   -
-----------------------------------------------------------------------------*/
function DrawStealthMeter(ECanvas Canvas)
{
    local int xPos, yPos, xBkgPos, yBkgPos, stealStatusWidth, stealStatusHeight, i;
    local float  visibility, vPos;

	// Joshua - PS2 HUD
	if (Epc.bPS2HUD)
	{
		DrawStealthMeterPS2(Canvas);
		return;
	}

    xPos = SCREEN_END_X - eGame.HUD_OFFSET_X - ITEMBOX_WIDTH_L;
    yPos = SCREEN_END_Y - eGame.HUD_OFFSET_Y - ITEMBOX_HEIGHT_L * 2 - ITEMBOX_HEIGHT_B - SPACE_BETWEEN_BOX * 2 - SPACE_EXTRA_GOAL;

	DrawBoxBorders(Canvas, xPos, yPos, ITEMBOX_WIDTH_L, ITEMBOX_HEIGHT_L, , true);

    xBkgPos = xPos + 5;
    yBkgPos = yPos + 6;

    // METER BORDERS //

    xPos += (ITEMBOX_WIDTH_L - STEALTH_METER_WIDTH) / 2;
    yPos += (ITEMBOX_HEIGHT_L - STEALTH_METER_HEIGHT) / 2 + 1;

    Canvas.DrawLine(xPos + 1, yPos, STEALTH_METER_WIDTH - 2, 1, Canvas.black, BLACK_BORDER_ALPHA, eLevel.TGAME);
    Canvas.DrawLine(xPos + 1, yPos + STEALTH_METER_HEIGHT - 1, STEALTH_METER_WIDTH - 2, 1, Canvas.black, BLACK_BORDER_ALPHA, eLevel.TGAME);
    Canvas.DrawLine(xPos, yPos + 1, 1, STEALTH_METER_HEIGHT - 2, Canvas.black, BLACK_BORDER_ALPHA, eLevel.TGAME);
    Canvas.DrawLine(xPos + STEALTH_METER_WIDTH - 1, yPos + 1, 1, STEALTH_METER_HEIGHT - 2, Canvas.black, BLACK_BORDER_ALPHA, eLevel.TGAME);

    Canvas.DrawLine(xPos + 1, yPos + 1, 1, 1, Canvas.black, BLACK_BORDER_ALPHA, eLevel.TGAME);
    Canvas.DrawLine(xPos + 1, yPos + STEALTH_METER_HEIGHT - 2, 1, 1, Canvas.black, BLACK_BORDER_ALPHA, eLevel.TGAME);
    Canvas.DrawLine(xPos + STEALTH_METER_WIDTH - 2, yPos + 1, 1, 1, Canvas.black, BLACK_BORDER_ALPHA, eLevel.TGAME);
    Canvas.DrawLine(xPos + STEALTH_METER_WIDTH - 2, yPos + STEALTH_METER_HEIGHT - 2, 1, 1, Canvas.black, BLACK_BORDER_ALPHA, eLevel.TGAME);

    stealStatusWidth  = (STEALTH_METER_WIDTH - 2 - (NB_STEALTH_STATUS - 1)) / NB_STEALTH_STATUS;
    stealStatusHeight = (STEALTH_METER_HEIGHT - 3) / 2;

    for (i = 0; i < NB_STEALTH_STATUS - 1; i++)
    {
        Canvas.DrawLine(xPos + (i + 1) * (stealStatusWidth + 1), yPos + 1, 1, stealStatusHeight, Canvas.black, BLACK_BORDER_ALPHA, eLevel.TGAME);
        Canvas.DrawLine(xPos + (i + 1) * (stealStatusWidth + 1), yPos + STEALTH_METER_HEIGHT - stealStatusHeight - 1, 1, stealStatusHeight, Canvas.black, BLACK_BORDER_ALPHA, eLevel.TGAME);
    }

    Canvas.SetDrawColor(128, 128, 128, BLACK_BORDER_ALPHA);
    Canvas.SetPos(xPos + 1, yPos);
    eLevel.TMENU.DrawTileFromManager(Canvas, eLevel.TMENU.slidder_degrade, STEALTH_METER_WIDTH - 2, STEALTH_METER_HEIGHT, 0, 0, eLevel.TMENU.GetWidth(eLevel.TMENU.slidder_degrade), 1);

    visibility = Epc.ePawn.Visibilityfactor;

    // METER //
    if (visibility >= FULLY_VISIBLE_VALUE)
        visibility = FULLY_VISIBLE_VALUE;

    if (visibility < eGame.VisBarelyThreshold)
    {
        vPos = (visibility / eGame.VisBarelyThreshold) * stealStatusWidth;
        DrawStealthMeterSelectBox(Canvas, xPos + 1 + vPos, yPos - 2);
    }
    else if (visibility < eGame.VisPartiallyThreshold)
    {
        vPos = ((visibility - eGame.VisBarelyThreshold) / (eGame.VisPartiallyThreshold - eGame.VisBarelyThreshold)) * (stealStatusWidth + 1);
        DrawStealthMeterSelectBox(Canvas, xPos + stealStatusWidth + 1 + vPos, yPos - 2);
    }
    else if (visibility < eGame.VisMostlyThreshold)
    {
        vPos = ((visibility - eGame.VisPartiallyThreshold) / (eGame.VisMostlyThreshold - eGame.VisPartiallyThreshold)) * (stealStatusWidth + 1);
        DrawStealthMeterSelectBox(Canvas, xPos + (stealStatusWidth + 1) * 2 + vPos, yPos - 2);
    }
    else if (visibility < eGame.VisFullyThreshold)
    {
        vPos = ((visibility - eGame.VisMostlyThreshold) / (eGame.VisFullyThreshold - eGame.VisMostlyThreshold)) * (stealStatusWidth + 1);
        DrawStealthMeterSelectBox(Canvas, xPos + (stealStatusWidth + 1) * 3 + vPos, yPos - 2);
    }
    else //if (visibility < FULLY_VISIBLE_VALUE)
    {
        vPos = ((visibility - eGame.VisFullyThreshold) / (FULLY_VISIBLE_VALUE - eGame.VisFullyThreshold)) * (stealStatusWidth + 1 - 6);
        DrawStealthMeterSelectBox(Canvas, xPos + (stealStatusWidth + 1) * 4 + vPos, yPos - 2);
    }

    // BACKGROUND //
    Canvas.SetDrawColor(64, 64, 64, 255);
    Canvas.Style = ERenderStyle.STY_Modulated;

    Canvas.SetPos(xBkgPos, yBkgPos);
    Canvas.DrawTile(Texture'HUD.HUD.ETMenuBar', ITEMBOX_WIDTH_L - 10, ITEMBOX_HEIGHT_L - 10, 0, 0, 128, 2);

    Canvas.Style = ERenderStyle.STY_Normal;
}

/*-----------------------------------------------------------------------------
 Function:      DrawStealthMeterSelectBox

 Description:   -
-----------------------------------------------------------------------------*/
function DrawStealthMeterSelectBox(ECanvas Canvas, int xPos, int yPos)
{
    Canvas.DrawLine(xPos + 1, yPos + 1, 4, ITEMBOX_HEIGHT_L - 14, Canvas.white, 192, eLevel.TGAME);

    Canvas.DrawColor = HUDColor;
    Canvas.DrawColor.A = BLACK_BORDER_ALPHA;

    // TOP LEFT CORNER //
    Canvas.SetPos(xPos, yPos);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.li_coin, 2, 2, 2, 0, -2, 2);

    // BOTTOM LEFT CORNER //
    Canvas.SetPos(xPos, yPos + ITEMBOX_HEIGHT_L - 14);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.li_coin, 2, 2, 2, 2, -2, -2);

    // TOP RIGHT CORNER //
    Canvas.SetPos(xPos + 4, yPos);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.li_coin, 2, 2, 0, 0, 2, 2);

    // BOTTOM RIGHT CORNER //
    Canvas.SetPos(xPos + 4, yPos + ITEMBOX_HEIGHT_L - 14);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.li_coin, 2, 2, 0, 2, 2, -2);

    // TOP BORDER //
    Canvas.SetPos(xPos + 2, yPos);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.sl_stroke, 2, 1, 0, 0, 1, 1);

    // BOTTOM BORDER //
    Canvas.SetPos(xPos + 2, yPos + ITEMBOX_HEIGHT_L - 13);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.sl_stroke, 2, 1, 0, 0, 1, 1);

    // LEFT BORDER //
    Canvas.SetPos(xPos, yPos + 2);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.sl_stroke, 1, ITEMBOX_HEIGHT_L - 16, 0, 0, 1, 1);

    // RIGHT BORDER //
    Canvas.SetPos(xPos + 5, yPos + 2);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.sl_stroke, 1, ITEMBOX_HEIGHT_L - 16, 0, 0, 1, 1);
}

/*-----------------------------------------------------------------------------
 Function:      DrawRateOfFire

 Description:   -
-----------------------------------------------------------------------------*/
function DrawRateOfFire(ECanvas Canvas)
{
    local int xPos, yPos, sel, j;
    local eWeapon selWeapon;

    xPos = SCREEN_END_X - eGame.HUD_OFFSET_X - ITEMBOX_WIDTH_L;
    yPos = SCREEN_END_Y - eGame.HUD_OFFSET_Y - ITEMBOX_HEIGHT_L - SPACE_EXTRA_GOAL;

	DrawBoxBorders(Canvas, xPos, yPos, ITEMBOX_WIDTH_L, ITEMBOX_HEIGHT_L);

    // RATE OF FIRE //
    selWeapon = eWeapon(PCInventory.GetSelectedItem());

    Canvas.DrawColor = HUDColor;

    if (selWeapon != None)
    {
        // Single //
        if (!selWeapon.IsROFModeAvailable(ROF_Single))
            Canvas.DrawColor.A = 25;
        else if (selWeapon.eROFMode == ROF_Single)
            Canvas.DrawColor.A = BLACK_BORDER_ALPHA;
        else
            Canvas.DrawColor.A = INSIDE_BORDER_ALPHA;

        Canvas.SetPos(xPos + 16, yPos + 8);
		Canvas.Style = ERenderStyle.STY_Alpha;
        eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_fire, 5, 8, 0, 0, 5, 8);
		Canvas.Style = ERenderStyle.STY_Normal;

        // Burst // Joshua - Restoring burst fire from early Splinter Cell builds
		if (Epc.bF2000BurstFire)
		{
			if (!selWeapon.IsROFModeAvailable(ROF_Burst))
				Canvas.DrawColor.A = 25;
			else if (selWeapon.eROFMode == ROF_Burst)
				Canvas.DrawColor.A = BLACK_BORDER_ALPHA;
			else
				Canvas.DrawColor.A = INSIDE_BORDER_ALPHA;

			for (j = 0; j < 3; j++)
			{
				Canvas.SetPos(xPos + 30 + j * 5, yPos + 8);
				Canvas.Style = ERenderStyle.STY_Alpha;
				eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_fire, 5, 8, 0, 0, 5, 8);
				Canvas.Style = ERenderStyle.STY_Normal;
			}
		}

        // Auto //
        if (!selWeapon.IsROFModeAvailable(ROF_Auto))
            Canvas.DrawColor.A = 25;
        else if (selWeapon.eROFMode == ROF_Auto)
            Canvas.DrawColor.A = BLACK_BORDER_ALPHA;
        else
            Canvas.DrawColor.A = INSIDE_BORDER_ALPHA;

       for (j = 0; j < 5; j++)
       {
            Canvas.SetPos(xPos + 54 + j * 5, yPos + 8);
			Canvas.Style = ERenderStyle.STY_Alpha;
            eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_fire, 5, 8, 0, 0, 5, 8);
			Canvas.Style = ERenderStyle.STY_Normal;
       }
    }
}

function GetWeaponInfo(EWeapon Weapon, out int nbAmmo, out int nbClip)
{
	local float f;

	nbAmmo = int(float(Weapon.ClipAmmo) / float(Weapon.ClipMaxAmmo) * 10.0f + 0.99f);

    nbClip = (Weapon.Ammo - Weapon.ClipAmmo) / Weapon.ClipMaxAmmo;
	f = float(Weapon.Ammo - Weapon.ClipAmmo) / Weapon.ClipMaxAmmo;
	if (f - nbClip > 0)
		nbClip++;
}

/*-----------------------------------------------------------------------------
 Function:      DrawHandItem

 Description:   -
-----------------------------------------------------------------------------*/
function DrawHandItem(ECanvas Canvas, int yPos, bool bDisplayState)
{
    local int xPos, width, i, offset, nbAmmo, nbClip, maxClip;
    local float xLen, yLen;
    local EInventoryItem Item;
    local EMainGun MainGun;
    local EWeapon Weapon;
    local ESecondaryAmmo SecAmmo;
    local string szText;

    Canvas.DrawColor = HUDColor;
    Canvas.Font = Canvas.ETextFont;

    Item = PCInventory.GetSelectedItem();

    // SET BOX SIZE //
	MainGun = EMainGun(Item);
	if (MainGun != None && MainGun.SecondaryAmmo != None)
    {
        xPos  = SCREEN_END_X - eGame.HUD_OFFSET_X - ITEMBOX_WIDTH_B;
        width = ITEMBOX_WIDTH_B;
        offset = SEC_AMMO_WIDTH;
    }
    else
    {
        xPos = SCREEN_END_X - eGame.HUD_OFFSET_X - ITEMBOX_WIDTH_L;
        width = ITEMBOX_WIDTH_L;
        offset = 0;
    }

    // BOX //
	DrawBoxBorders(Canvas, xPos, yPos, width, ITEMBOX_HEIGHT_B);

    Item = PCInventory.GetSelectedItem();
    if (Item != None)
    {
        Canvas.SetDrawColor(64, 64, 64);
        Canvas.Style = ERenderStyle.STY_Modulated;

        // draw icon //
        Canvas.SetPos(xPos + width - ITEMBOX_WIDTH_L + 4, yPos + 4);
        eLevel.TICON.DrawTileFromManager(Canvas, Item.HUDTex, eLevel.TICON.GetWidth(Item.HUDTex), eLevel.TICON.GetHeight(Item.HUDTex), 0, 0, eLevel.TICON.GetWidth(Item.HUDTex), eLevel.TICON.GetHeight(Item.HUDTex));

        Canvas.Style = ERenderStyle.STY_Normal;
    }

    // WEAPON DISPLAY //
    Weapon = EWeapon(Item);
	if (Weapon != None)
	{
        Canvas.DrawColor = Canvas.TextBlack;
        Canvas.SetPos(xPos + offset + 36, yPos + 29);
        Canvas.DrawTextRightAligned(string(Weapon.Ammo));

        Canvas.DrawColor = HUDColor;

		GetWeaponInfo(Weapon, nbAmmo, nbClip);

        for (i = 0; i < 10; i++)
		{
            Canvas.DrawColor.A = BLACK_BORDER_ALPHA;

			Canvas.SetPos(xPos + offset + 38 + i * 5, yPos + 35);
			Canvas.Style = ERenderStyle.STY_Alpha;
            eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.sl_stroke, 3, 1, 0, 0, 1, 1);
			Canvas.Style = ERenderStyle.STY_Normal;

            if (i < nbAmmo)
                Canvas.DrawColor.A = BLACK_BORDER_ALPHA;
            else
                Canvas.DrawColor.A = INSIDE_BORDER_ALPHA;

            Canvas.SetPos(xPos + offset + 38 + i * 5, yPos + 37);
			Canvas.Style = ERenderStyle.STY_Alpha;
            eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bullet, 3, 5, 0, 0, 3, 5);
			Canvas.Style = ERenderStyle.STY_Normal;

            if (i < nbClip)
            {
                Canvas.DrawColor.A = BLACK_BORDER_ALPHA;

                Canvas.SetPos(xPos + offset + 38 + i * 5, yPos + 30);
				Canvas.Style = ERenderStyle.STY_Alpha;
                eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_clip, 3, 4, 0, 0, 3, 4);
				Canvas.Style = ERenderStyle.STY_Normal;
            }
		}

        Canvas.DrawColor = HUDColor;

        // SECONDARY AMMO //
        if (MainGun != None && MainGun.SecondaryAmmo != None)
        {
            SecAmmo = ESecondaryAmmo(MainGun.SecondaryAmmo);

            Canvas.SetPos(xPos + SEC_AMMO_WIDTH + 1, yPos + 6);
            eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_v2, 4, ITEMBOX_HEIGHT_B - 10, 0, 0, 4, 1);

            if (SecAmmo.MaxQuantity > 1)
            {
                szText = string(SecAmmo.Quantity);
                Canvas.TextSize(szText, xLen, yLen);
                WriteText(Canvas, xPos + 3 + SEC_AMMO_WIDTH / 2 - xLen / 2, yPos + 30, szText, Canvas.TextBlack);
            }

            // DRAW ICON //
			Canvas.SetDrawColor(64, 64, 64);
            Canvas.Style = ERenderStyle.STY_Modulated;

            Canvas.SetPos(xPos + 5, yPos + 5);
            eLevel.TICON.DrawTileFromManager(Canvas, SecAmmo.HUDTexSD, eLevel.TICON.GetWidth(SecAmmo.HUDTexSD), eLevel.TICON.GetHeight(SecAmmo.HUDTexSD), 0, 0, eLevel.TICON.GetWidth(SecAmmo.HUDTexSD), eLevel.TICON.GetHeight(SecAmmo.HUDTexSD));

            Canvas.Style = ERenderStyle.STY_Normal;
        }
    }
    else if (Item != None && Item.MaxQuantity > 1)
    {
		WriteText(Canvas, xPos + 70, yPos + 9, "x", Canvas.TextBlack);

        if (Item.Quantity < 10)
        {
            if (Item.Quantity == 1)
                WriteText(Canvas, xPos + 69, yPos + 24, Item.Quantity, Canvas.TextBlack);
            else
                WriteText(Canvas, xPos + 70, yPos + 24, Item.Quantity, Canvas.TextBlack);
        }
        else
            WriteText(Canvas, xPos + 65, yPos + 24, Item.Quantity, Canvas.TextBlack);
    }

    // NOT SELECTED FILTER (Controller only) //
    if (bDisplayState && eGame.bUseController)
    {
        if (!(CurrentCategory == -1))
        {
			Canvas.Style = ERenderStyle.STY_Alpha;
            Canvas.DrawLine(xPos + offset + 5, yPos + 6, ITEMBOX_WIDTH_L - 10, ITEMBOX_HEIGHT_B - 10, Canvas.black, INSIDE_BORDER_ALPHA, eLevel.TGAME);

            if (MainGun != None && MainGun.SecondaryAmmo != None)
                Canvas.DrawLine(xPos + 5, yPos + 6, SEC_AMMO_WIDTH - 4, ITEMBOX_HEIGHT_B - 10, Canvas.black, INSIDE_BORDER_ALPHA, eLevel.TGAME);
			Canvas.Style = ERenderStyle.STY_Normal;
         }
    }

    Canvas.DrawColor = HUDColor;
    Canvas.DrawColor.A = 128;
    if (bDisplayState && eGame.bUseController && CurrentCategory == -1)
    {
		Canvas.Style = ERenderStyle.STY_Alpha;
        Canvas.SetPos(xPos + width - ITEMBOX_WIDTH_L + 5, yPos + 6);
        eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_light, 35, 37, 0, 2, 35, 37);
		Canvas.Style = ERenderStyle.STY_Normal;
    }
}

/*-----------------------------------------------------------------------------
 Function:      DrawInfoBar

 Description:   -
-----------------------------------------------------------------------------*/
function DrawInfoBar(ECanvas Canvas)
{
	local EInventoryItem Item;
    local int xPos, yPos, nbCat, width;
	local float xLen, yLen;

	nbCat = PCInventory.GetNumberOfCategories();
	width = FIRSTCAT_OFFSET + nbCat * ITEMBOX_WIDTH_L + (nbCat - 1) * SPACE_BETWEEN_CAT;
    xPos = SCREEN_END_X - eGame.HUD_OFFSET_X - FIRSTCAT_OFFSET - nbCat * ITEMBOX_WIDTH_L - (nbCat - 1) * SPACE_BETWEEN_CAT;
    yPos = SCREEN_END_Y - eGame.HUD_OFFSET_Y - ITEMBOX_HEIGHT_L - SPACE_EXTRA_GOAL;

	// Joshua - PS2 HUD
	if (Epc.bPS2HUD)
	{
		DrawBoxBordersPS2(Canvas, xPos, yPos - 1, width, ITEMBOX_HEIGHT_L + 1, 1);

		// Joshua - Center the text on the PS2 bar (center at yPos + 12, text drawn at yPos + 5) for any font height
		Canvas.Font = Canvas.ETextFont;
		Canvas.TextSize("T", xLen, yLen);
		yPos += int(7 - yLen / 2);
	}
	else
		DrawBoxBorders(Canvas, xPos, yPos, width, ITEMBOX_HEIGHT_L);

    // No current cursor over item
	if (CurrentCategory == -1 || CurrentItem == -1)
	{
		Canvas.Font = Canvas.ETextFont;
		Canvas.DrawColor = GetTextBlack(Canvas);
		Canvas.SetPos(xPos + width - 15, yPos + 5);

		if ((Epc.CurrentGoalSection != "") && (Epc.CurrentGoalKey != "") && (Epc.CurrentGoalPackage != ""))
		{
			if (Localize(Epc.CurrentGoalSection, Epc.CurrentGoalKey, Epc.CurrentGoalPackage) != "(null)")
			{
				Canvas.DrawTextRightAligned(Localize(Epc.CurrentGoalSection, Epc.CurrentGoalKey, Epc.CurrentGoalPackage));
			}
		}
		return;
	}


    Canvas.Font = Canvas.ETextFont;
    Canvas.DrawColor = GetTextBlack(Canvas);

	Item = PCInventory.GetItemInCategory(GetCategory(CurrentCategory), CurrentItem + 1);
    if (Item != None)
    {
        Canvas.SetPos(xPos + width - 15, yPos + 5);
        WriteText(Canvas, xPos + 15, yPos + 5, Localize("InventoryItem", Item.ItemName, "Localization\\HUD"), GetTextBlack(Canvas));
    }
}

/*-----------------------------------------------------------------------------
 Function:      DrawNavigationText

 Description:   -
-----------------------------------------------------------------------------*/
function DrawNavigationText(ECanvas Canvas)
{
    local int xPos, yPos, width, j, hold, nbCat;
    local float xLen, yLen;
    local bool bBackPack;
    local string szText;
    local color drawColor;

    //Canvas.Font = Font'EHUDFont';
	Canvas.Font = Font'ETextFont';
    Canvas.DrawColor = HUDColor;

    nbCat = PCInventory.GetNumberOfCategories();

    width = FIRSTCAT_OFFSET + nbCat * ITEMBOX_WIDTH_L + (nbCat - 1) * SPACE_BETWEEN_CAT;
    xPos  = SCREEN_END_X - eGame.HUD_OFFSET_X - FIRSTCAT_OFFSET - nbCat * ITEMBOX_WIDTH_L - (nbCat - 1) * SPACE_BETWEEN_CAT;
    yPos = SCREEN_END_Y - eGame.HUD_OFFSET_Y - ITEMBOX_HEIGHT_L - (TEXTBOX_HEIGHT + SPACE_BETWEEN_BOX) - SPACE_EXTRA_GOAL;

	// Joshua - PS2 HUD
	if (Epc.bPS2HUD)
	{
		DrawBoxBordersPS2(Canvas, xPos, yPos - 3, width, TEXTBOX_HEIGHT + 3, 0, false, true);
		Canvas.DrawColor.A = 255;

		// Joshua - Center the labels on the PS2 bar (center at yPos + 10, labels drawn at yPos + 4) for any font height
		Canvas.TextSize("T", xLen, yLen);
		yPos += int(6 - yLen / 2);
	}
	else
	{
		DrawBoxBorders(Canvas, xPos, yPos, width, TEXTBOX_HEIGHT, true);

		// FILL IN BLACK //
		Canvas.DrawColor.A = 255 * 0.60;
		Canvas.SetPos(xPos + 4, yPos + 3);

		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.sl_stroke, width - 9, TEXTBOX_HEIGHT - 7, 0, 0, 1, 1);
	}

    // Joshua - On controller, highlight backpack when no category selected
    if (eGame.bUseController && CurrentCategory == -1)
        drawColor = TextSelectedColor;
    else
        drawColor = TextColor;

    szText = PCInventory.GetPackageName();
    Canvas.TextSize(szText, xLen, yLen);
    WriteText(Canvas, xPos + width - ITEMBOX_WIDTH_L / 2 - xLen / 2, yPos + 4, szText, drawColor);

    hold = CurrentCategory;
    for (j = 0; j < nbCat; j++)
    {
        CurrentCategory = j;
        szText = PCInventory.GetCategoryName(GetCategory(CurrentCategory));

        if (j == hold)
        {
            drawColor = TextSelectedColor;
            szText = "-" $ szText $ "-";
        }
        else if (IsCategoryAvailable(GetCategory(j)))
            drawColor = TextColor;
        else
            drawColor = TextDisabledColor;

        Canvas.TextSize(szText, xLen, yLen);
        WriteText(Canvas, xPos + width - FIRSTCAT_OFFSET - j * (ITEMBOX_WIDTH_L + SPACE_BETWEEN_CAT) - ITEMBOX_WIDTH_L / 2 - xLen / 2, yPos + 4, szText, drawColor);
    }
    CurrentCategory = hold;
}

//------------------------------------------------------------------------
// Description
//		Draw a standard 3d-style quick inventory box
//------------------------------------------------------------------------
function DrawBoxBorders(ECanvas Canvas, int xPos, int yPos, int width, int height, optional bool bNoDrawBackGround, optional bool bOpacityOnly)
{
    Canvas.DrawColor = HUDColor;

	Canvas.Style = ERenderStyle.STY_Alpha;
    // TOP LEFT CORNER //
    Canvas.SetPos(xPos, yPos);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin1, 8, 7, 0, 7, 8, -7);

    // TOP RIGHT CORNER //
    Canvas.SetPos(xPos + width - 8, yPos);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin1, 8, 7, 8, 7, -8, -7);

    // BOTTOM LEFT CORNER //
    Canvas.SetPos(xPos, yPos + height - 4);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin2, 8, 4, 8, 0, -8, 4);

    // BOTTOM RIGHT CORNER //
    Canvas.SetPos(xPos + width - 8, yPos + height - 7);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_coin1, 8, 7, 8, 0, -8, 7);

    // TOP BORDER //
    Canvas.SetPos(xPos + 8, yPos);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_h, width - 16, 6, 0, 6, 1, -6);

    // BOTTOM BORDER //
    Canvas.SetPos(xPos + 8, yPos + height - 4);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_h2, width - 13, 4, 0, 0, 1, 4);

    // LEFT BORDER //
    Canvas.SetPos(xPos, yPos + 7);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_v, 5, height - 11, 0, 0, 5, 1);

    // RIGHT BORDER //
    Canvas.SetPos(xPos + width - 5, yPos + 7);
    eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bord_v, 5, height - 11, 5, 0, -5, 1);

	if (bNoDrawBackGround)
		return;

    // OPACITY BACKGROUND //
    Canvas.DrawLine(xPos + 5, yPos + 6, width - 10, height - 10, Canvas.white, -1, eLevel.TGAME);
    Canvas.DrawRectangle(xPos + 5, yPos + 6, width - 10, height - 10, 1, Canvas.black, INSIDE_BORDER_ALPHA, eLevel.TGAME);

	if (bOpacityOnly)
		return;

    // TRANSPARENCY BACKGROUND //
    Canvas.SetDrawColor(64, 64, 64, 255);
    Canvas.Style = ERenderStyle.STY_Modulated;

    Canvas.SetPos(xPos + 5, yPos + 6);
    Canvas.DrawTile(Texture'HUD.HUD.ETMenuBar', width - 10, height - 10, 0, 0, 128, 2);

    Canvas.Style = ERenderStyle.STY_Normal;
}

/*-----------------------------------------------------------------------------
 Function:      DrawCategory

 Description:   -
-----------------------------------------------------------------------------*/
function DrawCategory(ECanvas Canvas)
{
    local int xPos, yPos, xLightPos, yLightPos, i, nbItems, height, CatIndex;
	local int startCat, EndCat; // Joshua - Option to hide inactive categories on controller

	// Joshua - Option to hide inactive categories on controller
	if (Epc.bHideInactiveCategories && eGame.bUseController)
	{
        if (CurrentCategory == -1)
            return;

        StartCat = CurrentCategory;
        EndCat = CurrentCategory;
	}
    else
    {
        StartCat = 0;
        EndCat = PCInventory.GetNumberOfCategories() /*-1*/;
    }

	//for (CatIndex = 0; CatIndex < PCInventory.GetNumberOfCategories()/*-1*/; CatIndex++)
	for (CatIndex = StartCat; CatIndex <= EndCat; CatIndex++)
	{
		// Filter not-available categories
		if (!IsCategoryAvailable(GetCategory(CatIndex)))
			continue;

		// Filter empty categories
		nbItems = PCInventory.GetNbItemInCategory(GetCategory(CatIndex));
		if (nbItems == 0)
			continue;

		xPos = SCREEN_END_X - eGame.HUD_OFFSET_X - FIRSTCAT_OFFSET - (CatIndex + 1) * ITEMBOX_WIDTH_L - CatIndex * SPACE_BETWEEN_CAT;
		yPos = SCREEN_END_Y - eGame.HUD_OFFSET_Y - ITEMBOX_HEIGHT_L - (TEXTBOX_HEIGHT + SPACE_BETWEEN_BOX) - SPACE_EXTRA_GOAL;

		height = nbItems * ITEMBOX_HEIGHT_CAT + (nbItems - 1) * SEPARATOR_HEIGTHT + 12;

		Canvas.Style = ERenderStyle.STY_Alpha;
		// Joshua - PS2 HUD keeps the PC category width so mouse selection still lines up
		if (Epc.bPS2HUD)
			DrawBoxBordersPS2(Canvas, xPos, yPos - height, ITEMBOX_WIDTH_L, height, 1);
		else
			DrawBoxBorders(Canvas, xPos, yPos - height, ITEMBOX_WIDTH_L, height);
		Canvas.Style = ERenderStyle.STY_Normal;

		// SEPARATOR //
		Canvas.DrawColor = HUDColor;

		// ITEMS //
		for (i = 1; i <= nbItems; i++)
		{
			Canvas.Style = ERenderStyle.STY_Alpha;
			Canvas.DrawLine(xPos + 7, yPos - ITEMBOX_HEIGHT_CAT * i - SEPARATOR_HEIGTHT * i - 5, ITEMBOX_WIDTH_L - 14, 1, Canvas.black, INSIDE_BORDER_ALPHA, eLevel.TGAME);
			Canvas.DrawLine(xPos + 6, yPos - ITEMBOX_HEIGHT_CAT * i - SEPARATOR_HEIGTHT * i - 6, 1, 3, Canvas.black, INSIDE_BORDER_ALPHA, eLevel.TGAME);
			Canvas.DrawLine(xPos + ITEMBOX_WIDTH_L - 7, yPos - ITEMBOX_HEIGHT_CAT * i - SEPARATOR_HEIGTHT * i - 6, 1, 3, Canvas.black, INSIDE_BORDER_ALPHA, eLevel.TGAME);

			if (CurrentCategory == CatIndex && i - 1 == CurrentItem)
			{
				xLightPos = xPos + 5;
				yLightPos = yPos - ITEMBOX_HEIGHT_CAT * i - SEPARATOR_HEIGTHT * i - 4;
				DrawItem(Canvas, xPos + 5,  yPos - ITEMBOX_HEIGHT_CAT * i - SEPARATOR_HEIGTHT * i - 4, PCInventory.GetItemInCategory(GetCategory(CatIndex), i), true);
			}
			else
			{
				DrawItem(Canvas, xPos + 5,  yPos - ITEMBOX_HEIGHT_CAT * i - SEPARATOR_HEIGTHT * i - 4, PCInventory.GetItemInCategory(GetCategory(CatIndex), i), false);
			}
			Canvas.Style = ERenderStyle.STY_Normal;
		}

		// LIGHT //
		if (CurrentCategory == CatIndex && CurrentItem > -1)
		{
			Canvas.SetDrawColor(128, 128, 128, 128);
			Canvas.SetPos(xLightPos, yLightPos);
			Canvas.Style = ERenderStyle.STY_Alpha;
			eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_light, 35, ITEMBOX_HEIGHT_CAT, 0, 1, 35, ITEMBOX_HEIGHT_CAT);
			Canvas.Style = ERenderStyle.STY_Normal;
		}
	}
}

/*-----------------------------------------------------------------------------
 Function:      DrawItem

 Description:   -
-----------------------------------------------------------------------------*/
function DrawItem(ECanvas Canvas, int xPos, int yPos, EInventoryItem Item, bool bSelected)
{
    local int i, nbAmmo, nbClip;
    local EMainGun MainGun;
    local EWeapon Weapon;
    local bool bEquipedItem;
    local color txtColor;

    Canvas.DrawColor = HUDColor;
    Canvas.Font = Canvas.ETextFont;

    MainGun = EMainGun(PCInventory.GetSelectedItem());
    if (Item == PCInventory.GetSelectedItem() || (MainGun != None && MainGun.SecondaryAmmo != None && Item == MainGun.SecondaryAmmo))
       bEquipedItem = true;
    else
       bEquipedItem = false;

    Canvas.SetDrawColor(64, 64, 64);

    Canvas.Style = ERenderStyle.STY_Modulated;

    Canvas.SetPos(xPos, yPos);
    eLevel.TICON.DrawTileFromManager(Canvas, Item.HUDTex, eLevel.TICON.GetWidth(Item.HUDTex), eLevel.TICON.GetHeight(Item.HUDTex), 0, 0, eLevel.TICON.GetWidth(Item.HUDTex), eLevel.TICON.GetHeight(Item.HUDTex));

    Canvas.Style = ERenderStyle.STY_Normal;

	//return;

      // WEAPON DISPLAY //
    Weapon = EWeapon(Item);
	if (Weapon != None)
	{
        Canvas.DrawColor = GetTextBlack(Canvas);

        Canvas.SetPos(xPos + 31, yPos + 25);
        Canvas.DrawTextRightAligned(String(Weapon.Ammo));

        Canvas.DrawColor = HUDColor;

		GetWeaponInfo(Weapon, nbAmmo, nbClip);

        for (i = 0; i < 10; i++)
		{
            Canvas.DrawColor = HUDColor;
            if (bEquipedItem)
                Canvas.DrawColor.A = INSIDE_BORDER_ALPHA;
            else
                Canvas.DrawColor.A = BLACK_BORDER_ALPHA;

			Canvas.SetPos(xPos + 33 + i * 5, yPos + 31);
			Canvas.Style = ERenderStyle.STY_Alpha;
            eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.sl_stroke, 3, 1, 0, 0, 1, 1);
			Canvas.Style = ERenderStyle.STY_Normal;

            if (i < nbAmmo)
            {
                if (bEquipedItem)
                    Canvas.DrawColor.A = INSIDE_BORDER_ALPHA;
                else
                    Canvas.DrawColor.A = BLACK_BORDER_ALPHA;
            }
            else
            {
                if (bEquipedItem)
                    Canvas.DrawColor.A = INSIDE_BORDER_ALPHA / 2;
                else
                    Canvas.DrawColor.A = INSIDE_BORDER_ALPHA;
            }

            Canvas.SetPos(xPos + 33 + i * 5, yPos + 33);
			Canvas.Style = ERenderStyle.STY_Alpha;
            eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_bullet, 3, 5, 0, 0, 3, 5);
			Canvas.Style = ERenderStyle.STY_Normal;

            if (i < nbClip)
            {
                if (bEquipedItem)
                    Canvas.DrawColor.A = INSIDE_BORDER_ALPHA;
                else
                    Canvas.DrawColor.A = BLACK_BORDER_ALPHA;

                Canvas.SetPos(xPos + 33 + i * 5, yPos + 26);
				Canvas.Style = ERenderStyle.STY_Alpha;
                eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_clip, 3, 4, 0, 0, 3, 4);
				Canvas.Style = ERenderStyle.STY_Normal;
            }
		}
    }
	else if (Item != None && Item.MaxQuantity > 1)
    {
        txtColor = GetTextBlack(Canvas);

		WriteText(Canvas, xPos + 65, yPos + 5, "x", txtColor);

        if (Item.Quantity < 10)
        {
            if (Item.Quantity == 1)
                WriteText(Canvas, xPos + 64, yPos + 20, Item.Quantity, txtColor);
            else
                WriteText(Canvas, xPos + 65, yPos + 20, Item.Quantity, txtColor);
        }
        else
            WriteText(Canvas, xPos + 60, yPos + 20, Item.Quantity, txtColor);
    }

    if (!bSelected)
	{
		Canvas.Style = ERenderStyle.STY_Alpha;
        Canvas.DrawLine(xPos, yPos - 1, ITEMBOX_WIDTH_L - 10, ITEMBOX_HEIGHT_CAT + 2, Canvas.black, INSIDE_BORDER_ALPHA, eLevel.TGAME);
		Canvas.Style = ERenderStyle.STY_Normal;
	}
}

//-----------------------------------------------------------------------------
// Function:      DisplayCurrentGoal
//
// Description:   -
//-----------------------------------------------------------------------------
function DisplayCurrentGoal(ECanvas Canvas)
{
	local int xPos, yPos, blackHeight;
	local float xLen, yLen;

	// Get font size
	Canvas.Font = Canvas.ETextFont;
    Canvas.TextSize("T", xLen, yLen);

	blackHeight	= yLen + 10;

	xPos = SCREEN_END_X - eGame.HUD_OFFSET_X - ITEMBOX_WIDTH_L - CURRENT_GOAL_WIDTH - 5;
    yPos = SCREEN_END_Y - eGame.HUD_OFFSET_Y + 1 - ITEMBOX_HEIGHT_L - SPACE_EXTRA_GOAL;


	// Joshua - Bypass velocity check for keypad interactions and current gadget
	if (VSize(Epc.ePawn.Velocity) != 0.0 && !(Epc.bShowKeyNum && Epc.bShowKeyPadGoal) && !(Epc.bShowCurrentGadget && bDisplayGadget))
	{
		fTimerValue = 0.0;
		bStopDrawing = true;
	}
	else
	{
		if (bStartTimer && (fTimerValue > fHIDE_TIME))
		{
			bStopDrawing = false;
			bStartTimer = false;
		}
		// Joshua - Immediately show keypad code when in keypad interaction and current gadget
		if ((Epc.bShowKeyNum && Epc.bShowKeyPadGoal) || (Epc.bShowCurrentGadget && bDisplayGadget))
		{
			// Joshua - Tracks if the goal display animation has been initialized at least once
			if (!bGoalAnimInitialized)
			{
				// Joshua - If this is the first time showing anything, initialize from hidden position
				iCurrentPos = 100;
				fCurrentPosAccum = 0.0;
				bGoalAnimInitialized = true;
			}
			bStopDrawing = false;
			bStartTimer = false;
		}
	}

	yPos += iCurrentPos;
	Epc.SubtitleMaxY = yPos; // Joshua - Subtitles are drawn above the goal box

	// Joshua - PS2 HUD
	if (Epc.bPS2HUD)
	{
		DrawCurrentGoalPS2(Canvas, yPos, yLen);
		return;
	}

    Canvas.SetDrawColor(128, 128, 128);
	Canvas.Style = ERenderStyle.STY_Alpha;

	// Draw the second box with the interaction messages
	// TOP LEFT CORNER
	Canvas.SetPos(xPos, yPos);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.int_coin, 3, 3, 0, 3, 3, -3);

	// BOTTOM LEFT CORNER
	Canvas.SetPos(xPos, yPos + blackHeight - 3);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.int_coin, 3, 3, 0, 0, 3, 3);

	// TOP RIGHT CORNER
	Canvas.SetPos(xPos + CURRENT_GOAL_WIDTH - 3, yPos);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.int_coin, 3, 3, 3, 3, -3, -3);

	// BOTTOM RIGHT CORNER
	Canvas.SetPos(xPos + CURRENT_GOAL_WIDTH - 3, yPos + blackHeight - 3);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.int_coin, 3, 3, 3, 0, -3, 3);

	// LEFT BORDER
	Canvas.SetPos(xPos, yPos + 3);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.int_bord_v, 2, blackHeight - 3, 0, 0, 2, 1);

	// RIGHT
	Canvas.SetPos(xPos + CURRENT_GOAL_WIDTH - 2, yPos + 3);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.int_bord_v, 2, blackHeight - 3, 2, 1, -2, -1);

	// TOP
	Canvas.SetPos(xPos + 3, yPos);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.int_bord_h, CURRENT_GOAL_WIDTH - 6, 2, 0, 0, 1, 2);

	// BOTTOM
	Canvas.SetPos(xPos + 3, yPos + blackHeight - 2);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.int_bord_h, CURRENT_GOAL_WIDTH - 6, 2, 0, 0, 1, 2);
	Canvas.Style = ERenderStyle.STY_Normal;

	// Fill the background
	Canvas.DrawLine(xPos + 2, yPos + 2, CURRENT_GOAL_WIDTH - 4, blackHeight - 4, Canvas.black, 200, eLevel.TMENU);

	// Write the mission current goal
	Canvas.SetClip(CURRENT_GOAL_WIDTH, yLen);
	Canvas.SetPos(xPos + CURRENT_GOAL_WIDTH - 5, yPos + 4);
	Canvas.SetDrawColor(68, 77, 55);
	//DrawAnimText(Canvas, xPos, yPos, xLen, yLen);

	Canvas.DrawTextAligned(sCurrentGoal, TXT_RIGHT);

	// Joshua - Keypad hint
	if (Epc.bShowKeyNum)
		Canvas.DrawTextAligned(Epc.CurrentGoal, TXT_RIGHT);

	Canvas.Style = ERenderStyle.STY_Normal;
	Canvas.SetClip(640, 480);
}

/*-----------------------------------------------------------------------------
 Function:      DrawAnimText

 Description:   -
-----------------------------------------------------------------------------*/
function DrawAnimText(ECanvas Canvas, int xPos, int yPos, FLOAT xLen, FLOAT yLen)
{
    local int length, i, iEmptySpot, y;

    // Update text
    if (fTime > ALARM_TEXT_ROT_TIME)
    {
        // Update current Alarm or Goal text
        szAlarmText = Epc.CurrentGoal;

        length = Len(szAlarmText);

		// Fill with blank
		iEmptySpot = int((CURRENT_GOAL_WIDTH - (length * xLen)) / xLen);
		if (iEmptySpot > 0)
		{
			for (y = 0; y < iEmptySpot; y++)
			{
				szAlarmText = " " $ szAlarmText;
			}
		}

		// Real length
		length = Len(szAlarmText);

        iAlarmIndex++;
        if (iAlarmIndex >= length)
            iAlarmIndex = 0;

        szAlarmText = Mid(szAlarmText, iAlarmIndex, length + iEmptySpot);

        fTime = 0.0f;
    }

    //Canvas.font = Canvas.ETextFont;
    Canvas.SetPos(xPos, yPos + yLen / 4);
    Canvas.DrawText(szAlarmText);
}


/*-----------------------------------------------------------------------------
 Function:      DisplayIconsGoalNoteRecon

 Description:   - When you got a new RECON,GOAL or NOTE, displays an icon
-----------------------------------------------------------------------------*/
function DisplayIconsGoalNoteRecon(ECanvas Canvas)
{
	local int xPos, yPos, temp;
	local FLOAT test;


	// Joshua - PS2 HUD has no rate of fire box, so the icons sit on its taller item box
	if (Epc.bPS2HUD)
	{
		xPos = SCREEN_END_X - eGame.HUD_OFFSET_X - PS2_ITEMBOX_WIDTH;
		yPos = SCREEN_END_Y - eGame.HUD_OFFSET_Y - ITEMBOX_HEIGHT_L - PS2_ITEMBOX_HEIGHT_B - SPACE_BETWEEN_BOX - SPACE_EXTRA_GOAL - ICON_HEIGHT;
	}
	else
	{
		xPos = SCREEN_END_X - eGame.HUD_OFFSET_X - ITEMBOX_WIDTH_L;
		yPos = SCREEN_END_Y - eGame.HUD_OFFSET_Y - ITEMBOX_HEIGHT_L * 2 - ITEMBOX_HEIGHT_B - SPACE_BETWEEN_BOX * 2 - SPACE_EXTRA_GOAL - ICON_HEIGHT;
	}

	Canvas.Style = ERenderStyle.STY_Alpha;
	Canvas.SetDrawColor(128, 128, 128, 255);
	Canvas.SetPos(xPos, yPos);

	temp = ITEMBOX_WIDTH_L / 3;

	if (Epc.bNewGoal && (bBlink || bStopBlinkGoal))
	{
		fNbrGoalBlink += FBLINKINGTIME;
		if (fNbrGoalBlink > MAX_BLINK_TIME)
			bStopBlinkGoal = true;

		Canvas.SetPos(xPos + (temp / 2) - eLevel.TGAME.GetWidth(eLevel.TGAME.com_ic_goals) / 2, yPos);
		eLevel.TGAME.DrawTileFromManager(Canvas,
										  eLevel.TGAME.com_ic_goals,
		                                  eLevel.TGAME.GetWidth(eLevel.TGAME.com_ic_goals),
										  eLevel.TGAME.GetHeight(eLevel.TGAME.com_ic_goals),
										  0,
										  0,
										  eLevel.TGAME.GetWidth(eLevel.TGAME.com_ic_goals),
										  eLevel.TGAME.GetHeight(eLevel.TGAME.com_ic_goals));
	}
	else
	{
		if (bStopBlinkGoal)
		{
			bStopBlinkGoal = false;
		 	fNbrGoalBlink = 0;
		}
	}

	if (Epc.bNewNote && (bBlink || bStopBlinkNote))
	{
		fNbrNoteBlink += FBLINKINGTIME;
		if (fNbrNoteBlink > MAX_BLINK_TIME)
			bStopBlinkNote = true;

		Canvas.SetPos(xPos + temp + (temp / 2) - eLevel.TGAME.GetWidth(eLevel.TGAME.com_ic_notes) / 2, yPos);
		eLevel.TGAME.DrawTileFromManager(Canvas,
										  eLevel.TGAME.com_ic_notes,
		                                  eLevel.TGAME.GetWidth(eLevel.TGAME.com_ic_notes),
										  eLevel.TGAME.GetHeight(eLevel.TGAME.com_ic_notes),
										  0,
										  0,
										  eLevel.TGAME.GetWidth(eLevel.TGAME.com_ic_notes),
										  eLevel.TGAME.GetHeight(eLevel.TGAME.com_ic_notes));
	}
	else
	{
		if (bStopBlinkNote)
		{
			bStopBlinkNote = false;
			fNbrNoteBlink = 0;
		}
	}

	if (Epc.bNewRecon && (bBlink || bStopBlinkRecon))
	{
		fNbrReconBlink += FBLINKINGTIME;
		if (fNbrReconBlink > MAX_BLINK_TIME)
			bStopBlinkRecon = true;

		Canvas.SetPos(xPos + 2 * temp + (temp / 2) - eLevel.TGAME.GetWidth(eLevel.TGAME.com_ic_recon) / 2, yPos);
		eLevel.TGAME.DrawTileFromManager(Canvas,
										  eLevel.TGAME.com_ic_recon,
		                                  eLevel.TGAME.GetWidth(eLevel.TGAME.com_ic_recon),
										  eLevel.TGAME.GetHeight(eLevel.TGAME.com_ic_recon),
										  0,
										  0,
										  eLevel.TGAME.GetWidth(eLevel.TGAME.com_ic_recon),
										  eLevel.TGAME.GetHeight(eLevel.TGAME.com_ic_recon));
	}
	else
	{
		if (bStopBlinkRecon)
		{
			bStopBlinkRecon = false;
			fNbrReconBlink = 0;
		}
	}

	Canvas.Style = ERenderStyle.STY_Normal;
}

/*-----------------------------------------------------------------------------
 Function:      DrawStealthMeterPS2

 Description:   Joshua - Stealth meter from the PS2 version
-----------------------------------------------------------------------------*/
function DrawStealthMeterPS2(ECanvas Canvas)
{
	local int xPos, yPos;
	local float visibility, vPos;

	xPos = SCREEN_END_X - eGame.HUD_OFFSET_X - PS2_ITEMBOX_WIDTH;
	yPos = SCREEN_END_Y - eGame.HUD_OFFSET_Y - ITEMBOX_HEIGHT_L - PS2_ITEMBOX_HEIGHT_B - SPACE_BETWEEN_BOX - SPACE_EXTRA_GOAL;

	Canvas.DrawColor = HUDColor;
	Canvas.Style = ERenderStyle.STY_Alpha;
	Canvas.SetPos(xPos, yPos);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.q_inventory_bar1_PS2, 99, 29, 0, 0, 99, 29);

	xPos += (PS2_ITEMBOX_WIDTH - PS2_STEALTH_METER_WIDTH) / 2;
	yPos += (ITEMBOX_HEIGHT_L - STEALTH_METER_HEIGHT) / 2 + 1;

	visibility = Epc.ePawn.Visibilityfactor;
	if (visibility >= FULLY_VISIBLE_VALUE)
		visibility = FULLY_VISIBLE_VALUE;

	if (visibility < eGame.VisBarelyThreshold)
		vPos = 1 + (visibility / eGame.VisBarelyThreshold) * 13;
	else if (visibility < eGame.VisPartiallyThreshold)
		vPos = 14 + ((visibility - eGame.VisBarelyThreshold) / (eGame.VisPartiallyThreshold - eGame.VisBarelyThreshold)) * 17;
	else if (visibility < eGame.VisMostlyThreshold)
		vPos = 14 + 17 + ((visibility - eGame.VisPartiallyThreshold) / (eGame.VisMostlyThreshold - eGame.VisPartiallyThreshold)) * 17;
	else if (visibility < eGame.VisFullyThreshold)
		vPos = 14 + 17 * 2 + ((visibility - eGame.VisMostlyThreshold) / (eGame.VisFullyThreshold - eGame.VisMostlyThreshold)) * 17;
	else
		vPos = 14 + 17 * 3 + ((visibility - eGame.VisFullyThreshold) / (FULLY_VISIBLE_VALUE - eGame.VisFullyThreshold)) * 12;

	Canvas.DrawColor = HUDColor;
	Canvas.SetPos(int(xPos + vPos) - 4, yPos - 6);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.imp_qi1_icon_PS2, 11, 23, 0, 0, 11, 23);
	Canvas.Style = ERenderStyle.STY_Normal;
}

/*-----------------------------------------------------------------------------
 Function:      DrawHandItemPS2

 Description:   Joshua - Item box from the PS2 version, with the
                ammo and rate of fire drawn inside it
-----------------------------------------------------------------------------*/
function DrawHandItemPS2(ECanvas Canvas, int yPos, bool bDisplayState)
{
	local int xPos, width, offset, nbAmmo, iWidth, iItemWidth, iItemHeight;
	local float xLen, yLen;
	local EInventoryItem Item;
	local EMainGun MainGun;
	local EWeapon Weapon;
	local ESecondaryAmmo SecAmmo;
	local string szText;

	Canvas.DrawColor = HUDColor;
	Canvas.Font = Canvas.ETextFont;

	Item = PCInventory.GetSelectedItem();

	MainGun = EMainGun(Item);
	if (MainGun != None && MainGun.SecondaryAmmo != None)
	{
		xPos = SCREEN_END_X - eGame.HUD_OFFSET_X - PS2_ITEMBOX_WIDTH_B;
		width = PS2_ITEMBOX_WIDTH_B;
		offset = SEC_AMMO_WIDTH;
	}
	else
	{
		xPos = SCREEN_END_X - eGame.HUD_OFFSET_X - PS2_ITEMBOX_WIDTH;
		width = PS2_ITEMBOX_WIDTH;
		offset = 0;
	}

	Canvas.Style = ERenderStyle.STY_Alpha;
	Canvas.SetPos(xPos + offset, yPos);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.imp_q_inventory_bar2_PS2, 99, 80, 0, 0, 99, 80);
	if (offset > 0)
	{
		Canvas.SetPos(xPos + 2, yPos);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.imp_q_inventory_bar2_sec_PS2, 31, 51, 0, 0, 31, 51);
	}
	Canvas.Style = ERenderStyle.STY_Normal;

	if (Item != None)
	{
		Canvas.SetDrawColor(64, 64, 64);
		Canvas.Style = ERenderStyle.STY_Modulated;

		if (Item.HUDTex == eLevel.TICON.qi_ic_maingun)
		{
			Canvas.SetPos(xPos + width - PS2_ITEMBOX_WIDTH + 9, yPos + 8);
			eLevel.TICON.DrawTileFromManager(Canvas, eLevel.TICON.imp_qi_ic_maingun_PS2, 79, 32, 0, 0, 79, 32);
		}
		else if (Item.HUDTex == eLevel.TICON.qi_ic_beretta)
		{
			Canvas.SetPos(xPos + width - PS2_ITEMBOX_WIDTH + 9, yPos + 8);
			eLevel.TICON.DrawTileFromManager(Canvas, eLevel.TICON.imp_qi_ic_beretta_PS2, 79, 32, 0, 0, 79, 32);
		}
		else
		{
			iItemWidth = eLevel.TICON.GetWidth(Item.HUDTex);
			iItemHeight = eLevel.TICON.GetHeight(Item.HUDTex);
			if (Item.HUDTex == eLevel.TICON.qi_ic_lockjam) // Joshua - Adjust the Disposable Pick's position to align with its quantity, 2px left to keep the tip off the "x"
				Canvas.SetPos(xPos + width - PS2_ITEMBOX_WIDTH + 28 - iItemWidth / 2, yPos + 33 - iItemHeight / 2);
			else if (Item.MaxQuantity > 1)
				Canvas.SetPos(xPos + width - PS2_ITEMBOX_WIDTH + 30 - iItemWidth / 2, yPos + 38 - iItemHeight / 2);
			else
				Canvas.SetPos(xPos + width - PS2_ITEMBOX_WIDTH + 7, yPos + 38 - iItemHeight / 2);
			eLevel.TICON.DrawTileFromManager(Canvas, Item.HUDTex, iItemWidth, iItemHeight, 0, 0, iItemWidth, iItemHeight);
		}

		Canvas.Style = ERenderStyle.STY_Normal;
	}

	Weapon = EWeapon(Item);
	if (Weapon != None)
	{
		Canvas.DrawColor = GetTextBlack(Canvas);
		Canvas.Font = Canvas.ETitleBoldFont;
		Canvas.SetPos(xPos + offset + 11, yPos + 39);
		Canvas.DrawTextAligned(string(Weapon.Ammo), TXT_LEFT);
		Canvas.Font = Canvas.ETextFont;

		// Joshua - PS2 splits the clip into two rows of ten
		Canvas.DrawColor = HUDColor;
		nbAmmo = int(float(Weapon.ClipAmmo) / float(Weapon.ClipMaxAmmo) * 20.0f + 0.99f);

		Canvas.Style = ERenderStyle.STY_Alpha;
		Canvas.SetPos(xPos + offset + 38, yPos + 40);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.imp_qi_back_bullets_PS2, 50, 15, 0, 0, 50, 15);

		if (nbAmmo > 10)
		{
			iWidth = 50 * (nbAmmo - 10) / 10;
			Canvas.SetPos(xPos + offset + 38, yPos + 40);
			eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.imp_qi_bullets_PS2, iWidth, 7, 0, 0, iWidth, 7);
			iWidth = 50;
		}
		else
			iWidth = 50 * nbAmmo / 10;
		Canvas.SetPos(xPos + offset + 38, yPos + 48);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.imp_qi_bullets_PS2, iWidth, 7, 0, 0, iWidth, 7);

		// RATE OF FIRE //
		if (Epc.bF2000BurstFire)
		{
			DrawRateOfFireSlotPS2(Canvas, xPos + offset + 8, yPos + 61, 10, 12, 10, 7, Weapon, ROF_Single);
			DrawRateOfFireSlotPS2(Canvas, xPos + offset + 24, yPos + 61, 35, 31, 25, 7, Weapon, ROF_Burst);
			DrawRateOfFireSlotPS2(Canvas, xPos + offset + 55, yPos + 61, 35, 42, 34, 7, Weapon, ROF_Auto);
		}
		else
		{
			DrawRateOfFireSlotPS2(Canvas, xPos + offset + 11, yPos + 60, 0, 32, 32, 9, Weapon, ROF_Single);
			DrawRateOfFireSlotPS2(Canvas, xPos + offset + 45, yPos + 60, 33, 45, 45, 9, Weapon, ROF_Auto);
		}
		Canvas.Style = ERenderStyle.STY_Normal;

		Canvas.DrawColor = HUDColor;

		// SECONDARY AMMO //
		if (MainGun != None && MainGun.SecondaryAmmo != None)
		{
			SecAmmo = ESecondaryAmmo(MainGun.SecondaryAmmo);

			if (SecAmmo.MaxQuantity > 1)
			{
				szText = string(SecAmmo.Quantity);
				Canvas.TextSize(szText, xLen, yLen);
				WriteText(Canvas, xPos + 9 + SEC_AMMO_WIDTH / 2 - xLen / 2, yPos + 29, szText, GetTextBlack(Canvas));
			}

			Canvas.SetDrawColor(64, 64, 64);
			Canvas.Style = ERenderStyle.STY_Modulated;
			Canvas.SetPos(xPos + 8, yPos + 6);
			eLevel.TICON.DrawTileFromManager(Canvas, SecAmmo.HUDTexSD, eLevel.TICON.GetWidth(SecAmmo.HUDTexSD), eLevel.TICON.GetHeight(SecAmmo.HUDTexSD), 0, 0, eLevel.TICON.GetWidth(SecAmmo.HUDTexSD), eLevel.TICON.GetHeight(SecAmmo.HUDTexSD));
			Canvas.Style = ERenderStyle.STY_Normal;
		}
	}
	else if (Item != None && Item.MaxQuantity > 1)
	{
		WriteText(Canvas, xPos + 55, yPos + 31, "x", GetTextBlack(Canvas));
		Canvas.Font = Canvas.ETitleBoldFont;
		WriteText(Canvas, xPos + 70, yPos + 31, Item.Quantity, GetTextBlack(Canvas));
		Canvas.Font = Canvas.ETextFont;
	}

	// NOT SELECTED FILTER (Controller only) //
	if (bDisplayState && eGame.bUseController)
	{
		Canvas.Style = ERenderStyle.STY_Alpha;
		if (CurrentCategory != -1)
		{
			Canvas.DrawLine(xPos + offset + 5, yPos + 6, PS2_ITEMBOX_WIDTH - 10, PS2_ITEMBOX_HEIGHT_B - 4, Canvas.black, INSIDE_BORDER_ALPHA, eLevel.TGAME);

			if (offset > 0)
				Canvas.DrawLine(xPos + 8, yPos + 7, 23, 37, Canvas.black, INSIDE_BORDER_ALPHA, eLevel.TGAME);
		}
		else
		{
			Canvas.DrawColor = HUDColor;
			Canvas.DrawColor.A = 128;
			Canvas.SetPos(xPos + width - PS2_ITEMBOX_WIDTH + 6, yPos + 9);
			eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.qi_light, 35, 37, 0, 2, 35, 37);
		}
		Canvas.Style = ERenderStyle.STY_Normal;
	}

	Canvas.DrawColor = HUDColor;
}

// Joshua - One rate of fire slot of the PS2 item box, lit when selected and dimmed when the weapon lacks that mode
function DrawRateOfFireSlotPS2(ECanvas Canvas, int xPos, int yPos, int U, int width, int DrawWidth, int DrawHeight, EWeapon Weapon, EWeapon.ERateOfFireMode Mode)
{
	Canvas.DrawColor = HUDColor;
	if (!Weapon.IsROFModeAvailable(Mode))
		Canvas.DrawColor.A = 64;

	Canvas.SetPos(xPos, yPos);
	if (Weapon.eROFMode == Mode)
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.imp_qi_fires_PS2, DrawWidth, DrawHeight, U, 0, width, 9);
	else
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.imp_qi_back_fires_PS2, DrawWidth, DrawHeight, U, 0, width, 9);
}

/*-----------------------------------------------------------------------------
 Function:      DrawBoxBordersPS2

 Description:   Joshua - Quick inventory box from the PS2 version,
                StyleFlag 0 and 1 pick between its two border sets
-----------------------------------------------------------------------------*/
function DrawBoxBordersPS2(ECanvas Canvas, int xPos, int yPos, int width, int height, int StyleFlag, optional bool bNoDrawBackGround, optional bool bOpacityOnly)
{
	local int Corner, BorderH, BorderV;

	if (!bNoDrawBackGround)
	{
		if (bOpacityOnly)
			Canvas.DrawLine(xPos + 6, yPos + 6, width - 12, height - 12, Canvas.black, -1, eLevel.TGAME);
		else
		{
			// Joshua - PS2 draws the menu bar as is, with no opaque base for a modulated pass to tint
			Canvas.SetDrawColor(128, 128, 128, 255);
			Canvas.Style = ERenderStyle.STY_Normal;
			Canvas.SetPos(xPos + 6, yPos + 6);
			Canvas.DrawTile(Texture'HUD.HUD.ETMenuBar', width - 12, height - 12, 0, 0, 128, 2);
		}
	}

	if (StyleFlag == 0)
	{
		Corner = eLevel.TGAME.imp_qi_coin1_PS2;
		BorderH = eLevel.TGAME.imp_qi_bord_h1_PS2;
		BorderV = eLevel.TGAME.imp_qi_bord_v1_PS2;
	}
	else
	{
		Corner = eLevel.TGAME.imp_qi_coin2_PS2;
		BorderH = eLevel.TGAME.imp_qi_bord_h2_PS2;
		BorderV = eLevel.TGAME.imp_qi_bord_v2_PS2;
	}

	Canvas.DrawColor = HUDColor;
	Canvas.Style = ERenderStyle.STY_Alpha;

	Canvas.SetPos(xPos, yPos);
	eLevel.TGAME.DrawTileFromManager(Canvas, Corner, 9, 9, 0, 0, 9, 9);
	Canvas.SetPos(xPos + width - 9, yPos);
	eLevel.TGAME.DrawTileFromManager(Canvas, Corner, 9, 9, 9, 0, -9, 9);
	Canvas.SetPos(xPos, yPos + height - 9);
	eLevel.TGAME.DrawTileFromManager(Canvas, Corner, 9, 9, 0, 9, 9, -9);
	Canvas.SetPos(xPos + width - 9, yPos + height - 9);
	eLevel.TGAME.DrawTileFromManager(Canvas, Corner, 9, 9, 9, 9, -9, -9);

	Canvas.SetPos(xPos + 9, yPos);
	eLevel.TGAME.DrawTileFromManager(Canvas, BorderH, width - 18, 9, 0, 0, 1, 9);
	Canvas.SetPos(xPos + 9, yPos + height - 9);
	eLevel.TGAME.DrawTileFromManager(Canvas, BorderH, width - 18, 9, 0, 9, 1, -9);

	Canvas.SetPos(xPos, yPos + 9);
	eLevel.TGAME.DrawTileFromManager(Canvas, BorderV, 9, height - 18, 0, 0, 9, 1);
	Canvas.SetPos(xPos + width - 9, yPos + 9);
	eLevel.TGAME.DrawTileFromManager(Canvas, BorderV, 9, height - 18, 9, 0, -9, 1);

	Canvas.Style = ERenderStyle.STY_Normal;
}

/*-----------------------------------------------------------------------------
 Function:      DrawCurrentGoalPS2

 Description:   Joshua - Current goal box from the PS2 version
-----------------------------------------------------------------------------*/
function DrawCurrentGoalPS2(ECanvas Canvas, int yPos, float yLen)
{
	local int xPos;

	if (iCurrentPos >= 100)
		return;

	xPos = SCREEN_END_X - eGame.HUD_OFFSET_X - PS2_ITEMBOX_WIDTH - CURRENT_GOAL_WIDTH - 5;

	Canvas.SetDrawColor(128, 128, 128);
	Canvas.Style = ERenderStyle.STY_Alpha;
	Canvas.SetPos(xPos, yPos);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.goal_left_border_PS2, 8, 32, 0, 0, 8, 32);
	Canvas.SetPos(xPos + 8, yPos);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.goal_center_line_PS2, CURRENT_GOAL_WIDTH - 16, 32, 0, 0, 1, 32);
	Canvas.SetPos(xPos + CURRENT_GOAL_WIDTH - 8, yPos);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.goal_right_border_PS2, 8, 32, 0, 0, 8, 32);
	Canvas.Style = ERenderStyle.STY_Normal;

	Canvas.SetClip(CURRENT_GOAL_WIDTH, yLen);
	Canvas.SetPos(xPos + CURRENT_GOAL_WIDTH - 10, yPos + 8);
	Canvas.SetDrawColor(68, 77, 55);
	Canvas.DrawTextAligned(sCurrentGoal, TXT_RIGHT);

	if (Epc.bShowKeyNum)
		Canvas.DrawTextAligned(Epc.CurrentGoal, TXT_RIGHT);

	Canvas.SetClip(640, 480);
}

/*-----------------------------------------------------------------------------
 Function:      DrawAlarmBoxPS2

 Description:   Joshua - Alarm counter from the PS2 version
-----------------------------------------------------------------------------*/
/*function DrawAlarmBoxPS2(ECanvas Canvas, int xPos, int yPos, string szText, int AlarmAlpha)
{
	Canvas.Style = ERenderStyle.STY_Alpha;

	Canvas.DrawColor = HUDColor;
	Canvas.DrawColor.A = AlarmAlpha;
	Canvas.SetPos(xPos, yPos);
	eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.alarm_BKG_PS2, eLevel.TGAME.GetWidth(eLevel.TGAME.alarm_BKG_PS2), eLevel.TGAME.GetHeight(eLevel.TGAME.alarm_BKG_PS2), 0, 0, eLevel.TGAME.GetWidth(eLevel.TGAME.alarm_BKG_PS2), eLevel.TGAME.GetHeight(eLevel.TGAME.alarm_BKG_PS2));

	Canvas.Font = Canvas.ETextFont;
	Canvas.SetDrawColor(68, 77, 55);
	Canvas.DrawColor.A = AlarmAlpha;
	Canvas.SetPos(xPos + 22, yPos + 2);
	Canvas.DrawTextAligned(szText, TXT_LEFT);

	if (!eLevel.bAlarmStageChanged || bAlarmBlink)
	{
		Canvas.DrawColor = HUDColor;
		Canvas.DrawColor.A = AlarmAlpha;
		Canvas.SetPos(xPos + 3, yPos + 2);
		eLevel.TGAME.DrawTileFromManager(Canvas, eLevel.TGAME.alarm_icon_PS2, eLevel.TGAME.GetWidth(eLevel.TGAME.alarm_icon_PS2), eLevel.TGAME.GetHeight(eLevel.TGAME.alarm_icon_PS2), 0, 0, eLevel.TGAME.GetWidth(eLevel.TGAME.alarm_icon_PS2), eLevel.TGAME.GetHeight(eLevel.TGAME.alarm_icon_PS2));
	}

	Canvas.Style = ERenderStyle.STY_Normal;
}*/

// Joshua - Start of quick switch gadgets
function bool HaveTheMainGun()
{
	local int i;
	local EInventoryItem CheckItem;

	i = -1;

	do
	{
		i++;
		CheckItem = PCInventory.GetItemInCategory(GetCategory(0), i + 1);
		if (CheckItem != None && CheckItem.IsA('EMainGun'))
		{
			return true;
		}
	}
	until (i > PCInventory.GetNbItemInCategory(GetCategory(0)));
	return false;
}

function CheckNextWeapon()
{
	local int CurItem, CurCategory, MainGunPos, loopCounter;
	local EInventoryItem Item, MyItem, MySecItem, CheckItem;

	if (!Epc.m_ChooseNextGadget)
		return;

	Epc.m_ChooseNextGadget = false;

	if (GetStateName() == 's_QDisplay')
		return;

	// Get the current category and current item
	// Get the main weapon
	MyItem = PCInventory.GetSelectedItem();

	// Check the secondary weapon
	MySecItem = PCInventory.GetSelectedItem(1);

	// Check the current category
	if (MyItem == None)
	{
		if (HaveTheMainGun())
			CurCategory = -1;
		else
			CurCategory = 0;

		do
		{
			CurCategory++;
			if (CurCategory > PCInventory.GetNumberOfCategories())
				return;
		}
		until (PCInventory.GetNbItemInCategory(GetCategory(CurCategory)) > 0);

	}
	else
		CurCategory = MyItem.Category - 1; // I have a item so get the category directly

	// End of check the current category

	// Check the current item
	CurItem = -1;
	if (MyItem != None && MyItem.IsA('EMainGun'))
	{
		if (MySecItem != None)
		{
			// Check to find the position of secondary ammo
			do
			{
				CurItem++;
			}
			until (MySecItem == PCInventory.GetItemInCategory(GetCategory(0), CurItem + 1)); // Joshua - Secondary ammo for the SC-20K is CAT_MAINGUN in SC1
		}
		else
		{
			// Check to find the position of main gun
			do
			{
				CurItem++;
			}
			until (PCInventory.GetItemInCategory(GetCategory(CurCategory), CurItem + 1).IsA('EMainGun'));

		}
	}
	else if (MyItem != None)
	{
		//Check to find the position of item
		do
		{
			CurItem++;
		}
		until (MyItem == PCInventory.GetItemInCategory(GetCategory(CurCategory), CurItem + 1));
	}
	else
	{
		// I do not have current Item but I have the category
		if (HaveTheMainGun())
			CurCategory = 0;
		else
			CurCategory = 1;
		CurItem = 0;
	}
	// End of check the current item

	// We got the category and item position of current item

	// Find the correct previous weapon
	loopCounter = 0;
	if (Epc.ePawn.WeaponStance > 0)
	{
		// Gun is drawn
		if (MyItem.IsA('EMainGun')) // Only happen on main gun
		{
			do // Go through all the items and find the correct position
			{
				loopCounter++;
				CurItem++;
				if (CurItem == PCInventory.GetNbItemInCategory(GetCategory(CurCategory)))
					CurItem = 0;
				CheckItem = PCInventory.GetItemInCategory(GetCategory(CurCategory), CurItem + 1);
			}
			until (loopCounter > PCInventory.GetNbItemInCategory(GetCategory(CurCategory)) || (CheckItem.IsA('EMainGun') == false && CheckItem.Quantity != 0));
		}
	}
	else
	{
		// Gun is undrawn
		do
		{
			if (MyItem == None || MyItem.IsA('EMainGun') || CurItem == PCInventory.GetNbItemInCategory(GetCategory(CurCategory)) - 1) // Go to the end
			{
				// Find not empty category
				do
				{
					// Reset the category
					if (CurCategory == PCInventory.GetNumberOfCategories() - 1)
					{
						if (HaveTheMainGun())
							CurCategory = 0;
						else
							CurCategory = 1;
					}
					else
						CurCategory++;
				}
				until (PCInventory.GetNbItemInCategory(GetCategory(CurCategory)) != 0);
				CurItem = 0;
			}
			else if (MyItem != None)
				CurItem++;
		}
		until ((!PCInventory.GetItemInCategory(GetCategory(CurCategory), CurItem + 1).IsA('EMedKit')) &&
			(!PCInventory.GetItemInCategory(GetCategory(CurCategory), CurItem + 1).IsA('EAbstractGoggle')) &&
			(!PCInventory.GetItemInCategory(GetCategory(CurCategory), CurItem + 1).IsA('ESecondaryAmmo')))
	}

	// Item is finally found
	// Get the item and set it as selected
	Item = PCInventory.GetItemInCategory(GetCategory(CurCategory), CurItem + 1);

	if (CurCategory == 0 && MySecItem != None && Epc.ePawn.WeaponStance == 0)
		Item = MySecItem;

	if (Item != None && MyItem != Item)
	{
		PCInventory.SetSelectedItem(Item);
		// Joshua - Briefly displays the gadget name after selection (GameCube feature)
		bDisplayGadget = true;
		fGadgetNameTimer = 0;
	}
}

function CheckPreviousWeapon()
{
	local int CurItem, CurCategory, loopCounter;
	local EInventoryItem Item, MyItem, MySecItem, CheckItem;

	if (!Epc.m_ChoosePreviousGadget)
		return;

	Epc.m_ChoosePreviousGadget = false;

	if (GetStateName() == 's_QDisplay')
		return;

	// Get the current category and current item
	// Get the main weapon
	MyItem = PCInventory.GetSelectedItem();

	// Check the secondary weapon
	MySecItem = PCInventory.GetSelectedItem(1);

	// Check the current category
	if (MyItem == None)
	{
		if (HaveTheMainGun())
			CurCategory = -1;
		else
			CurCategory = 0;

		do
		{
			CurCategory--;
			if (CurCategory < 0)
				return;
		}
		until (PCInventory.GetNbItemInCategory(GetCategory(CurCategory)) > 0);
	}
	else
		CurCategory = MyItem.Category - 1; // I have a item so get the category directly

	// End of check the current category

	// Check the current item
	CurItem = -1;
	if (MyItem != None && MyItem.IsA('EMainGun'))
	{
		if (MySecItem != None)
		{
			// Check to find the position of secondary ammo
			do
			{
				CurItem++;
			}
			until (MySecItem == PCInventory.GetItemInCategory(GetCategory(0), CurItem + 1)); // Joshua - Secondary ammo for the SC-20K is CAT_MAINGUN in SC1
		}
		else
		{
			// Check to find the position of main gun
			do
			{
				CurItem++;
			}
			until (PCInventory.GetItemInCategory(GetCategory(CurCategory), CurItem + 1).IsA('EMainGun'));
		}
	}
	else if (MyItem != None)
	{
		//Check to find the position of item
		do
		{
			CurItem++;
		}
		until (MyItem == PCInventory.GetItemInCategory(GetCategory(CurCategory), CurItem + 1));
	}
	else
	{
		// I do not have current Item but I have the category
		if (HaveTheMainGun())
			CurCategory = 0;
		else
			CurCategory = 1;
		CurItem = 0;
	}
	// End of check the current item

	// We got the category and item position of current item

	// Find the correct previous weapon
	loopCounter = 0;
	if (Epc.ePawn.WeaponStance > 0)
	{
		// Gun is drawn
		if (MyItem.IsA('EMainGun')) // Only happen on main gun
		{
			do // Go through all the items and find the correct position
			{
				loopCounter++;
				CurItem--;
				if (CurItem < 0)
					CurItem = PCInventory.GetNbItemInCategory(GetCategory(CurCategory)) - 1;

				CheckItem = PCInventory.GetItemInCategory(GetCategory(CurCategory), CurItem + 1);
			}
			until (loopCounter > PCInventory.GetNbItemInCategory(GetCategory(CurCategory)) || (CheckItem.IsA('EMainGun') == false && CheckItem.Quantity != 0));
		}
	}
	else
	{
		// Gun is undrawn
		do
		{
			if (MyItem == None || MyItem.IsA('EMainGun') || CurItem == 0) // Go to the end
			{
				// Find not empty category
				do
				{
					// Reset the category
					if (CurCategory <= 0)
					{
						if (HaveTheMainGun())
							CurCategory = PCInventory.GetNumberOfCategories() - 1;
						else
							CurCategory = PCInventory.GetNumberOfCategories() - 2;
					}
					else
						CurCategory--;
				}
				until (PCInventory.GetNbItemInCategory(GetCategory(CurCategory)) != 0);

				CurItem = PCInventory.GetNbItemInCategory(GetCategory(CurCategory)) - 1;
			}
			else if (MyItem != None)
				CurItem--;
		}
		until ((!PCInventory.GetItemInCategory(GetCategory(CurCategory), CurItem + 1).IsA('EMedKit')) &&
			(!PCInventory.GetItemInCategory(GetCategory(CurCategory), CurItem + 1).IsA('EAbstractGoggle')) &&
			(!PCInventory.GetItemInCategory(GetCategory(CurCategory), CurItem + 1).IsA('ESecondaryAmmo')))
	}

	// Item is finally found
	// Get the item and set it as selected
	Item = PCInventory.GetItemInCategory(GetCategory(CurCategory), CurItem + 1);

	if (CurCategory == 0 && MySecItem != None && Epc.ePawn.WeaponStance == 0)
		Item = MySecItem;

	if (Item != None && MyItem != Item)
	{
		PCInventory.SetSelectedItem(Item);
		// Joshua - Briefly displays the gadget name after selection (GameCube feature)
		bDisplayGadget = true;
		fGadgetNameTimer = 0;
	}
}
// Joshua - End of quick switch gadgets

// Joshua - Force exit the quick inventory when the player dies
function ForceExitQuickInventory()
{
	// Only exit if we're currently in the quick inventory state
	if (IsInState('s_QDisplay'))
	{
		bForceExited = true;
		GotoState('');
		Owner.GotoState(EchelonMainHud(Owner).RestoreState());
	}
}

defaultproperties
{
    TextColor=(R=75,G=83,B=60,A=255)
    TextSelectedColor=(R=96,G=101,B=79,A=255)
    TextDisabledColor=(R=51,G=56,B=41,A=255)
    HUDColor=(R=128,G=128,B=128,A=255)
    bHidden=True
    bAlwaysTick=True
	iMaxAlarmFlashNbr=24
	fAlarmFlashMaxTimePer=0.250000
}