#include "stdafx.h"
#include "custom_map_names.hpp"

#include "helper.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"

#include <cwchar>
#include <cstdio>

namespace
{
    constexpr uintptr_t kMenusGhidraBase = 0x10000000u;
    constexpr uintptr_t kLocalizeIATAddr = 0x10055610u;

    using LocalizeFn = const wchar_t* (__cdecl*)(const wchar_t* section,
                                                 const wchar_t* key,
                                                 const wchar_t* package,
                                                 const wchar_t* langExt,
                                                 int            bOptional);

    LocalizeFn    g_Localize = nullptr;
    SafetyHookMid g_hookLevelName{};

    // UE2 Localize returns <?lang?Package.Section.Key?> for a missing key
    inline bool IsNotFoundMarker(const wchar_t* s)
    {
        return s != nullptr && s[0] == L'<' && s[1] == L'?';
    }

    // Runs after RenderItem's Localize("HUD", mapName, ...) with its cdecl args still on the stack
    // EAX = result, [ESP+4] = raw map name
    void LevelName_Fallback(SafetyHookContext& ctx)
    {
        const wchar_t* result = reinterpret_cast<const wchar_t*>(ctx.eax);
        if (!IsNotFoundMarker(result))
            return;

        const wchar_t* mapName = *reinterpret_cast<const wchar_t* const*>(ctx.esp + 4);
        if (!mapName || !mapName[0])
            return;

        if (g_Localize)
        {
            wchar_t pkg[192];
            _snwprintf_s(pkg, _countof(pkg), _TRUNCATE, L"Localization\\%s", mapName);
            const wchar_t* title = g_Localize(L"General", L"MapName", pkg, nullptr, 0);
            if (title && title[0] && !IsNotFoundMarker(title))
            {
                ctx.eax = reinterpret_cast<uintptr_t>(title);
                return;
            }
        }

        ctx.eax = reinterpret_cast<uintptr_t>(mapName);
    }
}

void CustomMapNames::Initialize()
{
    spdlog::info("CustomMapNames: Initializing EchelonMenus.dll hook...");

    if (g_GameDLLs.EchelonMenus == nullptr)
    {
        spdlog::warn("CustomMapNames: EchelonMenus.dll handle is null; skipping.");
        return;
    }

    const uintptr_t base = reinterpret_cast<uintptr_t>(g_GameDLLs.EchelonMenus);

    g_Localize = *reinterpret_cast<LocalizeFn*>(base + (kLocalizeIATAddr - kMenusGhidraBase));
    if (!g_Localize)
        spdlog::warn("CustomMapNames: could not resolve Localize; [General] MapName titles disabled (raw-name fallback still active).");

    // UEPCLevelListBox::RenderItem, just after the HUD Localize call (0x100295e5)
    if (uint8_t* p = Memory::PatternScan(g_GameDLLs.EchelonMenus,
            "8B 4C 24 44 83 C4 14 3B C8 89 44 24 54 74 66",
            "CustomMapNames: RenderItem Localize pattern"))
    {
        g_hookLevelName = safetyhook::create_mid(p, LevelName_Fallback);
        LOG_HOOK(g_hookLevelName, "CustomMapNames: level-name fallback");
    }
    else
    {
        spdlog::warn("CustomMapNames: pattern not found - custom map names will show the <?int?...?> marker.");
    }
}
