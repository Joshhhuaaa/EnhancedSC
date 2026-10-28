#pragma once

#include <d3d9.h>

// Xbox pyramid bloom (SC_BLOOM): per-channel bright-pass, four-level blur, additive before the HUD.
namespace Bloom
{
	void Configure();
	void DisableForEditorHost();

	// At dof.cpp's pre-HUD mid-frame point, ahead of the DOF composite. WorldRect = x0, y0, x1, y1 (x1 == 0: none).
	void OnMidFrame(IDirect3DDevice9 *Device, const UINT *WorldRect);
	void OnPresentFrameReset();

	void  OnDeviceLost();   // DEFAULT-pool teardown (pre-Reset / windowed resize)
	void  Shutdown();
	DWORD InternalDeviceRefs();
}
