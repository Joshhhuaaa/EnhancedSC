#include "fog.hpp"
#include "settings.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <set>
#include <utility>

namespace
{
	// bit0 = modulate family (white/grey), bit1 = additive family (black).
	int NeutralMask = 3;
}

void Fog::Configure()
{
	if (const char *Val = Settings::Get("SC_FOGNEUTRAL"))
	{
		NeutralMask = std::atoi(Val);
		if (NeutralMask < 0 || NeutralMask > 3)
			NeutralMask = 3;
	}
}

bool Fog::DumpEnabled()
{
	static int Enabled = -1;
	if (Enabled < 0)
	{
		const char *Val = Settings::Get("SC_FOGDUMP");
		Enabled = (Val != nullptr && Val[0] != '0' && Val[0] != '\0') ? 1 : 0;
	}
	return Enabled == 1;
}

const char *Fog::StateName(D3DRENDERSTATETYPE State)
{
	switch (State)
	{
	case D3DRS_FOGENABLE:       return "FOGENABLE";
	case D3DRS_FOGCOLOR:        return "FOGCOLOR";
	case D3DRS_FOGTABLEMODE:    return "FOGTABLEMODE";
	case D3DRS_FOGVERTEXMODE:   return "FOGVERTEXMODE";
	case D3DRS_FOGSTART:        return "FOGSTART";
	case D3DRS_FOGEND:          return "FOGEND";
	case D3DRS_FOGDENSITY:      return "FOGDENSITY";
	case D3DRS_RANGEFOGENABLE:  return "RANGEFOGENABLE";
	default:                    return nullptr;
	}
}

std::string Fog::StateValue(D3DRENDERSTATETYPE State, DWORD Value)
{
	char Buf[96];
	switch (State)
	{
	case D3DRS_FOGSTART:
	case D3DRS_FOGEND:
	case D3DRS_FOGDENSITY:
	{
		float F = 0.0f;
		std::memcpy(&F, &Value, sizeof(F));
		std::snprintf(Buf, sizeof(Buf), "%g", F);
		break;
	}
	case D3DRS_FOGTABLEMODE:
	case D3DRS_FOGVERTEXMODE:
		std::snprintf(Buf, sizeof(Buf), "%lu (%s)", Value,
			Value == D3DFOG_NONE ? "NONE" : Value == D3DFOG_EXP ? "EXP" :
			Value == D3DFOG_EXP2 ? "EXP2" : Value == D3DFOG_LINEAR ? "LINEAR" : "?");
		break;
	case D3DRS_FOGCOLOR:
		std::snprintf(Buf, sizeof(Buf), "0x%06lX (r=%lu g=%lu b=%lu)", Value & 0xFFFFFF,
			(Value >> 16) & 0xFF, (Value >> 8) & 0xFF, Value & 0xFF);
		break;
	default:
		std::snprintf(Buf, sizeof(Buf), "%lu", Value);
		break;
	}
	return std::string(Buf);
}

int Fog::NeutralColorForBlend(DWORD BlendEnable, DWORD Src, DWORD Dst)
{
	if (!BlendEnable)
		return -1; // opaque overwrite: real fog color is correct
	// 1x modulate; the game uses both spellings.
	if ((Src == D3DBLEND_DESTCOLOR && Dst == D3DBLEND_ZERO) ||
	    (Src == D3DBLEND_ZERO && Dst == D3DBLEND_SRCCOLOR))
		return 0xFFFFFF;
	// 2x modulate.
	if (Src == D3DBLEND_DESTCOLOR && Dst == D3DBLEND_SRCCOLOR)
		return 0x7F7F7F;
	// ONE:INVSRCALPHA cannot be fully neutralised by any colour; Epic chose black too.
	if (Dst == D3DBLEND_ONE || Dst == D3DBLEND_INVSRCCOLOR)
		return 0x000000;
	if (Src == D3DBLEND_ONE && Dst == D3DBLEND_INVSRCALPHA)
		return 0x000000;
	return -1; // lerp of two fogged colours
}

void Fog::OnBeginDraw(IDirect3DDevice9 *Device, Fog::State &S, bool IsRecordingState,
	DWORD FogEnable, DWORD FogColor, DWORD BlendEnable, DWORD Src, DWORD Dst)
{
	S.Overridden = false;
	// A SetRenderState mid-record would be captured into the game's state block.
	if (NeutralMask == 0 || IsRecordingState)
		return;

	if (!FogEnable)
		return;

	if (!BlendEnable)
		return;

	const int Neutral = Fog::NeutralColorForBlend(BlendEnable, Src, Dst);
	if (Neutral < 0)
		return;

	// Classify by the neutral colour, not Src: DESTCOLOR:ONE is additive despite its Src.
	const int Bit = (Neutral != 0x000000) ? 1 : 2;
	if ((NeutralMask & Bit) == 0)
		return;

	const DWORD Cur = FogColor;
	if ((Cur & 0xFFFFFF) == static_cast<DWORD>(Neutral))
		return; // D3DDrv already neutralised this pass

	// Log before the override: a throw after it would leave FOGCOLOR clobbered.
	if (Fog::DumpEnabled())
	{
		static std::set<std::pair<DWORD, DWORD>> SeenNeutralized;
		static int Logged = 0;
		const std::pair<DWORD, DWORD> Key((Src << 8) | Dst, Cur & 0xFFFFFF);
		if (Logged < 32 && SeenNeutralized.insert(Key).second)
		{
			++Logged;
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "SC_FOGNEUTRAL: blend " << Src << ":" << Dst
				    << " fogged with 0x" << std::hex << (Cur & 0xFFFFFF)
				    << " -> forced to 0x" << static_cast<unsigned>(Neutral) << std::dec
				    << " (D3DDrv left this pass un-neutralized)\n";
		}
	}

	S.SavedColor = Cur;
	S.Overridden = true;
	Device->SetRenderState(D3DRS_FOGCOLOR, (Cur & 0xFF000000) | static_cast<DWORD>(Neutral));
}

void Fog::OnEndDraw(IDirect3DDevice9 *Device, const Fog::State &S)
{
	if (S.Overridden)
		Device->SetRenderState(D3DRS_FOGCOLOR, S.SavedColor);
}
