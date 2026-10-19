#pragma once

#include <d3d9.h>
#include <windows.h>

// Swaps the night vision composite for a twin with the combiner clamp restored, with an optional green tint matching Splinter Cell Essentials.
namespace NightVision
{
	bool IsCompositeShader(const DWORD *pFunction);

	void OnCompositeCreated(IDirect3DDevice9 *Device, DWORD StockHandle);

	IDirect3DPixelShader9 *OnBind(DWORD Handle, IDirect3DPixelShader9 *Stock);

	// The twin dies with its stock shader.
	void OnShaderDeleted(DWORD Handle);

	DWORD InternalRefs(); // InternalDeviceRefs
	void Shutdown();
}
