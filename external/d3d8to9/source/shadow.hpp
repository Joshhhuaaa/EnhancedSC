/**
 * Copyright (C) 2015 Patrick Mours. All rights reserved.
 * License: https://github.com/crosire/d3d8to9#license
 */

#pragma once

#include <d3d9.h>
#include <iosfwd>
#include <string>

// Called directly from upstream D3D methods, so not file-static.
unsigned char ClassifyShadowPS(const std::string &Source);
DWORD MakeForcedShadowTTFF(DWORD Stage, DWORD GameValue);

// Global so d3d8to9.hpp can size GameTexMatrix with SHADOW_ADDR_STAGES.
constexpr DWORD SHADOW_FORCED_STAGES = 2;   // stages 0 (shadow map) and 1 (light cookie)
constexpr DWORD SHADOW_ADDR_STAGES   = 3;   // stages 0 (shadow map), 1 (cookie), 2 (attenuation)

namespace Shadow
{
	// Must run before any accessor below is read.
	void Configure();

	void LogConfig(std::ostream &Log, bool IsEditorHost);

	void SetMapDesc(DWORD BitCount, DWORD Width, DWORD Height);

	int   AddressMode();
	float SlopeBias();
	float BiasConst();
	float SlopeBiasBSP();
	bool  UseINTZ();
	float ZScaleOverride();
	DWORD MapBits();
	float EffectiveUnbias();

	bool MapBound();
	void SetMapBound(bool Bound);

	// True = the game's write was recorded for restore and swallowed.
	bool OnSetSamplerAddress(DWORD Stage, DWORD Type, DWORD Value);

	// May rewrite Value to force projective sampling; true = swallow the write.
	bool OnSetTextureTransformFlags(DWORD Stage, DWORD &Value);

	// Reports the game's value, hiding the forced flag; true = handled.
	bool OnGetTextureTransformFlags(DWORD Stage, DWORD *pValue);

	DWORD GameTTFF(DWORD Stage);

	// InternalRefs must count exactly what Shutdown releases, or the game-visible refcount drifts.
	void  Shutdown();
	DWORD InternalRefs();
	void  ReleaseDeviceObjects(IDirect3DDevice9 *Device);
	void  OnDeviceCreate();        // state here outlives the device object

	bool PSOverrideActive();
	void SetPSOverrideActive(bool Active);

	// Only non-None kinds are stored, so ShadowPS_None means "not one of ours".
	void OnPSCreated(DWORD Handle, unsigned char Kind);
	void OnPSDeleted(DWORD Handle);
	unsigned char PSKind(DWORD Handle);

	// True while the game renders into the shadow map.
	bool InCasterPass();
	void SetInCasterPass(bool In);

	// One caster pass per shadow light, in frame order; reset each Present.
	int  LightPassIndex();
	void BeginCasterPass();
	// The driver may apply the next light's clear to the shared INTZ map before batched receive draws
	// that still sample it (lit 16x16 screen tiles in shadow), so a flush preserves the ordering.
	void FlushBeforeCasterPass(IDirect3DDevice9 *Device);
	void ResetLightPassIndex();
}
