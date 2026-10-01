#include "overlay.hpp"

#include <cstring>

namespace
{
	SCOverlayCallbacks Callbacks = {};
	bool Registered = false;
}

void Overlay::Set(const SCOverlayCallbacks *In)
{
	Registered = false;
	std::memset(&Callbacks, 0, sizeof(Callbacks));

	if (In == nullptr || In->StructSize < sizeof(SCOverlayCallbacks))
		return;

	std::memcpy(&Callbacks, In, sizeof(Callbacks));
	Registered = Callbacks.OnPresent != nullptr && Callbacks.OnDeviceLost != nullptr &&
		Callbacks.OnDeviceReady != nullptr && Callbacks.OnDeviceDestroy != nullptr &&
		Callbacks.InternalRefs != nullptr;
}

void Overlay::OnPresent(IDirect3DDevice9 *Device)
{
	if (Registered)
		Callbacks.OnPresent(Device);
}

void Overlay::OnDeviceLost()
{
	if (Registered)
		Callbacks.OnDeviceLost();
}

void Overlay::OnDeviceReady(IDirect3DDevice9 *Device)
{
	if (Registered)
		Callbacks.OnDeviceReady(Device);
}

void Overlay::OnDeviceDestroy()
{
	if (Registered)
		Callbacks.OnDeviceDestroy();
}

DWORD Overlay::InternalRefs()
{
	return Registered ? Callbacks.InternalRefs() : 0;
}
