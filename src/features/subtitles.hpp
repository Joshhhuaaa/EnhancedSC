#pragma once

// Restores the Korean/Chinese-SKU dialogue subtitles: which recorded line is playing, and for how long.

#include "stdafx.h"

namespace Subtitles
{
    // Must run before Echelon.u is loaded and bound.
    void Initialize();

    // SNDDSound3DDLL_VBR.dll loads after the ASI's own init pass.
    void InitSNDHooks();

    // Fallback pairing for the USound +0x30 container id. Call AFTER the original
    // PlaySoundW/AddRequest returns, so the request has already passed the DARE hook.
    void OnSoundPlayed(uint32_t editorId);
}
