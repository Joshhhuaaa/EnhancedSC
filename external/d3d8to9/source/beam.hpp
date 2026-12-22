/**
 * Copyright (C) 2015 Patrick Mours. All rights reserved.
 * License: https://github.com/crosire/d3d8to9#license
 */

#pragma once

#include <d3d9.h>

namespace Beam
{
	// Split in two: the engine patches must stay after the specular config in the constructor.
	void Configure();              // SC_BEAM_FIX, SC_BEAM_OCCL
	void ConfigureEnginePatches(); // SC_BEAM_CULLFIX / _MULTI, SC_OMNI_CULLFIX

	// InternalRefs must count exactly what Shutdown releases.
	void  Shutdown();              // ~Direct3DDevice8
	DWORD InternalRefs();          // InternalDeviceRefs
	void  ReleaseDeviceObjects();
	void  OnDeviceCreate();        // state here outlives the device object
	void  OnTextureDestroyed(void *Texture); // drops cache entries keyed on it

	void OnPresent();

	void SetVSIsBeam(bool Is);   // SetVertexShader
	bool VSIsBeam();             // debug.cpp
	void SetMapOnStage2(bool On);// SetTexture: depth texture bound to stage 2

	// Seeds the light view; the authoritative value is read at the pass's first draw.
	void OnCasterPassEnter(const float ViewMatrix[16]);

	// Held only between pass enter and leave, so it never pins a default-pool texture across Reset.
	// Takes over the caller's reference (no AddRef) and releases the previous one; nullptr just releases.
	void SetCasterMap(IDirect3DTexture9 *Tex);
	IDirect3DTexture9 *CasterMap();   // debug.cpp
}
