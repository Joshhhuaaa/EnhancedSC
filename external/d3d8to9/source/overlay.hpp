#pragma once

#include <d3d9.h>
#include <windows.h>

// In-game overlay (EnhancedSC achievements). Dear ImGui and everything it draws
// live in the ASI; the wrapper only forwards the device lifecycle through the
// callbacks EnhancedSC registers via SC_SetOverlayCallbacks. All D3D9 objects the
// ASI creates on our device are reported back through InternalRefs so the
// undead-device accounting in Direct3DDevice8::Release stays exact.
// See .local/notes/achievements.md.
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
