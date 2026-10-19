#pragma once

class FocusLoss
{
public:
    static void Initialize();
    static void InitWinDrvHooks();
    static void InitDareAudioHooks();
    static void Tick();
    static bool Frozen();
    static float CapResumeDelta(float deltaTime);
};
