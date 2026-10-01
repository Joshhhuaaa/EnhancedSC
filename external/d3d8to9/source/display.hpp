#pragma once

#include <d3d9.h>
#include <windows.h>

// Live values are read SEH-guarded from EchelonGameInfo addresses EnhancedSC pushes;
// Enhanced.ini is only the boot-time fallback (the game flushes it at exit).
namespace Display
{
	// UnrealEd's device window is a viewport pane and must never be restyled.
	bool IsEditorHost();

	// 0 = fullscreen, 1 = windowed, 2 = borderless, -1 = unknown.
	long Mode();

	// -1 = nothing configured, leave the engine's own behaviour alone.
	long VSyncMode();

	// Call after ConvertPresentParameters, at both CreateDevice and Reset.
	void ApplyVSyncOverride(D3DPRESENT_PARAMETERS &PresentParams);

	// Must run after Reset succeeds: D3D9 restores the pre-fullscreen style during Reset.
	// Sub-native backbuffers are left alone; resizing under them crashes D3DDrv.
	void ApplyBorderlessWindowFix(HWND hwnd, unsigned int BackBufferWidth, unsigned int BackBufferHeight);

	// The mod and engine restyle the window after Reset, so Present re-asserts for ~90 frames.
	void ArmBorderlessRecheck(HWND Hwnd, unsigned int W, unsigned int H);
	void DisarmBorderlessRecheck();
	void OnPresentRecheck();
}
