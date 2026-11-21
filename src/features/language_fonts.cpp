#include "stdafx.h"
#include "language_fonts.hpp"

#include "hook_dlls.hpp"
#include "logging.hpp"

namespace
{
    // Must match ECanvas.ELanguageFontType
    enum LanguageFontType : uint8_t
    {
        LangFont_Standard,
        LangFont_Chinese,
        LangFont_Korean,
        LangFont_Japanese,
        LangFont_Russian,
        LangFont_Brazilian,
        LangFont_Polish,
    };

    // GetLanguage() code -> font set, every other language uses the stock PCX fonts
    struct LangFont
    {
        const wchar_t*   code;
        LanguageFontType font;
    };

    constexpr LangFont kLangFonts[] = {
        { L"chn", LangFont_Chinese   },
        { L"kor", LangFont_Korean    },
        { L"jpn", LangFont_Japanese  },
        { L"rus", LangFont_Russian   },
        { L"ukr", LangFont_Russian   },
        { L"bra", LangFont_Brazilian },
        { L"pol", LangFont_Polish    },
        // The Liberation Sans charset covers Latin Extended-A, Romanian, basic Cyrillic and Greek
        { L"tur", LangFont_Russian   },
        { L"cze", LangFont_Russian   },
        { L"hun", LangFont_Russian   },
        { L"hrv", LangFont_Russian   },
        { L"dan", LangFont_Russian   },
        { L"nor", LangFont_Russian   },
        { L"por", LangFont_Russian   },
        { L"bul", LangFont_Russian   },
        { L"srp", LangFont_Russian   },
        { L"ron", LangFont_Russian   },
        { L"gre", LangFont_Russian   },
    };

    struct FFrame
    {
        void*    VTable;
        void*    Node;
        void*    Object;
        uint8_t* Code;
        uint8_t* Locals;
    };
    using Native = void(__fastcall*)(void* Self, void* Edx, FFrame& Stack, void* Result);
    using GetLanguageFn = const wchar_t*(__cdecl*)();

    constexpr int     kNativeIndex  = 2343; // ECanvas.GetLanguageFontType
    constexpr uint8_t kEX_DebugInfo = 0x42;

    void(__fastcall* g_FFrameStep)(FFrame*, void*, void*, void*) = nullptr;
    GetLanguageFn g_GetLanguage = nullptr;

    // native(2343) static final function ELanguageFontType GetLanguageFontType();  (ECanvas)
    void __fastcall execGetLanguageFontType(void* /*Self*/, void* /*Edx*/, FFrame& Stack, void* Result)
    {
        ++Stack.Code;                                       // P_FINISH
        if (*Stack.Code == kEX_DebugInfo)
            g_FFrameStep(&Stack, nullptr, Stack.Object, nullptr);

        LanguageFontType font = LangFont_Standard;
        if (const wchar_t* lang = g_GetLanguage())
        {
            for (const LangFont& entry : kLangFonts)
            {
                if (_wcsicmp(lang, entry.code) == 0)
                {
                    font = entry.font;
                    break;
                }
            }
        }
        *static_cast<uint8_t*>(Result) = font;
    }

    template <typename T>
    T CoreSym(const char* mangled)
    {
        return reinterpret_cast<T>(GetProcAddress(g_GameDLLs.Core, mangled));
    }
}

void LanguageFonts::Initialize()
{
    if (g_GameDLLs.Core == nullptr)
        return;

    g_FFrameStep  = CoreSym<decltype(g_FFrameStep)>("?Step@FFrame@@QAEXPAVUObject@@QAX@Z");
    g_GetLanguage = CoreSym<GetLanguageFn>("?GetLanguage@UObject@@SAPBGXZ");
    auto registerNative = CoreSym<uint8_t(__cdecl*)(int, Native*)>("?GRegisterNative@@YAEHABQ8UObject@@AEXAAUFFrame@@QAX@Z@Z");
    auto natives        = CoreSym<Native*>("?GNatives@@3PAP8UObject@@AEXAAUFFrame@@QAX@ZA");
    auto undefined      = CoreSym<Native>("?execUndefined@UObject@@QAEXAAUFFrame@@QAX@Z");

    if (!g_FFrameStep || !g_GetLanguage || !registerNative || !natives || !undefined)
    {
        spdlog::error("[LanguageFonts] Core exports missing; GetLanguageFontType not registered");
        return;
    }
    if (natives[kNativeIndex] != undefined)
    {
        spdlog::error("[LanguageFonts] native slot {} already taken; GetLanguageFontType not registered", kNativeIndex);
        return;
    }

    Native fn = &execGetLanguageFontType;
    registerNative(kNativeIndex, &fn);
    spdlog::log(natives[kNativeIndex] == fn ? spdlog::level::info : spdlog::level::err,
                "[LanguageFonts] native {} -> GetLanguageFontType ({})", kNativeIndex,
                natives[kNativeIndex] == fn ? "registered" : "FAILED");
}
