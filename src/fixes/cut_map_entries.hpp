#pragma once

class CutMapEntries final
{
public:
    static void Initialize();

    // GGameMaps count before the cut maps were appended, 0 if none were
    static int OriginalMapCount();
};
