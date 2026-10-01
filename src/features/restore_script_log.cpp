#include "stdafx.h"
#include "restore_script_log.hpp"
#include "common.hpp"
#include "logging.hpp"

#include <spdlog/spdlog.h>
#include <safetyhook.hpp>

namespace
{
    struct FFrame
    {
        void*    vtable;
        void*    Node;
        void*    Object;
        uint8_t* Code;
        void*    Locals;
        int      LineNum;
    };

    struct FString
    {
        wchar_t* Data;
        int      ArrayNum;
        int      ArrayMax;
    };

    struct FName
    {
        int Index;
        int Number;
    };

    // Values from this build's execLog
    constexpr int NAME_ScriptLog = 0x302;
    constexpr uint8_t EX_DebugInfo = 0x42;

    using Step_t = void(__thiscall*)(FFrame* Stack, void* Context, void* Result);
    using Log_t = void(__thiscall*)(void* Device, int Event, const wchar_t* Str);
    using FStringDtor_t = void(__thiscall*)(FString* Str);

    Step_t        pStep = nullptr;
    Log_t         pLog = nullptr;
    FStringDtor_t pFStringDtor = nullptr;
    void**        ppGLog = nullptr;
    int*          pGLogFlags = nullptr;

    safetyhook::InlineHook shExecLog;

    // Retail execLog still parses its parameters, but its debugf output was compiled out
    void __fastcall HookedExecLog(void* /*Self*/, void* /*edx*/, FFrame* Stack, void* /*Result*/)
    {
        FString S{ nullptr, 0, 0 };
        FName   N{ NAME_ScriptLog, 0 };
        int     Flags = 0;

        __try
        {
            // P_GET_STR, P_GET_NAME_OPTX, P_GET_INT_OPTX; must consume exactly what the original does
            pStep(Stack, Stack->Object, &S);
            pStep(Stack, Stack->Object, &N);
            pStep(Stack, Stack->Object, &Flags);

            // P_FINISH
            Stack->Code++;
            if (*Stack->Code == EX_DebugInfo)
                pStep(Stack, Stack->Object, nullptr);

            void* GLog = ppGLog ? *ppGLog : nullptr;
            if (GLog && S.Data)
            {
                const bool show = (Flags == 0) || (pGLogFlags == nullptr) || ((*pGLogFlags & Flags) != 0);
                if (show)
                    pLog(GLog, N.Index, S.Data);
            }
        }
        __finally
        {
            if (S.Data && pFStringDtor)
                pFStringDtor(&S);
        }
    }
}

void RestoreScriptLog::Initialize()
{
    HMODULE core = GetModuleHandleA("Core.dll");
    if (!core)
    {
        spdlog::error("Restore ScriptLog: Core.dll not loaded.");
        return;
    }

    auto execLog = GetProcAddress(core, "?execLog@UObject@@QAEXAAUFFrame@@QAX@Z");
    pStep        = reinterpret_cast<Step_t>(GetProcAddress(core, "?Step@FFrame@@QAEXPAVUObject@@QAX@Z"));
    pLog         = reinterpret_cast<Log_t>(GetProcAddress(core, "?Log@FOutputDevice@@QAEXW4EName@@PBG@Z"));
    pFStringDtor = reinterpret_cast<FStringDtor_t>(GetProcAddress(core, "??1FString@@QAE@XZ"));
    ppGLog       = reinterpret_cast<void**>(GetProcAddress(core, "?GLog@@3PAVFOutputDevice@@A"));
    pGLogFlags   = reinterpret_cast<int*>(GetProcAddress(core, "?GLogFlags@UObject@@0HA"));

    if (!execLog || !pStep || !pLog || !pFStringDtor || !ppGLog)
    {
        spdlog::error("Restore ScriptLog: missing Core export(s) (execLog={}, Step={}, Log={}, ~FString={}, GLog={}); skipping.",
            (void*)execLog, (void*)pStep, (void*)pLog, (void*)pFStringDtor, (void*)ppGLog);
        return;
    }

    shExecLog = safetyhook::create_inline(reinterpret_cast<void*>(execLog), &HookedExecLog);
    if (shExecLog)
        spdlog::info("Restore ScriptLog: UnrealScript Log() output restored.");
    else
        spdlog::error("Restore ScriptLog: failed to hook execLog.");
}
