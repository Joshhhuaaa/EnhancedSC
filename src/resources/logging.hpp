#pragma once
#include <spdlog/spdlog.h>

class Logging final
{
public:
    static void ShowConsole();
    static void Initialize();
    static void LogSysInfo();

    bool bIsSteamDeck = false;
    bool bCheckedSteamDeck = false;
    bool bVerboseLogging = true;

private:
    bool bConsoleShown = false;
};

inline Logging g_Logging;
