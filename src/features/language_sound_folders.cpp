#include "stdafx.h"
#include "language_sound_folders.hpp"

#include "common.hpp"
#include "helper.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"

#include <safetyhook.hpp>

namespace
{
    // GetLanguage() code -> folder under ..\Sounds, Italien and Brazil are Ubisoft's spellings
    struct LangFolder
    {
        const wchar_t* code;
        const char*    folder;
    };

    constexpr LangFolder kLangFolders[] = {
        { L"int", "English"   },
        { L"esp", "Spanish"   },
        { L"deu", "German"    },
        { L"fra", "French"    },
        { L"ita", "Italien"   },
        { L"bra", "Brazil"    },
        { L"rus", "Russian"   },
        { L"ukr", "Ukrainian" },
        { L"pol", "Polish"    },
        { L"fin", "Finnish"   },
        { L"tur", "Turkish"   },
        { L"cze", "Czech"     },
        { L"hun", "Hungarian" },
        { L"hrv", "Croatian"  },
        { L"dan", "Danish"    },
        { L"nor", "Norwegian" },
        { L"por", "Portuguese"},
        { L"bul", "Bulgarian" },
        { L"srp", "Serbian"   },
        { L"ron", "Romanian"  },
        { L"gre", "Greek"     },
        { L"kor", "Korean"    },
        { L"jpn", "Japanese"  },
        { L"chn", "Chinese"   },
    };

    // DARE's own fallback is the base Sounds root, which has no voice banks
    constexpr bool  kFallbackToEnglishWhenMissing = true;
    constexpr char  kFallbackFolder[]             = "English";

    using SetCurrentLanguageFn = void(__stdcall*)(const char* folder);
    using GetLanguageFn        = const wchar_t*(__cdecl*)();

    GetLanguageFn              g_GetLanguage = nullptr;
    safetyhook::InlineHook     g_hookSetCurrentLanguage{};

    bool DirectoryExists(const char* path)
    {
        const DWORD attrs = GetFileAttributesA(path);
        return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0;
    }

    // The game runs from System, so DARE's ..\Sounds\ is relative to it
    bool SoundFolderExists(const char* folder)
    {
        if (!folder || folder[0] == '\0')
            return false;
        char rel[192];
        _snprintf_s(rel, sizeof(rel), _TRUNCATE, "..\\Sounds\\%s", folder);
        return DirectoryExists(rel);
    }

    const char* FolderForCode(const wchar_t* code)
    {
        if (!code)
            return nullptr;
        for (const auto& e : kLangFolders)
            if (_wcsicmp(code, e.code) == 0)
                return e.folder;
        return nullptr;
    }

    // ELangType has no Korean or Chinese, so the folder comes from GetLanguage() instead
    void __stdcall SetCurrentLanguage_Detour(const char* folder)
    {
        char code[16] = "?";
        const char* chosen = folder;

        if (g_GetLanguage != nullptr)
        {
            const wchar_t* lang = g_GetLanguage();
            if (lang != nullptr && lang[0] != L'\0')
            {
                WideCharToMultiByte(CP_ACP, 0, lang, -1, code, sizeof(code), nullptr, nullptr);
                if (const char* mapped = FolderForCode(lang))
                    chosen = mapped;
            }
        }

        if (kFallbackToEnglishWhenMissing && chosen != nullptr &&
            _stricmp(chosen, kFallbackFolder) != 0 && !SoundFolderExists(chosen))
        {
            spdlog::warn("[LangFolders] '{}' -> Sounds\\{} not found; using {} instead.",
                         code, chosen, kFallbackFolder);
            chosen = kFallbackFolder;
        }

        if (chosen != folder)
            spdlog::info("[LangFolders] language '{}' -> Sounds\\{} (engine requested '{}').",
                         code, chosen ? chosen : "(null)", folder ? folder : "(null)");

        g_hookSetCurrentLanguage.stdcall<void>(chosen);
    }
}

void LanguageSoundFolders::InitSNDHooks()
{
    const HMODULE snd = g_GameDLLs.SNDDSound3DDLL_VBR;
    if (snd == nullptr)
    {
        spdlog::warn("[LangFolders] SNDDSound3DDLL_VBR.dll handle is null; language folder "
                     "routing disabled.");
        return;
    }

    if (g_GameDLLs.Core != nullptr)
        g_GetLanguage = reinterpret_cast<GetLanguageFn>(
            GetProcAddress(g_GameDLLs.Core, "?GetLanguage@UObject@@SAPBGXZ"));

    if (g_GetLanguage == nullptr)
    {
        spdlog::error("[LangFolders] Core UObject::GetLanguage not found; language folder "
                      "routing disabled (Korean/Chinese would map to English anyway).");
        return;
    }

    void* setLang = reinterpret_cast<void*>(
        GetProcAddress(snd, "_SND_fn_vSetCurrentLanguage@4"));
    if (setLang == nullptr)
    {
        spdlog::error("[LangFolders] _SND_fn_vSetCurrentLanguage@4 not found; language folder "
                      "routing disabled.");
        return;
    }

    g_hookSetCurrentLanguage = safetyhook::create_inline(setLang, &SetCurrentLanguage_Detour);
    LOG_HOOK(g_hookSetCurrentLanguage, "LangFolders: DARE _SND_fn_vSetCurrentLanguage");
}
