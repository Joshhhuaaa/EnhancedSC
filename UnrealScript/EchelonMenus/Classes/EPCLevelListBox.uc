//=============================================================================
//  EPCLevelListBox.uc : List box with locks
//  Copyright 2002 Ubi Soft, Inc. All Rights Reserved.
//
//  Revision history:
//    2002/11/29 * Created by Alexandre Dionne
//=============================================================================
class EPCLevelListBox extends EPCListBox
				native;

var INT NameWidth, DateWidth; // Joshua - Column widths, set to match the original header labels

// Joshua - Drawn in script instead of the native RenderItem so names left-align under a
// header with the profile's best rating and time, and custom maps are tagged
function DrawItem(Canvas C, UWindowList Item, float X, float Y, float W, float H)
{
    local EPlayerController EPC;
    local EPCListBoxItem L;
    local int i;
    local float Rating, BestTime, XL, YL, TextY;
    local ETMENU TM;

    L = EPCListBoxItem(Item);
    EPC = EPlayerController(GetPlayerOwner());

    C.Font = Root.Fonts[Font];
    W -= m_IRightPadding;

    // Joshua - Same faded bar the native saved games RenderItem draws
    if (L.bSelected)
    {
        TM = EchelonLevelInfo(GetLevel()).TMENU;
        C.Style = 5; // STY_Alpha
        C.SetDrawColor(128, 128, 128, 153);
        C.SetPos(X, Y);
        TM.DrawTileFromManager(ECanvas(C), TM.sl_cote2, 10, 18, 0, 0, TM.GetWidth(TM.sl_cote2), TM.GetHeight(TM.sl_cote2));
        C.SetPos(X + W - 10, Y);
        TM.DrawTileFromManager(ECanvas(C), TM.sl_cote2, 10, 18, 10, 0, -TM.GetWidth(TM.sl_cote2), TM.GetHeight(TM.sl_cote2));
        C.SetPos(X + 10, Y);
        TM.DrawTileFromManager(ECanvas(C), TM.sl_mil2, W - 20, 18, 0, 0, TM.GetWidth(TM.sl_mil2), TM.GetHeight(TM.sl_mil2));
        C.Style = 1; // STY_Normal
        C.DrawColor = SelectionColor;
    }
    else
        C.DrawColor = TextColor;

    C.TextSize("A", XL, YL);
    TextY = Y + (H - YL) / 2;
    ClipText(C, X, TextY, GetDisplayName(L.Caption));

    i = GetMissionIndex(L.Caption);
    if (i == -1)
    {
        ClipText(C, X + NameWidth, TextY, Localize("PlayerStats", "LevelCustom", "Localization\\Enhanced"));
        return;
    }

    if (i < 0 || EPC == None || EPC.eGame == None || EPC.PlayerStatsMode == 0) // SM_Disabled
        return;

    if (EPC.PlayerStatsMode == 2) // SM_Stealth
        Rating = EPC.eGame.MissionStealthRatings[i];
    else
        Rating = EPC.eGame.MissionGhostRatings[i];
    BestTime = EPC.eGame.MissionBestTimes[i];

    if (BestTime <= 0 && Rating <= 0)
        return;

    ClipText(C, X + NameWidth, TextY, int(Rating) $ "%");
    if (BestTime > 0)
        ClipText(C, X + NameWidth + DateWidth, TextY, FormatTime(BestTime));
}

// Joshua - The original native Render only draws this header strip while the saved games list is
// visible, so its Paint calls this; same DrawLine calls, one pixel up-left of the given position
function DrawHeader(Canvas C, int X, int Y, int H)
{
    local ECanvas EC;
    local ETMENU TM;

    EC = ECanvas(C);
    TM = EchelonLevelInfo(GetLevel()).TMENU;
    X -= 1;
    Y -= 1;
    C.Style = 5; // STY_Alpha
    EC.DrawLine(X, Y, WinWidth + 1, H, EC.black, 76, TM);
    EC.DrawLine(X, Y + H, WinWidth + 1, 1, EC.black, 153, TM);
    if (EPlayerController(GetPlayerOwner()).PlayerStatsMode != 0) // SM_Disabled
    {
        EC.DrawLine(X + NameWidth, Y, 1, H, EC.black, 153, TM);
        EC.DrawLine(X + NameWidth + DateWidth, Y, 1, H, EC.black, 153, TM);
    }
    C.Style = 1; // STY_Normal
}

// Joshua - Rating header follows the rating the mission stats screen shows; no records when it's disabled
function string GetRatingLabel()
{
    if (EPlayerController(GetPlayerOwner()).PlayerStatsMode == 0) // SM_Disabled
        return "";
    if (EPlayerController(GetPlayerOwner()).PlayerStatsMode == 2) // SM_Stealth
        return Localize("PlayerStats", "LevelStealthRating", "Localization\\Enhanced");
    return Localize("PlayerStats", "LevelGhostRating", "Localization\\Enhanced");
}

function string GetBestTimeLabel()
{
    if (EPlayerController(GetPlayerOwner()).PlayerStatsMode == 0) // SM_Disabled
        return "";
    return Localize("PlayerStats", "LevelBestTime", "Localization\\Enhanced");
}

// Joshua - Same lookup the native row used (HUD.int), then the custom map's own MapName, then the file name
function string GetDisplayName(string MapName)
{
    local string S;

    S = Localize("HUD", MapName, "Localization\\HUD");
    if (Left(S, 2) != "<?")
        return S;

    S = Localize("General", "MapName", "Localization\\" $ MapName);
    if (S != "" && Left(S, 2) != "<?")
        return S;

    return MapName;
}

// Joshua - Same slots as EPlayerStats.GetMissionIndex, on each mission's first part
// Parts from stock levels return -2 so All Parts mode leaves them blank instead of tagging them Custom
function int GetMissionIndex(string MapName)
{
    switch (MapName)
    {
        case "0_0_2_Training": return 0;
        case "1_1_0Tbilisi": return 1;
        case "1_2_1DefenseMinistry": return 2;
        case "1_3_2CaspianOilRefinery": return 3;
        case "2_1_0CIA": return 4;
        case "2_2_1_Kalinatek": return 5;
        case "4_1_1ChineseEmbassy": return 6;
        case "4_2_1_Abattoir": return 7;
        case "4_3_0ChineseEmbassy": return 8;
        case "5_1_1_PresidentialPalace": return 9;
        case "1_6_1_1KolaCell": return 10;
        case "1_7_1_1VselkaInfiltration": return 11;
        case "3_2_1_PowerPlant": return 12;
        case "3_4_2Severonickel": return 13;
        case "0_0_3_Training": case "1_1_1Tbilisi": case "1_1_2Tbilisi": case "1_2_2DefenseMinistry":
        case "1_3_3CaspianOilRefinery": case "2_1_1CIA": case "2_1_2CIA": case "2_2_2_Kalinatek":
        case "2_2_3_Kalinatek": case "4_1_2ChineseEmbassy": case "4_2_2_Abattoir": case "4_3_1ChineseEmbassy":
        case "4_3_2ChineseEmbassy": case "5_1_2_PresidentialPalace": case "1_7_1_2Vselka":
        case "3_2_2_PowerPlant": case "3_4_3Severonickel":
            return -2;
    }
    return -1;
}

function string FormatTime(float Seconds)
{
    local int T, Hours, Minutes;

    T = int(Seconds);
    Hours = T / 3600;
    Minutes = (T / 60) % 60;
    T = T % 60;
    return Right("0" $ Hours, 2) $ ":" $ Right("0" $ Minutes, 2) $ ":" $ Right("0" $ T, 2);
}
