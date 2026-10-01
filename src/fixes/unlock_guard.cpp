#include "stdafx.h"
#include "unlock_guard.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    // UViewport::Lock fails while the device is lost (alt-tab out of exclusive fullscreen) and the
    // engine still calls Unlock with the null render interface
    safetyhook::InlineHook g_UnlockHook{};
    void __fastcall Unlock_Hook(void* device, void* /*edx*/, void* renderInterface)
    {
        if (renderInterface != nullptr)
            g_UnlockHook.thiscall<void>(device, renderInterface);
    }
}

void UnlockGuard::InitD3DDrvHooks()
{
    if (g_GameDLLs.D3DDrv != nullptr)
    {
        if (void* fn = reinterpret_cast<void*>(
                GetProcAddress(g_GameDLLs.D3DDrv, "?Unlock@UD3DRenderDevice@@UAEXPAVFRenderInterface@@@Z")))
            g_UnlockHook = safetyhook::create_inline(fn, &Unlock_Hook);
    }

    spdlog::log(g_UnlockHook ? spdlog::level::info : spdlog::level::warn,
                "[UnlockGuard] Initialized (hook={})", g_UnlockHook ? "installed" : "FAILED");
}
