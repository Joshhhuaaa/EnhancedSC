#pragma once

class CheckpointQuickload final
{
public:
    // Runs from InitializeSubsystems(), before Echelon.dll is loaded
    void Initialize();

    // Runs from InitEchelon() once the game has loaded Echelon.dll
    void InitEchelonHooks();
};

inline CheckpointQuickload g_CheckpointQuickload;
