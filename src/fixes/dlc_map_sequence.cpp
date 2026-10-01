#include "stdafx.h"
#include "dlc_map_sequence.hpp"

#include "helper.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"

// thunk_FUN_103df300, arg3: 0 = head/replace, 1 = append
using PlayBinkFn = void (__cdecl*)(void*           engineThis,
                                   const wchar_t*  filename,
                                   int             arg3,
                                   int             arg4);

namespace
{
    constexpr uintptr_t kGhidraBase    = 0x10300000u;
    constexpr int       kBaseMapCount  = 25;

    PlayBinkFn      g_PlayBink      = nullptr;
    const wchar_t*  g_SamSharaBik  = nullptr;
    const wchar_t*  g_CreditsBik   = nullptr;
    const int*      g_MapCount     = nullptr;

    static SafetyHookMid g_hookStateSet4{};
    static SafetyHookMid g_hookStateSet5Splash{};
    static SafetyHookMid g_hookLastMapMenu{};

    // EAX = new state (4 on PresidentialPalace, else 3), ESI = 1 on PresidentialPalace, EDI = UGameEngine*
    void HookA_StateSet4(SafetyHookContext& ctx)
    {
        if (!g_MapCount || !g_PlayBink || *g_MapCount <= kBaseMapCount || ctx.esi == 0)
            return;

        // With DLC KolaCell follows PresidentialPalace, so take the normal transition instead of the finale
        spdlog::info("DLCMapSequence [A]: PP+DLC — state 4→3, queuing Sam&Shara.bik");
        // PlayBink pumps the game loop until the movie ends, so the state must be written first
        *reinterpret_cast<int*>(ctx.edi + 0x1b4) = 3;
        g_PlayBink(reinterpret_cast<void*>(ctx.edi), g_SamSharaBik, 0, 1);
        ctx.eax = 3;
    }

    // InitSplashDisplay failed. ECX = new state (5 on PresidentialPalace, else 1), ESI = 1 on PresidentialPalace
    void HookB_StateSet5Splash(SafetyHookContext& ctx)
    {
        if (!g_MapCount || *g_MapCount <= kBaseMapCount || ctx.esi == 0)
            return;

        // State 5 would go straight to the menu, 1 lets the loading sequence still attempt the transition
        spdlog::info("DLCMapSequence [B]: PP+DLC+splash-fail — state 5→1");
        ctx.ecx = 1;
    }

    void HookC_LastMapMenu(SafetyHookContext& ctx)
    {
        if (!g_MapCount || !g_PlayBink || *g_MapCount <= kBaseMapCount)
            return;

        // CustomMapSequence also routes custom maps here, so only Vselka (by travel URL at +0x164) gets credits
        const uintptr_t engine = ctx.ebp;
        bool isVselkaFinale = false;
        if (engine)
        {
            const int urlNum = *reinterpret_cast<const int*>(engine + 0x168);
            if (urlNum > 0)
            {
                const wchar_t* urlData =
                    *reinterpret_cast<const wchar_t* const*>(engine + 0x164);
                if (urlData && wcsstr(urlData, L"1_7_1_2Vselka") != nullptr)
                    isVselkaFinale = true;
            }
        }

        if (!isVselkaFinale)
        {
            spdlog::info("DLCMapSequence [C]: non-finale map — menu without credits.bik");
            return;
        }

        spdlog::info("DLCMapSequence [C]: Vselka finale — queuing credits.bik before menu");

        // PlayBink pumps the game, and playing while the state is still 3 re-enters this hook (shutdown crash)
        *reinterpret_cast<int*>(ctx.ebp + 0x1b4) = 5;
        g_PlayBink(reinterpret_cast<void*>(ctx.ebp), g_CreditsBik, 0, 1);
    }
}

void DLCMapSequence::Initialize()
{
    spdlog::info("DLCMapSequence: Initializing...");

    if (g_GameDLLs.Engine == nullptr)
    {
        spdlog::warn("DLCMapSequence: Engine.dll handle is null; skipping.");
        return;
    }

    const uintptr_t base = reinterpret_cast<uintptr_t>(g_GameDLLs.Engine);

    g_PlayBink     = reinterpret_cast<PlayBinkFn>   (base + (0x1030220cu - kGhidraBase));
    g_SamSharaBik  = reinterpret_cast<const wchar_t*>(base + (0x10536d18u - kGhidraBase));
    g_CreditsBik   = reinterpret_cast<const wchar_t*>(base + (0x10536cfcu - kGhidraBase));
    g_MapCount     = reinterpret_cast<const int*>    (base + (0x105b7e70u - kGhidraBase));

    spdlog::info("DLCMapSequence: Engine base  @ 0x{:08x}", base);
    spdlog::info("DLCMapSequence: PlayBink     @ 0x{:08x}", reinterpret_cast<uintptr_t>(g_PlayBink));
    spdlog::info("DLCMapSequence: Sam&Shara    @ 0x{:08x}", reinterpret_cast<uintptr_t>(g_SamSharaBik));
    spdlog::info("DLCMapSequence: Credits      @ 0x{:08x}", reinterpret_cast<uintptr_t>(g_CreditsBik));
    spdlog::info("DLCMapSequence: MapCount ptr @ 0x{:08x}", reinterpret_cast<uintptr_t>(g_MapCount));

    // m_vMapEndGameflowInit success path, state = isPP + 3: MOV [EDI+0x1b4],EAX at +10
    if (uint8_t* pA = Memory::PatternScan(g_GameDLLs.Engine,
            "33 C0 85 F6 0F 95 C0 83 C0 03 89 87 B4 01 00 00",
            "DLCMapSequence: Hook A pattern"))
    {
        g_hookStateSet4 = safetyhook::create_mid(pA + 10, HookA_StateSet4);
        if (g_hookStateSet4)
            spdlog::info("DLCMapSequence: Hook A (state 4→3) installed @ 0x{:08x}",
                         reinterpret_cast<uintptr_t>(pA + 10));
        else
            spdlog::error("DLCMapSequence: Hook A installation FAILED.");
    }
    else
    {
        spdlog::warn("DLCMapSequence: Hook A pattern not found — PP+DLC transition fix inactive.");
    }

    // m_vMapEndGameflowInit splash-failed path, state = isPP * 4 + 1: MOV [EDI+0x1b4],ECX at +14
    if (uint8_t* pB = Memory::PatternScan(g_GameDLLs.Engine,
            "33 C9 85 F6 0F 95 C1 8D 0C 8D 01 00 00 00 89 8F B4 01 00 00",
            "DLCMapSequence: Hook B pattern"))
    {
        g_hookStateSet5Splash = safetyhook::create_mid(pB + 14, HookB_StateSet5Splash);
        if (g_hookStateSet5Splash)
            spdlog::info("DLCMapSequence: Hook B (state 5→1 splash-fail) installed @ 0x{:08x}",
                         reinterpret_cast<uintptr_t>(pB + 14));
        else
            spdlog::error("DLCMapSequence: Hook B installation FAILED.");
    }
    else
    {
        spdlog::warn("DLCMapSequence: Hook B pattern not found — PP+DLC splash-fail fix inactive.");
    }

    // FUN_103dfd70 last-map branch (currentMap == mapCount - 1): MOV [EBP+0x1b4],5 at +29
    if (uint8_t* pC = Memory::PatternScan(g_GameDLLs.Engine,
            "C7 85 B4 01 00 00 01 00 00 00 "
            "EB ?? "
            "A1 ?? ?? ?? ?? "
            "8D 48 FF "
            "A1 ?? ?? ?? ?? "
            "3B C1 75 ?? "
            "C7 85 B4 01 00 00 05 00 00 00",
            "DLCMapSequence: Hook C pattern"))
    {
        g_hookLastMapMenu = safetyhook::create_mid(pC + 29, HookC_LastMapMenu);
        if (g_hookLastMapMenu)
            spdlog::info("DLCMapSequence: Hook C (Vselka credits) installed @ 0x{:08x}",
                         reinterpret_cast<uintptr_t>(pC + 29));
        else
            spdlog::error("DLCMapSequence: Hook C installation FAILED.");
    }
    else
    {
        spdlog::warn("DLCMapSequence: Hook C pattern not found — Vselka credits fix inactive.");
    }
}
