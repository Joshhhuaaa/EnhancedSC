#include "stdafx.h"
#include "stale_lightmap.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    uint32_t g_Revision = 0;

    // A composited BSP lightmap page lives in GCache, so a flush restarts its revision and D3DDrv skips the upload
    // whenever the rebuilt page lands on the revision it already holds, leaving the other vision mode's texels on screen.
    void UniqueRevision(SafetyHookContext& ctx)
    {
        *reinterpret_cast<uint32_t*>(ctx.edx + 0x1C) = ++g_Revision;
    }
}

void StaleLightmap::Initialize()
{
    static SafetyHookMid hook{};
    if (g_GameDLLs.Engine != nullptr)
    {
        if (uint8_t* p = Memory::PatternScan(g_GameDLLs.Engine,
                "8B 42 1C 8B 74 24 34 40 89 42 1C", "BSP lightmap revision"))
            hook = safetyhook::create_mid(p + 11, &UniqueRevision);
    }

    spdlog::log(hook ? spdlog::level::info : spdlog::level::warn,
                "[StaleLightmap] Initialized (hook={})", hook ? "installed" : "FAILED");
}
