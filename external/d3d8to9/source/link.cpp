/**
 * Copyright (C) 2015 Patrick Mours. All rights reserved.
 * License: https://github.com/crosire/d3d8to9#license
 */

// The EnhancedSC ABI. EnhancedSC resolves these with GetProcAddress, so a foreign wrapper fails
// the resolve and EnhancedSC stands down. Exports only store or read raw values; policy lives on
// the consuming side. Every export must also be listed in res/d3d8.def.

#include "d3d8to9.hpp"
#include "overlay.hpp"

#include <cstring>

volatile long  SCDOFPhase2Active = 0;
volatile float SCDOFFocusDepthByte = -1.0f;
volatile unsigned long long SCDOFLastParamMs = 0;

// Signature frozen for EnhancedSC: FeedbackCoef drove the removed Phase-1 blur and is ignored.
extern "C" void WINAPI SC_SetDOFParams(float FeedbackCoef, int DofActive, float FocusDepthByte)
{
	UNREFERENCED_PARAMETER(FeedbackCoef);
	SCDOFPhase2Active = DofActive;
	SCDOFFocusDepthByte = FocusDepthByte;
	SCDOFLastParamMs = GetTickCount64();
}

// World-space sniper focus target, transformed to camera Z by dof.cpp when DofActive bit 2 is set.
volatile float SCDOFFocusWorld[3] = { 0.0f, 0.0f, 0.0f };

extern "C" void WINAPI SC_SetDOFFocusWorld(float X, float Y, float Z)
{
	SCDOFFocusWorld[0] = X;
	SCDOFFocusWorld[1] = Y;
	SCDOFFocusWorld[2] = Z;
}

// EchelonGameInfo.bEssentialsNightVision: non-zero binds the Essentials-tinted NV composite.
volatile long SCNVGreenActive = 0;

extern "C" void WINAPI SC_SetNightVisionGreen(int Active)
{
	SCNVGreenActive = (Active != 0) ? 1 : 0;
}

// -1 = EnhancedSC has not spoken: keep the sc_wrapper.ini / env seed.
volatile long SCVideoAnisoLevel = -1; // requested multiplier: 0/1 = off, 2..16
volatile long SCVideoSMAAMode   = -1; // 0 = off, 1 = on

// -1 = EnhancedSC has not spoken: leave the engine's present interval alone.
volatile long SCVideoVSyncMode = -1;

// Set by Display::ApplyVSyncOverride at each CreateDevice/Reset; -1 = nothing baked yet.
volatile long SCVSyncBakedMode = -1;

// GameInfo bEnableVSync address and mask, read live: Enhanced.ini is only flushed at exit.
volatile uintptr_t     SCVSyncSrcAddr = 0;
volatile unsigned long SCVSyncSrcMask = 0;

// GameInfo DisplayMode byte address (0 = fullscreen, 1 = windowed, 2 = borderless); 0 = unset.
volatile uintptr_t SCDisplayModeSrcAddr = 0;

// Set at each successful CreateDevice/Reset; -1 = nothing baked yet.
volatile long SCDisplayModeBakedMode = -1;

// Called only on change; the device clamps/gates the values at read time.
extern "C" void WINAPI SC_SetVideoParams(int AnisoMultiplier, int SmaaEnabled)
{
	SCVideoAnisoLevel = AnisoMultiplier;
	SCVideoSMAAMode   = (SmaaEnabled != 0) ? 1 : 0;
}

// 0 = off, 1 = on, 2 = half. Applied at the next CreateDevice/Reset the game drives: D3DDrv caches
// its backbuffer/depth-stencil across SetRes, so a wrapper-initiated Reset crashes it.
extern "C" void WINAPI SC_SetVSync(int Mode)
{
	SCVideoVSyncMode   = Mode;
}

// nullptr clears it (GameInfo teardown).
extern "C" void WINAPI SC_SetVSyncSource(const void *Addr, unsigned int Mask)
{
	SCVSyncSrcAddr = reinterpret_cast<uintptr_t>(Addr);
	SCVSyncSrcMask = Mask;
}

// Lets the WidescreenFix SetRes hook pass a same-resolution SetRes while a VSync change is pending.
extern "C" int WINAPI SC_VSyncResetPending()
{
	return (Display::VSyncMode() != SCVSyncBakedMode) ? 1 : 0;
}

extern "C" void WINAPI SC_SetDisplayModeSource(const void *Addr)
{
	SCDisplayModeSrcAddr = reinterpret_cast<uintptr_t>(Addr);
}

// Live GameInfo byte, else the Enhanced.ini value (boot into borderless), else -1.
extern "C" int WINAPI SC_GetDisplayMode()
{
	return static_cast<int>(Display::Mode());
}

// Lets the WidescreenFix SetRes de-dupe pass a mode-only change (640 fullscreen -> 640 borderless).
extern "C" int WINAPI SC_DisplayModeResetPending()
{
	return (Display::Mode() != SCDisplayModeBakedMode) ? 1 : 0;
}

// The device forwards Present and the Reset/destroy lifecycle to it; nullptr unregisters.
extern "C" void WINAPI SC_SetOverlayCallbacks(const SCOverlayCallbacks *Callbacks)
{
	Overlay::Set(Callbacks);
}

// Build tag to tell builds apart in logs: FNV-1a over __DATE__ __TIME__.
static unsigned int SC_BuildDateHash()
{
	const char *S = __DATE__ " " __TIME__;
	unsigned int H = 2166136261u;
	for (; *S; ++S) { H ^= static_cast<unsigned char>(*S); H *= 16777619u; }
	return H;
}

extern "C" int WINAPI SC_GetWrapperInfo(SCWrapperInfo *Out)
{
	if (Out == nullptr)
		return 0;

	// Never write past a caller built against an older, smaller struct.
	const unsigned int CallerSize = Out->StructSize;

	SCWrapperInfo Info = {};
	Info.StructSize   = sizeof(SCWrapperInfo);
	Info.Magic        = SC_WRAPPER_MAGIC;
	Info.AbiVersion   = SC_WRAPPER_ABI_VERSION;
	Info.FeatureFlags = SC_FEAT_DOF | SC_FEAT_VIDEO_PARAMS | SC_FEAT_VSYNC | SC_FEAT_DISPLAYMODE | SC_FEAT_NVGREEN | SC_FEAT_OVERLAY;
	Info.BuildDateHash = SC_BuildDateHash();
	lstrcpynA(Info.Name, "EnhancedSC-d3d8to9", sizeof(Info.Name));

	unsigned int N = sizeof(SCWrapperInfo);
	if (CallerSize != 0 && CallerSize < N)
		N = CallerSize;
	memcpy(Out, &Info, N);
	return 1;
}
