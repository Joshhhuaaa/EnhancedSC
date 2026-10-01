#pragma once

// Index order must match EAchievementID in EAchievement.uc.

namespace AchievementTable
{
    constexpr int kCount = 60;

    struct Entry
    {
        const wchar_t* enumName;
        int            goal;
    };

    constexpr Entry kEntries[kCount] =
    {
        { L"Achievement_Platinum_EchelonElite",           1 }, // 0
        { L"Achievement_Platinum_SplinterCell",           1 }, // 1
        { L"Achievement_Gold_StealthOperative",           1 }, // 2
        { L"Achievement_Gold_PassiveAggression",          1 }, // 3
        { L"Achievement_Gold_EchelonMercenary",           1 }, // 4
        { L"Achievement_Gold_Immune",                     1 }, // 5
        { L"Achievement_Silver_EchelonRecruit",           1 }, // 6
        { L"Achievement_Silver_UrbanLegend",              1 }, // 7
        { L"Achievement_Silver_Enforcement",              1 }, // 8
        { L"Achievement_Silver_Expendable",               1 }, // 9
        { L"Achievement_Silver_Tycoon",                   1 }, // 10
        { L"Achievement_Silver_SecretService",            1 }, // 11
        { L"Achievement_Silver_TechWars",                 1 }, // 12
        { L"Achievement_Silver_PowerStruggle",            1 }, // 13
        { L"Achievement_Silver_SecuredAssets",            1 }, // 14
        { L"Achievement_Silver_ReRun",                    1 }, // 15
        { L"Achievement_Silver_SealedFate",               1 }, // 16
        { L"Achievement_Silver_UnfinishedBusiness",       1 }, // 17
        { L"Achievement_Silver_OutToSea",                 1 }, // 18
        { L"Achievement_Bronze_FieldAgent",              25 }, // 19
        { L"Achievement_Bronze_CyberWarfare",            47 }, // 20
        { L"Achievement_Bronze_AdrenalineRush",          10 }, // 21
        { L"Achievement_Bronze_PinpointSpecialist",      25 }, // 22
        { L"Achievement_Bronze_FatalEmbrace",           100 }, // 23
        { L"Achievement_Bronze_SurgicalStrike",          13 }, // 24
        { L"Achievement_Bronze_Afterwinds",              11 }, // 25
        { L"Achievement_Bronze_Nightlife",               25 }, // 26
        { L"Achievement_Bronze_PrivacyMatters",          25 }, // 27
        { L"Achievement_Bronze_FriendlyChats",            5 }, // 28
        { L"Achievement_Bronze_Collector",               15 }, // 29
        { L"Achievement_Bronze_InhumanMenace",           10 }, // 30
        { L"Achievement_Bronze_QuickDraw",                1 }, // 31
        { L"Achievement_Bronze_ChargedUp",               10 }, // 32
        { L"Achievement_Bronze_KnockKnock",              10 }, // 33
        { L"Achievement_Bronze_OverHere",                10 }, // 34
        { L"Achievement_Bronze_PassingThrough",           1 }, // 35
        { L"Achievement_Bronze_PeaceStalker",             1 }, // 36
        { L"Achievement_Bronze_ActiveDuty",               1 }, // 37
        { L"Achievement_Bronze_NonExistantTarget",        1 }, // 38
        { L"Achievement_Bronze_DataHacker",              50 }, // 39
        { L"Achievement_Gold_Samaritan",                  1 }, // 40
        { L"Achievement_Gold_Veteran",                    1 }, // 41
        { L"Achievement_Silver_FiveSeveN",                1 }, // 42
        { L"Achievement_Silver_GhostsDontDie",            1 }, // 43
        { L"Achievement_Bronze_BootCall",                50 }, // 44
        { L"Achievement_Bronze_SleepOvers",               1 }, // 45
        { L"Achievement_Bronze_Execution",               10 }, // 46
        { L"Achievement_Bronze_DarkInstance",            50 }, // 47
        { L"Achievement_Bronze_LiveOnTheEdge",            1 }, // 48
        { L"Achievement_Bronze_Surprise",                10 }, // 49
        { L"Achievement_Bronze_SafeAndSecure",           13 }, // 50
        { L"Achievement_Bronze_YouCantSeeMe",             5 }, // 51
        { L"Achievement_Bronze_ExponentialHeat",          5 }, // 52
        { L"Achievement_Bronze_Oneshot",                 10 }, // 53
        { L"Achievement_Bronze_Onekill",                 50 }, // 54
        { L"Achievement_Bronze_InhouseMedic",            10 }, // 55
        { L"Achievement_Gold_GreaterGood",                1 }, // 56
        { L"Achievement_Bronze_ArtofUnseen",              1 }, // 57
        { L"Achievement_Bronze_HeatWaves",               10 }, // 58
        { L"Achievement_Bronze_UnsungHero",               1 }, // 59
    };

    constexpr int Goal(int index)
    {
        return (index >= 0 && index < kCount) ? kEntries[index].goal : 1;
    }
}
