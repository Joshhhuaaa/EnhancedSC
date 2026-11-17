#pragma once

#include <d3d9.h>
#include <windows.h>
#include <string>

// Fog applies before the framebuffer blend, so additive/modulate passes need a neutral
// fog color; D3DDrv only sets one on its fixed-function path.
namespace Fog
{
	struct State
	{
		bool  Overridden = false;
		bool  Multipass = false;
		DWORD SavedColor = 0;   // alpha included
	};

	void Configure();   // SC_FOGNEUTRAL, SC_FOGMULTIPASS

	// Call immediately before the draw, after every other Begin* hook has set blend state.
	void OnBeginDraw(IDirect3DDevice9 *Device, State &S, bool IsRecordingState,
		DWORD FogEnable, DWORD FogColor, DWORD BlendEnable, DWORD Src, DWORD Dst, bool ModulatePassVS);
	void OnEndDraw(IDirect3DDevice9 *Device, const State &S);

	// The light-accumulation modulate pass scales the fog already in the target, so the fog is
	// subtracted before the draw (REVSUBTRACT) and added back after it (ADD).
	void DrawFogOnly(IDirect3DDevice9 *Device, const State &S, D3DBLENDOP Op,
		D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex, UINT PrimitiveCount);

	// Also used by the draw-signature census.
	int NeutralColorForBlend(DWORD BlendEnable, DWORD Src, DWORD Dst);
	bool DumpEnabled();
	const char *StateName(D3DRENDERSTATETYPE State);
	std::string StateValue(D3DRENDERSTATETYPE State, DWORD Value);
}
