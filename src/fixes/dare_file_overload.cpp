#include "stdafx.h"
#include "dare_file_overload.hpp"

#include "helper.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"

#include <safetyhook.hpp>

namespace
{
    SafetyHookInline g_hookTestFileExist{};

    // DARE probes with FindFirstFileA, which the ASI loader only redirects when the stock file exists.
    // GetFileAttributesA is redirected whenever the System\Enhanced copy exists, so new sound files resolve too.
    int __stdcall TestFileExist_Detour(const char* path)
    {
        if (g_hookTestFileExist.stdcall<int>(path))
            return 1;

        const DWORD attrs = GetFileAttributesA(path);
        return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0;
    }
}

void DareFileOverload::InitSNDHooks()
{
    FARPROC pTest = GetProcAddress(g_GameDLLs.SNDext_VBR, "_SND_fn_bTestFileExistSnd@4");
    if (!pTest)
    {
        spdlog::warn("DareFileOverload: could not resolve _SND_fn_bTestFileExistSnd@4; new sound files in System\\Enhanced will not load.");
        return;
    }

    g_hookTestFileExist = safetyhook::create_inline(reinterpret_cast<void*>(pTest), TestFileExist_Detour);
    LOG_HOOK(g_hookTestFileExist, "DareFileOverload: _SND_fn_bTestFileExistSnd");
}
