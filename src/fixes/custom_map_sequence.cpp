#include "stdafx.h"
#include "custom_map_sequence.hpp"

#include "helper.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"

#include <cwchar>

namespace
{
    constexpr uintptr_t kEngineGhidraBase = 0x10300000u;

    static int*      g_pCurrentMapIdx = nullptr;
    static int*      g_pMapCount      = nullptr;
    static uint8_t*  g_pGGameMapsArr  = nullptr;

    volatile bool   g_curMapIsCustom = false;
    const wchar_t*  g_nextMapOverride = nullptr;

    // The engine FString copy-ctor only reads Data/ArrayNum, so a static fake source is safe
    struct FakeFString
    {
        wchar_t* Data;
        int      ArrayNum;
        int      ArrayMax;
    };
    static wchar_t     g_customMapName[96] = { 0 };
    static FakeFString g_FakeFStr_custom   = { g_customMapName, 0, 0 };

    struct MapChain { const wchar_t* from; const wchar_t* to; };
    static const MapChain g_chains[] =
    {
        { L"3_2_2_PowerPlant", L"3_4_2Severonickel" },
    };

    bool NormalizeMapName(const wchar_t* url, wchar_t* out, size_t outCch)
    {
        if (!url || outCch == 0)
            return false;

        const wchar_t* base = url;
        for (const wchar_t* p = url; *p; ++p)
            if (*p == L'\\' || *p == L'/')
                base = p + 1;

        size_t i = 0;
        for (const wchar_t* q = base; *q && *q != L'?' && *q != L'#'; ++q)
        {
            if (i + 1 >= outCch)
                break;
            out[i++] = *q;
        }
        out[i] = L'\0';

        if (wchar_t* dot = wcsrchr(out, L'.'))
            *dot = L'\0';

        return out[0] != L'\0';
    }

    bool IsExcludedName(const wchar_t* n)
    {
        return _wcsicmp(n, L"menu")  == 0
            || _wcsicmp(n, L"entry") == 0
            || _wcsicmp(n, L"startup") == 0;
    }

    // GGameMaps is an FArray {Data,Count,Max} of 0x30-byte entries, map name FString at +0xc
    bool IsMapInGGameMaps(const wchar_t* name)
    {
        if (!g_pGGameMapsArr)
            return false;

        uint8_t* data  = *reinterpret_cast<uint8_t**>(g_pGGameMapsArr);
        const int count = *reinterpret_cast<int*>(g_pGGameMapsArr + 4);
        if (!data || count <= 0)
            return false;

        for (int i = 0; i < count; ++i)
        {
            uint8_t* entry = data + static_cast<size_t>(i) * 0x30;
            const wchar_t* nm  = *reinterpret_cast<const wchar_t* const*>(entry + 0x0c);
            const int      num = *reinterpret_cast<const int*>(entry + 0x10);
            if (nm && num > 0 && _wcsicmp(nm, name) == 0)
                return true;
        }
        return false;
    }

    const wchar_t* LookupChain(const wchar_t* name)
    {
        for (const auto& c : g_chains)
            if (_wcsicmp(c.from, name) == 0)
                return c.to;
        return nullptr;
    }

    void SetCustomName(const wchar_t* bareName)
    {
        wcsncpy_s(g_customMapName, bareName, _TRUNCATE);
        const int n = static_cast<int>(wcslen(g_customMapName)) + 1;
        g_FakeFStr_custom.Data     = g_customMapName;
        g_FakeFStr_custom.ArrayNum = n;
        g_FakeFStr_custom.ArrayMax = n;
    }

    // eng+0x164 is the pending travel URL FString
    FakeFString* PickCustomFakeFString(uintptr_t eng)
    {
        if (!eng)
            return nullptr;

        const int num = *reinterpret_cast<const int*>(eng + 0x168);
        if (num <= 0)
            return nullptr;
        const wchar_t* url = *reinterpret_cast<const wchar_t* const*>(eng + 0x164);
        if (!url)
            return nullptr;

        wchar_t name[96];
        if (!NormalizeMapName(url, name, _countof(name)))
            return nullptr;
        if (IsExcludedName(name) || IsMapInGGameMaps(name))
            return nullptr;

        SetCustomName(name);
        return &g_FakeFStr_custom;
    }

    static SafetyHookInline g_hookDetectMap{};

    static void __fastcall DetectMap_Hook(void* engineThis, void* /*edx*/)
    {
        const uintptr_t eng = reinterpret_cast<uintptr_t>(engineThis);

        bool           isCustom = false;
        const wchar_t* chainTo  = nullptr;

        const int      urlNum  = *reinterpret_cast<const int*>(eng + 0x168);
        const wchar_t* urlData = (urlNum > 0)
            ? *reinterpret_cast<const wchar_t* const*>(eng + 0x164)
            : nullptr;

        wchar_t name[96];
        if (urlData && NormalizeMapName(urlData, name, _countof(name)) &&
            !IsExcludedName(name) && !IsMapInGGameMaps(name))
        {
            isCustom = true;
            chainTo  = LookupChain(name);
            SetCustomName(name);
        }

        g_curMapIsCustom  = isCustom;
        g_nextMapOverride = chainTo;

        // Index 0 (coming from the main menu) makes the original skip the start splash,
        // any valid non-last index takes the start-splash branch
        if (isCustom && g_pCurrentMapIdx && *g_pCurrentMapIdx == 0)
        {
            *g_pCurrentMapIdx = 1;
            spdlog::info("CustomMapSequence [1]: main-menu sentinel DAT_105b7e78=1");
        }

        if (isCustom)
            spdlog::info("CustomMapSequence [1]: loading custom map '{}' (chain={})",
                         Util::WideToUTF8(name), chainTo ? "yes" : "menu");

        g_hookDetectMap.unsafe_fastcall<void>(engineThis, nullptr);
    }

    // ESI = UGameEngine*, EAX = FString source for the _start splash name
    static SafetyHookMid g_hookStartSplash{};

    static void HookStartSplash(SafetyHookContext& ctx)
    {
        if (FakeFString* fake = PickCustomFakeFString(ctx.esi))
        {
            ctx.eax = reinterpret_cast<uintptr_t>(fake);
            spdlog::info("CustomMapSequence [4]: _start.tga source -> '{}' (Num={})",
                         Util::WideToUTF8(g_customMapName), fake->ArrayNum);
        }
    }

    // EDI = UGameEngine*, EAX = FString source for the _complete splash name
    static SafetyHookMid g_hookCompleteSplash{};

    static void HookCompleteSplash(SafetyHookContext& ctx)
    {
        if (FakeFString* fake = PickCustomFakeFString(ctx.edi))
        {
            ctx.eax = reinterpret_cast<uintptr_t>(fake);
            spdlog::info("CustomMapSequence [5]: _complete.tga source -> '{}' (Num={})",
                         Util::WideToUTF8(g_customMapName), fake->ArrayNum);
        }
    }

    // EAX = ServerTravel destination URL
    static SafetyHookMid g_hookServerTravel{};

    static void HookServerTravel(SafetyHookContext& ctx)
    {
        if (g_nextMapOverride)
        {
            ctx.eax = reinterpret_cast<uintptr_t>(g_nextMapOverride);
            spdlog::info("CustomMapSequence [3]: ServerTravel URL redirected to chain target");
        }
    }

    // AddMap never finds a custom map in GGameMaps, so m_vMapEndGameflowInit never runs and the game hangs
    static SafetyHookInline g_hookAddMap{};

    static void __fastcall AddMap_Hook(
        void* hudThis, void* /*edx*/,
        wchar_t* nameData, int nameNum, int nameAllocMax)
    {
        g_hookAddMap.unsafe_fastcall<void>(hudThis, nullptr, nameData, nameNum, nameAllocMax);

        if (!g_curMapIsCustom)
            return;

        spdlog::info("CustomMapSequence [2]: mission complete on custom map '{}'", Util::WideToUTF8(g_customMapName));

        // A stale index could hit m_vMapEndGameflowInit's hardcoded PresidentialPalace check (idx == 0x18)
        if (g_pCurrentMapIdx)
            *g_pCurrentMapIdx = 0;

        const uintptr_t outer =
            *reinterpret_cast<const uintptr_t*>(reinterpret_cast<uintptr_t>(hudThis) + 0x70);
        void* const engine = *reinterpret_cast<void* const*>(outer + 0x3c);
        if (!engine)
        {
            spdlog::error("CustomMapSequence [2]: engine ptr null — aborting.");
            return;
        }

        int* const statePtr =
            reinterpret_cast<int*>(reinterpret_cast<uintptr_t>(engine) + 0x1b4);

        // Must run before routing: it loads the _complete splash and advances the state to 3
        if (g_GameDLLs.Engine)
        {
            using MapEndGameflowFn = void(__fastcall*)(void* engineThis, void* edx);
            const auto mapEndGameflow = reinterpret_cast<MapEndGameflowFn>(
                reinterpret_cast<uintptr_t>(g_GameDLLs.Engine) + (0x103df7a0u - kEngineGhidraBase));
            mapEndGameflow(engine, nullptr);
        }
        else
        {
            *statePtr = 3;
        }

        // After the splash, index 0 takes the ServerTravel path (redirected by HookServerTravel)
        // and the last index takes the last-map path back to menu/menu
        if (g_nextMapOverride)
        {
            spdlog::info("CustomMapSequence [2]: -> chain (ServerTravel) after _complete.tga");
        }
        else if (g_pCurrentMapIdx && g_pMapCount && *g_pMapCount > 0)
        {
            *g_pCurrentMapIdx = *g_pMapCount - 1;
            spdlog::info("CustomMapSequence [2]: -> main menu after _complete.tga");
        }
        else
        {
            *statePtr = 5;
            spdlog::warn("CustomMapSequence [2]: mapCount unreadable — forced state=5 (menu, no input wait)");
        }
    }
}

void CustomMapSequence::Initialize()
{
    spdlog::info("CustomMapSequence: Initializing Engine.dll hooks...");

    if (g_GameDLLs.Engine == nullptr)
    {
        spdlog::warn("CustomMapSequence: Engine.dll handle is null; skipping.");
        return;
    }

    const uintptr_t base = reinterpret_cast<uintptr_t>(g_GameDLLs.Engine);
    g_pCurrentMapIdx = reinterpret_cast<int*>(base + (0x105b7e78u - kEngineGhidraBase));
    g_pMapCount      = reinterpret_cast<int*>(base + (0x105b7e70u - kEngineGhidraBase));
    g_pGGameMapsArr  = reinterpret_cast<uint8_t*>(base + (0x105b7e6cu - kEngineGhidraBase));

    // FUN_103df5f0 prologue
    if (uint8_t* p1 = Memory::PatternScan(g_GameDLLs.Engine,
            "A1 ?? ?? ?? ?? 53 55 33 DB 56 57 85 C0 8B F1 7E",
            "CustomMapSequence: Hook 1 pattern"))
    {
        g_hookDetectMap = safetyhook::create_inline(p1, DetectMap_Hook);
        LOG_HOOK(g_hookDetectMap, "CustomMapSequence: Hook 1 (custom map detect)");
    }
    else
    {
        spdlog::warn("CustomMapSequence: Hook 1 pattern not found — custom map handling inactive.");
    }

    // FUN_103df5f0 _start splash FString copy-ctor, PUSH EAX at +8
    if (uint8_t* p4 = Memory::PatternScan(g_GameDLLs.Engine,
            "83 EC 0C 83 C0 0C 8B CC 50 FF 15 ?? ?? ?? ?? 8B CE E8",
            "CustomMapSequence: Hook 4 pattern"))
    {
        g_hookStartSplash = safetyhook::create_mid(p4 + 8, HookStartSplash);
        LOG_HOOK(g_hookStartSplash, "CustomMapSequence: Hook 4 (_start.tga)");
    }
    else
    {
        spdlog::warn("CustomMapSequence: Hook 4 pattern not found — _start.tga fix inactive.");
    }

    // FUN_103df7a0 _complete splash FString copy-ctor, PUSH EAX at +8
    if (uint8_t* p5 = Memory::PatternScan(g_GameDLLs.Engine,
            "83 EC 0C 83 C0 0C 8B CC 50 FF 15 ?? ?? ?? ?? 8B CF E8",
            "CustomMapSequence: Hook 5 pattern"))
    {
        g_hookCompleteSplash = safetyhook::create_mid(p5 + 8, HookCompleteSplash);
        LOG_HOOK(g_hookCompleteSplash, "CustomMapSequence: Hook 5 (_complete.tga)");
    }
    else
    {
        spdlog::warn("CustomMapSequence: Hook 5 pattern not found — _complete.tga fix inactive.");
    }

    // FUN_103dfd70 state 3 ServerTravel, PUSH EAX at +22
    if (uint8_t* p3 = Memory::PatternScan(g_GameDLLs.Engine,
            "85 C9 74 04 8B 00 EB 05 B8 ?? ?? ?? ?? 6A 00 6A 01 6A 00 8B 55 00 50",
            "CustomMapSequence: Hook 3 pattern"))
    {
        g_hookServerTravel = safetyhook::create_mid(p3 + 22, HookServerTravel);
        LOG_HOOK(g_hookServerTravel, "CustomMapSequence: Hook 3 (ServerTravel redirect)");
    }
    else
    {
        spdlog::warn("CustomMapSequence: Hook 3 pattern not found — chain travel redirect inactive.");
    }
}

void CustomMapSequence::InitEchelonHUDHooks()
{
    spdlog::info("CustomMapSequence: Initializing EchelonHUD.dll hooks...");

    if (g_GameDLLs.EchelonHUD == nullptr)
    {
        spdlog::warn("CustomMapSequence: EchelonHUD.dll handle is null; skipping.");
        return;
    }

    // AEGameMenuHUD::AddMap real body (0x10011e50)
    if (uint8_t* p2 = Memory::PatternScan(g_GameDLLs.EchelonHUD,
            "83 EC 14 A1 ?? ?? ?? ?? 53 55 8B E9 8B 48 04 33 DB 56 3B CB 57",
            "CustomMapSequence: Hook 2 pattern"))
    {
        g_hookAddMap = safetyhook::create_inline(p2, AddMap_Hook);
        LOG_HOOK(g_hookAddMap, "CustomMapSequence: Hook 2 (AddMap mission-complete)");
    }
    else
    {
        spdlog::warn("CustomMapSequence: Hook 2 pattern not found — custom map mission-complete inactive.");
    }
}
