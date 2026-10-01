#include "aniso.hpp"
#include "settings.hpp"

#include <cstdlib>

namespace
{
	constexpr DWORD Stages = 8;

	DWORD ForcedLevel = 0;   // 0 = off, else the clamped multiplier
	DWORD CapsMax = 1;    // device MaxAnisotropy, captured once at create

	DWORD GameMinFilter[Stages] = {};       // last MINFILTER the game asked for
	DWORD GameMaxAnisotropy[Stages] = {};   // last MAXANISOTROPY the game asked for
	bool  DepthTexOnStage[Stages] = {};

	// Only ever upgrade LINEAR: POINT is an intentional look, and depth/shadow
	// stages need plain LINEAR for the hardware PCF compare taps.
	DWORD EffectiveMinFilter(DWORD Stage, DWORD GameValue)
	{
		if (ForcedLevel > 1 && Stage < Stages && GameValue == D3DTEXF_LINEAR && !DepthTexOnStage[Stage])
			return D3DTEXF_ANISOTROPIC;
		return GameValue;
	}
}

DWORD Aniso::Level()
{
	return ForcedLevel;
}

void Aniso::Configure(IDirect3DDevice9 *Device)
{
	// A Reset cannot change the cap, so query it once.
	D3DCAPS9 Caps = {};
	if (SUCCEEDED(Device->GetDeviceCaps(&Caps)) &&
		(Caps.TextureFilterCaps & D3DPTFILTERCAPS_MINFANISOTROPIC) != 0 && Caps.MaxAnisotropy > 1)
		CapsMax = Caps.MaxAnisotropy;

	// Dev fallback; EnhancedSC's live value overrides it via OnLiveLevel.
	if (const char *Val = Settings::Get("SC_ANISO"))
	{
		const int Requested = std::atoi(Val);
		if (Requested >= 2 && CapsMax > 1)
			ForcedLevel = static_cast<DWORD>(Requested) > CapsMax ? CapsMax : static_cast<DWORD>(Requested);
	}
}

void Aniso::OnDeviceReady(IDirect3DDevice9 *Device)
{
	for (DWORD Stage = 0; Stage < Stages; ++Stage)
	{
		GameMinFilter[Stage] = D3DTEXF_POINT; // D3D8 MINFILTER default
		GameMaxAnisotropy[Stage] = 1;         // D3D8 MAXANISOTROPY default
		DepthTexOnStage[Stage] = false;
	}

	if (ForcedLevel <= 1)
		return;

	for (DWORD Stage = 0; Stage < Stages; ++Stage)
		Device->SetSamplerState(Stage, D3DSAMP_MAXANISOTROPY, ForcedLevel);
}

void Aniso::OnLiveLevel(IDirect3DDevice9 *Device, long Requested)
{
	if (Requested < 0)
		return;

	DWORD Want = (Requested <= 1) ? 0 : static_cast<DWORD>(Requested);
	if (Want > CapsMax)
		Want = CapsMax;
	const DWORD NewLevel = (Want > 1) ? Want : 0;
	if (NewLevel == ForcedLevel)
		return;

	ForcedLevel = NewLevel;
	for (DWORD Stage = 0; Stage < Stages; ++Stage)
		Device->SetSamplerState(Stage, D3DSAMP_MAXANISOTROPY, ForcedLevel > 1 ? ForcedLevel : 1);

	// The live level arrives after the game set its filters, so upgrade stages already LINEAR.
	if (ForcedLevel <= 1)
		return;

	for (DWORD Stage = 0; Stage < Stages; ++Stage)
	{
		if (DepthTexOnStage[Stage])
			continue;
		DWORD Cur = D3DTEXF_POINT;
		Device->GetSamplerState(Stage, D3DSAMP_MINFILTER, &Cur);
		if (Cur == D3DTEXF_LINEAR)
		{
			GameMinFilter[Stage] = D3DTEXF_LINEAR;
			Device->SetSamplerState(Stage, D3DSAMP_MINFILTER, D3DTEXF_ANISOTROPIC);
		}
	}
}

// The game may set the filter before binding the texture, so re-apply the
// effective filter whenever a stage's depth-texture status flips.
void Aniso::OnTextureBound(IDirect3DDevice9 *Device, DWORD Stage, bool IsDepthTexture)
{
	if (ForcedLevel > 1 && Stage < Stages && DepthTexOnStage[Stage] != IsDepthTexture)
	{
		DepthTexOnStage[Stage] = IsDepthTexture;
		Device->SetSamplerState(Stage, D3DSAMP_MINFILTER, EffectiveMinFilter(Stage, GameMinFilter[Stage]));
	}
}

DWORD Aniso::OnSetMinFilter(DWORD Stage, DWORD Value)
{
	if (ForcedLevel > 1 && Stage < Stages)
	{
		GameMinFilter[Stage] = Value;
		return EffectiveMinFilter(Stage, Value);
	}
	return Value;
}

// Never let the game lower the forced level.
DWORD Aniso::OnSetMaxAnisotropy(DWORD Stage, DWORD Value)
{
	if (ForcedLevel > 1 && Stage < Stages)
	{
		GameMaxAnisotropy[Stage] = Value;
		if (Value < ForcedLevel)
			return ForcedLevel;
	}
	return Value;
}

// Hide the forced filter from the game: report what it last asked for.
bool Aniso::OnGetMinFilter(DWORD Stage, DWORD *Value)
{
	if (ForcedLevel <= 1 || Stage >= Stages)
		return false;
	if (Value != nullptr)
		*Value = GameMinFilter[Stage];
	return true;
}

bool Aniso::OnGetMaxAnisotropy(DWORD Stage, DWORD *Value)
{
	if (ForcedLevel <= 1 || Stage >= Stages)
		return false;
	if (Value != nullptr)
		*Value = GameMaxAnisotropy[Stage];
	return true;
}
