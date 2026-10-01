#pragma once

#include <d3d9.h>
#include <windows.h>

// SMAA 1x at Present, ported from GTA IV FusionFix. The scene copy, vertex declaration
// and state block are shared with DOF and live in postfx.cpp.
namespace Smaa
{
	void Configure();                 // SC_SMAA at device create
	void Disable();                   // editor host: no game-presentation FX
	int  Mode();
	bool Want();                      // armed and not permanently failed
	void OnLiveMode(long Requested);  // negative = EnhancedSC silent

	// Called in order from PostFX::EnsureResources; any early-out aborts the pool build.
	bool NeedsCompile();
	void MarkInitFailed();            // a precondition shared with DOF failed
	bool EnsureShaders(IDirect3DDevice9 *Device);  // false => caller drops the whole pool
	bool EnsureLookups(IDirect3DDevice9 *Device);
	bool EnsureTargets(IDirect3DDevice9 *Device, UINT Width, UINT Height);
	void LogReadyOnce(UINT Width, UINT Height);

	// PostFX::ApplyPresent hooks.
	bool Ready();
	bool AcquireTargets(IDirect3DSurface9 *&Edges, IDirect3DSurface9 *&Blend);
	void ApplyPasses(IDirect3DDevice9 *Device, IDirect3DSurface9 *BackBuffer,
		IDirect3DSurface9 *SceneSurf, IDirect3DTexture9 *SceneCopy,
		IDirect3DSurface9 *EdgesSurf, IDirect3DSurface9 *BlendSurf, UINT Width, UINT Height);

	DWORD InternalDeviceRefs();
	void OnDeviceLost();              // the edges/blend targets are DEFAULT-pool
	void Shutdown();
}
