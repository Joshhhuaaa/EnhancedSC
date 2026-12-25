class EPlayerStats extends Actor;

var EPlayerController Epc;

var string MissionName;
var float MissionTime;

var int PlayerIdentified;
var int BodyFound;
var int AlarmTriggered;

var int EnemyKnockedOut;
var int EnemyKnockedOutRequired;
var int EnemyInjured;
var int EnemyKilled;
var int EnemyKilledRequired;

var int CivilianKnockedOut;
var int CivilianKnockedOutRequired;
var int CivilianInjured;
var int CivilianKilled;
var int CivilianKilledRequired;

var int BulletFired;
var int LightDestroyed;
var int ObjectDestroyed;

var int LockPicked;
var int LockDestroyed;
var int MedkitUsed;

var int NPCsInterrogated;

var float GhostRating;
var float StealthRating;
var bool bMissionComplete;
var bool bCheatsActive;
var bool bStatsInitialized;
var bool bHackedTurretFire; // Joshua - Set while an IFF-disabled turret applies damage

// Achievement-specific
var bool bUsedMainGunFire;
var bool bUsedMainGunAltFire;
var bool bSkippedParts;

// Pending achievement counts, not committed until mission complete
var byte AchPending[60];

function ResetSessionStats()
{
    local int idx;

    MissionTime = 0;

    PlayerIdentified = 0;
    BodyFound = 0;
    AlarmTriggered = 0;

    EnemyKnockedOut = 0;
    EnemyKnockedOutRequired = 0;
    EnemyInjured = 0;
    EnemyKilled = 0;
    EnemyKilledRequired = 0;

    CivilianKnockedOut = 0;
    CivilianKnockedOutRequired = 0;
    CivilianInjured = 0;
    CivilianKilled = 0;
    CivilianKilledRequired = 0;

    BulletFired = 0;
    LightDestroyed = 0;
    ObjectDestroyed = 0;

    LockPicked = 0;
    LockDestroyed = 0;
    MedkitUsed = 0;

    NPCsInterrogated = 0;

    GhostRating = 100.0;
    StealthRating = 100.0;
    bMissionComplete = false;
    bCheatsActive = false;

    bUsedMainGunFire = false;
    bUsedMainGunAltFire = false;

    for (idx = 0; idx < 60; idx++)
        AchPending[idx] = 0;
}

function PostBeginPlay()
{
    Epc = EPlayerController(Owner);
    bStatsInitialized = false;

    // Joshua - Reset stats initially, will load from console once Player is ready
    ResetSessionStats();
    MissionName = GetCurrentMapName();

	if (GetCurrentMapName() == "0_0_2_Training")
	{
		Epc.AchievementObj.ResetCount(Achievement_Bronze_PassingThrough);
	}

    Enable('Tick');
}

function Tick(float DeltaTime)
{
    if (!bStatsInitialized && Epc.Player != None && Epc.Player.Console != None)
    {
        InitializeStats();
    }

    if (!bMissionComplete)
    {
        MissionTime += DeltaTime;
    }
}

// Joshua - Called once Player.Console is ready to initialize stats
function InitializeStats()
{
    local string CurrentMap;
    local bool bReset;

    CurrentMap = GetCurrentMapName();
    bReset = false;
    bSkippedParts = false;

    // Joshua - Only reset stats if we're moving to a new mission
    if (Console(Epc.Player.Console).StatsMissionName != "")
    {
        bReset = ShouldResetStats(Console(Epc.Player.Console).StatsMissionName, CurrentMap);
    }

    if (bReset || Console(Epc.Player.Console).StatsMissionName == "")
    {
        ResetSessionStats();
        bSkippedParts = IsNonFirstPart(CurrentMap); // Joshua - Check if they skipped parts for achievements
    }
    else
    {
        LoadStatsFromConsole();
    }

    MissionName = CurrentMap;

    CalculateGhostRating();
    CalculateStealthRating();

    bStatsInitialized = true;
}

function AddStat(string StatName, optional int Amount)
{
    if (bMissionComplete)
        return;

    if (Amount == 0)
        Amount = 1;

    switch (StatName)
    {
        case "PlayerIdentified":
            PlayerIdentified += Amount;
            break;
        case "BodyFound":
            BodyFound += Amount;
            break;
        case "AlarmTriggered":
            AlarmTriggered += Amount;
            break;
        case "EnemyKnockedOut":
            EnemyKnockedOut += Amount;
            break;
        case "EnemyKnockedOutRequired":
            EnemyKnockedOutRequired += Amount;
            break;
        case "EnemyInjured":
            EnemyInjured += Amount;
            break;
        case "EnemyKilled":
            EnemyKilled += Amount;
            break;
        case "EnemyKilledRequired":
            EnemyKilledRequired += Amount;
            break;
        case "CivilianKnockedOut":
            CivilianKnockedOut += Amount;
            break;
        case "CivilianKnockedOutRequired":
            CivilianKnockedOutRequired += Amount;
            break;
        case "CivilianInjured":
            CivilianInjured += Amount;
            break;
        case "CivilianKilled":
            CivilianKilled += Amount;
            break;
        case "CivilianKilledRequired":
            CivilianKilledRequired += Amount;
            break;
        case "BulletFired":
            BulletFired += Amount;
            break;
        case "LightDestroyed":
            LightDestroyed += Amount;
            break;
        case "ObjectDestroyed":
            ObjectDestroyed += Amount;
            break;
        case "LockPicked":
            LockPicked += Amount;
            break;
        case "LockDestroyed":
            LockDestroyed += Amount;
            break;
        case "MedkitUsed":
            MedkitUsed += Amount;
            break;
        case "NPCsInterrogated":
            NPCsInterrogated += Amount;
            break;
    }

    CalculateGhostRating();
    CalculateStealthRating();
    SaveStatsToConsole();
}

function bool ShouldResetStats(string PreviousMap, string NextMap)
{
    if (PreviousMap == "0_0_2_Training" && NextMap == "0_0_3_Training") return false;

    if (PreviousMap == "1_1_0Tbilisi" && NextMap == "1_1_1Tbilisi") return false;
    if (PreviousMap == "1_1_1Tbilisi" && NextMap == "1_1_2Tbilisi") return false;

    if (PreviousMap == "1_2_1DefenseMinistry" && NextMap == "1_2_2DefenseMinistry") return false;

    if (PreviousMap == "1_3_2CaspianOilRefinery" && NextMap == "1_3_3CaspianOilRefinery") return false;

    if (PreviousMap == "1_7_1_1VselkaInfiltration" && NextMap == "1_7_1_2Vselka") return false;

    if (PreviousMap == "2_1_0CIA" && NextMap == "2_1_1CIA") return false;
    if (PreviousMap == "2_1_1CIA" && NextMap == "2_1_2CIA") return false;

    if (PreviousMap == "2_2_1_Kalinatek" && NextMap == "2_2_2_Kalinatek") return false;
    if (PreviousMap == "2_2_2_Kalinatek" && NextMap == "2_2_3_Kalinatek") return false;

    if (PreviousMap == "3_2_1_PowerPlant" && NextMap == "3_2_2_PowerPlant") return false;

    if (PreviousMap == "3_4_2Severonickel" && NextMap == "3_4_3Severonickel") return false;

    if (PreviousMap == "4_1_1ChineseEmbassy" && NextMap == "4_1_2ChineseEmbassy") return false;

    if (PreviousMap == "4_2_1_Abattoir" && NextMap == "4_2_2_Abattoir") return false;

    if (PreviousMap == "4_3_0ChineseEmbassy" && NextMap == "4_3_1ChineseEmbassy") return false;
    if (PreviousMap == "4_3_1ChineseEmbassy" && NextMap == "4_3_2ChineseEmbassy") return false;

    if (PreviousMap == "5_1_1_PresidentialPalace" && NextMap == "5_1_2_PresidentialPalace") return false;

    return true;
}

function bool IsNonFirstPart(string MapName)
{
    return MapName == "0_0_3_Training"
        || MapName == "1_1_1Tbilisi"     || MapName == "1_1_2Tbilisi"
        || MapName == "1_2_2DefenseMinistry"
        || MapName == "1_3_3CaspianOilRefinery"
        || MapName == "1_7_1_2Vselka"
        || MapName == "2_1_1CIA"         || MapName == "2_1_2CIA"
        || MapName == "2_2_2_Kalinatek"  || MapName == "2_2_3_Kalinatek"
        || MapName == "3_2_2_PowerPlant"
        || MapName == "3_4_3Severonickel"
        || MapName == "4_1_2ChineseEmbassy"
        || MapName == "4_2_2_Abattoir"
        || MapName == "4_3_1ChineseEmbassy" || MapName == "4_3_2ChineseEmbassy"
        || MapName == "5_1_2_PresidentialPalace";
}

// Joshua - Stock maps, excluding the prototype and custom maps
function bool IsStockMap(string MapName)
{
    return MapName == "0_0_2_Training"           || MapName == "0_0_3_Training"
        || MapName == "1_1_0Tbilisi"             || MapName == "1_1_1Tbilisi"     || MapName == "1_1_2Tbilisi"
        || MapName == "1_2_1DefenseMinistry"     || MapName == "1_2_2DefenseMinistry"
        || MapName == "1_3_2CaspianOilRefinery"  || MapName == "1_3_3CaspianOilRefinery"
        || MapName == "2_1_0CIA"                 || MapName == "2_1_1CIA"         || MapName == "2_1_2CIA"
        || MapName == "2_2_1_Kalinatek"          || MapName == "2_2_2_Kalinatek"  || MapName == "2_2_3_Kalinatek"
        || MapName == "4_1_1ChineseEmbassy"      || MapName == "4_1_2ChineseEmbassy"
        || MapName == "4_2_1_Abattoir"           || MapName == "4_2_2_Abattoir"
        || MapName == "4_3_0ChineseEmbassy"      || MapName == "4_3_1ChineseEmbassy" || MapName == "4_3_2ChineseEmbassy"
        || MapName == "5_1_1_PresidentialPalace" || MapName == "5_1_2_PresidentialPalace"
        || MapName == "1_6_1_1KolaCell"
        || MapName == "1_7_1_1VselkaInfiltration" || MapName == "1_7_1_2Vselka";
}

// Joshua - Power Plant and Severonickel aren't stock maps, but they are part of the game
function bool IsCustomMap(string MapName)
{
    return !IsStockMap(MapName)
        && MapName != "3_2_1_PowerPlant"  && MapName != "3_2_2_PowerPlant"
        && MapName != "3_4_2Severonickel" && MapName != "3_4_3Severonickel";
}

function int GetMissionIndex(string MapName)
{
    if (MapName == "0_0_3_Training")           return 0;
    if (MapName == "1_1_2Tbilisi")             return 1;
    if (MapName == "1_2_2DefenseMinistry")     return 2;
    if (MapName == "1_3_3CaspianOilRefinery")  return 3;
    if (MapName == "2_1_2CIA")                 return 4;
    if (MapName == "2_2_3_Kalinatek")          return 5;
    if (MapName == "4_1_2ChineseEmbassy")      return 6;
    if (MapName == "4_2_2_Abattoir")           return 7;
    if (MapName == "4_3_2ChineseEmbassy")      return 8;
    if (MapName == "5_1_2_PresidentialPalace") return 9;
    if (MapName == "1_6_1_1KolaCell")          return 10;
    if (MapName == "1_7_1_2Vselka")            return 11;
    if (MapName == "3_2_2_PowerPlant")         return 12;
    if (MapName == "3_4_3Severonickel")        return 13;
    return -1;
}

function CalculateGhostRating()
{
    local float rating;
    rating = 100.0;

    rating -= float(PlayerIdentified) * 15.0;
    rating -= float(BodyFound) * 15.0;
    rating -= float(AlarmTriggered) * 20.0;

    rating -= float(EnemyKnockedOut) * 5.0;
    rating -= float(CivilianKnockedOut) * 5.0;

    rating -= float(EnemyKilled) * 15.0;
    rating -= float(CivilianKilled) * 30.0;

    rating -= float(LockDestroyed) * 2.0;

    /* Joshua - Allow rating to go below 0 like SCDA
    if (rating < 0)
        rating = 0;*/

    GhostRating = rating;
}

function CalculateStealthRating()
{
    local float rating;
    rating = 100.0;

    rating -= float(PlayerIdentified) * 15.0;
    rating -= float(BodyFound) * 15.0;
    rating -= float(AlarmTriggered) * 20.0;

    rating -= float(EnemyKilled) * 15.0;
    rating -= float(CivilianKilled) * 30.0;

    /* Joshua - Allow rating to go below 0 like SCDA
    if (rating < 0)
        rating = 0;*/

    StealthRating = rating;
}

// Joshua - Returns the play time in a formatted string (HH:MM:SS)
function string GetFormattedPlayTime(float TimeInSeconds)
{
    local int Hours, Minutes, Seconds;
    local string TimeString;

    Hours = int(TimeInSeconds / 3600);
    Minutes = int((TimeInSeconds - (Hours * 3600)) / 60);
    Seconds = int(TimeInSeconds - (Hours * 3600) - (Minutes * 60));

    if (Hours < 10)
        TimeString = "0" $ Hours $ ":";
    else
        TimeString = Hours $ ":";

    if (Minutes < 10)
        TimeString = TimeString $ "0" $ Minutes $ ":";
    else
        TimeString = TimeString $ Minutes $ ":";

    if (Seconds < 10)
        TimeString = TimeString $ "0" $ Seconds;
    else
        TimeString = TimeString $ Seconds;

    return TimeString;
}

function OnMissionComplete()
{
    local int i;
    local bool bIsTraining;

    bMissionComplete = true;

    if (bCheatsActive || bSkippedParts)
        return;

    Epc.AchievementObj.CommitPending();

    i = GetMissionIndex(MissionName);

    bIsTraining = GetCurrentMapName() == "0_0_2_Training" || GetCurrentMapName() == "0_0_3_Training";

    if (i < 0)
        return;

    // Store best mission ratings
    if (GhostRating > Epc.eGame.MissionGhostRatings[i])
        Epc.eGame.MissionGhostRatings[i] = GhostRating;

    if (StealthRating > Epc.eGame.MissionStealthRatings[i])
        Epc.eGame.MissionStealthRatings[i] = StealthRating;

    // Store best mission time
    if (MissionTime > 0.0 &&
        (Epc.eGame.MissionBestTimes[i] == 0.0 || MissionTime < Epc.eGame.MissionBestTimes[i]))
        Epc.eGame.MissionBestTimes[i] = MissionTime;

    // Joshua - PowerPlant (12) and Severonickel (13) are prototype maps, so they don't count toward completing the game
    if (i < 12)
        Epc.eGame.RunMissionMask = Epc.eGame.RunMissionMask | (1 << i);

    // Complete the <> mission
    // Complete the game on Normal, Hard, Elite, Elite and Permadeath
    Epc.AchievementObj.UnlockMissionAchievement(i);

    // Check if all missions now have 100% Stealth Rating
    Epc.AchievementObj.CheckMissionStealthAchievement();

    // Check if all missions now have 100% Ghost Rating
    Epc.AchievementObj.CheckMissionGhostAchievement();

    // Complete the game using only the 5.7mm Pistol and the SC-20K's alternate fire
    if (i < 12 && !bUsedMainGunFire)
        Epc.eGame.FiveSeveNMask = Epc.eGame.FiveSeveNMask | (1 << i);

    if (Epc.AchievementObj.CountBits(Epc.eGame.FiveSeveNMask) == 12)
        Epc.AchievementObj.UnlockAchievement(Achievement_Silver_FiveSeveN);

    // Complete all missions without raising an alarm even once
    if (i < 12 && AlarmTriggered == 0)
        Epc.eGame.StealthOperativeMask = Epc.eGame.StealthOperativeMask | (1 << i);

    if (Epc.AchievementObj.CountBits(Epc.eGame.StealthOperativeMask) == 12)
        Epc.AchievementObj.UnlockAchievement(Achievement_Gold_StealthOperative);

    // Complete the game without having more than 3 fatal casualties per level
    if (i < 12 && (EnemyKilled + CivilianKilled) <= 3)
        Epc.eGame.PassiveAggressionMask = Epc.eGame.PassiveAggressionMask | (1 << i);

    if (Epc.AchievementObj.CountBits(Epc.eGame.PassiveAggressionMask) == 12)
        Epc.AchievementObj.UnlockAchievement(Achievement_Gold_PassiveAggression);

    // Complete the game without using any medkits
    if (i < 12 && MedkitUsed == 0)
        Epc.eGame.ImmuneMask = Epc.eGame.ImmuneMask | (1 << i);

    if (Epc.AchievementObj.CountBits(Epc.eGame.ImmuneMask) == 12)
        Epc.AchievementObj.UnlockAchievement(Achievement_Gold_Immune);

    // Trigger 3 alarms (2 on Elite) and then complete the mission objective without compromising the mission
    if ((!Epc.eGame.bEliteMode && AlarmTriggered == 3)
    || (Epc.eGame.bEliteMode && AlarmTriggered == 2))
    {
        Epc.AchievementObj.UnlockAchievement(Achievement_Bronze_LiveOnTheEdge);
    }

    // Do not be detected throughout a mission
    if (PlayerIdentified == 0 && !bIsTraining)
        Epc.AchievementObj.UnlockAchievement(Achievement_Bronze_ArtofUnseen);

    // Complete a mission without any incapacitated enemies being discovered
    if (BodyFound == 0 && (EnemyKnockedOut > 0 || EnemyKnockedOutRequired > 0 || EnemyKilled > 0 || EnemyKilledRequired > 0) && !bIsTraining)
        Epc.AchievementObj.UnlockAchievement(Achievement_Bronze_SleepOvers);

    // Complete the Training mission without failing
    if (MissionName == "0_0_3_Training" && Epc.AchievementObj.GetCount(Achievement_Bronze_PassingThrough) == 0)
        Epc.AchievementObj.UnlockAchievement(Achievement_Bronze_PassingThrough);

    // Complete the Police Station mission without firing a bullet
    if (MissionName == "1_1_2Tbilisi" && BulletFired == 0)
        Epc.AchievementObj.UnlockAchievement(Achievement_Bronze_PeaceStalker);

    // Complete the Oil Refinery mission without losing health
    if (MissionName == "1_3_3CaspianOilRefinery" && MedkitUsed == 0 && Epc.EPawn.Health == Epc.EPawn.InitialHealth)
        Epc.AchievementObj.UnlockAchievement(Achievement_Bronze_NonExistantTarget);

    // Complete the Kalinatek mission using only 5.7mm Pistol
    if (MissionName == "2_2_3_Kalinatek" && !bUsedMainGunFire && !bUsedMainGunAltFire)
        Epc.AchievementObj.UnlockAchievement(Achievement_Bronze_QuickDraw);
}

function OnLevelChange()
{
    SaveStatsToConsole();
}

// Joshua - Load stats from console for persistence between level parts
function LoadStatsFromConsole()
{
    local int idx;
    MissionTime = Console(Epc.Player.Console).StatsMissionTime;
    PlayerIdentified = Console(Epc.Player.Console).StatsPlayerIdentified;
    BodyFound = Console(Epc.Player.Console).StatsBodyFound;
    AlarmTriggered = Console(Epc.Player.Console).StatsAlarmTriggered;
    EnemyKnockedOut = Console(Epc.Player.Console).StatsEnemyKnockedOut;
    EnemyKnockedOutRequired = Console(Epc.Player.Console).StatsEnemyKnockedOutRequired;
    EnemyInjured = Console(Epc.Player.Console).StatsEnemyInjured;
    EnemyKilled = Console(Epc.Player.Console).StatsEnemyKilled;
    EnemyKilledRequired = Console(Epc.Player.Console).StatsEnemyKilledRequired;
    CivilianKnockedOut = Console(Epc.Player.Console).StatsCivilianKnockedOut;
    CivilianKnockedOutRequired = Console(Epc.Player.Console).StatsCivilianKnockedOutRequired;
    CivilianInjured = Console(Epc.Player.Console).StatsCivilianInjured;
    CivilianKilled = Console(Epc.Player.Console).StatsCivilianKilled;
    CivilianKilledRequired = Console(Epc.Player.Console).StatsCivilianKilledRequired;
    BulletFired = Console(Epc.Player.Console).StatsBulletFired;
    LightDestroyed = Console(Epc.Player.Console).StatsLightDestroyed;
    ObjectDestroyed = Console(Epc.Player.Console).StatsObjectDestroyed;
    LockPicked = Console(Epc.Player.Console).StatsLockPicked;
    LockDestroyed = Console(Epc.Player.Console).StatsLockDestroyed;
    MedkitUsed = Console(Epc.Player.Console).StatsMedkitUsed;
    NPCsInterrogated = Console(Epc.Player.Console).StatsNPCsInterrogated;
    bCheatsActive = Console(Epc.Player.Console).StatsCheatsActive;
    bUsedMainGunFire = Console(Epc.Player.Console).StatsUsedMainGunFire;
    bUsedMainGunAltFire = Console(Epc.Player.Console).StatsUsedMainGunAltFire;
    bSkippedParts = Console(Epc.Player.Console).StatsSkippedParts;

    for (idx = 0; idx < 60; idx++)
        AchPending[idx] = Console(Epc.Player.Console).StatsAchPending[idx];
}

// Joshua - Save stats to console for persistence between level parts
function SaveStatsToConsole()
{
    local int idx;
    Console(Epc.Player.Console).StatsMissionName = MissionName;
    Console(Epc.Player.Console).StatsMissionTime = MissionTime;
    Console(Epc.Player.Console).StatsPlayerIdentified = PlayerIdentified;
    Console(Epc.Player.Console).StatsBodyFound = BodyFound;
    Console(Epc.Player.Console).StatsAlarmTriggered = AlarmTriggered;
    Console(Epc.Player.Console).StatsEnemyKnockedOut = EnemyKnockedOut;
    Console(Epc.Player.Console).StatsEnemyKnockedOutRequired = EnemyKnockedOutRequired;
    Console(Epc.Player.Console).StatsEnemyInjured = EnemyInjured;
    Console(Epc.Player.Console).StatsEnemyKilled = EnemyKilled;
    Console(Epc.Player.Console).StatsEnemyKilledRequired = EnemyKilledRequired;
    Console(Epc.Player.Console).StatsCivilianKnockedOut = CivilianKnockedOut;
    Console(Epc.Player.Console).StatsCivilianKnockedOutRequired = CivilianKnockedOutRequired;
    Console(Epc.Player.Console).StatsCivilianInjured = CivilianInjured;
    Console(Epc.Player.Console).StatsCivilianKilled = CivilianKilled;
    Console(Epc.Player.Console).StatsCivilianKilledRequired = CivilianKilledRequired;
    Console(Epc.Player.Console).StatsBulletFired = BulletFired;
    Console(Epc.Player.Console).StatsLightDestroyed = LightDestroyed;
    Console(Epc.Player.Console).StatsObjectDestroyed = ObjectDestroyed;
    Console(Epc.Player.Console).StatsLockPicked = LockPicked;
    Console(Epc.Player.Console).StatsLockDestroyed = LockDestroyed;
    Console(Epc.Player.Console).StatsMedkitUsed = MedkitUsed;
    Console(Epc.Player.Console).StatsNPCsInterrogated = NPCsInterrogated;
    Console(Epc.Player.Console).StatsCheatsActive = bCheatsActive;
    Console(Epc.Player.Console).StatsUsedMainGunFire = bUsedMainGunFire;
    Console(Epc.Player.Console).StatsUsedMainGunAltFire = bUsedMainGunAltFire;
    Console(Epc.Player.Console).StatsSkippedParts = bSkippedParts;

    for (idx = 0; idx < 60; idx++)
        Console(Epc.Player.Console).StatsAchPending[idx] = AchPending[idx];
}

defaultproperties
{
    bHidden=True
}
