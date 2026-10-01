#pragma once

#include <d3d9.h>
#include <windows.h>
#include <string>

// Fog applies before the framebuffer blend, so additive/modulate passes need a neutral
// fog colour; D3DDrv only sets one on its fixed-function path.
namespace Fog
{
	struct State
	{
		bool  Overridden = false;
		DWORD SavedColor = 0;   // alpha included
	};

	void Configure();   // SC_FOGNEUTRAL

	// Call immediately before the draw, after every other Begin* hook has set blend state.
	void OnBeginDraw(IDirect3DDevice9 *Device, State &S, bool IsRecordingState,
		DWORD FogEnable, DWORD FogColor, DWORD BlendEnable, DWORD Src, DWORD Dst);
	void OnEndDraw(IDirect3DDevice9 *Device, const State &S);

	// Also used by the draw-signature census.
	int NeutralColorForBlend(DWORD BlendEnable, DWORD Src, DWORD Dst);
	bool DumpEnabled();
	const char *StateName(D3DRENDERSTATETYPE State);
	std::string StateValue(D3DRENDERSTATETYPE State, DWORD Value);
}
