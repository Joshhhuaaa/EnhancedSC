class EAchievement extends Actor;

var	EPlayerController m_EPC;
var bool bEnabled;

enum EAchievementID
{
    Achievement_Platinum_EchelonElite, // Complete the game on Elite difficulty with Permadeath mode enabled.
    Achievement_Platinum_SplinterCell, // Achieve a 100% Ghost Rating in all missions.

	Achievement_Gold_StealthOperative, // Complete all missions without raising an alarm even once.
	Achievement_Gold_PassiveAggression, // Complete the game without having more than 3 fatal casualties per level.
	Achievement_Gold_EchelonMercenary, // Complete the game on Hard difficulty.
	Achievement_Gold_Immune, // Complete the game without using any medkits.

	Achievement_Silver_EchelonRecruit, // Complete the game on Normal difficulty.
	Achievement_Silver_UrbanLegend, // Complete the game without dying more than 5 times.
	Achievement_Silver_Enforcement, // Complete the Police Station mission.
	Achievement_Silver_Expendable, // Complete the Defense Ministry mission.
	Achievement_Silver_Tycoon, // Complete the Oil Refinery mission.
	Achievement_Silver_SecretService, // Complete the CIA Headquarters mission.
	Achievement_Silver_TechWars, // Complete the Kalinatek mission.
	Achievement_Silver_PowerStruggle, // Complete the Chinese Embassy mission.
	Achievement_Silver_SecuredAssets, // Complete the Abattoir mission.
	Achievement_Silver_ReRun, // Complete the Return to Chinese Embassy mission.
	Achievement_Silver_SealedFate, // Complete the Presidential Palace mission.
    Achievement_Silver_UnfinishedBusiness, // Complete the Kola Cell mission.
    Achievement_Silver_OutToSea, // Complete the Vselka mission.

	Achievement_Bronze_FieldAgent, // Pick lock on 25 doors.
	Achievement_Bronze_CyberWarfare, // Collect data stick from 47 computer terminals.
	Achievement_Bronze_AdrenalineRush, // Put down 10 enemies once they notice you, before they raise the alarm.
	Achievement_Bronze_PinpointSpecialist, // Get 25 headshots.
	Achievement_Bronze_FatalEmbrace, // Perform 100 captures.
	Achievement_Bronze_SurgicalStrike, // Take out 13 opponents by jumping on them from above.
	Achievement_Bronze_Afterwinds, // Kill 11 enemies with grenades.
	Achievement_Bronze_Nightlife, // Destroy 25 lights.
	Achievement_Bronze_PrivacyMatters, // Disable 25 unguarded cameras.
	Achievement_Bronze_FriendlyChats, // Interrogate 5 victims.
	Achievement_Bronze_Collector, // Disarm 15 wall mines.
	Achievement_Bronze_InhumanMenace, // Deactivate 10 turrets.
	Achievement_Bronze_QuickDraw, // Complete the Kalinatek mission using only 5.7mm Pistol.
	Achievement_Bronze_ChargedUp, // Take out 10 guards using the Sticky Shocker.
	Achievement_Bronze_KnockKnock, // Peek under 10 doors.
	Achievement_Bronze_OverHere, // Capture 10 guards investigating disturbances.
	Achievement_Bronze_PassingThrough, // Complete the Training mission without failing.
	Achievement_Bronze_PeaceStalker, // Complete the Police Station mission without firing a bullet.
	Achievement_Bronze_ActiveDuty, // Complete the Training mission.
	Achievement_Bronze_NonExistantTarget, // Complete the Oil Refinery mission without losing health.
	Achievement_Bronze_DataHacker, // Collect 50 data sticks.

    // Extended SCPT
    Achievement_Gold_Samaritan, // Complete the game without dying.
    Achievement_Gold_Veteran, // Complete the game on Elite difficulty.

    Achievement_Silver_FiveSeveN, // Complete the game using only the 5.7mm Pistol and the SC-20K's alternate fire.
    Achievement_Silver_GhostsDontDie, // Complete the game without dying more than 3 times.
    Achievement_Bronze_BootCall, // Whistle and knock out 50 people.
    Achievement_Bronze_SleepOvers, // Complete a mission without any incapacitated enemies being discovered.
    Achievement_Bronze_Execution, // Put down 10 enemies without dying.
    Achievement_Bronze_DarkInstance, // Destroy 50 lights.
    Achievement_Bronze_LiveOnTheEdge, // Trigger 3 alarms (2 on Elite) and then complete the mission objective without compromising the mission.
    Achievement_Bronze_Surprise, // Grab 10 guards as soon as they switch on the lights.
    Achievement_Bronze_SafeAndSecure, // Scout in all 3 vision modes for 13 different doors that can be opened.
    Achievement_Bronze_YouCantSeeMe, // Bypass 5 security cameras by jamming them.
    Achievement_Bronze_ExponentialHeat, // Deactivate 5 turrets.
    Achievement_Bronze_Oneshot, // Take out 10 guards in Sniper mode.
    Achievement_Bronze_Onekill, // Kill 50 enemies with a single headshot, whenever fatality is allowed.
	Achievement_Bronze_InhouseMedic, // Use 10 medkits.

    // Extended SCCT
	Achievement_Gold_GreaterGood, // Achieve a 100% Stealth Rating in all missions.

    Achievement_Bronze_ArtofUnseen, // Do not be detected throughout a mission.
    Achievement_Bronze_HeatWaves, // Snipe 10 enemies in Thermal Vision.
    Achievement_Bronze_UnsungHero, // Help the dying technician in the Kalinatek mission.
	Achievement_MAX
};

const NUM_ACHIEVEMENT = 59;

function PostBeginPlay()
{
    m_EPC = EPlayerController(Owner);
}

function bool CheatsActive()
{
    return m_EPC != None && m_EPC.playerStats != None && m_EPC.playerStats.bCheatsActive;
}

function UnlockAchievement(EAchievementID Ach)
{
    local int Index;

    //if (CheatsActive()) return;

    Index = int(Ach);

    if (m_EPC == None || m_EPC.eGame == None)
        return;

    if (m_EPC.eGame.AchievementStatus[Index] == 1)
        return;

    m_EPC.eGame.AchievementStatus[Index] = 1;
    m_EPC.eGame.bAchievementDirty = true; // signal C++
}

function AddProgress(EAchievementID Ach, int Amount)
{
    local int i;
    local int cur;
    //if (CheatsActive()) return;
    i = int(Ach);
    if (m_EPC == None || m_EPC.eGame == None || Amount <= 0) return;
    cur = m_EPC.eGame.AchievementProgress[i];
    if (cur + Amount > 255) cur = 255;
    else cur += Amount;
    m_EPC.eGame.AchievementProgress[i] = cur;
    m_EPC.eGame.bAchievementDirty = true; // signal C++
}

function StepUpCount(EAchievementID AchievementID)
{
    if (!bEnabled) return;
    AddProgress(AchievementID, 1);
}

function AddProgressQuiet(EAchievementID Ach, int Amount)
{
    local int i;
    local int cur;
    //if (CheatsActive()) return;
    i = int(Ach);
    if (m_EPC == None || m_EPC.playerStats == None || Amount <= 0) return;
    cur = m_EPC.playerStats.AchPending[i];
    if (cur + Amount > 255) cur = 255;
    else cur += Amount;
    m_EPC.playerStats.AchPending[i] = cur;
    m_EPC.playerStats.SaveStatsToConsole(); // persist (quicksave + cross-part)
}

function StepUpCountQuiet(EAchievementID AchievementID)
{
    if (!bEnabled) return;
    AddProgressQuiet(AchievementID, 1);
}

function AddProgressByIndex(int i, int Amount)
{
    local int cur;
    if (m_EPC == None || m_EPC.eGame == None || Amount <= 0) return;
    if (i < 0 || i >= NUM_ACHIEVEMENT) return;
    cur = m_EPC.eGame.AchievementProgress[i];
    if (cur + Amount > 255) cur = 255;
    else cur += Amount;
    m_EPC.eGame.AchievementProgress[i] = cur;
    m_EPC.eGame.bAchievementDirty = true; // signal C++
}

function CommitPending()
{
    local int k;
    if (m_EPC == None || m_EPC.eGame == None || m_EPC.playerStats == None) return;
    for (k = 0; k < NUM_ACHIEVEMENT; k++)
    {
        if (m_EPC.playerStats.AchPending[k] > 0)
        {
            // Execution resets on death, so never persist it
            if (k == int(EAchievementID.Achievement_Bronze_Execution))
                continue;

            AddProgressByIndex(k, m_EPC.playerStats.AchPending[k]);
            m_EPC.playerStats.AchPending[k] = 0;
        }
    }
    m_EPC.playerStats.SaveStatsToConsole();
}

function ResetCount(EAchievementID AchievementID)
{
    local int i;
    i = int(AchievementID);
    if (m_EPC == None || m_EPC.eGame == None) return;
    m_EPC.eGame.AchievementProgress[i] = 0;
    m_EPC.eGame.bAchievementDirty = true;

    if (m_EPC.playerStats != None)
    {
        m_EPC.playerStats.AchPending[i] = 0;
        m_EPC.playerStats.SaveStatsToConsole();
    }
}

function byte GetCount(EAchievementID AchievementID)
{
    local int i, total;
    i = int(AchievementID);
    if (m_EPC == None || m_EPC.eGame == None) return 0;

    total = m_EPC.eGame.AchievementProgress[i];
    if (m_EPC.playerStats != None)
        total += m_EPC.playerStats.AchPending[i];
    if (total > 255) total = 255;
    return total;
}

function SetCount(EAchievementID AchievementID, int Value)
{
    local int i;
    i = int(AchievementID);
    if (m_EPC == None || m_EPC.eGame == None) return;
    if (Value < 0)   Value = 0;
    if (Value > 255) Value = 255;
    m_EPC.eGame.AchievementProgress[i] = Value;
    m_EPC.eGame.bAchievementDirty = true;
}

function int CountBits(int Mask)
{
    local int count;
    count = 0;
    while (Mask != 0)
    {
        count += (Mask & 1);
        Mask = Mask >> 1;
    }
    return count;
}

function SetEnable(bool bIsEnabled)
{
    bEnabled = bIsEnabled;
}

function bool IsUnlocked(EAchievementID Ach)
{
    if (m_EPC == None || m_EPC.eGame == None) return false;
    return m_EPC.eGame.AchievementStatus[int(Ach)] == 1;
}

function DebugDraw(Canvas C, out float YL, out float YPos, int Page)
{
    local int i, unlocked, startIdx, endIdx, totalPages;
    local float XL;

    if (m_EPC == None || m_EPC.eGame == None) return;

    C.SetDrawColor(255, 255, 0);
    C.Style = ERenderStyle.STY_Normal;
    C.StrLen("TEST", XL, YL);

    startIdx  = Page * 10;
    endIdx    = Min(startIdx + 10, NUM_ACHIEVEMENT);
    totalPages = (NUM_ACHIEVEMENT + 9) / 10;

    C.SetPos(4, YPos);
    C.DrawText("[Achievements] Page " $ (Page + 1) $ "/" $ totalPages);
    YPos += YL;

    C.SetPos(4, YPos);
    if (m_EPC.playerInfo != None)
        C.DrawText("Player: " $ m_EPC.playerInfo.PlayerName);
    else
        C.DrawText("Player: (none)");
    YPos += YL;

    unlocked = 0;
    for (i = 0; i < NUM_ACHIEVEMENT; i++)
    {
        if (m_EPC.eGame.AchievementStatus[i] == 1)
            unlocked++;
    }
    C.SetPos(4, YPos);
    C.DrawText("Unlocked: " $ unlocked $ " / " $ NUM_ACHIEVEMENT);
    YPos += YL;

    for (i = startIdx; i < endIdx; i++)
        DrawAchLineByIdx(C, YL, YPos, i);
}

function DrawAchLineByIdx(Canvas C, float YL, out float YPos, int idx)
{
    switch (idx)
    {
        case  0: DrawAchLine(C, YL, YPos, Achievement_Platinum_EchelonElite);     break;
        case  1: DrawAchLine(C, YL, YPos, Achievement_Platinum_SplinterCell);     break;
        case  2: DrawAchLine(C, YL, YPos, Achievement_Gold_StealthOperative);     break;
        case  3: DrawAchLine(C, YL, YPos, Achievement_Gold_PassiveAggression);    break;
        case  4: DrawAchLine(C, YL, YPos, Achievement_Gold_EchelonMercenary);     break;
        case  5: DrawAchLine(C, YL, YPos, Achievement_Gold_Immune);               break;
        case  6: DrawAchLine(C, YL, YPos, Achievement_Silver_EchelonRecruit);     break;
        case  7: DrawAchLine(C, YL, YPos, Achievement_Silver_UrbanLegend);        break;
        case  8: DrawAchLine(C, YL, YPos, Achievement_Silver_Enforcement);        break;
        case  9: DrawAchLine(C, YL, YPos, Achievement_Silver_Expendable);         break;
        case 10: DrawAchLine(C, YL, YPos, Achievement_Silver_Tycoon);             break;
        case 11: DrawAchLine(C, YL, YPos, Achievement_Silver_SecretService);      break;
        case 12: DrawAchLine(C, YL, YPos, Achievement_Silver_TechWars);           break;
        case 13: DrawAchLine(C, YL, YPos, Achievement_Silver_PowerStruggle);      break;
        case 14: DrawAchLine(C, YL, YPos, Achievement_Silver_SecuredAssets);      break;
        case 15: DrawAchLine(C, YL, YPos, Achievement_Silver_ReRun);              break;
        case 16: DrawAchLine(C, YL, YPos, Achievement_Silver_SealedFate);         break;
        case 17: DrawAchLine(C, YL, YPos, Achievement_Silver_UnfinishedBusiness); break;
        case 18: DrawAchLine(C, YL, YPos, Achievement_Silver_OutToSea);           break;
        case 19: DrawAchLine(C, YL, YPos, Achievement_Bronze_FieldAgent);         break;
        case 20: DrawAchLine(C, YL, YPos, Achievement_Bronze_CyberWarfare);       break;
        case 21: DrawAchLine(C, YL, YPos, Achievement_Bronze_AdrenalineRush);     break;
        case 22: DrawAchLine(C, YL, YPos, Achievement_Bronze_PinpointSpecialist); break;
        case 23: DrawAchLine(C, YL, YPos, Achievement_Bronze_FatalEmbrace);       break;
        case 24: DrawAchLine(C, YL, YPos, Achievement_Bronze_SurgicalStrike);     break;
        case 25: DrawAchLine(C, YL, YPos, Achievement_Bronze_Afterwinds);         break;
        case 26: DrawAchLine(C, YL, YPos, Achievement_Bronze_Nightlife);          break;
        case 27: DrawAchLine(C, YL, YPos, Achievement_Bronze_PrivacyMatters);     break;
        case 28: DrawAchLine(C, YL, YPos, Achievement_Bronze_FriendlyChats);      break;
        case 29: DrawAchLine(C, YL, YPos, Achievement_Bronze_Collector);          break;
        case 30: DrawAchLine(C, YL, YPos, Achievement_Bronze_InhumanMenace);      break;
        case 31: DrawAchLine(C, YL, YPos, Achievement_Bronze_QuickDraw);          break;
        case 32: DrawAchLine(C, YL, YPos, Achievement_Bronze_ChargedUp);          break;
        case 33: DrawAchLine(C, YL, YPos, Achievement_Bronze_KnockKnock);         break;
        case 34: DrawAchLine(C, YL, YPos, Achievement_Bronze_OverHere);           break;
        case 35: DrawAchLine(C, YL, YPos, Achievement_Bronze_PassingThrough);     break;
        case 36: DrawAchLine(C, YL, YPos, Achievement_Bronze_PeaceStalker);       break;
        case 37: DrawAchLine(C, YL, YPos, Achievement_Bronze_ActiveDuty);         break;
        case 38: DrawAchLine(C, YL, YPos, Achievement_Bronze_NonExistantTarget);  break;
        case 39: DrawAchLine(C, YL, YPos, Achievement_Bronze_DataHacker);         break;
        case 40: DrawAchLine(C, YL, YPos, Achievement_Gold_Samaritan);            break;
        case 41: DrawAchLine(C, YL, YPos, Achievement_Gold_Veteran);              break;
        case 42: DrawAchLine(C, YL, YPos, Achievement_Silver_FiveSeveN);          break;
        case 43: DrawAchLine(C, YL, YPos, Achievement_Silver_GhostsDontDie);      break;
        case 44: DrawAchLine(C, YL, YPos, Achievement_Bronze_BootCall);           break;
        case 45: DrawAchLine(C, YL, YPos, Achievement_Bronze_SleepOvers);         break;
        case 46: DrawAchLine(C, YL, YPos, Achievement_Bronze_Execution);          break;
        case 47: DrawAchLine(C, YL, YPos, Achievement_Bronze_DarkInstance);       break;
        case 48: DrawAchLine(C, YL, YPos, Achievement_Bronze_LiveOnTheEdge);      break;
        case 49: DrawAchLine(C, YL, YPos, Achievement_Bronze_Surprise);           break;
        case 50: DrawAchLine(C, YL, YPos, Achievement_Bronze_SafeAndSecure);      break;
        case 51: DrawAchLine(C, YL, YPos, Achievement_Bronze_YouCantSeeMe);       break;
        case 52: DrawAchLine(C, YL, YPos, Achievement_Bronze_ExponentialHeat);    break;
        case 53: DrawAchLine(C, YL, YPos, Achievement_Bronze_Oneshot);            break;
        case 54: DrawAchLine(C, YL, YPos, Achievement_Bronze_Onekill);            break;
        case 55: DrawAchLine(C, YL, YPos, Achievement_Bronze_InhouseMedic);       break;
        case 56: DrawAchLine(C, YL, YPos, Achievement_Gold_GreaterGood);          break;
        case 57: DrawAchLine(C, YL, YPos, Achievement_Bronze_ArtofUnseen);        break;
        case 58: DrawAchLine(C, YL, YPos, Achievement_Bronze_HeatWaves);          break;
    }
}

function DrawAchLine(Canvas C, float YL, out float YPos, EAchievementID Ach)
{
    local string T;
    local int idx, progress, goal;
    idx      = int(Ach);
    progress = GetCount(Ach);
    goal     = GetAchievementGoal(Ach);
    if (m_EPC.eGame.AchievementStatus[idx] == 1)
        T = GetAchievementName(Ach) $ " - " $ GetAchievementDesc(Ach) $ " [UNLOCKED]";
    else
        T = GetAchievementName(Ach) $ " - " $ GetAchievementDesc(Ach) $ " [" $ progress $ "/" $ goal $ "]";
    C.SetPos(4, YPos);
    C.DrawText(T);
    YPos += YL;
}

function int GetAchievementGoal(EAchievementID Ach)
{
    // Goals are defined in native code and shared by the overlay and script
    if (m_EPC == None || m_EPC.eGame == None) return 1;
    return m_EPC.eGame.GetAchievementGoal(int(Ach));
}

function string GetAchievementName(EAchievementID Ach)
{
    switch (Ach)
    {
        case Achievement_Platinum_EchelonElite:        return Localize("Achievements", "Achievement_Platinum_EchelonElite_Name",     "Localization\\Enhanced");
        case Achievement_Platinum_SplinterCell:        return Localize("Achievements", "Achievement_Platinum_SplinterCell_Name",     "Localization\\Enhanced");
        case Achievement_Gold_StealthOperative:        return Localize("Achievements", "Achievement_Gold_StealthOperative_Name",     "Localization\\Enhanced");
        case Achievement_Gold_PassiveAggression:       return Localize("Achievements", "Achievement_Gold_PassiveAggression_Name",    "Localization\\Enhanced");
        case Achievement_Gold_EchelonMercenary:        return Localize("Achievements", "Achievement_Gold_EchelonMercenary_Name",     "Localization\\Enhanced");
        case Achievement_Gold_Immune:                  return Localize("Achievements", "Achievement_Gold_Immune_Name",               "Localization\\Enhanced");
        case Achievement_Silver_EchelonRecruit:        return Localize("Achievements", "Achievement_Silver_EchelonRecruit_Name",     "Localization\\Enhanced");
        case Achievement_Silver_UrbanLegend:           return Localize("Achievements", "Achievement_Silver_UrbanLegend_Name",        "Localization\\Enhanced");
        case Achievement_Silver_Enforcement:           return Localize("Achievements", "Achievement_Silver_Enforcement_Name",        "Localization\\Enhanced");
        case Achievement_Silver_Expendable:            return Localize("Achievements", "Achievement_Silver_Expendable_Name",         "Localization\\Enhanced");
        case Achievement_Silver_Tycoon:                return Localize("Achievements", "Achievement_Silver_Tycoon_Name",             "Localization\\Enhanced");
        case Achievement_Silver_SecretService:         return Localize("Achievements", "Achievement_Silver_SecretService_Name",      "Localization\\Enhanced");
        case Achievement_Silver_TechWars:              return Localize("Achievements", "Achievement_Silver_TechWars_Name",           "Localization\\Enhanced");
        case Achievement_Silver_PowerStruggle:         return Localize("Achievements", "Achievement_Silver_PowerStruggle_Name",      "Localization\\Enhanced");
        case Achievement_Silver_SecuredAssets:         return Localize("Achievements", "Achievement_Silver_SecuredAssets_Name",      "Localization\\Enhanced");
        case Achievement_Silver_ReRun:                 return Localize("Achievements", "Achievement_Silver_ReRun_Name",              "Localization\\Enhanced");
        case Achievement_Silver_SealedFate:            return Localize("Achievements", "Achievement_Silver_SealedFate_Name",         "Localization\\Enhanced");
        case Achievement_Silver_UnfinishedBusiness:    return Localize("Achievements", "Achievement_Silver_UnfinishedBusiness_Name", "Localization\\Enhanced");
        case Achievement_Silver_OutToSea:              return Localize("Achievements", "Achievement_Silver_OutToSea_Name",           "Localization\\Enhanced");
        case Achievement_Bronze_FieldAgent:            return Localize("Achievements", "Achievement_Bronze_FieldAgent_Name",         "Localization\\Enhanced");
        case Achievement_Bronze_CyberWarfare:          return Localize("Achievements", "Achievement_Bronze_CyberWarfare_Name",       "Localization\\Enhanced");
        case Achievement_Bronze_AdrenalineRush:        return Localize("Achievements", "Achievement_Bronze_AdrenalineRush_Name",     "Localization\\Enhanced");
        case Achievement_Bronze_PinpointSpecialist:    return Localize("Achievements", "Achievement_Bronze_PinpointSpecialist_Name", "Localization\\Enhanced");
        case Achievement_Bronze_FatalEmbrace:          return Localize("Achievements", "Achievement_Bronze_FatalEmbrace_Name",       "Localization\\Enhanced");
        case Achievement_Bronze_SurgicalStrike:        return Localize("Achievements", "Achievement_Bronze_SurgicalStrike_Name",     "Localization\\Enhanced");
        case Achievement_Bronze_Afterwinds:            return Localize("Achievements", "Achievement_Bronze_Afterwinds_Name",         "Localization\\Enhanced");
        case Achievement_Bronze_Nightlife:             return Localize("Achievements", "Achievement_Bronze_Nightlife_Name",          "Localization\\Enhanced");
        case Achievement_Bronze_PrivacyMatters:        return Localize("Achievements", "Achievement_Bronze_PrivacyMatters_Name",     "Localization\\Enhanced");
        case Achievement_Bronze_FriendlyChats:         return Localize("Achievements", "Achievement_Bronze_FriendlyChats_Name",      "Localization\\Enhanced");
        case Achievement_Bronze_Collector:             return Localize("Achievements", "Achievement_Bronze_Collector_Name",          "Localization\\Enhanced");
        case Achievement_Bronze_InhumanMenace:         return Localize("Achievements", "Achievement_Bronze_InhumanMenace_Name",      "Localization\\Enhanced");
        case Achievement_Bronze_QuickDraw:             return Localize("Achievements", "Achievement_Bronze_QuickDraw_Name",          "Localization\\Enhanced");
        case Achievement_Bronze_ChargedUp:             return Localize("Achievements", "Achievement_Bronze_ChargedUp_Name",          "Localization\\Enhanced");
        case Achievement_Bronze_KnockKnock:            return Localize("Achievements", "Achievement_Bronze_KnockKnock_Name",         "Localization\\Enhanced");
        case Achievement_Bronze_OverHere:              return Localize("Achievements", "Achievement_Bronze_OverHere_Name",           "Localization\\Enhanced");
        case Achievement_Bronze_PassingThrough:        return Localize("Achievements", "Achievement_Bronze_PassingThrough_Name",     "Localization\\Enhanced");
        case Achievement_Bronze_PeaceStalker:          return Localize("Achievements", "Achievement_Bronze_PeaceStalker_Name",       "Localization\\Enhanced");
        case Achievement_Bronze_ActiveDuty:            return Localize("Achievements", "Achievement_Bronze_ActiveDuty_Name",         "Localization\\Enhanced");
        case Achievement_Bronze_NonExistantTarget:     return Localize("Achievements", "Achievement_Bronze_NonExistantTarget_Name",  "Localization\\Enhanced");
        case Achievement_Bronze_DataHacker:            return Localize("Achievements", "Achievement_Bronze_DataHacker_Name",         "Localization\\Enhanced");
        case Achievement_Gold_Samaritan:               return Localize("Achievements", "Achievement_Gold_Samaritan_Name",            "Localization\\Enhanced");
        case Achievement_Gold_Veteran:                 return Localize("Achievements", "Achievement_Gold_Veteran_Name",              "Localization\\Enhanced");
        case Achievement_Silver_FiveSeveN:             return Localize("Achievements", "Achievement_Silver_FiveSeveN_Name",          "Localization\\Enhanced");
        case Achievement_Silver_GhostsDontDie:         return Localize("Achievements", "Achievement_Silver_GhostsDontDie_Name",      "Localization\\Enhanced");
        case Achievement_Bronze_BootCall:              return Localize("Achievements", "Achievement_Bronze_BootCall_Name",           "Localization\\Enhanced");
        case Achievement_Bronze_SleepOvers:            return Localize("Achievements", "Achievement_Bronze_SleepOvers_Name",         "Localization\\Enhanced");
        case Achievement_Bronze_Execution:             return Localize("Achievements", "Achievement_Bronze_Execution_Name",          "Localization\\Enhanced");
        case Achievement_Bronze_DarkInstance:          return Localize("Achievements", "Achievement_Bronze_DarkInstance_Name",       "Localization\\Enhanced");
        case Achievement_Bronze_LiveOnTheEdge:         return Localize("Achievements", "Achievement_Bronze_LiveOnTheEdge_Name",      "Localization\\Enhanced");
        case Achievement_Bronze_Surprise:              return Localize("Achievements", "Achievement_Bronze_Surprise_Name",           "Localization\\Enhanced");
        case Achievement_Bronze_SafeAndSecure:         return Localize("Achievements", "Achievement_Bronze_SafeAndSecure_Name",      "Localization\\Enhanced");
        case Achievement_Bronze_YouCantSeeMe:          return Localize("Achievements", "Achievement_Bronze_YouCantSeeMe_Name",       "Localization\\Enhanced");
        case Achievement_Bronze_ExponentialHeat:       return Localize("Achievements", "Achievement_Bronze_ExponentialHeat_Name",    "Localization\\Enhanced");
        case Achievement_Bronze_Oneshot:               return Localize("Achievements", "Achievement_Bronze_Oneshot_Name",            "Localization\\Enhanced");
        case Achievement_Bronze_Onekill:               return Localize("Achievements", "Achievement_Bronze_Onekill_Name",            "Localization\\Enhanced");
        case Achievement_Bronze_InhouseMedic:          return Localize("Achievements", "Achievement_Bronze_InhouseMedic_Name",       "Localization\\Enhanced");
        case Achievement_Gold_GreaterGood:             return Localize("Achievements", "Achievement_Gold_GreaterGood_Name",          "Localization\\Enhanced");
        case Achievement_Bronze_ArtofUnseen:           return Localize("Achievements", "Achievement_Bronze_ArtofUnseen_Name",        "Localization\\Enhanced");
        case Achievement_Bronze_HeatWaves:             return Localize("Achievements", "Achievement_Bronze_HeatWaves_Name",          "Localization\\Enhanced");
        case Achievement_Bronze_UnsungHero:            return Localize("Achievements", "Achievement_Bronze_UnsungHero_Name",         "Localization\\Enhanced");
        default:                                       return "Unknown Achievement";
    }
}

function string GetAchievementDesc(EAchievementID Ach)
{
    switch (Ach)
    {
        case Achievement_Platinum_EchelonElite:        return Localize("Achievements", "Achievement_Platinum_EchelonElite_Desc",     "Localization\\Enhanced");
        case Achievement_Platinum_SplinterCell:        return Localize("Achievements", "Achievement_Platinum_SplinterCell_Desc",     "Localization\\Enhanced");
        case Achievement_Gold_StealthOperative:        return Localize("Achievements", "Achievement_Gold_StealthOperative_Desc",     "Localization\\Enhanced");
        case Achievement_Gold_PassiveAggression:       return Localize("Achievements", "Achievement_Gold_PassiveAggression_Desc",    "Localization\\Enhanced");
        case Achievement_Gold_EchelonMercenary:        return Localize("Achievements", "Achievement_Gold_EchelonMercenary_Desc",     "Localization\\Enhanced");
        case Achievement_Gold_Immune:                  return Localize("Achievements", "Achievement_Gold_Immune_Desc",               "Localization\\Enhanced");
        case Achievement_Gold_Samaritan:               return Localize("Achievements", "Achievement_Gold_Samaritan_Desc",            "Localization\\Enhanced");
        case Achievement_Gold_Veteran:                 return Localize("Achievements", "Achievement_Gold_Veteran_Desc",              "Localization\\Enhanced");
        case Achievement_Gold_GreaterGood:             return Localize("Achievements", "Achievement_Gold_GreaterGood_Desc",          "Localization\\Enhanced");
        case Achievement_Silver_EchelonRecruit:        return Localize("Achievements", "Achievement_Silver_EchelonRecruit_Desc",     "Localization\\Enhanced");
        case Achievement_Silver_UrbanLegend:           return Localize("Achievements", "Achievement_Silver_UrbanLegend_Desc",        "Localization\\Enhanced");
        case Achievement_Silver_Enforcement:           return Localize("Achievements", "Achievement_Silver_Enforcement_Desc",        "Localization\\Enhanced");
        case Achievement_Silver_Expendable:            return Localize("Achievements", "Achievement_Silver_Expendable_Desc",         "Localization\\Enhanced");
        case Achievement_Silver_Tycoon:                return Localize("Achievements", "Achievement_Silver_Tycoon_Desc",             "Localization\\Enhanced");
        case Achievement_Silver_SecretService:         return Localize("Achievements", "Achievement_Silver_SecretService_Desc",      "Localization\\Enhanced");
        case Achievement_Silver_TechWars:              return Localize("Achievements", "Achievement_Silver_TechWars_Desc",           "Localization\\Enhanced");
        case Achievement_Silver_PowerStruggle:         return Localize("Achievements", "Achievement_Silver_PowerStruggle_Desc",      "Localization\\Enhanced");
        case Achievement_Silver_SecuredAssets:         return Localize("Achievements", "Achievement_Silver_SecuredAssets_Desc",      "Localization\\Enhanced");
        case Achievement_Silver_ReRun:                 return Localize("Achievements", "Achievement_Silver_ReRun_Desc",              "Localization\\Enhanced");
        case Achievement_Silver_SealedFate:            return Localize("Achievements", "Achievement_Silver_SealedFate_Desc",         "Localization\\Enhanced");
        case Achievement_Silver_UnfinishedBusiness:    return Localize("Achievements", "Achievement_Silver_UnfinishedBusiness_Desc", "Localization\\Enhanced");
        case Achievement_Silver_OutToSea:              return Localize("Achievements", "Achievement_Silver_OutToSea_Desc",           "Localization\\Enhanced");
        case Achievement_Silver_FiveSeveN:             return Localize("Achievements", "Achievement_Silver_FiveSeveN_Desc",          "Localization\\Enhanced");
        case Achievement_Silver_GhostsDontDie:         return Localize("Achievements", "Achievement_Silver_GhostsDontDie_Desc",      "Localization\\Enhanced");
        case Achievement_Bronze_FieldAgent:            return Localize("Achievements", "Achievement_Bronze_FieldAgent_Desc",         "Localization\\Enhanced");
        case Achievement_Bronze_CyberWarfare:          return Localize("Achievements", "Achievement_Bronze_CyberWarfare_Desc",       "Localization\\Enhanced");
        case Achievement_Bronze_AdrenalineRush:        return Localize("Achievements", "Achievement_Bronze_AdrenalineRush_Desc",     "Localization\\Enhanced");
        case Achievement_Bronze_PinpointSpecialist:    return Localize("Achievements", "Achievement_Bronze_PinpointSpecialist_Desc", "Localization\\Enhanced");
        case Achievement_Bronze_FatalEmbrace:          return Localize("Achievements", "Achievement_Bronze_FatalEmbrace_Desc",       "Localization\\Enhanced");
        case Achievement_Bronze_SurgicalStrike:        return Localize("Achievements", "Achievement_Bronze_SurgicalStrike_Desc",     "Localization\\Enhanced");
        case Achievement_Bronze_Afterwinds:            return Localize("Achievements", "Achievement_Bronze_Afterwinds_Desc",         "Localization\\Enhanced");
        case Achievement_Bronze_Nightlife:             return Localize("Achievements", "Achievement_Bronze_Nightlife_Desc",          "Localization\\Enhanced");
        case Achievement_Bronze_PrivacyMatters:        return Localize("Achievements", "Achievement_Bronze_PrivacyMatters_Desc",     "Localization\\Enhanced");
        case Achievement_Bronze_FriendlyChats:         return Localize("Achievements", "Achievement_Bronze_FriendlyChats_Desc",      "Localization\\Enhanced");
        case Achievement_Bronze_Collector:             return Localize("Achievements", "Achievement_Bronze_Collector_Desc",          "Localization\\Enhanced");
        case Achievement_Bronze_InhumanMenace:         return Localize("Achievements", "Achievement_Bronze_InhumanMenace_Desc",      "Localization\\Enhanced");
        case Achievement_Bronze_QuickDraw:             return Localize("Achievements", "Achievement_Bronze_QuickDraw_Desc",          "Localization\\Enhanced");
        case Achievement_Bronze_ChargedUp:             return Localize("Achievements", "Achievement_Bronze_ChargedUp_Desc",          "Localization\\Enhanced");
        case Achievement_Bronze_KnockKnock:            return Localize("Achievements", "Achievement_Bronze_KnockKnock_Desc",         "Localization\\Enhanced");
        case Achievement_Bronze_OverHere:              return Localize("Achievements", "Achievement_Bronze_OverHere_Desc",           "Localization\\Enhanced");
        case Achievement_Bronze_PassingThrough:        return Localize("Achievements", "Achievement_Bronze_PassingThrough_Desc",     "Localization\\Enhanced");
        case Achievement_Bronze_PeaceStalker:          return Localize("Achievements", "Achievement_Bronze_PeaceStalker_Desc",       "Localization\\Enhanced");
        case Achievement_Bronze_ActiveDuty:            return Localize("Achievements", "Achievement_Bronze_ActiveDuty_Desc",         "Localization\\Enhanced");
        case Achievement_Bronze_NonExistantTarget:     return Localize("Achievements", "Achievement_Bronze_NonExistantTarget_Desc",  "Localization\\Enhanced");
        case Achievement_Bronze_DataHacker:            return Localize("Achievements", "Achievement_Bronze_DataHacker_Desc",         "Localization\\Enhanced");
        case Achievement_Bronze_BootCall:              return Localize("Achievements", "Achievement_Bronze_BootCall_Desc",           "Localization\\Enhanced");
        case Achievement_Bronze_SleepOvers:            return Localize("Achievements", "Achievement_Bronze_SleepOvers_Desc",         "Localization\\Enhanced");
        case Achievement_Bronze_Execution:             return Localize("Achievements", "Achievement_Bronze_Execution_Desc",          "Localization\\Enhanced");
        case Achievement_Bronze_DarkInstance:          return Localize("Achievements", "Achievement_Bronze_DarkInstance_Desc",       "Localization\\Enhanced");
        case Achievement_Bronze_LiveOnTheEdge:         return Localize("Achievements", "Achievement_Bronze_LiveOnTheEdge_Desc",      "Localization\\Enhanced");
        case Achievement_Bronze_Surprise:              return Localize("Achievements", "Achievement_Bronze_Surprise_Desc",           "Localization\\Enhanced");
        case Achievement_Bronze_SafeAndSecure:         return Localize("Achievements", "Achievement_Bronze_SafeAndSecure_Desc",      "Localization\\Enhanced");
        case Achievement_Bronze_YouCantSeeMe:          return Localize("Achievements", "Achievement_Bronze_YouCantSeeMe_Desc",       "Localization\\Enhanced");
        case Achievement_Bronze_ExponentialHeat:       return Localize("Achievements", "Achievement_Bronze_ExponentialHeat_Desc",    "Localization\\Enhanced");
        case Achievement_Bronze_Oneshot:               return Localize("Achievements", "Achievement_Bronze_Oneshot_Desc",            "Localization\\Enhanced");
        case Achievement_Bronze_Onekill:               return Localize("Achievements", "Achievement_Bronze_Onekill_Desc",            "Localization\\Enhanced");
        case Achievement_Bronze_InhouseMedic:          return Localize("Achievements", "Achievement_Bronze_InhouseMedic_Desc",       "Localization\\Enhanced");
        case Achievement_Bronze_ArtofUnseen:           return Localize("Achievements", "Achievement_Bronze_ArtofUnseen_Desc",        "Localization\\Enhanced");
        case Achievement_Bronze_HeatWaves:             return Localize("Achievements", "Achievement_Bronze_HeatWaves_Desc",          "Localization\\Enhanced");
        case Achievement_Bronze_UnsungHero:            return Localize("Achievements", "Achievement_Bronze_UnsungHero_Desc",         "Localization\\Enhanced");
        default:                                       return "";
    }
}

// Achievement Specific
function UnlockMissionAchievement(int idx)
{
    switch (idx)
    {
        case 0:  UnlockAchievement(Achievement_Bronze_ActiveDuty);         break; // Training
        case 1:  UnlockAchievement(Achievement_Silver_Enforcement);        break; // Tbilisi
        case 2:  UnlockAchievement(Achievement_Silver_Expendable);         break; // Defense Ministry
        case 3:  UnlockAchievement(Achievement_Silver_Tycoon);             break; // Oil Refinery
        case 4:  UnlockAchievement(Achievement_Silver_SecretService);      break; // CIA HQ
        case 5:  UnlockAchievement(Achievement_Silver_TechWars);           break; // Kalinatek
        case 6:  UnlockAchievement(Achievement_Silver_PowerStruggle);      break; // Chinese Embassy
        case 7:  UnlockAchievement(Achievement_Silver_SecuredAssets);      break; // Abattoir
        case 8:  UnlockAchievement(Achievement_Silver_ReRun);              break; // Chinese Embassy 2
        case 9:  UnlockAchievement(Achievement_Silver_SealedFate);         break; // Presidential Palace
        case 10: UnlockAchievement(Achievement_Silver_UnfinishedBusiness); break; // Kola Cell
        case 11: UnlockAchievement(Achievement_Silver_OutToSea);           break; // Vselka
    }

    if (!AreAllMissionsComplete())
        return;

	// Normal
    UnlockAchievement(Achievement_Silver_EchelonRecruit);

    // Hard
    if (m_EPC.playerInfo.Difficulty == 1)
        UnlockAchievement(Achievement_Gold_EchelonMercenary);

	// Elite
    if (m_EPC.eGame.bEliteMode)
        UnlockAchievement(Achievement_Gold_Veteran);

	// Elite and Permadeath
    if (m_EPC.eGame.bEliteMode && m_EPC.eGame.bPermadeathMode)
        UnlockAchievement(Achievement_Platinum_EchelonElite);
}

function bool AreAllMissionsComplete()
{
    return (
        m_EPC.eGame.AchievementStatus[int(EAchievementID.Achievement_Bronze_ActiveDuty)]         == 1 && // Training
        m_EPC.eGame.AchievementStatus[int(EAchievementID.Achievement_Silver_Enforcement)]        == 1 && // Tbilisi
        m_EPC.eGame.AchievementStatus[int(EAchievementID.Achievement_Silver_Expendable)]         == 1 && // Defense Ministry
        m_EPC.eGame.AchievementStatus[int(EAchievementID.Achievement_Silver_Tycoon)]             == 1 && // Oil Refinery
        m_EPC.eGame.AchievementStatus[int(EAchievementID.Achievement_Silver_SecretService)]      == 1 && // CIA HQ
        m_EPC.eGame.AchievementStatus[int(EAchievementID.Achievement_Silver_TechWars)]           == 1 && // Kalinatek
        m_EPC.eGame.AchievementStatus[int(EAchievementID.Achievement_Silver_PowerStruggle)]      == 1 && // Chinese Embassy
        m_EPC.eGame.AchievementStatus[int(EAchievementID.Achievement_Silver_SecuredAssets)]      == 1 && // Abattoir
        m_EPC.eGame.AchievementStatus[int(EAchievementID.Achievement_Silver_ReRun)]              == 1 && // Chinese Embassy 2
        m_EPC.eGame.AchievementStatus[int(EAchievementID.Achievement_Silver_SealedFate)]         == 1 && // Presidential Palace
        m_EPC.eGame.AchievementStatus[int(EAchievementID.Achievement_Silver_UnfinishedBusiness)] == 1 && // Kola Cell
        m_EPC.eGame.AchievementStatus[int(EAchievementID.Achievement_Silver_OutToSea)]           == 1 	 // Vselka
    );
}

function CheckMissionStealthAchievement()
{
    local int i;

    for (i = 0; i < 12; i++)
    {
        if (m_EPC.eGame.MissionStealthRatings[i] < 100.0)
            return;
    }

    // All missions have 100% Stealth Rating
    UnlockAchievement(Achievement_Gold_GreaterGood);
}

function CheckMissionGhostAchievement()
{
    local int i;

    for (i = 0; i < 12; i++)
    {
        if (m_EPC.eGame.MissionGhostRatings[i] < 100.0)
            return;
    }

    // All missions have 100% Ghost Rating
    UnlockAchievement(Achievement_Platinum_SplinterCell);
}

 defaultproperties
 {
	bHidden=True
 }