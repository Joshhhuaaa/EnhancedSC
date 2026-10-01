#pragma once

#include "stdafx.h"

struct IDirect3DDevice9;

// Byte-identical mirror of d3d8to9/source/d3d8to9.hpp. Append only; bump the ABI version on breaking changes.
#define SC_WRAPPER_MAGIC        0x53434439u   // 'SCD9'
#define SC_WRAPPER_ABI_VERSION  1u

#define SC_FEAT_DOF           (1u << 0)       // SC_SetDOFParams present
#define SC_FEAT_VIDEO_PARAMS  (1u << 1)       // SC_SetVideoParams present
#define SC_FEAT_VSYNC         (1u << 2)       // SC_SetVSync present
#define SC_FEAT_DISPLAYMODE   (1u << 3)       // SC_DisplayModeResetPending present
#define SC_FEAT_NVGREEN       (1u << 4)       // SC_SetNightVisionGreen present
#define SC_FEAT_OVERLAY       (1u << 5)       // SC_SetOverlayCallbacks present

struct SCWrapperInfo
{
    unsigned int StructSize;
    unsigned int Magic;
    unsigned int AbiVersion;
    unsigned int FeatureFlags;
    unsigned int BuildDateHash;
    char         Name[32];
    // APPEND-ONLY (guard new fields with StructSize/AbiVersion).
};

// Mirror of d3d8to9/source/overlay.hpp
struct SCOverlayCallbacks
{
    unsigned int StructSize;
    void  (WINAPI* OnPresent)(IDirect3DDevice9* Device);      // after post-FX, before the real Present
    void  (WINAPI* OnDeviceLost)();
    void  (WINAPI* OnDeviceReady)(IDirect3DDevice9* Device);
    void  (WINAPI* OnDeviceDestroy)();                          // the game's final Release
    DWORD (WINAPI* InternalRefs)();                             // D3D9 refs the ASI holds on the device
    // APPEND-ONLY (guard new fields with StructSize).
};

namespace WrapperLink
{
    // Returns false until d3d8.dll loads, so it can be retried each frame
    bool Verify();
    bool IsPresent();
    bool HasFeature(unsigned int featureFlag);

    // Valid once IsPresent()
    unsigned int AbiVersion();
    unsigned int FeatureFlags();
    const char*  Name();

    // Gated on Verify() so a foreign d3d8.dll's same-named export is never called
    void* GetProc(const char* exportName);
}
