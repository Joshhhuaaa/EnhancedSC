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
    using PlayFn               = HRESULT(STDMETHODCALLTYPE*)(IDirectSoundBuffer*, DWORD, DWORD, DWORD);

    DirectSoundCreate8Fn g_origDirectSoundCreate8    = nullptr;
    DirectSoundCreate8Fn g_origEAXDirectSoundCreate8 = nullptr;
    CreateSoundBufferFn  g_origCreateSoundBuffer     = nullptr;
    PlayFn               g_origPlay                  = nullptr;
    void**               g_patchedVtable             = nullptr;

    // System DirectSound can restart a stopped buffer (SND's pause/resume around saves and focus loss) without
    // its volume, so it plays silent. A static emitter never sets a different volume, so a real change is forced.
    HRESULT STDMETHODCALLTYPE Play_Hook(IDirectSoundBuffer* self, DWORD reserved, DWORD priority, DWORD flags)
    {
        const HRESULT hr = g_origPlay(self, reserved, priority, flags);
        LONG volume = 0;
        if (SUCCEEDED(hr) && SUCCEEDED(self->GetVolume(&volume)))
        {
            self->SetVolume(volume > DSBVOLUME_MIN ? volume - 1 : volume + 1);
            self->SetVolume(volume);
        }
        return hr;
    }

    HRESULT STDMETHODCALLTYPE CreateSoundBuffer_Hook(IDirectSound8* self, LPCDSBUFFERDESC desc, LPDIRECTSOUNDBUFFER* buffer, LPUNKNOWN outer)
    {
        if (desc == nullptr || (desc->dwFlags & DSBCAPS_PRIMARYBUFFER) != 0)
            return g_origCreateSoundBuffer(self, desc, buffer, outer);

        // dwSize may be the shorter DirectX 7 layout, so only that much is read and passed on
        DSBUFFERDESC copy = {};
        memcpy(&copy, desc, std::min<size_t>(desc->dwSize, sizeof(copy)));
        copy.dwFlags = (copy.dwFlags & ~DSBCAPS_STICKYFOCUS) | DSBCAPS_GLOBALFOCUS;
        const HRESULT hr = g_origCreateSoundBuffer(self, &copy, buffer, outer);

        if (SUCCEEDED(hr) && g_origPlay == nullptr && buffer != nullptr && *buffer != nullptr)
        {
            void** vtable = *reinterpret_cast<void***>(*buffer);
            g_origPlay = reinterpret_cast<PlayFn>(vtable[12]); // IDirectSoundBuffer::Play
            Memory::Write<void*>(reinterpret_cast<uintptr_t>(&vtable[12]), reinterpret_cast<void*>(&Play_Hook));
            spdlog::info("[BackgroundAudio] Play patched, restarted buffers reapply their volume");
        }
        return hr;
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
