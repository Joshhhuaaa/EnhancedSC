#pragma once

class CleanExit
{
public:
    static void Initialize();
    static bool OnViewportMessage(UINT msg, WPARAM wParam);
};
