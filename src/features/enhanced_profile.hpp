#pragma once

class EnhancedProfile final
{
public:
    static void Initialize();

    static bool IsElite();
    static bool IsPermadeath();

    // EchelonGameInfo is recreated every map, so the cache is re-asserted each tick.
    static void OnTick(void* playerController);

    // Returns a generation bumped per LoadProfile (0 = none) so callers can tell an
    // unlock from a profile switch.
    static constexpr int kAchievementCount = 59;
    static uint32_t AchievementSnapshot(uint8_t status[kAchievementCount], uint8_t progress[kAchievementCount]);

    static const std::wstring& ActiveProfileName();
};
