/**
 * Copyright (C) 2015 Patrick Mours. All rights reserved.
 * License: https://github.com/crosire/d3d8to9#license
 */

#pragma once

#include <d3d9.h>

// Present-time post-FX sequencer and the resource pool shared by SMAA and DOF.
namespace PostFX
{
	void ApplyPresent(IDirect3DDevice9 *Device);

	// Accumulation fix: put the FX-free frame back before the next frame's first backbuffer work.
	void RestorePreFXBackBuffer(IDirect3DDevice9 *Device);

	// false => skip this frame's post-FX.
	bool EnsureResources(IDirect3DDevice9 *Device, UINT Width, UINT Height, D3DFORMAT BackBufferFormat);

	// Assumes StateBlock()->Capture() has run.
	void ApplyInvariantState(IDirect3DDevice9 *Device, UINT Width, UINT Height);

	void  OnDeviceLost();        // DEFAULT-pool teardown (pre-Reset / windowed resize)
	void  Shutdown();            // + the vertex declaration and every feature's own set
	DWORD InternalDeviceRefs();

	// Used by the dof.cpp / bloom.cpp mid-frame applications.
	IDirect3DStateBlock9        *StateBlock();
	IDirect3DVertexDeclaration9 *QuadDecl();
	IDirect3DTexture9           *SceneCopy();   // free between Presents

	// Post-FX runs only on freshly drawn frames: re-applying an additive pass to a
	// re-presented frame (loading screens, idle menus) would compound it.
	bool FrameDirty();
	void MarkFrameDirty();
	void ClearFrameDirty();
}
