#include "stdafx.h"
#include "subtitles.hpp"

#include "common.hpp"
#include "helper.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"

#include <safetyhook.hpp>

#include <string>
#include <unordered_map>

namespace
{
    struct FFrame
    {
        void*    VTable;
        void*    Node;
        void*    Object;
        uint8_t* Code;
        uint8_t* Locals;
    };

    // MSVC lays out a single-inheritance member pointer as a plain address, so a __fastcall
    // free function with an explicit `this` is ABI-compatible.
    using Native = void(__fastcall*)(void* Self, void* Edx, FFrame& Stack, void* Result);

    constexpr uint8_t kEX_DebugInfo = 0x42;

    constexpr int kNativeIndex = 2339;
    constexpr bool kEnabled = false; // Unfinished: native stays registered (script calls it); hooks/arming off

    void(__fastcall* g_FFrameStep)(FFrame* Self, void* Edx, void* Object, void* Result) = nullptr;

    uint8_t(__cdecl* g_GRegisterNative)(int iNative, Native* Func) = nullptr;

    Native*   g_GNatives        = nullptr;
    int*      g_GNativeDuplicate= nullptr;
    Native    g_execUndefined   = nullptr;
    uint8_t** g_GPropAddr       = nullptr;

    // LangExt = nullptr follows Language= in SplinterCell.ini, with per-key fallback to .int.
    const wchar_t*(__cdecl* g_Localize)(const wchar_t* Section, const wchar_t* Key,
                                        const wchar_t* Package, const wchar_t* LangExt,
                                        int bQuiet) = nullptr;

    bool g_nativeRegistered = false;

    // Undecorated DARE exports are __cdecl (bare RET); the _Name@N ones are __stdcall.

    using SendSoundRequestFn      = long(__cdecl*)(uint32_t hSoundEvent, uint32_t a2,
                                                   uint32_t a3, uint32_t a4);
    using GetEditorIdFn           = uint32_t(__cdecl*)(uint32_t hSoundEvent);
    using GetLengthSoundRequestFn = float(__cdecl*)(long request);
    using GetLengthSoundEventFn   = float(__cdecl*)(uint32_t hSoundEvent);
    using IsRequestPlayingFn      = int(__cdecl*)(long request);

    GetEditorIdFn           g_GetEditorId        = nullptr;
    GetLengthSoundRequestFn g_GetLengthRequest   = nullptr;
    GetLengthSoundEventFn   g_GetLengthEvent     = nullptr;
    IsRequestPlayingFn      g_IsRequestPlaying   = nullptr;

    safetyhook::InlineHook g_hookSendSoundRequest{};

    volatile long     g_currentRequest  = -1;
    volatile uint32_t g_currentEditorId = 0;
    volatile float    g_currentLength   = 0.0f;

    // Lets OnSoundPlayed pair a USound container id with the request it generated.
    volatile long     g_lastRequest = -1;
    volatile uint32_t g_lastHandle  = 0;

    // lSendSoundRequest builds the whole container chain synchronously; the SAMPLE leaf's first
    // dword is the id the Korean [SubTitle] table is keyed by. Offsets are American v1.3 only.

    constexpr uintptr_t kRvaSendSoundRequest = 0xd480;
    constexpr uintptr_t kRvaIsRequestPlaying = 0xf1d0;
    constexpr uintptr_t kRvaRequestListHead  = 0x635dc; // doubly-linked request records
    constexpr uintptr_t kRvaSlotTable        = 0x61508; // 256 x 0x20 internal slots
    constexpr uintptr_t kRvaSlotTableEnd     = 0x63508;
    constexpr uintptr_t kRvaLengthOfRes      = 0x7970;  // int __cdecl (resource*), 1/65536 s
    constexpr uint32_t  kSlotMagic           = 0x04902385u;

    using CritSectionFn = void(__stdcall*)();
    using LengthOfResFn = int(__cdecl*)(const void* resource);

    uintptr_t     g_sndBase      = 0;
    CritSectionFn g_EnterCritSnd = nullptr;
    CritSectionFn g_QuitCritSnd  = nullptr;
    LengthOfResFn g_LengthOfRes  = nullptr;

    bool IsValidSlot(uintptr_t slot)
    {
        return slot >= g_sndBase + kRvaSlotTable &&
               slot <  g_sndBase + kRvaSlotTableEnd &&
               ((slot - (g_sndBase + kRvaSlotTable)) & 0x1Fu) == 0u &&
               *reinterpret_cast<const uint32_t*>(slot + 0x10) == kSlotMagic;
    }

    // Must run inside the DARE critical section; the caller provides SEH.
    uint32_t WalkToLeafSample(long request, float* outLengthSec)
    {
        uintptr_t rec = *reinterpret_cast<const uintptr_t*>(g_sndBase + kRvaRequestListHead);
        for (int hop = 0; rec != 0 && hop < 0x48; ++hop)
        {
            if (*reinterpret_cast<const int32_t*>(rec + 0x24) == request)
                break;
            rec = *reinterpret_cast<const uintptr_t*>(rec + 0x5C);
        }
        if (rec == 0 || *reinterpret_cast<const int32_t*>(rec + 0x24) != request)
            return 0;

        uintptr_t slot    = *reinterpret_cast<const uintptr_t*>(rec + 0x18);
        uintptr_t leafRes = 0;
        for (int depth = 0; depth < 8 && IsValidSlot(slot); ++depth)
        {
            const uintptr_t res  = *reinterpret_cast<const uintptr_t*>(slot + 0x18);
            const uintptr_t play = *reinterpret_cast<const uintptr_t*>(slot + 0x14);
            if (res == 0 || play == 0 || play == ~uintptr_t(0))
                break;

            const uint32_t type = *reinterpret_cast<const uint32_t*>(res + 4);
            if (type == 0x8 || type == 0xA)     // SWITCH / RANDOM: child slot at +0
            {
                slot = *reinterpret_cast<const uintptr_t*>(play);
            }
            else if (type == 0x4)               // SOUND wrapper: child slot at +0x10
            {
                slot = *reinterpret_cast<const uintptr_t*>(play + 0x10);
            }
            else if (type == 0xE)               // MULTILAYER: first layer's slot
            {
                const uintptr_t arr = *reinterpret_cast<const uintptr_t*>(play);
                if (arr == 0) { leafRes = res; break; }
                slot = *reinterpret_cast<const uintptr_t*>(arr);
            }
            else                                // 0x1 SAMPLE (or 0xD/0xF stream)
            {
                leafRes = res;
                break;
            }
        }
        if (leafRes == 0)
            return 0;

        const uint32_t id = *reinterpret_cast<const uint32_t*>(leafRes);
        if (id == 0u || id == 0xFFFFFFFFu || id == 0xFFFFFFFEu)
            return 0;

        // DARE's per-resource length; fGetLengthSoundRequest runs it on the top resource, so containers report 0.
        if (outLengthSec != nullptr && g_LengthOfRes != nullptr)
        {
            const int units = g_LengthOfRes(reinterpret_cast<const void*>(leafRes));
            if (units > 0)
                *outLengthSec = static_cast<float>(units) * 1.5258789e-05f;
        }
        return id;
    }

    // Kept free of C++ objects for __try (C2712); the crit section stops the sound thread freeing the record.
    uint32_t ResolveSampleForRequest(long request, float* outLengthSec)
    {
        if (g_sndBase == 0 || request < 0)
            return 0;

        g_EnterCritSnd();

        uint32_t id = 0;
        __try
        {
            id = WalkToLeafSample(request, outLengthSec);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            id = 0;
        }

        g_QuitCritSnd();
        return id;
    }

    std::unordered_map<uint32_t, bool> g_hasSubtitle;

    // Every distinct id is logged once: the authoring source for Subtitles.<lang>.
    int g_loggedIds = 0;
    int g_loggedArgs = 0;
    constexpr int kMaxLoggedIds = 512;

    bool HasSubtitleFor(uint32_t editorId, bool isSample = false)
    {
        const auto it = g_hasSubtitle.find(editorId);
        if (it != g_hasSubtitle.end())
            return it->second;

        bool found = false;
        if (g_Localize != nullptr)
        {
            // Signed: script keys with string(int) and the Korean build printf'd %d.
            const std::wstring key = std::to_wstring(static_cast<int32_t>(editorId));
            const wchar_t* text = g_Localize(L"SubTitle", key.c_str(),
                                             L"Localization\\Subtitles",
                                             nullptr /* current language */,
                                             1 /* bQuiet */);
            found = (text != nullptr && text[0] != L'\0');
        }

        g_hasSubtitle.emplace(editorId, found);

        if (g_loggedIds < kMaxLoggedIds)
        {
            ++g_loggedIds;
            spdlog::info("[Subtitles] id {:>10} (0x{:08x})  bank {:>5}  {} {:>5}  line={}",
                         editorId, editorId, editorId >> 16,
                         isSample ? "sample" : "event ", editorId & 0xFFFF,
                         found ? "YES" : "-");
        }
        else if (g_loggedIds == kMaxLoggedIds)
        {
            ++g_loggedIds;
            spdlog::info("[Subtitles] id log capped at {} distinct ids; further ids are "
                         "still matched, just not logged.", kMaxLoggedIds);
        }
        return found;
    }

    // The event handle is a3, not a1 (a1 is a UObject*). ulGetEditorIdFromSoundEventHandle
    // only NULL-checks, so -1 faults on the deref: range-check, with SEH as a backstop.
    bool LooksLikeHandle(uint32_t h)
    {
        return h >= 0x00010000u && h < 0x80000000u && (h & 3u) == 0u;
    }

    bool TryGetEditorId(uint32_t hSoundEvent, uint32_t& outId)
    {
        if (g_GetEditorId == nullptr || !LooksLikeHandle(hSoundEvent))
            return false;

        uint32_t id = 0;
        __try
        {
            id = g_GetEditorId(hSoundEvent);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return false;
        }

        // A real id is (Section << 16) | Index, so the high word is never zero.
        if (id == 0u || id == 0xFFFFFFFFu || (id >> 16) == 0u)
            return false;

        outId = id;
        return true;
    }

    float SafeLength(long request, uint32_t hSoundEvent)
    {
        float length = 0.0f;
        __try
        {
            if (request >= 0 && g_GetLengthRequest != nullptr)
                length = g_GetLengthRequest(request);
            if (length <= 0.0f && g_GetLengthEvent != nullptr && LooksLikeHandle(hSoundEvent))
                length = g_GetLengthEvent(hSoundEvent);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return 0.0f;
        }
        return length;
    }

    // Random containers report 0 length; it only drives the pager (lifetime is bIsSoundRequestPlaying).
    constexpr float kFallbackLength = 3.0f;

    float LengthOrFallback(long request, uint32_t handle, uint32_t editorId)
    {
        const float length = SafeLength(request, handle);
        if (length > 0.0f)
            return length;

        static std::unordered_map<uint32_t, bool> s_warned;
        if (s_warned.emplace(editorId, true).second)
        {
            spdlog::info("[Subtitles] id={} reports no duration (random container?); "
                         "using {:.1f}s fallback - the audio still decides when it clears.",
                         editorId, kFallbackLength);
        }
        return kFallbackLength;
    }

    bool SafeIsPlaying(long request)
    {
        if (request < 0 || g_IsRequestPlaying == nullptr)
            return false;
        __try
        {
            return g_IsRequestPlaying(request) != 0;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return false;
        }
    }

    long __cdecl SendSoundRequest_Detour(uint32_t a1, uint32_t a2,
                                         uint32_t hSoundEvent, uint32_t a4)
    {
        const long request = g_hookSendSoundRequest.ccall<long>(a1, a2, hSoundEvent, a4);

        g_lastRequest = request;
        g_lastHandle  = hSoundEvent;

        if (g_loggedArgs < 8)
        {
            ++g_loggedArgs;
            spdlog::info("[Subtitles] lSendSoundRequest(a1=0x{:08x} a2=0x{:08x} "
                         "a3=0x{:08x} a4=0x{:08x}) -> request {}",
                         a1, a2, hSoundEvent, a4, request);
        }

        uint32_t editorId = 0;
        if (TryGetEditorId(hSoundEvent, editorId))
        {
            float          sampleLen = 0.0f;
            const uint32_t sampleId  = ResolveSampleForRequest(request, &sampleLen);

            uint32_t armId = 0;
            if (sampleId != 0u && HasSubtitleFor(sampleId, true))
                armId = sampleId;
            else if (HasSubtitleFor(editorId))
                armId = editorId;

            if (armId != 0u)
            {
                const float length = (sampleLen > 0.0f)
                    ? sampleLen
                    : LengthOrFallback(request, hSoundEvent, armId);

                g_currentLength   = length;
                g_currentEditorId = armId;
                g_currentRequest  = request;

                if (armId == sampleId)
                    spdlog::info("[Subtitles] ARMED sample={} (container={}) request={} "
                                 "length={:.2f}s", sampleId, editorId, request, length);
                else
                    spdlog::info("[Subtitles] ARMED id={} request={} length={:.2f}s{}",
                                 armId, request, length,
                                 sampleId != 0u ? "" : " (take unresolved)");
            }
        }

        return request;
    }

    // native(2339) GetPlayingDialogueSound(out int, out float): hand-expanded P_GET_*_REF / P_FINISH.
    void __fastcall execGetPlayingDialogueSound(void* /*Self*/, void* /*Edx*/,
                                                FFrame& Stack, void* Result)
    {
        int  editorIdT = 0;
        *g_GPropAddr = nullptr;
        g_FFrameStep(&Stack, nullptr, Stack.Object, &editorIdT);
        int* pEditorId = *g_GPropAddr ? reinterpret_cast<int*>(*g_GPropAddr) : &editorIdT;

        float lengthT = 0.0f;
        *g_GPropAddr = nullptr;
        g_FFrameStep(&Stack, nullptr, Stack.Object, &lengthT);
        float* pLength = *g_GPropAddr ? reinterpret_cast<float*>(*g_GPropAddr) : &lengthT;

        ++Stack.Code;
        if (*Stack.Code == kEX_DebugInfo)
            g_FFrameStep(&Stack, nullptr, Stack.Object, nullptr);

        bool playing = false;

        const long     request  = g_currentRequest;
        const uint32_t editorId = g_currentEditorId;
        const float    length   = g_currentLength;

        if (request >= 0 && editorId != 0u)
        {
            playing = SafeIsPlaying(request);

            if (playing)
            {
                *pEditorId = static_cast<int>(editorId);
                *pLength   = length;
            }
            else
            {
                g_currentRequest  = -1;
                g_currentEditorId = 0;
            }
        }

        // UBOOL is a 4-byte INT, not a C++ bool.
        *reinterpret_cast<int*>(Result) = playing ? 1 : 0;
    }

    template <typename T>
    T CoreSym(const char* mangled)
    {
        return reinterpret_cast<T>(GetProcAddress(g_GameDLLs.Core, mangled));
    }
}

void Subtitles::Initialize()
{
    if (g_GameDLLs.Core == nullptr)
    {
        spdlog::warn("[Subtitles] Core.dll handle is null; skipping native registration.");
        return;
    }

    g_FFrameStep      = CoreSym<decltype(g_FFrameStep)>("?Step@FFrame@@QAEXPAVUObject@@QAX@Z");
    g_GRegisterNative = CoreSym<decltype(g_GRegisterNative)>("?GRegisterNative@@YAEHABQ8UObject@@AEXAAUFFrame@@QAX@Z@Z");
    g_GNatives        = CoreSym<Native*>("?GNatives@@3PAP8UObject@@AEXAAUFFrame@@QAX@ZA");
    g_GNativeDuplicate= CoreSym<int*>("?GNativeDuplicate@@3HA");
    g_execUndefined   = CoreSym<Native>("?execUndefined@UObject@@QAEXAAUFFrame@@QAX@Z");
    g_GPropAddr       = CoreSym<uint8_t**>("?GPropAddr@@3PAEA");
    g_Localize        = CoreSym<decltype(g_Localize)>("?Localize@@YAPBGPBG000H@Z");

    if (g_FFrameStep == nullptr || g_GRegisterNative == nullptr ||
        g_GNatives == nullptr || g_GPropAddr == nullptr || g_Localize == nullptr)
    {
        spdlog::error("[Subtitles] Core.dll export resolution failed "
                      "(Step={} GRegisterNative={} GNatives={} GPropAddr={} Localize={}); "
                      "subtitles disabled.",
                      static_cast<void*>(g_FFrameStep),
                      static_cast<void*>(g_GRegisterNative),
                      static_cast<void*>(g_GNatives),
                      static_cast<void*>(g_GPropAddr),
                      reinterpret_cast<void*>(g_Localize));
        return;
    }

    if (g_execUndefined != nullptr && g_GNatives[kNativeIndex] != g_execUndefined)
    {
        spdlog::error("[Subtitles] native index {} is already taken "
                      "(GNatives[{}]=0x{:08x}, execUndefined=0x{:08x}); refusing to overwrite.",
                      kNativeIndex, kNativeIndex,
                      reinterpret_cast<uintptr_t>(g_GNatives[kNativeIndex]),
                      reinterpret_cast<uintptr_t>(g_execUndefined));
        return;
    }

    // Not a direct GNatives[] write: GRegisterNative's first call refills the table with execUndefined.
    Native fn = &execGetPlayingDialogueSound;
    g_GRegisterNative(kNativeIndex, &fn);

    if (g_GNativeDuplicate != nullptr && *g_GNativeDuplicate == kNativeIndex)
    {
        spdlog::error("[Subtitles] GRegisterNative reported a duplicate at index {}.", kNativeIndex);
        return;
    }

    g_nativeRegistered = true;
    spdlog::info("[Subtitles] Registered native {} -> execGetPlayingDialogueSound (0x{:08x}).",
                 kNativeIndex, reinterpret_cast<uintptr_t>(fn));
}

void Subtitles::OnSoundPlayed(uint32_t editorId)
{
    if (!kEnabled || !g_nativeRegistered || editorId == 0u || editorId == 0xFFFFFFFFu)
        return;

    const long     request = g_lastRequest;
    const uint32_t handle  = g_lastHandle;
    if (request < 0)
        return;

    if (g_currentRequest == request && g_currentEditorId != 0u)
        return;

    float          sampleLen = 0.0f;
    const uint32_t sampleId  = ResolveSampleForRequest(request, &sampleLen);

    uint32_t armId = 0;
    if (sampleId != 0u && HasSubtitleFor(sampleId, true))
        armId = sampleId;
    else if (HasSubtitleFor(editorId))
        armId = editorId;
    if (armId == 0u)
        return;

    const float length = (sampleLen > 0.0f) ? sampleLen
                                            : LengthOrFallback(request, handle, armId);

    g_currentLength   = length;
    g_currentEditorId = armId;
    g_currentRequest  = request;

    spdlog::info("[Subtitles] ARMED id={} request={} length={:.2f}s (via USound +0x30{})",
                 armId, request, length, armId == sampleId ? ", take-resolved" : "");
}

void Subtitles::InitSNDHooks()
{
    if (!kEnabled || !g_nativeRegistered)
        return; // nothing will ever call us; don't hook the audio hot path

    const HMODULE snd = g_GameDLLs.SNDDSound3DDLL_VBR;
    if (snd == nullptr)
    {
        spdlog::warn("[Subtitles] SNDDSound3DDLL_VBR.dll handle is null; skipping DARE hook.");
        return;
    }

    g_GetEditorId      = reinterpret_cast<GetEditorIdFn>(
        GetProcAddress(snd, "SND_fn_ulGetEditorIdFromSoundEventHandle"));
    g_GetLengthRequest = reinterpret_cast<GetLengthSoundRequestFn>(
        GetProcAddress(snd, "SND_fn_fGetLengthSoundRequest"));
    g_GetLengthEvent   = reinterpret_cast<GetLengthSoundEventFn>(
        GetProcAddress(snd, "SND_fn_fGetLengthSoundEvent"));
    g_IsRequestPlaying = reinterpret_cast<IsRequestPlayingFn>(
        GetProcAddress(snd, "SND_fn_bIsSoundRequestPlaying"));

    void* send = reinterpret_cast<void*>(GetProcAddress(snd, "SND_fn_lSendSoundRequest"));

    if (g_GetEditorId == nullptr || send == nullptr)
    {
        spdlog::error("[Subtitles] DARE export resolution failed "
                      "(GetEditorId={} SendSoundRequest={}); subtitles will stay silent.",
                      reinterpret_cast<void*>(g_GetEditorId), send);
        return;
    }

    g_hookSendSoundRequest = safetyhook::create_inline(send, &SendSoundRequest_Detour);
    LOG_HOOK(g_hookSendSoundRequest, "Subtitles: DARE SND_fn_lSendSoundRequest");

    // The walk reads fixed offsets in this exact build; two export RVAs double as a fingerprint.
    const uintptr_t base    = reinterpret_cast<uintptr_t>(snd);
    const uintptr_t rvaSend = reinterpret_cast<uintptr_t>(send) - base;
    const uintptr_t rvaPlay = reinterpret_cast<uintptr_t>(g_IsRequestPlaying) - base;
    if (rvaSend == kRvaSendSoundRequest && rvaPlay == kRvaIsRequestPlaying)
    {
        // sic: the Enter export really is named with a trailing underscore.
        g_EnterCritSnd = reinterpret_cast<CritSectionFn>(
            GetProcAddress(snd, "_SND_fn_vEnterCriticalSectionThreadSnd_@0"));
        g_QuitCritSnd  = reinterpret_cast<CritSectionFn>(
            GetProcAddress(snd, "_SND_fn_vQuitCriticalSectionThreadSnd@0"));
        g_LengthOfRes  = reinterpret_cast<LengthOfResFn>(base + kRvaLengthOfRes);

        if (g_EnterCritSnd != nullptr && g_QuitCritSnd != nullptr)
        {
            g_sndBase = base;
            spdlog::info("[Subtitles] Per-take resolution enabled (DARE build check passed).");
        }
        else
        {
            spdlog::warn("[Subtitles] DARE critical-section exports missing "
                         "(Enter={} Quit={}); per-take resolution disabled, "
                         "container ids only.",
                         reinterpret_cast<void*>(g_EnterCritSnd),
                         reinterpret_cast<void*>(g_QuitCritSnd));
        }
    }
    else
    {
        spdlog::warn("[Subtitles] Unrecognized SNDDSound3DDLL_VBR build "
                     "(lSendSoundRequest RVA 0x{:x}, expected 0x{:x}; "
                     "bIsSoundRequestPlaying RVA 0x{:x}, expected 0x{:x}); "
                     "per-take resolution disabled, container ids only.",
                     rvaSend, kRvaSendSoundRequest, rvaPlay, kRvaIsRequestPlaying);
    }
}
