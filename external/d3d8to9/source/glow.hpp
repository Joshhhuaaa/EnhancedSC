#pragma once

#include <d3d9.h>
#include <windows.h>

// Fixes the glow "sprinkle": the game's extraction point-samples a backbuffer-sized
// snapshot into a 256x256 RT and binarizes it (Xbox fed it 640x480, quincunx-averaged).
namespace Glow
{
	void Configure();   // SC_GLOW_PREFILTER / _GAIN / _BIAS / _SOFTCND

	bool IsExtractShader(const DWORD *pFunction);

	void OnExtractCreated(IDirect3DDevice9 *Device, DWORD Handle, const DWORD *pFunction);

	IDirect3DPixelShader9 *OnBind(DWORD Handle, IDirect3DPixelShader9 *Stock);

	// Call only after the proxy bind succeeded.
	void OnBound(DWORD Handle);

	void OnShaderDeleted(DWORD Handle);

	bool OnBeginDraw(IDirect3DDevice9 *Device, D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex,
		UINT PrimitiveCount, bool Indexed, IDirect3DBaseTexture9 *&SavedTex, IDirect3DPixelShader9 *&SavedPS);
	void OnEndDraw(IDirect3DDevice9 *Device, IDirect3DBaseTexture9 *SavedTex, IDirect3DPixelShader9 *SavedPS);

	void OnDeviceLost(); // the halving chain is DEFAULT-pool
	DWORD InternalRefs(); // InternalDeviceRefs
	void Shutdown();
}
