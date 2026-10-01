#pragma once

#include <d3d9.h>
#include <windows.h>

// Depth/shadow stages stay LINEAR: hardware PCF needs plain LINEAR compare taps.
namespace Aniso
{
	// Device create, before anything reads Level().
	void Configure(IDirect3DDevice9 *Device);

	// Device create and after Reset -- both wipe all sampler state.
	void OnDeviceReady(IDirect3DDevice9 *Device);

	// Negative = EnhancedSC has not set a level.
	void OnLiveLevel(IDirect3DDevice9 *Device, long Requested);

	void OnTextureBound(IDirect3DDevice9 *Device, DWORD Stage, bool IsDepthTexture);

	DWORD OnSetMinFilter(DWORD Stage, DWORD Value);
	DWORD OnSetMaxAnisotropy(DWORD Stage, DWORD Value);
	bool  OnGetMinFilter(DWORD Stage, DWORD *Value);
	bool  OnGetMaxAnisotropy(DWORD Stage, DWORD *Value);

	DWORD Level();   // 0 = off
}
