#pragma once

#include <d3d9.h>
#include <iosfwd>

// Depth of field (SC_DOFDEPTH). Shares the post-FX pool in postfx.cpp.
namespace Dof
{
	void ConfigureDepth();
	void LogConfig(std::ostream &Log);
	void DisableForEditorHost();

	int   DepthMode();

	// postfx.cpp calls these in order: the interleaving with its shared pool matters.
	bool NeedsCompile();
	bool InitFailed();       // permanently off (compile failure, or no driver INTZ)
	void MarkInitFailed();

	// false => DOF init just failed; the caller decides whether that aborts the pool build.
	bool EnsureShaders(IDirect3DDevice9 *Device);
	// Per-size DEFAULT-pool targets. false => skip the frame's post-FX entirely.
	bool EnsureChain(IDirect3DDevice9 *Device, UINT Width, UINT Height, D3DFORMAT BackBufferFormat);

	bool ResourcesReady();
	void OnDeviceLost();     // DEFAULT-pool teardown (pre-Reset / windowed resize)
	void Shutdown();

	// postfx.cpp's Present sequencer gates on PresentReady, then runs the fallback composite.
	bool DepthActiveNow(float &FocusByte);
	bool PresentReady(float &FocusByte);
	void OnPresentFallback(IDirect3DDevice9 *Device, IDirect3DSurface9 *BackBuffer, UINT Width, UINT Height, float FocusByte);

	void OnDrawGate(IDirect3DDevice9 *Device, DWORD CurrentPixelShaderHandle);   // draw wrappers: deferred NV composite gate
	void OnMainZDraw(IDirect3DDevice9 *Device, DWORD CurrentVertexShaderHandle); // draw wrappers: main-z counters + rect + view row
	void OnClearZ(IDirect3DDevice9 *Device, DWORD Count, DWORD Flags);           // Clear: the mid-frame z-clear rescue
	void OnPresentFrameReset(IDirect3DDevice9 *Device);                          // Present: per-frame reset + main-z restore
	void OnLeaveWorldRT(IDirect3DDevice9 *Device, IDirect3DSurface9 *RTInterface, bool HasRenderTarget, bool NoNewZStencil);
	void OnRenderTargetSet(IDirect3DSurface9 *RTInterface);
	void RedirectZStencil(IDirect3DSurface9 *&ZStencilInterface);
	void OnZStencilSet(IDirect3DSurface9 *ZStencilInterface);
	void OnGetDepthStencil(IDirect3DSurface9 *&SurfaceInterface);
	void OnSetViewport(const D3DVIEWPORT9 *pViewport);

	// CreateDepthStencilSurface: the INTZ main-z substitution. Returns the
	// surface to hand the game, or null to create the depth-stencil normally.
	IDirect3DSurface9 *OnCreateDepthStencil(IDirect3DDevice9 *Device, UINT Width, UINT Height, D3DFORMAT Format, D3DMULTISAMPLE_TYPE MultiSample);

	// The main z is the auto depth-stencil, so the stand-in is bound at device create and after Reset.
	void  SubstituteAutoDepthStencil(IDirect3DDevice9 *Device, const char *When);
	void  ReleaseDepthStandIn(IDirect3DDevice9 *Device); // unbind-if-ours + release (Reset teardown / final purge)
	DWORD InternalDeviceRefs();

	bool MainZBound();
	void SetUsesWBuffer(bool On);   // SetRenderState D3DRS_ZENABLE
	void SetZFuncAlways(bool On);   // SetRenderState D3DRS_ZFUNC (world z-tests, UI does not)
	void OnZStencilUnbound();

	// debug.cpp: "OURS" = the main INTZ, "SCRATCH" = the post-swap stand-in.
	const char *DescribeBoundDepth(IDirect3DSurface9 *CurrentDS);

	// Shared with bloom.cpp.
	IDirect3DVertexShader9 *BlurVertexShader();
	IDirect3DPixelShader9  *BlurTapShader();
	IDirect3DTexture9      *BlurTarget(int Index);
}
