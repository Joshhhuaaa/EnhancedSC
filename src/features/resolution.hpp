#pragma once

class Resolution
{
public:
    // First boot only, writes the desktop resolution into SplinterCellUser.ini before the game loads it
    static void Initialize();
    static void InitD3DDrvHooks();
    static void InitWinDrvHooks();

    // D3DDrv's SetRes presents the old device right before resetting and releasing it
    static bool InSetRes();

    // Set after a windowed/borderless SetRes in the foreground: the mouse should be captured again
    static bool TakeRecaptureRequest();
};
