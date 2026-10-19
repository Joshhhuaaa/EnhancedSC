#include "stdafx.h"
#include "background_audio.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

#include <mmreg.h>
#include <dsound.h>

// System DirectSound mutes buffers without DSBCAPS_GLOBALFOCUS while another app has focus, DSOAL never does.
// Forcing it gives both the same background behavior and leaves focus muting to FocusLoss.

namespace
{
    using DirectSoundCreate8Fn = HRESULT(WINAPI*)(LPCGUID, LPDIRECTSOUND8*, LPUNKNOWN);
    using CreateSoundBufferFn  = HRESULT(STDMETHODCALLTYPE*)(IDirectSound8*, LPCDSBUFFERDESC, LPDIRECTSOUNDBUFFER*, LPUNKNOWN);

    DirectSoundCreate8Fn g_origDirectSoundCreate8    = nullptr;
    DirectSoundCreate8Fn g_origEAXDirectSoundCreate8 = nullptr;
    CreateSoundBufferFn  g_origCreateSoundBuffer     = nullptr;
    void**               g_patchedVtable             = nullptr;

    HRESULT STDMETHODCALLTYPE CreateSoundBuffer_Hook(IDirectSound8* self, LPCDSBUFFERDESC desc, LPDIRECTSOUNDBUFFER* buffer, LPUNKNOWN outer)
    {
        if (desc == nullptr || (desc->dwFlags & DSBCAPS_PRIMARYBUFFER) != 0)
            return g_origCreateSoundBuffer(self, desc, buffer, outer);

        // dwSize may be the shorter DirectX 7 layout, so only that much is read and passed on
        DSBUFFERDESC copy = {};
        memcpy(&copy, desc, std::min<size_t>(desc->dwSize, sizeof(copy)));
        copy.dwFlags = (copy.dwFlags & ~DSBCAPS_STICKYFOCUS) | DSBCAPS_GLOBALFOCUS;
        return g_origCreateSoundBuffer(self, &copy, buffer, outer);
    }

    void PatchDevice(LPDIRECTSOUND8 device)
    {
        void** vtable = *reinterpret_cast<void***>(device);
        if (vtable == g_patchedVtable)
            return;
        if (g_patchedVtable != nullptr)
        {
            spdlog::warn("[BackgroundAudio] second DirectSound vtable not patched, its buffers keep focus muting");
            return;
        }

        g_origCreateSoundBuffer = reinterpret_cast<CreateSoundBufferFn>(vtable[3]); // IDirectSound8::CreateSoundBuffer
        Memory::Write<void*>(reinterpret_cast<uintptr_t>(&vtable[3]), reinterpret_cast<void*>(&CreateSoundBuffer_Hook));
        g_patchedVtable = vtable;
        spdlog::info("[BackgroundAudio] CreateSoundBuffer patched, buffers use global focus");
    }

    HRESULT WINAPI DirectSoundCreate8_Hook(LPCGUID guid, LPDIRECTSOUND8* device, LPUNKNOWN outer)
    {
        const HRESULT hr = g_origDirectSoundCreate8(guid, device, outer);
        if (SUCCEEDED(hr) && device != nullptr && *device != nullptr)
            PatchDevice(*device);
        return hr;
    }

    HRESULT WINAPI EAXDirectSoundCreate8_Hook(LPCGUID guid, LPDIRECTSOUND8* device, LPUNKNOWN outer)
    {
        const HRESULT hr = g_origEAXDirectSoundCreate8(guid, device, outer);
        if (SUCCEEDED(hr) && device != nullptr && *device != nullptr)
            PatchDevice(*device);
        return hr;
    }
}

void BackgroundAudio::InitSNDHooks()
{
    HMODULE snd    = g_GameDLLs.SNDDSound3DDLL_VBR;
    HMODULE dsound = GetModuleHandleA("dsound.dll");
    HMODULE eax    = GetModuleHandleA("eax.dll");
    if (snd == nullptr)
        return;

    // Both are imported by ordinal, so the IAT slots are found by the resolved address
    if (dsound != nullptr)
        g_origDirectSoundCreate8 = reinterpret_cast<DirectSoundCreate8Fn>(GetProcAddress(dsound, "DirectSoundCreate8"));
    if (eax != nullptr)
        g_origEAXDirectSoundCreate8 = reinterpret_cast<DirectSoundCreate8Fn>(GetProcAddress(eax, "EAXDirectSoundCreate8"));

    const bool plain = g_origDirectSoundCreate8 != nullptr &&
                       Memory::HookIAT(snd, "DSOUND.dll", reinterpret_cast<void*>(g_origDirectSoundCreate8), reinterpret_cast<void*>(&DirectSoundCreate8_Hook));
    const bool withEAX = g_origEAXDirectSoundCreate8 != nullptr &&
                         Memory::HookIAT(snd, "EAX.DLL", reinterpret_cast<void*>(g_origEAXDirectSoundCreate8), reinterpret_cast<void*>(&EAXDirectSoundCreate8_Hook));

    spdlog::log((plain || withEAX) ? spdlog::level::info : spdlog::level::warn,
        "[BackgroundAudio] SND device creation hooked: DirectSoundCreate8={} EAXDirectSoundCreate8={}",
        plain ? "hooked" : "FAILED", withEAX ? "hooked" : "FAILED");
}
