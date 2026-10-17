#pragma once

#include <d3d9.h>

// Xbox pyramid bloom (SC_BLOOM): per-channel bright-pass, four-level blur, additive before the HUD.
namespace Bloom
{
	void Configure();
	void DisableForEditorHost();

	// At dof.cpp's pre-HUD mid-frame point, ahead of the DOF composite.
	void OnMidFrame(IDirect3DDevice9 *Device);
	void OnPresentFrameReset();

	void  OnDeviceLost();   // DEFAULT-pool teardown (pre-Reset / windowed resize)
	void  Shutdown();
	DWORD InternalDeviceRefs();
}
