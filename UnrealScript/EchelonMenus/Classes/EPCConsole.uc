//=============================================================================
//  EPCConsole.uc : Console routing inputs and rendering call to menu system
//  Copyright 2002 Ubi Soft, Inc. All Rights Reserved.
//
//  Revision history:
//    2002/10/18 * Created by Alexandre Dionne
//=============================================================================
class EPCConsole extends WindowConsole;

var ELeaveGame m_eNextStep;


var BOOL   bReturnToMenu;
var BOOL   bLaunchWasCalled;
var BOOL   bShowFakeWindow;
var BOOL   bMusicPlaying;
var BOOL   bInGameMenuActive;
var BOOL   bMainMenuActive;

var config BOOL StartMenus;
var config BOOL HideMenusAtStart;

var Sound   MenuMusic;

event Initialized()
{
   if (StartMenus == true)
        LaunchMainMenu();
}

event GameSaved(bool success)
{
    // Joshua - Update LastSaveName with the newest save file after any successful save
    if (success)
        UpdateLastSaveName();

    if (EPCMainMenuRootWindow(Root) != None)
        EPCMainMenuRootWindow(Root).GameSaved(success);
}

// Joshua - Find and store the most recent save file name
function UpdateLastSaveName()
{
    local EPCFileManager FileManager;
    local EPlayerInfo PlayerInfo;
    local EPlayerController EPC;
    local String Path, Name;
    local int i;
    local String NewestName;
    local String NewestTime;

    EPC = EPlayerController(ViewportOwner.Actor);
    if (EPC == None)
        return;

    PlayerInfo = EPC.playerInfo;
    if (PlayerInfo == None)
        return;

    FileManager = EPCMainMenuRootWindow(Root).m_FileManager;
    if (FileManager == None)
        return;

    Path = "..\\Save\\" $ PlayerInfo.PlayerName $ "\\*.en5";
    FileManager.DetailedFindFiles(Path);

    // Find the newest save by comparing FileCompletTime
    NewestName = "";
    NewestTime = "";
    for (i = 0; i < FileManager.m_pDetailedFileList.Length; i++)
    {
        if (FileManager.m_pDetailedFileList[i].FileCompletTime > NewestTime)
        {
            NewestTime = FileManager.m_pDetailedFileList[i].FileCompletTime;
            Name = FileManager.m_pDetailedFileList[i].Filename;
            NewestName = Left(Name, Len(Name) - 4); // Remove .en5 extension
        }
    }

    EPC.LastSaveName = NewestName;
}

// Joshua - Find the oldest checkpoint to overwrite
function string GetOldestCheckpointName()
{
    local EPCFileManager FileManager;
    local EPlayerInfo PlayerInfo;
    local EPlayerController EPC;
    local String Path, Name;
    local int i;
    local String OldestName;
    local String OldestTime;
    local String CheckpointNames[3];
    local int CheckpointExists[3];
    local String CheckpointTimes[3];

    EPC = EPlayerController(ViewportOwner.Actor);
    if (EPC == None)
        return Localize("Common", "CheckpointName", "Localization\\Enhanced") $ "1";

    PlayerInfo = EPC.playerInfo;
    if (PlayerInfo == None)
        return Localize("Common", "CheckpointName", "Localization\\Enhanced") $ "1";

    FileManager = EPCMainMenuRootWindow(Root).m_FileManager;
    if (FileManager == None)
        return Localize("Common", "CheckpointName", "Localization\\Enhanced") $ "1";

    CheckpointNames[0] = class'Actor'.static.Localize("Common", "CheckpointName", "Localization\\Enhanced") $ "1";
    CheckpointNames[1] = class'Actor'.static.Localize("Common", "CheckpointName", "Localization\\Enhanced") $ "2";
    CheckpointNames[2] = class'Actor'.static.Localize("Common", "CheckpointName", "Localization\\Enhanced") $ "3";

    Path = "..\\Save\\" $ PlayerInfo.PlayerName $ "\\*.en5";
    FileManager.DetailedFindFiles(Path);

    // Check which checkpoints exist and get their timestamps
    for (i = 0; i < FileManager.m_pDetailedFileList.Length; i++)
    {
        Name = FileManager.m_pDetailedFileList[i].Filename;
        Name = Left(Name, Len(Name) - 4); // Remove .en5 extension

        if (Name == CheckpointNames[0])
        {
            CheckpointExists[0] = 1;
            CheckpointTimes[0] = FileManager.m_pDetailedFileList[i].FileCompletTime;
        }
        else if (Name == CheckpointNames[1])
        {
            CheckpointExists[1] = 1;
            CheckpointTimes[1] = FileManager.m_pDetailedFileList[i].FileCompletTime;
        }
        else if (Name == CheckpointNames[2])
        {
            CheckpointExists[2] = 1;
            CheckpointTimes[2] = FileManager.m_pDetailedFileList[i].FileCompletTime;
        }
    }

    // If not all checkpoints exist, return the first non-existing one
    for (i = 0; i < 3; i++)
    {
        if (CheckpointExists[i] == 0)
            return CheckpointNames[i];
    }

    // All checkpoints exist, find the oldest by timestamp
    OldestName = CheckpointNames[0];
    OldestTime = CheckpointTimes[0];

    for (i = 1; i < 3; i++)
    {
        if (CheckpointTimes[i] < OldestTime)
        {
            OldestTime = CheckpointTimes[i];
            OldestName = CheckpointNames[i];
        }
    }

    return OldestName;
}

event GameLoaded(bool success)
{
    local EPlayerController EPC;

    // Joshua - Restore LastSaveName from pending load name (set before load started)
    if (success)
    {
        EPC = EPlayerController(ViewportOwner.Actor);
        if (EPC != None)
        {
            if (PendingLoadSaveName != "")
            {
                EPC.LastSaveName = PendingLoadSaveName;
                PendingLoadSaveName = "";
            }
            else if (EPC.LastSaveName == "")
            {
                // Fallback: scan for newest save if no pending name was set
                UpdateLastSaveName();
            }
        }
    }

    if (EPCMainMenuRootWindow(Root) != None)
        EPCMainMenuRootWindow(Root).GameLoaded(success);
}

event ShowFakeWindow()
{
    bShowFakeWindow = true;
    GotoState('FakeWindow');
}

event HideFakeWindow()
{
    bShowFakeWindow = false;
    GotoState('');
}

event ShowMainMenu()
{
	bLaunchWasCalled = false;
	GotoState('UWindow');
	LeaveGame(LG_MainMenu);
}

// Joshua - This isn't great, it's very easy to break sound
// As an alternative, implement Pause on Focus Loss directly in the ASI patch
/*
event ExitAltTab()
{
	if (bMainMenuActive)
	{
		ViewportOwner.Actor.StopAllSounds();
	}
	else
	{
		ViewportOwner.Actor.PauseSound(true);

		if (!bInGameMenuActive)
		{
			ViewportOwner.Actor.SetPause(true);
		}
	}
}
*/

event ShowGameMenu(bool GoToSaveLoadArea)
{
	GotoState('UWindow');
	Root.ChangeCurrentWidget(WidgetID_InGameMenu);
	if (GoToSaveLoadArea)
		EPCMainMenuRootWindow(Root).m_InGameMenu.GoToSaveLoadArea();
}

// Joshua - This isn't great, it's very easy to break sound
// As an alternative, implement Pause on Focus Loss directly in the ASI patch
/*
event EnterAltTab()
{
	if (bMainMenuActive)
	{
		MouseX = Root.WinWidth / 2;
		MouseY = Root.WinHeight / 2;
		bMusicPlaying = false;
	}
	else
	{
		if (!bInGameMenuActive)
		{
			ViewportOwner.Actor.SetPause(false);
		}
		else
		{
			MouseX = Root.WinWidth / 2;
			MouseY = Root.WinHeight / 2;
		}

		ViewportOwner.Actor.ResumeSound(true);
	}
}
*/

// Joshua - Clear main menu input state when tabbing back in
event EnterAltTab()
{
	if (bMainMenuActive && EPCMainMenuRootWindow(Root).m_MainMenuWidget != None)
	{
		EPCMainMenuRootWindow(Root).m_MainMenuWidget.ClearInputState();
	}
}

function PopCD()
{
	//ViewportOwner.Actor.SetPause(true);
	//GotoState('FakeWindow');
	EPCMainMenuRootWindow(Root).PopCD();
}

function bool KeyEvent(EInputKey Key, EInputAction Action, FLOAT Delta)
{
    // Joshua - If there's a new datastick, go directly to its details page
    local EPlayerController EPC;
    local ERecon MostRecentRecon;
    local EListNode Node;
    local ETransmissionObj TransObj;
    local string CurrentTransmissionText;

    if (bShowLog)
        log("Maint KeyEvent Key" @ Key @ "Action" @ Action);


//
//    if ((Key == EInputKey.IK_O) && (Action == IST_Release) && (Root != None))
//    {
//                GotoState('UWindow');
//                Root.ChangeCurrentWidget(WidgetID_MainMenu);
//                return true;
//    }
//    else if ((Key == EInputKey.IK_P) && (Action == IST_Release) && (Root != None))
//
//

    if (((Key == ViewportOwner.Actor.GetKey("FullInventory", false)) || (Key == ViewportOwner.Actor.GetKey("FullInventory", true))) && // Joshua - Added bAltKey for controller to pause
        (EPlayerController(ViewportOwner.Actor).CanGoBackToGame()) && // Joshua - Prevent the PC menus during GameOver
        (Action == IST_Press) && (Root != None))
    {
		if (ViewportOwner.Actor.Level.Pauser == None)
		{
            // Joshua - Clearing input after pausing game
            EPlayerController(ViewportOwner.Actor).ResetInputButtons();
			bLaunchWasCalled = false;
			bReturnToMenu = false;
			GotoState('UWindow');
			Root.ChangeCurrentWidget(WidgetID_InGameMenu);

			// Joshua - If transmission box is showing a recon related message, go directly to its details page
			EPC = EPlayerController(ViewportOwner.Actor);
			if (EPC != None && EPC.bQuickDataView)
			{
				// Get the currently displayed transmission from the communication box
				Node = EMainHUD(EPC.myHUD).CommunicationBox.GetCurrentNode();
				if (Node != None)
				{
					TransObj = ETransmissionObj(Node.Data);
					if (TransObj != None)
						CurrentTransmissionText = TransObj.Data;
				}

				if (InStr(CurrentTransmissionText, Localize("Transmission", "ComputerPickup", "Localization\\HUD")) != -1 ||
					InStr(CurrentTransmissionText, Localize("Transmission", "SatchelFind", "Localization\\HUD")) != -1 ||
                    InStr(CurrentTransmissionText, Localize("HUD", "Added", "Localization\\HUD")) != -1 ||
					InStr(CurrentTransmissionText, EPC.Player.Console.ProcessKeyBindingText(Localize("Transmission", "QuickDataViewPrompt", "Localization\\Enhanced"))) != -1)
				{
					MostRecentRecon = EPC.GetMostRecentRecon();
					// Only go if the most recent recon hasn't been read yet
					if (MostRecentRecon != None && !MostRecentRecon.bIsRead)
					{
						EPCMainMenuRootWindow(Root).m_InGameMenu.GoToDataDetails(MostRecentRecon);
						return true;
					}
				}
			}
			EPCMainMenuRootWindow(Root).m_InGameMenu.CheckSubMenu();
			return true;
		}
    }
    else if ((Key == ConsoleKey) && (Action == IST_Press))
    {
        if (bLocked)
            return true;

        Type();
        return true;

    }
    else
        return false;


}

function bool KeyType(EInputKey Key)
{
	if (bShowLog)
		log("ERROR!!!!!!!!!!!!!!!!!!! IN R6Console >> KeyType");
    return false;
}

function PostRender(Canvas Canvas)
{
	if (Root == None)
		CreateRootWindow(Canvas);
	if (bShowLog)
        log("ERROR!!!!!!!!!!!!!!!!!!! IN R6Console >> PostRender");
}

state FakeWindow extends UWindow
{
    function BeginState()
    {
        if (Root != None)
            Root.ChangeCurrentWidget(WidgetID_FakeWindow);
    }

    function PostRender(Canvas Canvas)
    {
        if (Root != None)
            Root.bUWindowActive = true;
        RenderUWindow(Canvas);
    }

    // Joshua - This isn't great, it's very easy to break sound
    // As an alternative, implement Pause on Focus Loss directly in the ASI patch
    /*
	event ExitAltTab()
	{
		if (!bMainMenuActive)
		{
			ViewportOwner.Actor.SetPause(true);
			ViewportOwner.Actor.PauseSound(true);
		}
	}

	event EnterAltTab()
	{
		if (!bMainMenuActive)
		{
			ViewportOwner.Actor.SetPause(false);
			ViewportOwner.Actor.ResumeSound(true);
		}
	}
    */

    function bool KeyEvent(EInputKey eKey, EInputAction eAction, FLOAT fDelta)
    {

        local byte k;
        k = eKey;

        if (bShowLog)
			log("Console state FakeWindow KeyEvent eAction" @ eAction @ "Key" @ eKey);

        switch (eAction)
        {
        case IST_Release:

            ///////////////////////////////////////////////////
            //---------------  No Root  -----------------------
            if (Root == None)
                return false;
            //-------------------------------------------------
            ///////////////////////////////////////////////////

            switch (eKey)
            {
            case EInputKey.IK_LeftMouse:
                Root.WindowEvent(WM_LMouseUp, None, MouseX, MouseY, k);
                break;
            case EInputKey.IK_RightMouse:
                Root.WindowEvent(WM_RMouseUp, None, MouseX, MouseY, k);
                break;
            case EInputKey.IK_MiddleMouse:
                Root.WindowEvent(WM_MMouseUp, None, MouseX, MouseY, k);
                break;
            case EInputKey.IK_Escape:
				// To close window when hitting ESC
				if (EPCMainMenuRootWindow(Root) != None && EPCMainMenuRootWindow(Root).m_FakeWidget != None)
	                EPCMainMenuRootWindow(Root).m_FakeWidget.Click(0.0, 0.0);
                break;
            default:
                return false;   //We only wan'to handle mouse input so return false when receiving any other input
                break;
            }
            break;


            case IST_Press:
                if (k == ConsoleKey)
                {
                    if (bLocked)
                        return true;

                    Type();
                    return true;
                }
                ///////////////////////////////////////////////////
                //---------------  No Root  -----------------------
                if (Root == None)
                    return false;
                //-------------------------------------------------
                ///////////////////////////////////////////////////

                switch (k)
                {
                case EInputKey.IK_LeftMouse:
                    Root.WindowEvent(WM_LMouseDown, None, MouseX, MouseY, k);
                    break;
                case EInputKey.IK_RightMouse:
                    Root.WindowEvent(WM_RMouseDown, None, MouseX, MouseY, k);
                    break;
                case EInputKey.IK_MiddleMouse:
                    Root.WindowEvent(WM_MMouseDown, None, MouseX, MouseY, k);
                    break;
                case EInputKey.IK_MouseWheelDown:
                    Root.WindowEvent(WM_MouseWheelDown, None, MouseX, MouseY, k);
                    break;
                case EInputKey.IK_MouseWheelUp:
                    Root.WindowEvent(WM_MouseWheelUp, None, MouseX, MouseY, k);
                    break;
                default:
                    return false;   //We only wan'to handle mouse input so return false when receiving any other input
                    break;
                }
                break;
                case IST_Axis:

                    switch (k)
                    {
                    case EInputKey.IK_MouseX:
                        MouseX = MouseX + (MouseScale * fDelta);
                        break;
                    case EInputKey.IK_MouseY:
                        MouseY = MouseY + (MouseScale * fDelta);
                        break;
                    }
                    break;

                    ///////////////////////////////////////////////////
                    //---------------  No Root  -----------------------
                    if (Root == None)
                        return false;
                    //-------------------------------------------------
                    ///////////////////////////////////////////////////

                    default:
                        break;
        }

        return true; //We have a root we keep the input
    }


    function EndState()
    {
        if (Root != None)
            Root.ChangeCurrentWidget(WidgetID_None);
    }

}

// A window is displayed, trapping all the input
state UWindow
{
    function PostRender(Canvas Canvas)
	{
        if (ViewportOwner.Actor != None)
        {
            ViewportOwner.Actor.SetPause(true);           //Pause Game
            ViewportOwner.Actor.bStopRenderWorld = true;    //Stop Rendering World

			if (ViewportOwner.Actor.Level != None &&
				ViewportOwner.Actor.Level.bIsStartMenu /*&&
				!bMusicPlaying*/)
			{
				if (!ViewportOwner.Actor.IsPlaying(MenuMusic)) // Joshua - Always check if music is playing
				{
					if (ViewportOwner.Actor.PlaySound(MenuMusic, SLOT_Music))
					{
						bMusicPlaying = true;
					}
				}
			}
        }

        if (bReturnToMenu == true && Root != None)
        {
            bReturnToMenu = false;

            //Force Menu Res

            switch (m_eNextStep)
            {
            case LG_MainMenu:
                //Go to Next Level
                Root.ChangeCurrentWidget(WidgetID_MainMenu);
                break;
            }

        }

        if (bLaunchWasCalled == true && Root != None)
        {
           ReturnToGame();
           bLaunchWasCalled = false;

        }
        else
        {
            if (Root != None)
			    Root.bUWindowActive = true;

		    RenderUWindow(Canvas);

        }

	}

    function bool KeyEvent(EInputKey eKey, EInputAction eAction, FLOAT fDelta)
    {
        local byte k;
        local EMainMenuHUD MenuHUD;

        k = eKey;

        if (bShowLog)
            log("Console state Uwindow KeyEvent eAction" @ eAction @ "Key" @ eKey);

        // Joshua - Reset inactivity timer on PC menus
        MenuHUD = EchelonMainHUD(ViewportOwner.Actor.myHUD).MainMenuHUD;
        if (MenuHUD != None)
            MenuHUD.DemoTimer = 0.0f;

        // Joshua - Add functionality to skip inactivity videos
        if (eAction == IST_Press)
        {
            if (MenuHUD != None && MenuHUD.bInactVideoPlaying)
            {
                bMusicPlaying = false; // Joshua - Fixes a bug where music stops playing after skipping inactivity video
                MenuHUD.bStopInactVideo = true;
                return true;
            }
        }


        switch (eAction)
        {
		case IST_Release:

            ///////////////////////////////////////////////////
            //---------------  No Root  -----------------------
            if (Root == None)
                return false;
            //-------------------------------------------------
            ///////////////////////////////////////////////////

			switch (eKey)
			{
//            case EInputKey.IK_O:
//           		LaunchGame();
//           		break;
//

			case EInputKey.IK_LeftMouse:
				Root.WindowEvent(WM_LMouseUp, None, MouseX, MouseY, k);
                break;
			case EInputKey.IK_RightMouse:
                Root.WindowEvent(WM_RMouseUp, None, MouseX, MouseY, k);
                break;
			case EInputKey.IK_MiddleMouse:
				Root.WindowEvent(WM_MMouseUp, None, MouseX, MouseY, k);
                break;
			default:
                Root.WindowEvent(WM_KeyUp, None, MouseX, MouseY, k);
				break;
			}
			break;


        case IST_Press:
            if (k == ConsoleKey)
            {
                if (bLocked)
                    return true;

                Type();
                return true;
            }
            ///////////////////////////////////////////////////
            //---------------  No Root  -----------------------
            if (Root == None)
                return false;
            //-------------------------------------------------
            ///////////////////////////////////////////////////

            switch (k)
            {
			case EInputKey.IK_LeftMouse:
			    Root.WindowEvent(WM_LMouseDown, None, MouseX, MouseY, k);
                break;
			case EInputKey.IK_RightMouse:
				Root.WindowEvent(WM_RMouseDown, None, MouseX, MouseY, k);
                break;
			case EInputKey.IK_MiddleMouse:
				Root.WindowEvent(WM_MMouseDown, None, MouseX, MouseY, k);
                break;
			case EInputKey.IK_MouseWheelDown:
				Root.WindowEvent(WM_MouseWheelDown, None, MouseX, MouseY, k);
                break;
			case EInputKey.IK_MouseWheelUp:
				Root.WindowEvent(WM_MouseWheelUp, None, MouseX, MouseY, k);
                break;
			default:
				Root.WindowEvent(WM_KeyDown, None, MouseX, MouseY, k);
				break;
			}
			break;
		case IST_Axis:

            switch (k)
		    {
		    case EInputKey.IK_MouseX:
			    MouseX = MouseX + (MouseScale * fDelta);
			    break;
		    case EInputKey.IK_MouseY:
                MouseY = MouseY + (MouseScale * fDelta);
			    break;
		    }
            break;

            ///////////////////////////////////////////////////
            //---------------  No Root  -----------------------
            if (Root == None)
                return false;
            //-------------------------------------------------
            ///////////////////////////////////////////////////

		default:
			break;
        }

        return true; //We have a root we keep the input
    }


	function BeginState()
	{
		if (ViewportOwner != None &&
			ViewportOwner.Actor != None &&
			ViewportOwner.Actor.Level != None &&
			!ViewportOwner.Actor.Level.bIsStartMenu)
			ViewportOwner.Actor.PauseSound(false);
	}

	function EndState()
	{
        local Canvas C;

		if (bMusicPlaying && ViewportOwner.Actor != None)
		{
			ViewportOwner.Actor.StopSound(MenuMusic, 0.25);
			bMusicPlaying = false;
		}

        if (ViewportOwner.Actor != None)
        {
		    ViewportOwner.Actor.SetPause(false);         //Unpause Game
            ViewportOwner.Actor.bStopRenderWorld = false; //Render World
			ViewportOwner.Actor.SkipPresent(1);
        }

        C = class'Actor'.static.GetCanvas();
        C.VideoStop();

        if (bShowFakeWindow)
            GotoState('FakeWindow');
        else if (Root != None)
		{
			if (!ViewportOwner.Actor.Level.bIsStartMenu)
			{
				ViewportOwner.Actor.ResumeSound(ViewportOwner.Actor.bShouldResumeAll);
				ViewportOwner.Actor.bShouldResumeAll = false;
			}

            Root.ChangeCurrentWidget(WidgetID_None);
		}
	}
}

function LaunchMainMenu()
{
	bUWindowActive = true;
	bVisible = true;

	bQuickKeyEnable = false;
	LaunchUWindow();

	if (Root != None)
    {
        //something wrong!!!!
		Root.bWindowVisible = true;
    }
}

function CloseMainMenu()
{
    bVisible = false;
    ResetUWindow();
}

event ResetMainMenu()
{
	ResetUWindow();
	LaunchUWindow();
	bUWindowActive = true;
	bVisible = true;
	bLaunchWasCalled = true;
	HideMenusAtStart = false;
	ReturnToGame();
}

event LeaveGame(ELeaveGame _bwhatToDo)
{
    //Go Back to menu
    if (bReturnToMenu)
        return;

    bReturnToMenu   = true;

	ViewportOwner.Actor.StopAllSounds();

    CloseMainMenu();
    LaunchMainMenu();

    switch (_bwhatToDo)
    {
	    case LG_MainMenu:
		default: //Go back to main menu
			m_eNextStep = LG_MainMenu;
			break;
    }
}

//This can be called to closed menus and return to game
function LaunchGame()
{
	ViewportOwner.Actor.bStopRenderWorld = false; //Render World
	bLaunchWasCalled = true;
	HideMenusAtStart = false;
}


//This should not be called except by Console Code
function ReturnToGame() //used to return to game and hide menus as well
{
    GotoState('');

}

// ====================================================================
// ConvertKeyToLocalisation: This is convert a key to the name of the key localization
// Ex: English to French: A is A -- Space is Espace -- Backspace is Retour etc.
// ====================================================================
function string ConvertKeyToLocalisation(BYTE _Key, string _szEnumKeyName)
{
	local string szResult;
	local bool bUsePlayStationIcons;

    // Chr(0xFD) = Square
    // Chr(0xDA) = Cross
    // Chr(0xD9) = Circle
    // Chr(0xDB) = Triangle

	// Joshua - Check if we should use PlayStation controller icons
	if (ViewportOwner != None &&
		ViewportOwner.Actor != None &&
		EPlayerController(ViewportOwner.Actor) != None)
	{
		bUsePlayStationIcons = (EPlayerController(ViewportOwner.Actor).ControllerIcon == CI_PlayStation);
	}

	// Joshua - Hardcode controller button labels (Xbox or PlayStation)
	if (_Key == EInputKey.IK_Joy1)
	{
		if (bUsePlayStationIcons)
			return Chr(0xDA); // Cross
		else
			return "A";
	}
	else if (_Key == EInputKey.IK_Joy2)
	{
		if (bUsePlayStationIcons)
			return Chr(0xD9); // Circle
		else
			return "B";
	}
	else if (_Key == EInputKey.IK_Joy3)
	{
		if (bUsePlayStationIcons)
			return Chr(0xFD); // Square
		else
			return "X";
	}
	else if (_Key == EInputKey.IK_Joy4)
	{
		if (bUsePlayStationIcons)
			return Chr(0xDB); // Triangle
		else
			return "Y";
	}
	else if (_Key == EInputKey.IK_Joy5)
	{
		if (bUsePlayStationIcons)
			return "L1";
		else
			return "LB";
	}
	else if (_Key == EInputKey.IK_Joy6)
	{
		if (bUsePlayStationIcons)
			return "R1";
		else
			return "RB";
	}
	else if (_Key == EInputKey.IK_Joy7)
	{
		if (bUsePlayStationIcons)
			return "L2";
		else
			return "LT";
	}
	else if (_Key == EInputKey.IK_Joy8)
	{
		if (bUsePlayStationIcons)
			return "R2";
		else
			return "RT";
	}
	else if (_Key == EInputKey.IK_Joy9)
	{
		if (bUsePlayStationIcons)
			return "Select";
		else
			return "Back";
	}
	else if (_Key == EInputKey.IK_Joy10)
		return "Start";
	else if (_Key == EInputKey.IK_Joy11)
	{
		if (bUsePlayStationIcons)
			return "L3";
		else
			return "LS";
	}
	else if (_Key == EInputKey.IK_Joy12)
	{
		if (bUsePlayStationIcons)
			return "R3";
		else
			return "RS";
	}
	else if (_Key == EInputKey.IK_Joy13)
		return "D-Pad Up";
	else if (_Key == EInputKey.IK_Joy14)
		return "D-Pad Down";
	else if (_Key == EInputKey.IK_Joy15)
		return "D-Pad Left";
	else if (_Key == EInputKey.IK_Joy16)
		return "D-Pad Right";

	// number
	if ((_Key > EInputKey.IK_0 - 1) && (_Key < EInputKey.IK_9 + 1))
	{
		szResult = string(_Key - EInputKey.IK_0);
	}
	// alphabet
	else if ((_Key > EInputKey.IK_A - 1) && (_Key < EInputKey.IK_Z + 1))
	{
		szResult = Chr(_Key);
	}
	// F1 to F24
	else if ((_Key > EInputKey.IK_F1 - 1) && (_Key < EInputKey.IK_F24 + 1))
	{
		szResult = "F" $ (_Key - EInputKey.IK_F1 + 1); //+1 because of the substraction
	}
	else
	{
		szResult = Localize("Interactions", "IK_" $ _szEnumKeyName, "Localization\\HUD");

		// if the key is not define
		if (szResult == Localize("Interactions", "IK_None", "Localization\\HUD"))
		{
			szResult = "";
		}
	}

	return szResult;
}

// Joshua - Hack to show more common key even if its secondary bind
function bool IsPreferredKey(BYTE OldKey, BYTE NewKey)
{
	// Prefer Space over Enter (Space=32, Enter=13)
	if (OldKey == EInputKey.IK_Enter && NewKey == EInputKey.IK_Space)
		return true;

	// Prefer letter keys (WASD) over arrow keys
	// Arrow keys are IK_Up=38, IK_Down=40, IK_Left=37, IK_Right=39
	if (OldKey >= 37 && OldKey <= 40 && NewKey >= EInputKey.IK_A && NewKey <= EInputKey.IK_Z)
		return true;

	return false;
}

// Joshua - Get the localized key name for a specific action
function string GetActionKeyName(string ActionName, optional bool bAltKey, optional bool bUsingController)
{
	local BYTE Key, AltKey;
	local string szEnumKeyName;
	local string szResult;
	local string BoundAction;
	local int i;

	if (ViewportOwner == None || ViewportOwner.Actor == None)
		return "";

	// If we prefer controller, scan all 16 controller buttons to find which one is bound to this action
	if (bUsingController)
	{
		// Check all controller buttons (196-215 = IK_AnalogUp through IK_Joy16)
		for (i = 196; i <= 215; i++)
		{
			// Get what action this controller button is bound to
			BoundAction = ViewportOwner.Actor.GetActionKey(i);

			// If this button is bound to the action we're looking for, use it
			if (BoundAction ~= ActionName)
			{
				Key = i;
				break;
			}
		}
	}

	// If no controller button found (or not using controller), fall back to normal key binding
	if (Key == 0)
	{
		Key = ViewportOwner.Actor.GetKey(ActionName, false);     // Primary binding
		AltKey = ViewportOwner.Actor.GetKey(ActionName, true);   // Secondary binding

		// Joshua - Hack to show more common key even if its secondary bind
		if (AltKey != 0 && IsPreferredKey(Key, AltKey))
		{
			Key = AltKey;
		}
		// If bAltKey was specifically requested and we have an alt key, use it
		else if (bAltKey && AltKey != 0)
		{
			Key = AltKey;
		}
	}

	if (Key == 0)
		return "";

	// Convert the key byte to enum name (e.g., "IK_Space")
	szEnumKeyName = string(GetEnum(enum'EInputKey', Key));

	// Remove "IK_" prefix if present, since ConvertKeyToLocalisation adds it back
	if (Left(szEnumKeyName, 3) == "IK_")
		szEnumKeyName = Mid(szEnumKeyName, 3);

	// Convert to localized key name
	szResult = ConvertKeyToLocalisation(Key, szEnumKeyName);

	return szResult;
}

// Joshua - Replace {ActionName} placeholders with actual key bindings in localization
function string ProcessKeyBindingText(string InputText)
{
	local string ResultText;
	local string LeftPart, RightPart, ActionName;
	local string KeyName;
	local int StartPos, EndPos;
	local bool bUsingController;

	ResultText = InputText;

	// Check if controller is being used
	if (ViewportOwner != None &&
		ViewportOwner.Actor != None &&
		ViewportOwner.Actor.Level != None &&
		ViewportOwner.Actor.Level.Game != None)
	{
		bUsingController = EchelonGameInfo(ViewportOwner.Actor.Level.Game).bUseController;
	}

	// Keep processing until no more placeholders found
	while (true)
	{
		// Find the next placeholder
		StartPos = InStr(ResultText, "{");
		if (StartPos == -1)
			break; // No more placeholders

		EndPos = InStr(ResultText, "}");
		if (EndPos == -1 || EndPos <= StartPos)
			break; // Malformed placeholder

		// Extract the action name without braces
		ActionName = Mid(ResultText, StartPos + 1, EndPos - StartPos - 1);

		// Get the key bound to this action
		KeyName = GetActionKeyName(ActionName, false, bUsingController);

		// If no key found, keep the action name as fallback
		if (KeyName == "")
			KeyName = ActionName;

		// Replace the placeholder with the key name
		LeftPart = Left(ResultText, StartPos);
		RightPart = Mid(ResultText, EndPos + 1);
		ResultText = LeftPart $ KeyName $ RightPart;
	}

	return ResultText;
}

defaultproperties
{
    MenuMusic=Sound'CommonMusic.Play_theme_Menu'
    RootWindow="EchelonMenus.EPCInGameMenuRootWindow"
}