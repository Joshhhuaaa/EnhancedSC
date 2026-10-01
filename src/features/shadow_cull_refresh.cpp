#include "stdafx.h"
#include "shadow_cull_refresh.hpp"

#include "hook_dlls.hpp"
#include "logging.hpp"

#include <safetyhook.hpp>

#include <cstdint>

namespace
{
    constexpr uintptr_t kEnginePrefBase = 0x10300000;
    constexpr uintptr_t kCullFnVA       = 0x10468A20; // ShadowLight_ViewFrustumCull
    constexpr unsigned  kRecFlags       = 0x7C;       // FDynamicLight flags
    constexpr uint32_t  kVerdictCached  = 0x40;

    SafetyHookInline g_hkCull = {};

    bool IsValidPtr(const void* p)
    {
        const uintptr_t v = reinterpret_cast<uintptr_t>(p);
        return v >= 0x00010000u && v < 0x80000000u;
    }

    uint32_t __cdecl CullHook(void* ctx, void* rec, void* frustum, void* viewActor)
    {
        if (IsValidPtr(rec))
        {
            // The engine never clears this bit, so the first cull verdict would be permanent
            *reinterpret_cast<uint32_t*>(
                reinterpret_cast<char*>(rec) + kRecFlags) &= ~kVerdictCached;
        }
        return g_hkCull.unsafe_ccall<uint32_t>(ctx, rec, frustum, viewActor);
    }

    // mov eax,[GIsEditor]; push ebx; push ebp; push esi; mov ecx,[eax]; push edi
    bool VerifySignature(const uint8_t* p)
    {
        MEMORY_BASIC_INFORMATION mbi = {};
        if (VirtualQuery(p, &mbi, sizeof(mbi)) != sizeof(mbi) ||
            mbi.State != MEM_COMMIT || (mbi.Protect & PAGE_NOACCESS) ||
            (mbi.Protect & PAGE_GUARD))
            return false;
        static const uint8_t kBytes[] = { 0x53, 0x55, 0x56, 0x8B, 0x08, 0x57 };
        return p[0] == 0xA1 && std::memcmp(p + 5, kBytes, sizeof(kBytes)) == 0;
    }
}

void ShadowCullRefresh::Initialize()
{
    char env[8] = {};
    if (GetEnvironmentVariableA("SC_CULLFIX", env, sizeof(env)) && env[0] == '0')
    {
        spdlog::info("[ShadowCullRefresh] disabled via SC_CULLFIX=0");
        return;
    }
    if (g_GameDLLs.Engine == nullptr)
    {
        spdlog::warn("[ShadowCullRefresh] Engine.dll not loaded - not installed");
        return;
    }

    const uintptr_t addr = reinterpret_cast<uintptr_t>(g_GameDLLs.Engine)
                         + (kCullFnVA - kEnginePrefBase);
    if (!VerifySignature(reinterpret_cast<const uint8_t*>(addr)))
    {
        spdlog::error("[ShadowCullRefresh] signature mismatch at Engine+{:#x} "
                      "(unexpected Engine.dll build) - not installed",
                      kCullFnVA - kEnginePrefBase);
        return;
    }

    g_hkCull = safetyhook::create_inline(
        reinterpret_cast<void*>(addr), reinterpret_cast<void*>(&CullHook));
    if (!g_hkCull)
    {
        spdlog::error("[ShadowCullRefresh] hook failed");
        return;
    }
    spdlog::info("[ShadowCullRefresh] installed (shadow-light cull verdict "
                 "re-evaluated per frame; SC_CULLFIX=0 to disable)");
}
