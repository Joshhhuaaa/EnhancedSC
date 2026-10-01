#include "stdafx.h"
#include "local_directsound.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

#include <objbase.h>

// eax.dll makes the DirectSound device through COM, which always loads system32's dsound, so a
// dsound.dll beside the exe would never be used and the game's audio would run on a second
// native DirectSound session. Its CoCreateInstance import is sent to the loaded dsound.dll's
// own class factory instead.

namespace
{
    constexpr GUID kClsidDirectSound  = { 0x47d4d946, 0x62e8, 0x11cf, { 0x93, 0xbc, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };
    constexpr GUID kClsidDirectSound8 = { 0x3901cc3f, 0x84b5, 0x4fa4, { 0xba, 0x35, 0xaa, 0x81, 0x72, 0xb8, 0xa0, 0x9b } };

    using CoCreateInstanceFn = HRESULT(WINAPI*)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID*);
    CoCreateInstanceFn g_CoCreateInstance = nullptr;

    HRESULT WINAPI CoCreateInstance_Hook(REFCLSID clsid, LPUNKNOWN outer, DWORD context, REFIID iid, LPVOID* out)
    {
        if (clsid == kClsidDirectSound || clsid == kClsidDirectSound8)
        {
            HMODULE dsound = GetModuleHandleW(L"dsound.dll");

            // Ultimate ASI Loader can also be dsound.dll, and forwards DllGetClassObject to system32
            auto getClassObject = (dsound != nullptr && GetProcAddress(dsound, "IsUltimateASILoader") == nullptr)
                ? reinterpret_cast<LPFNGETCLASSOBJECT>(GetProcAddress(dsound, "DllGetClassObject"))
                : nullptr;

            IClassFactory* factory = nullptr;
            if (getClassObject != nullptr && SUCCEEDED(getClassObject(clsid, IID_IClassFactory, reinterpret_cast<LPVOID*>(&factory))))
            {
                const HRESULT hr = factory->CreateInstance(outer, iid, out);
                factory->Release();
                return hr;
            }
        }

        return g_CoCreateInstance(clsid, outer, context, iid, out);
    }
}

void LocalDirectSound::InitEaxHooks()
{
    if (g_GameDLLs.eax == nullptr)
        return;

    // Chained rather than replaced, in case Ultimate ASI Loader or another mod already hooks the import
    g_CoCreateInstance = reinterpret_cast<CoCreateInstanceFn>(Memory::ReadIAT(g_GameDLLs.eax, "OLE32.DLL", "CoCreateInstance"));
    if (g_CoCreateInstance == nullptr
        || !Memory::WriteIAT(g_GameDLLs.eax, "OLE32.DLL", "CoCreateInstance", reinterpret_cast<void*>(&CoCreateInstance_Hook)))
    {
        spdlog::error("[LocalDirectSound] CoCreateInstance import not found in eax.dll, not installed");
        return;
    }

    wchar_t path[MAX_PATH]{};
    if (HMODULE dsound = GetModuleHandleW(L"dsound.dll"))
        GetModuleFileNameW(dsound, path, MAX_PATH);

    spdlog::info("[LocalDirectSound] EAX DirectSound creation redirected, dsound.dll is {}", std::filesystem::path(path).string());
}
