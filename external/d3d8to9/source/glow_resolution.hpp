#pragma once

#include <d3d9.h>
#include <windows.h>

// Rebuilds the EGlow chain (256 -> 32 plus their sum) on a finer grid that follows the screen width.
namespace GlowResolution
{
	// EnhancedSC sets these around GlowPostProcessing and NightVisionPostProcessing; nullptrs clear them.
	void SetChain(IDirect3DTexture9 *Source, IDirect3DTexture9 *Sum, bool NightVision);

	// Swaps the stock sum for the finer one when the game binds it for the screen composite.
	IDirect3DBaseTexture9 *OnBind(IDirect3DDevice9 *Device, DWORD Stage, IDirect3DBaseTexture9 *Texture);

	void OnDeviceLost(); // the chain is DEFAULT-pool
	DWORD InternalRefs(); // InternalDeviceRefs
	void Shutdown();
}
