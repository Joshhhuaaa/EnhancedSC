#pragma once

class Hud
{
public:
    static void Initialize();
    static void InitEchelonHUDHooks();

    // The loading splash draws without a canvas Update, so a new device size has to reach the layout here too
    static void OnSetRes(int width, int height);
};
