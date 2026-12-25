#pragma once

class LanguageSoundFolders final
{
public:
    static void InitSNDHooks();
    // Call while no sound data is loaded, an empty name restores the player's language
    static void SelectForMap(const char* mapName);
};
