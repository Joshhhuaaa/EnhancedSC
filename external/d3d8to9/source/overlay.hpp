#pragma once

#include <d3d9.h>
#include <windows.h>

// Device lifecycle callbacks for the ASI's ImGui overlay.
struct SCOverlayCallbacks
{
	unsigned int StructSize;
	void  (WINAPI *OnPresent)(IDirect3DDevice9 *Device);      // after post-FX, before the real Present
	void  (WINAPI *OnDeviceLost)();                             // before ProxyInterface->Reset
	void  (WINAPI *OnDeviceReady)(IDirect3DDevice9 *Device);   // after a successful Reset
	void  (WINAPI *OnDeviceDestroy)();                          // the game's final Release: drop every device object
	DWORD (WINAPI *InternalRefs)();                             // D3D9 refs the ASI currently holds on the device
	// APPEND-ONLY (guard new fields with StructSize).
};

namespace Overlay
{
	void Set(const SCOverlayCallbacks *Callbacks); // SC_SetOverlayCallbacks; nullptr unregisters

	void OnPresent(IDirect3DDevice9 *Device);
	void OnDeviceLost();
	void OnDeviceReady(IDirect3DDevice9 *Device);
	void OnDeviceDestroy();
	DWORD InternalRefs();
}
