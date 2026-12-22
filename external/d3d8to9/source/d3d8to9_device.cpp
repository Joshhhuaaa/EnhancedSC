/**
 * Copyright (C) 2015 Patrick Mours. All rights reserved.
 * License: https://github.com/crosire/d3d8to9#license
 */

// Silences MSVC's C4996 on std::getenv.
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS // WRAPPER
#endif

#include "d3dx9.hpp"
#include "d3d8to9.hpp"
#include "shaderinfo.hpp" // WRAPPER
#include "settings.hpp" // WRAPPER
#include "aniso.hpp" // ANISO
#include "nightvision.hpp" // NIGHTVISION
#include "fog.hpp" // FOG
#include "glow_resolution.hpp" // GLOW
#include "smaa.hpp" // SMAA
#include "debug.hpp" // DEBUG
#include "shadow.hpp" // SHADOW
#include "beam.hpp" // BEAM
#include "dof.hpp" // DOF
#include "bloom.hpp" // BLOOM
#include "postfx.hpp" // POSTFX
#include "overlay.hpp" // OVERLAY
#include <regex>
#include <assert.h>
#include <cstdio> // WRAPPER
#include <cstdlib> // WRAPPER
#include <cstring> // WRAPPER
#include <cstdint> // WRAPPER
#include <cmath> // WRAPPER
#include <algorithm> // WRAPPER
#include <fstream> // WRAPPER
#include <sstream> // WRAPPER
#include <set> // WRAPPER
#include <utility> // WRAPPER

// The beam volume VS's scale/taper preamble reads the beam parameters from c86.
static bool IsBeamVSSource(const std::string &Source) // BEAM
{
	std::string S;
	S.reserve(Source.size());
	for (const char C : Source)
		if (C != ' ' && C != '\t')
			S.push_back(C);

	return S.find("mulr0.x,v0.x,c86.x") != std::string::npos &&
	       S.find("m4x4oPos,r0,c2") != std::string::npos;
}

// Only the all-v3 passthrough variant carries the specular pass; variants using v4 are lightmap passes.
static bool IsSpecPassVSSource(const std::string &Source)
{
	std::string S;
	S.reserve(Source.size());
	for (const char C : Source)
		if (C != ' ' && C != '\t')
			S.push_back(C);

	return S.find("dp4oPos.x,v0,c2") != std::string::npos &&
	       S.find("movoT0,v3") != std::string::npos &&
	       S.find("movoT1,v3") != std::string::npos &&
	       S.find("movoT2,v3") != std::string::npos &&
	       S.find("movoT3,v3") != std::string::npos &&
	       S.find("movoD0,c1") != std::string::npos;
}

void ApplySpecFixLightPatch();
void ApplyEnvMapMaterialPatch();
void ApplyBSPSpecShadowPatch();
void ApplyEGlowSelfLitPatch();


unsigned Direct3DDevice8::LiveCount = 0; // WRAPPER

Direct3DDevice8::Direct3DDevice8(Direct3D8 *d3d, IDirect3DDevice9 *ProxyInterface, DWORD BehaviorFlags, D3DFORMAT ZBufferFormat, BOOL EnableZBufferDiscarding) :
	D3D(d3d), ProxyInterface(ProxyInterface), ZBufferDiscarding(EnableZBufferDiscarding)
{
	++LiveCount; // WRAPPER
	ProxyAddressLookupTable = new AddressLookupTable(this);

	const HDC hDC = GetDC(nullptr);
	IsPaletteSupported = (::GetDeviceCaps(hDC, RASTERCAPS) & RC_PALETTE) != 0;
	ReleaseDC(nullptr, hDC);

	IsMixedVertexProcessingDevice = (BehaviorFlags & D3DCREATE_MIXED_VERTEXPROCESSING) != 0;

	// Not GetDepthStencilBitCount: FOURCC depth formats must not resolve to 0 here.
	CurrentZBufferBitCount = GetDepthBitCountForBias(ZBufferFormat); // SHADOW

	// The default value of D3DRS_POINTSIZE_MIN is 0.0f in D3D8,
	// whereas in D3D9 it is 1.0f, so adjust it as needed
	ProxyInterface->SetRenderState(D3DRS_POINTSIZE_MIN, (DWORD)0.0f);
	// The DEPTHBIAS value of -0.0f works differently than 0.0f
	// Some games require defaulting to -0.0f to work correctly
	const float DepthBias = -0.0f;
	ProxyInterface->SetRenderState(D3DRS_DEPTHBIAS, *(const DWORD *)&DepthBias);

	Shadow::Configure(); // SHADOW
	Beam::Configure(); // BEAM
	// 0 = off, 1 = on, 2 = coordinate viz.
	if (const char *Val = Settings::Get("SC_SPECFIX"))
	{
		SpecFixMode = std::atoi(Val);
		if (SpecFixMode < 0 || SpecFixMode > 2)
			SpecFixMode = 1;
	}
	// Bit 0 negates the reflection x, bit 1 y.
	if (const char *Val = Settings::Get("SC_SPECFIX_FLIP"))
	{
		SpecFixFlip = std::atoi(Val);
		if (SpecFixFlip < 0 || SpecFixFlip > 3)
			SpecFixFlip = 0;
	}
	// Only meaningful with SC_SPECFIX=1.
	if (const char *Val = Settings::Get("SC_SPECFIX_LIGHTS"))
		SpecFixLights = (Val[0] == '1');
	if (SpecFixLights && SpecFixMode != 0)
		ApplySpecFixLightPatch();
	if (SpecFixMode != 0)
		ApplyEnvMapMaterialPatch();
	Beam::ConfigureEnginePatches(); // BEAM
	// Diagnosis-only.
	if (const char *Val = Settings::Get("SC_BSPSPEC_TEST"))
	{
		BSPSpecTest = std::atoi(Val);
		if (BSPSpecTest < 0 || BSPSpecTest > 3)
			BSPSpecTest = 0;
	}
	if (const char *Val = Settings::Get("SC_BSPSPEC_FIX"))
		BSPSpecFix = (Val[0] == '1') ? 1 : 0;
	if (const char *Val = Settings::Get("SC_BSPSPEC_DBG"))
	{
		BSPSpecDbg = std::atoi(Val);
		if (BSPSpecDbg < 0 || BSPSpecDbg > 4)
			BSPSpecDbg = 0;
	}
	// 0 = off, 1 = linear, 2 = squared.
	if (const char *Val = Settings::Get("SC_BSPSPEC_RANGEWIN"))
	{
		BSPSpecRangeWin = std::atoi(Val);
		if (BSPSpecRangeWin < 0 || BSPSpecRangeWin > 3)
			BSPSpecRangeWin = 3;
	}
	if (const char *Val = Settings::Get("SC_BSPSPEC_TEXGEN"))
	{
		BSPSpecTexgen = std::atoi(Val);
		if (BSPSpecTexgen < 0 || BSPSpecTexgen > 3)
			BSPSpecTexgen = 0;
	}
	Fog::Configure(); // FOG
	{
		const char *Val = Settings::Get("SC_BSPSPEC_SHADOWSPEC");
		if (Val == nullptr || Val[0] != '0')
			ApplyBSPSpecShadowPatch();
	}
	// Skeletal-mesh glow sections render unlit, as on Xbox, so glows still bloom in 0-light rooms.
	{
		const char *Val = Settings::Get("SC_EGLOW_SELFLIT");
		if (Val == nullptr || Val[0] != '0')
			ApplyEGlowSelfLitPatch();
	}
	// c31.x in the variant-2 PS.
	if (const char *Val = Settings::Get("SC_BSPSPEC_LMSCALE"))
	{
		BSPSpecLMScale = static_cast<float>(std::atof(Val));
		if (!(BSPSpecLMScale > 0.0f) || BSPSpecLMScale > 16.0f)
			BSPSpecLMScale = 1.0f;
	}
	if (const char *Val = Settings::Get("SC_BSPSPEC_XBOX"))
		BSPSpecXbox = (Val[0] == '1') ? 1 : 0;
	if (const char *Val = Settings::Get("SC_SPECLIGHT"))
	{
		SpecLight = std::atoi(Val);
		if (SpecLight < 0 || SpecLight > 3)
			SpecLight = 3;
	}
	if (const char *Val = Settings::Get("SC_SPECLIGHT_K"))
	{
		SpecLightK = static_cast<float>(std::atof(Val));
		if (!(SpecLightK > 0.0f) || SpecLightK > 16.0f)
			SpecLightK = 2.0f;
	}
	if (const char *Val = Settings::Get("SC_SPECLIGHT_GAIN"))
	{
		SpecLightGain = static_cast<float>(std::atof(Val));
		if (!(SpecLightGain > 0.0f) || SpecLightGain > 4.0f)
			SpecLightGain = 2.0f;
	}
	if (const char *Val = Settings::Get("SC_SPECFIX_NSRC"))
	{
		SpecFixNormalSrc = std::atoi(Val);
		if (SpecFixNormalSrc < 0 || SpecFixNormalSrc > 2)
			SpecFixNormalSrc = 0;
	}
	Smaa::Configure(); // SMAA
	Dof::ConfigureDepth(); // DOF
	Bloom::Configure(); // BLOOM
	Aniso::Configure(ProxyInterface); // ANISO

	// Game-only features stay off under UnrealEd.
	{
		IsEditorHost = Display::IsEditorHost(); // DISPLAY
		if (IsEditorHost)
		{
			Smaa::Disable(); // SMAA
			Dof::DisableForEditorHost(); // DOF
			Bloom::DisableForEditorHost(); // BLOOM
		}
	}

	// The build stamp is unconditional so any bug report proves our wrapper loaded.
	{
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
		{
			Log << "=== d3d8to9 Splinter Cell shadow wrapper: device created (build " __DATE__ " " __TIME__ ") ===\n";
			if (Debug::DumpEnabled()) // DEBUG
			{
				static const char *const Vars[] =
					{ "SC_SHADOW_DUMP", "SC_SHADOW_ADDRESS", "SC_SHADOW_BORDERCOLOR", "SC_SHADOW_DEPTHBIAS", "SC_SHADOW_PS", "SC_SHADOW_LIGHTID", "SC_SHADOW_ZSCALE", "SC_SHADOW_UVGUARD", "SC_SHADOW_INTZ", "SC_SHADOW_UNBIAS_TEXEL", "SC_BEAM_FIX", "SC_BEAM_OCCL", "SC_BEAM_CULLFIX", "SC_BEAM_ZONECONE", "SC_BEAM_MULTI", "SC_OMNI_CULLFIX",
					  "SC_SHADOW_UNBIAS", "SC_SHADOW_SLOPEBIAS", "SC_SHADOW_SLOPEBIAS_BSP", "SC_SHADOW_BIASCONST", "SC_SHADOW_FILTER", "SC_SHADOW_FILTER_MAXSPREAD", "SC_SHADOW_FILTER_RADIUS", "SC_SHADOW_FILTER_WORLD", "SC_SMAA", "SC_DOFDEPTH", "SC_DOFDEPTH_FORCE", "SC_DOFDEPTH_VIZ", "SC_DOFDEPTH_NEAR", "SC_DOFDEPTH_FAR", "SC_BLOOM", "SC_ANISO", "SC_VSYNC", "SC_SPECFIX", "SC_SPECFIX_FLIP", "SC_SPECFIX_NSRC", "SC_SPECFIX_LIGHTS", "SC_BSPSPEC_TEST", "SC_BSPSPEC_FIX", "SC_BSPSPEC_RANGEWIN", "SC_BSPSPEC_TEXGEN", "SC_BSPSPEC_DBG", "SC_BSPSPEC_LMSCALE", "SC_BSPSPEC_SHADOWSPEC", "SC_BSPSPEC_XBOX", "SC_SPECLIGHT", "SC_SPECLIGHT_K", "SC_SPECLIGHT_GAIN", "SC_EGLOW_SELFLIT", "SC_FOGDUMP", "SC_FOGNEUTRAL", "SC_FOGMULTIPASS", "SC_SHADOW_FLUSH", "SC_BEAM_SLOTS", "SC_LOG" };
				for (const char *V : Vars)
				{
					const char *Val = Settings::Get(V);
					Log << "  " << V << " = " << (Val ? Val : "(not set)") << "\n";
				}
				Shadow::LogConfig(Log, IsEditorHost); // SHADOW

				IDirect3DSurface9 *BackBuffer = nullptr;
				if (SUCCEEDED(ProxyInterface->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &BackBuffer)) && BackBuffer != nullptr)
				{
					D3DSURFACE_DESC BBDesc;
					BackBuffer->GetDesc(&BBDesc);
					BackBuffer->Release();
					Log << "  backbuffer " << BBDesc.Width << "x" << BBDesc.Height
					    << " multisample=" << BBDesc.MultiSampleType
					    << "\n";
				}
				Log << "  AnisoLevel=" << Aniso::Level()
				    << (Aniso::Level() > 1 ? "x (SC_ANISO ACTIVE, clamped to caps)" : " (off)")
				    << "\n";
				Log << "  SMAAMode=" << Smaa::Mode() // SMAA
				    << (Smaa::Mode() == 1 ? " (SC_SMAA ACTIVE: passes lazily initialized on first Present)" : " (off)")
				    << "\n";
				Dof::LogConfig(Log); // DOF

				// SC_FOGDUMP: the RasterCaps fog bits pick UE2's fog mode; compare against a dgVoodoo run.
				if (Fog::DumpEnabled())
				{
					D3DCAPS9 Caps = {};
					if (SUCCEEDED(ProxyInterface->GetDeviceCaps(&Caps)))
					{
						const bool HasFogTable = (Caps.RasterCaps & D3DPRASTERCAPS_FOGTABLE) != 0;
						const bool HasWFog     = (Caps.RasterCaps & D3DPRASTERCAPS_WFOG) != 0;
						const bool HasFogRange = (Caps.RasterCaps & D3DPRASTERCAPS_FOGRANGE) != 0;
						const bool HasFogVertex = (Caps.RasterCaps & D3DPRASTERCAPS_FOGVERTEX) != 0;
						Log << "  SC_FOGDUMP: RasterCaps=0x" << std::hex << Caps.RasterCaps << std::dec
						    << " FOGTABLE=" << (HasFogTable ? 1 : 0)
						    << " WFOG=" << (HasWFog ? 1 : 0)
						    << " FOGRANGE=" << (HasFogRange ? 1 : 0)
						    << " FOGVERTEX=" << (HasFogVertex ? 1 : 0) << "\n";
						Log << "  SC_FOGDUMP: UE2 will use "
						    << (!HasFogTable
						            ? (HasFogRange ? "RANGE fog (per-vertex, radial; Start/End in world units)"
						                           : "VERTEX fog (per-vertex, planar; Start/End in world units)")
						            : (HasWFog ? "W- pixel/table fog (per-pixel, Start/End in world units)"
						                       : "Z- pixel/table fog (per-pixel, Start/End DIVIDED by far clip)"))
						    << "\n";
					}
				}
			}
			Log << "\n";
		}
	}

	Aniso::OnDeviceReady(ProxyInterface); // ANISO
	Dof::SubstituteAutoDepthStencil(ProxyInterface, "device create"); // DOF
	Shadow::OnDeviceCreate(); // SHADOW
	Beam::OnDeviceCreate(); // BEAM
	ResetSpecFixFailures(); // SPECULAR
	SyncRenderStateMirror(); // WRAPPER
}
Direct3DDevice8::~Direct3DDevice8()
{
	Shadow::Shutdown(); // SHADOW
	Beam::Shutdown(); // BEAM
	NightVision::Shutdown(); // NIGHTVISION
	GlowResolution::Shutdown(); // GLOW
	if (SpecFixVS != nullptr)
	{
		SpecFixVS->Release();
		SpecFixVS = nullptr;
	}
	if (SpecFixVSNoColor != nullptr)
	{
		SpecFixVSNoColor->Release();
		SpecFixVSNoColor = nullptr;
	}
	if (SpecFixVSLit != nullptr)
	{
		SpecFixVSLit->Release();
		SpecFixVSLit = nullptr;
	}
	if (SpecFixVSLitNoColor != nullptr)
	{
		SpecFixVSLitNoColor->Release();
		SpecFixVSLitNoColor = nullptr;
	}
	if (SpecFixSpotPS != nullptr)
	{
		SpecFixSpotPS->Release();
		SpecFixSpotPS = nullptr;
	}
	if (BSPSpecVS != nullptr)
	{
		BSPSpecVS->Release();
		BSPSpecVS = nullptr;
	}
	if (BSPSpecVSNoColor != nullptr)
	{
		BSPSpecVSNoColor->Release();
		BSPSpecVSNoColor = nullptr;
	}
	if (BSPSpecPS != nullptr)
	{
		BSPSpecPS->Release();
		BSPSpecPS = nullptr;
	}
	if (BSPSpecPSAdd != nullptr)
	{
		BSPSpecPSAdd->Release();
		BSPSpecPSAdd = nullptr;
	}
	if (BSPSpecVS2 != nullptr)
	{
		BSPSpecVS2->Release();
		BSPSpecVS2 = nullptr;
	}
	if (BSPSpecVS2NoColor != nullptr)
	{
		BSPSpecVS2NoColor->Release();
		BSPSpecVS2NoColor = nullptr;
	}
	if (BSPSpecPSLM != nullptr)
	{
		BSPSpecPSLM->Release();
		BSPSpecPSLM = nullptr;
	}
	if (SpecFixDebugTex != nullptr)
	{
		SpecFixDebugTex->Release();
		SpecFixDebugTex = nullptr;
	}
	if (ShadowMapDumpPS != nullptr)
	{
		ShadowMapDumpPS->Release();
		ShadowMapDumpPS = nullptr;
	}

	PostFX::Shutdown(); // POSTFX

	delete ProxyAddressLookupTable;
	--LiveCount; // WRAPPER

	// Missing between a release and the next CreateDevice = device pinned by leaked refs.
	{
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << "SC_DEVICE: device wrapper destroyed (proxy device released) wrapper=" << this << " d3d9=" << ProxyInterface
			    << " live=" << LiveCount << "\n";
	}
}

// Applies video settings EnhancedSC pushes live via SC_SetVideoParams; cheap, runs per Present.
void Direct3DDevice8::RefreshLiveVideoSettings()
{
	if (IsEditorHost)
		return;

	Smaa::OnLiveMode(SCVideoSMAAMode); // SMAA

	Aniso::OnLiveLevel(ProxyInterface, SCVideoAnisoLevel); // ANISO
}

// Proxy-device refs held by the wrapper's own objects, hidden from the game's refcount.
DWORD Direct3DDevice8::InternalDeviceRefs() const
{
	DWORD Refs = Shadow::InternalRefs(); // SHADOW
	Refs += Beam::InternalRefs(); // BEAM
	if (SpecFixVS != nullptr)
		++Refs;
	if (SpecFixVSNoColor != nullptr)
		++Refs;
	if (SpecFixVSLit != nullptr)
		++Refs;
	if (SpecFixVSLitNoColor != nullptr)
		++Refs;
	if (SpecFixSpotPS != nullptr)
		++Refs;
	if (BSPSpecVS != nullptr)
		++Refs;
	if (BSPSpecVSNoColor != nullptr)
		++Refs;
	if (BSPSpecPS != nullptr)
		++Refs;
	if (BSPSpecPSAdd != nullptr)
		++Refs;
	if (BSPSpecVS2 != nullptr)
		++Refs;
	if (BSPSpecVS2NoColor != nullptr)
		++Refs;
	if (BSPSpecPSLM != nullptr)
		++Refs;
	if (SpecFixDebugTex != nullptr)
		++Refs;
	if (ShadowMapDumpPS != nullptr)
		++Refs;
	Refs += GlowResolution::InternalRefs(); // GLOW
	Refs += NightVision::InternalRefs(); // NIGHTVISION
	Refs += PostFX::InternalDeviceRefs(); // POSTFX
	Refs += Smaa::InternalDeviceRefs(); // SMAA
	Refs += Dof::InternalDeviceRefs(); // DOF
	Refs += Bloom::InternalDeviceRefs(); // BLOOM
	Refs += Overlay::InternalRefs(); // OVERLAY
	return Refs;
}
// Lets the game's final Release really destroy the device (and leave exclusive fullscreen).
void Direct3DDevice8::ReleaseInternalDeviceObjects()
{
	Shadow::ReleaseDeviceObjects(ProxyInterface); // SHADOW
	Beam::ReleaseDeviceObjects(); // BEAM
	if (SpecFixVS != nullptr)
	{
		SpecFixVS->Release();
		SpecFixVS = nullptr;
	}
	if (SpecFixVSNoColor != nullptr)
	{
		SpecFixVSNoColor->Release();
		SpecFixVSNoColor = nullptr;
	}
	if (SpecFixVSLit != nullptr)
	{
		SpecFixVSLit->Release();
		SpecFixVSLit = nullptr;
	}
	if (SpecFixVSLitNoColor != nullptr)
	{
		SpecFixVSLitNoColor->Release();
		SpecFixVSLitNoColor = nullptr;
	}
	if (SpecFixSpotPS != nullptr)
	{
		SpecFixSpotPS->Release();
		SpecFixSpotPS = nullptr;
	}
	if (BSPSpecVS != nullptr)
	{
		BSPSpecVS->Release();
		BSPSpecVS = nullptr;
	}
	if (BSPSpecVSNoColor != nullptr)
	{
		BSPSpecVSNoColor->Release();
		BSPSpecVSNoColor = nullptr;
	}
	if (BSPSpecPS != nullptr)
	{
		BSPSpecPS->Release();
		BSPSpecPS = nullptr;
	}
	if (BSPSpecPSAdd != nullptr)
	{
		BSPSpecPSAdd->Release();
		BSPSpecPSAdd = nullptr;
	}
	if (BSPSpecVS2 != nullptr)
	{
		BSPSpecVS2->Release();
		BSPSpecVS2 = nullptr;
	}
	if (BSPSpecVS2NoColor != nullptr)
	{
		BSPSpecVS2NoColor->Release();
		BSPSpecVS2NoColor = nullptr;
	}
	if (BSPSpecPSLM != nullptr)
	{
		BSPSpecPSLM->Release();
		BSPSpecPSLM = nullptr;
	}
	if (SpecFixDebugTex != nullptr)
	{
		SpecFixDebugTex->Release();
		SpecFixDebugTex = nullptr;
	}
	if (ShadowMapDumpPS != nullptr)
	{
		ShadowMapDumpPS->Release();
		ShadowMapDumpPS = nullptr;
	}

	PostFX::Shutdown(); // POSTFX
	Dof::ReleaseDepthStandIn(ProxyInterface); // DOF
	GlowResolution::Shutdown(); // GLOW
	NightVision::Shutdown(); // NIGHTVISION
	Overlay::OnDeviceDestroy(); // OVERLAY

	std::ofstream Log(Settings::LogPath(), std::ios::app);
	if (Log)
		Log << "SC_DEVICE: final device Release -- wrapper-owned proxy objects purged (device can now be destroyed)\n";
}

HRESULT STDMETHODCALLTYPE Direct3DDevice8::QueryInterface(REFIID riid, void **ppvObj)
{
	if (ppvObj == nullptr)
		return E_POINTER;

	if (riid == __uuidof(IDirect3DDevice8) ||
		riid == __uuidof(IUnknown))
	{
		AddRef();
		*ppvObj = static_cast<IDirect3DDevice8 *>(this);

		return S_OK;
	}

	const HRESULT hr = ProxyInterface->QueryInterface(ConvertREFIID(riid), ppvObj);
	if (SUCCEEDED(hr))
		GenericQueryInterface(riid, ppvObj, this);

	return hr;
}
ULONG STDMETHODCALLTYPE Direct3DDevice8::AddRef()
{
	ULONG LastRefCount = ProxyInterface->AddRef();

	// Shaders and state blocks increase ref counter in d3d9 but not in d3d8.
	// The wrapper's own proxy objects are hidden the same way.
	DWORD ExtraRefs = VertexShaderAndDeclarationCount + PixelShaderHandles.size() + StateBlockTokens.size() + InternalDeviceRefs(); // WRAPPER
	if (ExtraRefs <= LastRefCount)
	{
		LastRefCount = LastRefCount - ExtraRefs;
	}

	return LastRefCount;
}

ULONG STDMETHODCALLTYPE Direct3DDevice8::Release()
{
	// Get current value before releasing the device reference
	ULONG LastRefCount = ProxyInterface->AddRef();
	LastRefCount = ProxyInterface->Release();

	// Shaders and StateBlocks are destroyed alongside the device that created them in D3D8 but not in D3D9
	// so we need to Release any remaining shaders or state blocks when the device is released to mirror that behaviour.
	// Wrapper proxy objects pin the device too: miss one in InternalDeviceRefs and the final
	// Release is missed, leaving the device alive in exclusive fullscreen.
	DWORD ExtraRefs = VertexShaderAndDeclarationCount + PixelShaderHandles.size() + StateBlockTokens.size() + InternalDeviceRefs(); // WRAPPER
	if (ExtraRefs <= LastRefCount)
	{
		LastRefCount = LastRefCount - ExtraRefs;
		if (LastRefCount == 1) // the game's last reference
		{
			ReleaseShadersAndStateBlocks();
			ReleaseInternalDeviceObjects(); // WRAPPER
		}
	}

	// Release device reference
	LastRefCount = ProxyInterface->Release();

	if (LastRefCount == 0)
		delete this;

	return LastRefCount;
}

HRESULT STDMETHODCALLTYPE Direct3DDevice8::TestCooperativeLevel()
{
	return ProxyInterface->TestCooperativeLevel();
}
UINT STDMETHODCALLTYPE Direct3DDevice8::GetAvailableTextureMem()
{
	return ProxyInterface->GetAvailableTextureMem();
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::ResourceManagerDiscardBytes(DWORD Bytes)
{
	UNREFERENCED_PARAMETER(Bytes);

	return ProxyInterface->EvictManagedResources();
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetDirect3D(IDirect3D8 **ppD3D8)
{
	if (ppD3D8 == nullptr)
		return D3DERR_INVALIDCALL;

	D3D->AddRef();
	*ppD3D8 = D3D;

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetDeviceCaps(D3DCAPS8 *pCaps)
{
	if (pCaps == nullptr)
		return D3DERR_INVALIDCALL;

	D3DCAPS9 DeviceCaps;

	const HRESULT hr = ProxyInterface->GetDeviceCaps(&DeviceCaps);
	if (FAILED(hr))
		return hr;

	ConvertCaps(DeviceCaps, *pCaps);

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetDisplayMode(D3DDISPLAYMODE *pMode)
{
	return ProxyInterface->GetDisplayMode(0, pMode);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetCreationParameters(D3DDEVICE_CREATION_PARAMETERS *pParameters)
{
	return ProxyInterface->GetCreationParameters(pParameters);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::SetCursorProperties(UINT XHotSpot, UINT YHotSpot, IDirect3DSurface8 *pCursorBitmap)
{
	if (pCursorBitmap == nullptr)
		return D3DERR_INVALIDCALL;

	auto pCursorBitmapImpl = static_cast<Direct3DSurface8 *>(pCursorBitmap);
	return ProxyInterface->SetCursorProperties(XHotSpot, YHotSpot, pCursorBitmapImpl->GetProxyInterface());
}
void STDMETHODCALLTYPE Direct3DDevice8::SetCursorPosition(UINT XScreenSpace, UINT YScreenSpace, DWORD Flags)
{
	ProxyInterface->SetCursorPosition(XScreenSpace, YScreenSpace, Flags);
}
BOOL STDMETHODCALLTYPE Direct3DDevice8::ShowCursor(BOOL bShow)
{
	return ProxyInterface->ShowCursor(bShow);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::CreateAdditionalSwapChain(D3DPRESENT_PARAMETERS8 *pPresentationParameters, IDirect3DSwapChain8 **ppSwapChain)
{
#ifndef D3D8TO9NOLOG
	LOG << "Redirecting '" << "IDirect3DDevice8::CreateAdditionalSwapChain" << "(" << this << ", " << pPresentationParameters << ", " << ppSwapChain << ")' ..." << std::endl;
#endif

	if (pPresentationParameters == nullptr || ppSwapChain == nullptr)
		return D3DERR_INVALIDCALL;

	*ppSwapChain = nullptr;

	D3DPRESENT_PARAMETERS PresentParams;
	ConvertPresentParameters(*pPresentationParameters, PresentParams);

	IDirect3DSwapChain9 *SwapChainInterface = nullptr;

	const HRESULT hr = ProxyInterface->CreateAdditionalSwapChain(&PresentParams, &SwapChainInterface);
	if (FAILED(hr))
		return hr;

	*ppSwapChain = ProxyAddressLookupTable->FindAddress<Direct3DSwapChain8>(SwapChainInterface);

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::Reset(D3DPRESENT_PARAMETERS8 *pPresentationParameters)
{
#ifndef D3D8TO9NOLOG
	LOG << "Redirecting '" << "IDirect3DDevice8::Reset" << "(" << this << ", " << pPresentationParameters << ")' ..." << std::endl;
#endif

	if (pPresentationParameters == nullptr)
		return D3DERR_INVALIDCALL;

	CurrentZBiasRenderState = 0;

	const HRESULT deviceState = ProxyInterface->TestCooperativeLevel();

	if (deviceState == D3DERR_DEVICENOTRESET) {
		while (!StateBlockTokens.empty())
		{
			DWORD Token = *StateBlockTokens.begin();
			DeleteStateBlock(Token);
		}
	}

	D3DPRESENT_PARAMETERS PresentParams;
	ConvertPresentParameters(*pPresentationParameters, PresentParams);

	// A null hDeviceWindow means the device uses its focus window.
	HWND DevWindow = PresentParams.hDeviceWindow;
	if (DevWindow == nullptr)
	{
		D3DDEVICE_CREATION_PARAMETERS CP;
		if (SUCCEEDED(ProxyInterface->GetCreationParameters(&CP)))
			DevWindow = CP.hFocusWindow;
	}

	// Never while D3DERR_DEVICELOST: the game retries and assumes a failed Reset left its state
	// untouched. Only our own surfaces are unbound.
	if (deviceState != D3DERR_DEVICELOST)
	{
		// DEFAULT-pool RTs and state blocks make Reset fail; all are re-created lazily.
		PostFX::OnDeviceLost(); // POSTFX
		Overlay::OnDeviceLost(); // OVERLAY
		Dof::ReleaseDepthStandIn(ProxyInterface); // DOF
		Beam::ReleaseDeviceObjects(); // BEAM
	}
	// Vsync only changes on the engine's own Reset; never force one (D3DDrv caches surfaces across SetRes).
	Display::ApplyVSyncOverride(PresentParams); // DISPLAY

	HRESULT hr = ProxyInterface->Reset(&PresentParams);

	// Unlogged failures ended in the game's recreate-device fallback and a crash.
	if (FAILED(hr))
	{
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << "SC_DEVICE: Reset FAILED hr=0x" << std::hex << static_cast<unsigned long>(hr) << std::dec
			    << " (TestCooperativeLevel was 0x" << std::hex << static_cast<unsigned long>(deviceState) << std::dec
			    << ", game asked: " << pPresentationParameters->BackBufferWidth << "x" << pPresentationParameters->BackBufferHeight
			    << " windowed=" << pPresentationParameters->Windowed
			    << " swapeffect=" << pPresentationParameters->SwapEffect << ")\n";
	}

	if (SUCCEEDED(hr))
	{
		Dof::SubstituteAutoDepthStencil(ProxyInterface, "Reset"); // DOF
		Aniso::OnDeviceReady(ProxyInterface); // ANISO
		Overlay::OnDeviceReady(ProxyInterface); // OVERLAY
		// The default value of D3DRS_POINTSIZE_MIN is 0.0f in D3D8,
		// whereas in D3D9 it is 1.0f, so adjust it as needed
		ProxyInterface->SetRenderState(D3DRS_POINTSIZE_MIN, (DWORD) 0.0f);
		// The DEPTHBIAS value of -0.0f works differently than 0.0f
		// Some games require defaulting to -0.0f to work correctly
		float DepthBias = -0.0f;
		ProxyInterface->SetRenderState(D3DRS_DEPTHBIAS, *(DWORD*)&DepthBias);

		Shadow::SetMapBound(false); // SHADOW
		Shadow::SetPSOverrideActive(false); // SHADOW
		CurrentPixelShaderHandle = 0;
		Shadow::SetInCasterPass(false); // SHADOW
		LightsOnDeviceMask = 0;

		// Reset restored the default render states.
		SyncRenderStateMirror(); // WRAPPER

		// Leaving exclusive fullscreen, Reset restores the old 640x480 captioned window; re-strip it.
		// Must follow a successful Reset (D3D9 clobbers the style during it).
		if (PresentParams.Windowed && Display::Mode() == 2) // DISPLAY
		{
			Display::ApplyBorderlessWindowFix(DevWindow, PresentParams.BackBufferWidth, PresentParams.BackBufferHeight); // DISPLAY
			// The mod restyles the window after Reset returns; re-assert from Present.
			Display::ArmBorderlessRecheck(DevWindow, PresentParams.BackBufferWidth, PresentParams.BackBufferHeight); // DISPLAY
		}
		else
		{
			Display::DisarmBorderlessRecheck(); // DISPLAY
		}
	}

	return hr;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::Present(const RECT *pSourceRect, const RECT *pDestRect, HWND hDestWindowOverride, const RGNDATA *pDirtyRegion)
{
	UNREFERENCED_PARAMETER(pDirtyRegion);

	// Runs after the mod/engine window setup for the frame, so this correction sticks.
	Display::OnPresentRecheck(); // DISPLAY

	// Before the post-FX gate reads Smaa::Want().
	RefreshLiveVideoSettings();

	// Night/thermal vision copy the backbuffer before Present, so post-FX never touches them.
	float DOFDepthPresentFocus = -1.0f;
	if ((Smaa::Want() || Dof::DepthActiveNow(DOFDepthPresentFocus)) && // SMAA // DOF
		PostFX::FrameDirty())
		PostFX::ApplyPresent(ProxyInterface); // POSTFX
	Dof::OnPresentFrameReset(ProxyInterface); // DOF
	Bloom::OnPresentFrameReset(); // BLOOM
	PostFX::ClearFrameDirty(); // POSTFX
	Shadow::ResetLightPassIndex(); // SHADOW
	Beam::OnPresent(); // BEAM
	Overlay::OnPresent(ProxyInterface); // OVERLAY

	const HRESULT hr = ProxyInterface->Present(pSourceRect, pDestRect, hDestWindowOverride, nullptr);

	UpdateFrameDumpTrigger();
	UpdateSpecCaptureTrigger();

	return hr;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetBackBuffer(UINT iBackBuffer, D3DBACKBUFFER_TYPE Type, IDirect3DSurface8 **ppBackBuffer)
{
	if (ppBackBuffer == nullptr)
		return D3DERR_INVALIDCALL;

	*ppBackBuffer = nullptr;

	IDirect3DSurface9 *SurfaceInterface = nullptr;

	const HRESULT hr = ProxyInterface->GetBackBuffer(0, iBackBuffer, Type, &SurfaceInterface);
	if (FAILED(hr))
		return hr;

	*ppBackBuffer = ProxyAddressLookupTable->FindAddress<Direct3DSurface8>(SurfaceInterface);

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetRasterStatus(D3DRASTER_STATUS *pRasterStatus)
{
	return ProxyInterface->GetRasterStatus(0, pRasterStatus);
}
void STDMETHODCALLTYPE Direct3DDevice8::SetGammaRamp(DWORD Flags, const D3DGAMMARAMP *pRamp)
{
	ProxyInterface->SetGammaRamp(0, Flags, pRamp);
}
void STDMETHODCALLTYPE Direct3DDevice8::GetGammaRamp(D3DGAMMARAMP *pRamp)
{
	ProxyInterface->GetGammaRamp(0, pRamp);
}
// Creation refusals are otherwise invisible: the game just draws untextured. // WRAPPER
static void LogCreateFailure(const char *What, HRESULT hr, UINT A, UINT B, DWORD Usage, DWORD Format, D3DPOOL Pool)
{
	static int Logged = 0;
	if (Logged >= 32)
		return;
	++Logged;
	std::ofstream Log(Settings::LogPath(), std::ios::app);
	if (Log)
		Log << "SC_DEVICE: " << What << " FAILED hr=0x" << std::hex << static_cast<unsigned long>(hr)
		    << " (" << std::dec << A << "x" << B << " usage=0x" << std::hex << Usage << " fmt=0x" << Format
		    << std::dec << " pool=" << Pool << ")\n";
}

HRESULT STDMETHODCALLTYPE Direct3DDevice8::CreateTexture(UINT Width, UINT Height, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DTexture8 **ppTexture)
{
	if (ppTexture == nullptr)
		return D3DERR_INVALIDCALL;

	if (Format == D3DFMT_UNKNOWN)
		return D3DERR_INVALIDCALL;

	*ppTexture = nullptr;

	if (Pool == D3DPOOL_DEFAULT)
	{
		D3DDEVICE_CREATION_PARAMETERS CreationParams;
		ProxyInterface->GetCreationParameters(&CreationParams);

		if ((Usage & D3DUSAGE_DYNAMIC) == 0 &&
			SUCCEEDED(D3D->GetProxyInterface()->CheckDeviceFormat(CreationParams.AdapterOrdinal, CreationParams.DeviceType, D3DFMT_X8R8G8B8, D3DUSAGE_RENDERTARGET, D3DRTYPE_TEXTURE, Format)))
		{
			Usage |= D3DUSAGE_RENDERTARGET;
		}
		else if (Usage != D3DUSAGE_DEPTHSTENCIL)
		{
			Usage |= D3DUSAGE_DYNAMIC;
		}
	}

	// SC_SHADOW_INTZ: DXVK/wined3d don't PCF-compare a sampled D24S8, so the override compares INTZ
	// in-shader. Only shadow maps reach CreateTexture with depth-stencil usage.
	D3DFORMAT CreateFormat = Format; // SHADOW
	if (Shadow::UseINTZ() && (Usage & D3DUSAGE_DEPTHSTENCIL) && GetDepthStencilBitCount(Format) == 24)
	{
		const D3DFORMAT INTZ = static_cast<D3DFORMAT>(MAKEFOURCC('I', 'N', 'T', 'Z'));
		D3DDEVICE_CREATION_PARAMETERS CP;
		if (SUCCEEDED(ProxyInterface->GetCreationParameters(&CP)) &&
			SUCCEEDED(D3D->GetProxyInterface()->CheckDeviceFormat(CP.AdapterOrdinal, CP.DeviceType, D3DFMT_X8R8G8B8, D3DUSAGE_DEPTHSTENCIL, D3DRTYPE_TEXTURE, INTZ)))
			CreateFormat = INTZ;
	}

	IDirect3DTexture9 *TextureInterface = nullptr;

	const HRESULT hr = ProxyInterface->CreateTexture(Width, Height, Levels, Usage, CreateFormat, Pool, &TextureInterface, nullptr);
	if (FAILED(hr))
	{
		LogCreateFailure("CreateTexture", hr, Width, Height, Usage, CreateFormat, Pool); // WRAPPER
		return hr;
	}

	// SC_SHADOW_DUMP: the depth-reference rescale must match the shadow-map bit depth.
	if (IsShadowMapFormat(Format) && Debug::DumpEnabled()) // SHADOW
	{
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << "depth texture created: format=0x" << std::hex << Format << std::dec
			    << " (" << GetDepthStencilBitCount(Format) << "-bit) "
			    << Width << "x" << Height << " usage=0x" << std::hex << Usage << std::dec
			    << (CreateFormat != Format ? " -> substituted INTZ (SC_SHADOW_INTZ)" : "") << "\n";
	}

	*ppTexture = ProxyAddressLookupTable->FindAddress<Direct3DTexture8>(TextureInterface);

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::CreateVolumeTexture(UINT Width, UINT Height, UINT Depth, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DVolumeTexture8 **ppVolumeTexture)
{
	if (ppVolumeTexture == nullptr)
		return D3DERR_INVALIDCALL;

	if (Format == D3DFMT_UNKNOWN)
		return D3DERR_INVALIDCALL;

	*ppVolumeTexture = nullptr;

	IDirect3DVolumeTexture9 *TextureInterface = nullptr;

	const HRESULT hr = ProxyInterface->CreateVolumeTexture(Width, Height, Depth, Levels, Usage, Format, Pool, &TextureInterface, nullptr);
	if (FAILED(hr))
		return hr;

	*ppVolumeTexture = ProxyAddressLookupTable->FindAddress<Direct3DVolumeTexture8>(TextureInterface);

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::CreateCubeTexture(UINT EdgeLength, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DCubeTexture8 **ppCubeTexture)
{
	if (ppCubeTexture == nullptr)
		return D3DERR_INVALIDCALL;

	if (Format == D3DFMT_UNKNOWN)
		return D3DERR_INVALIDCALL;

	*ppCubeTexture = nullptr;

	IDirect3DCubeTexture9 *TextureInterface = nullptr;

	const HRESULT hr = ProxyInterface->CreateCubeTexture(EdgeLength, Levels, Usage, Format, Pool, &TextureInterface, nullptr);
	if (FAILED(hr))
		return hr;

	*ppCubeTexture = ProxyAddressLookupTable->FindAddress<Direct3DCubeTexture8>(TextureInterface);

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::CreateVertexBuffer(UINT Length, DWORD Usage, DWORD FVF, D3DPOOL Pool, IDirect3DVertexBuffer8 **ppVertexBuffer)
{
	if (ppVertexBuffer == nullptr)
		return D3DERR_INVALIDCALL;

	*ppVertexBuffer = nullptr;

	IDirect3DVertexBuffer9 *BufferInterface = nullptr;

	const HRESULT hr = ProxyInterface->CreateVertexBuffer(Length, Usage, FVF, Pool, &BufferInterface, nullptr);
	if (FAILED(hr))
	{
		LogCreateFailure("CreateVertexBuffer", hr, Length, 0, Usage, FVF, Pool); // WRAPPER
		return hr;
	}

	*ppVertexBuffer = ProxyAddressLookupTable->FindAddress<Direct3DVertexBuffer8>(BufferInterface);

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::CreateIndexBuffer(UINT Length, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DIndexBuffer8 **ppIndexBuffer)
{
	if (ppIndexBuffer == nullptr)
		return D3DERR_INVALIDCALL;

	*ppIndexBuffer = nullptr;

	IDirect3DIndexBuffer9 *BufferInterface = nullptr;

	const HRESULT hr = ProxyInterface->CreateIndexBuffer(Length, Usage, Format, Pool, &BufferInterface, nullptr);
	if (FAILED(hr))
	{
		LogCreateFailure("CreateIndexBuffer", hr, Length, 0, Usage, Format, Pool); // WRAPPER
		return hr;
	}

	*ppIndexBuffer = ProxyAddressLookupTable->FindAddress<Direct3DIndexBuffer8>(BufferInterface);

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::CreateRenderTarget(UINT Width, UINT Height, D3DFORMAT Format, D3DMULTISAMPLE_TYPE MultiSample, BOOL Lockable, IDirect3DSurface8 **ppSurface)
{
	if (ppSurface == nullptr)
		return D3DERR_INVALIDCALL;

	if (Format == D3DFMT_UNKNOWN)
		return D3DERR_INVALIDCALL;

	*ppSurface = nullptr;

	IDirect3DSurface9 *SurfaceInterface = nullptr;

	const HRESULT hr = ProxyInterface->CreateRenderTarget(Width, Height, Format, MultiSample, 0, Lockable, &SurfaceInterface, nullptr);
	if (FAILED(hr))
		return hr;

	*ppSurface = ProxyAddressLookupTable->FindAddress<Direct3DSurface8>(SurfaceInterface);

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::CreateDepthStencilSurface(UINT Width, UINT Height, D3DFORMAT Format, D3DMULTISAMPLE_TYPE MultiSample, IDirect3DSurface8 **ppSurface)
{
	if (ppSurface == nullptr)
		return D3DERR_INVALIDCALL;

	if (Format == D3DFMT_UNKNOWN)
		return D3DERR_INVALIDCALL;

	*ppSurface = nullptr;

	IDirect3DSurface9 *SurfaceInterface = nullptr;

	if (IDirect3DSurface9 *DepthSurf = Dof::OnCreateDepthStencil(ProxyInterface, Width, Height, Format, MultiSample)) // DOF
	{
		*ppSurface = ProxyAddressLookupTable->FindAddress<Direct3DSurface8>(DepthSurf);
		return D3D_OK;
	}

	HRESULT hr = ProxyInterface->CreateDepthStencilSurface(Width, Height, Format, MultiSample, 0, ZBufferDiscarding, &SurfaceInterface, nullptr);

	if (FAILED(hr))
		return hr;

	*ppSurface = ProxyAddressLookupTable->FindAddress<Direct3DSurface8>(SurfaceInterface);

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::CreateImageSurface(UINT Width, UINT Height, D3DFORMAT Format, IDirect3DSurface8 **ppSurface)
{
#ifndef D3D8TO9NOLOG
	LOG << "Redirecting '" << "IDirect3DDevice8::CreateImageSurface" << "(" << this << ", " << Width << ", " << Height << ", " << Format << ", " << ppSurface << ")' ..." << std::endl;
#endif

	if (ppSurface == nullptr)
		return D3DERR_INVALIDCALL;

	// Only 'CreateImageSurface' clears the content of ppSurface before checking if Format is equal to D3DFMT_UNKNOWN.
	*ppSurface = nullptr;

	if (Format == D3DFMT_UNKNOWN)
		return D3DERR_INVALIDCALL;

	IDirect3DSurface9 *SurfaceInterface = nullptr;

	const HRESULT hr = ProxyInterface->CreateOffscreenPlainSurface(Width, Height, Format, D3DPOOL_SYSTEMMEM, &SurfaceInterface, nullptr);

	if (FAILED(hr) && FAILED(ProxyInterface->CreateOffscreenPlainSurface(Width, Height, Format, D3DPOOL_SCRATCH, &SurfaceInterface, nullptr)))
	{
#ifndef D3D8TO9NOLOG
		LOG << "> 'IDirect3DDevice9::CreateOffscreenPlainSurface' failed with error code " << std::hex << hr << std::dec << "!" << std::endl;
#endif
		return hr;
	}

	*ppSurface = ProxyAddressLookupTable->FindAddress<Direct3DSurface8>(SurfaceInterface);

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::CopyRects(IDirect3DSurface8 *pSourceSurface, const RECT *pSourceRectsArray, UINT cRects, IDirect3DSurface8 *pDestinationSurface, const POINT *pDestPointsArray)
{
	if (pSourceSurface == nullptr || pDestinationSurface == nullptr || pSourceSurface == pDestinationSurface)
		return D3DERR_INVALIDCALL;

	auto pSourceSurfaceImpl = static_cast<Direct3DSurface8 *>(pSourceSurface);
	auto pDestinationSurfaceImpl = static_cast<Direct3DSurface8 *>(pDestinationSurface);

	D3DSURFACE_DESC SourceDesc, DestinationDesc;
	pSourceSurfaceImpl->GetProxyInterface()->GetDesc(&SourceDesc);
	pDestinationSurfaceImpl->GetProxyInterface()->GetDesc(&DestinationDesc);

	if (SourceDesc.Format != DestinationDesc.Format)
		return D3DERR_INVALIDCALL;

	if (GetDepthStencilBitCount(SourceDesc.Format) != 0)
		return D3DERR_INVALIDCALL;

	// A multisampled source can't be locked, read back or sub-rect StretchRect'd: resolve it
	// once into a cached 1x RT and copy from that.
	IDirect3DSurface9 *SourceInterface = pSourceSurfaceImpl->GetProxyInterface(); // WRAPPER

	HRESULT hr = D3DERR_INVALIDCALL;

	if (cRects == 0)
		cRects  = 1;

	for (UINT i = 0; i < cRects; i++)
	{
		RECT SourceRect, DestinationRect;

		if (pSourceRectsArray != nullptr)
		{
			SourceRect = pSourceRectsArray[i];
		}
		else
		{
			SourceRect.left = 0;
			SourceRect.right = SourceDesc.Width;
			SourceRect.top = 0;
			SourceRect.bottom = SourceDesc.Height;
		}

		if (pDestPointsArray != nullptr)
		{
			DestinationRect.left = pDestPointsArray[i].x;
			DestinationRect.right = DestinationRect.left + (SourceRect.right - SourceRect.left);
			DestinationRect.top = pDestPointsArray[i].y;
			DestinationRect.bottom = DestinationRect.top + (SourceRect.bottom - SourceRect.top);
		}
		else
		{
			DestinationRect = SourceRect;
		}

		if (SourceDesc.Pool == D3DPOOL_MANAGED || DestinationDesc.Pool != D3DPOOL_DEFAULT)
		{
			hr = D3DERR_INVALIDCALL;

			// UnrealEd hit-test readback: a default-pool RT isn't lockable, so the D3DX fallback below
			// fails or reads stale data.
			if (DestinationDesc.Pool == D3DPOOL_SYSTEMMEM &&
				SourceDesc.Pool == D3DPOOL_DEFAULT &&
				(SourceDesc.Usage & D3DUSAGE_RENDERTARGET) != 0 &&
				SourceDesc.Width == DestinationDesc.Width &&
				SourceDesc.Height == DestinationDesc.Height &&
				SourceRect.left == 0 && SourceRect.top == 0 &&
				SourceRect.right == static_cast<LONG>(SourceDesc.Width) &&
				SourceRect.bottom == static_cast<LONG>(SourceDesc.Height) &&
				DestinationRect.left == 0 && DestinationRect.top == 0)
			{
				hr = ProxyInterface->GetRenderTargetData(SourceInterface, pDestinationSurfaceImpl->GetProxyInterface()); // WRAPPER
			}

			if (FAILED(hr) && D3DXLoadSurfaceFromSurface != nullptr)
			{
				if (SUCCEEDED(D3DXLoadSurfaceFromSurface(pDestinationSurfaceImpl->GetProxyInterface(), nullptr, &DestinationRect, SourceInterface, nullptr, &SourceRect, D3DX_FILTER_NONE, 0)))
				{
					// Explicitly call AddDirtyRect on the surface
					void *pContainer = nullptr;
					if (SUCCEEDED(pDestinationSurfaceImpl->GetContainer(IID_IDirect3DTexture9, &pContainer)) && pContainer)
					{
						IDirect3DTexture9 *pTexture = (IDirect3DTexture9*)pContainer;
						pTexture->AddDirtyRect(&DestinationRect);
						pTexture->Release();
					}
					hr = D3D_OK;
				}
			}
		}
		else if (SourceDesc.Pool == D3DPOOL_DEFAULT)
		{
			hr = ProxyInterface->StretchRect(SourceInterface, &SourceRect, pDestinationSurfaceImpl->GetProxyInterface(), &DestinationRect, D3DTEXF_NONE);
		}
		else if (SourceDesc.Pool == D3DPOOL_SYSTEMMEM)
		{
			const POINT pt = { DestinationRect.left, DestinationRect.top };

			hr = ProxyInterface->UpdateSurface(SourceInterface, &SourceRect, pDestinationSurfaceImpl->GetProxyInterface(), &pt);
		}

		if (FAILED(hr))
		{
#ifndef D3D8TO9NOLOG
			LOG << "Failed to translate 'IDirect3DDevice8::CopyRects' call from '[" << SourceDesc.Width << "x" << SourceDesc.Height << ", " << SourceDesc.Format << ", " << SourceDesc.MultiSampleType << ", " << SourceDesc.Usage << ", " << SourceDesc.Pool << "]' to '[" << DestinationDesc.Width << "x" << DestinationDesc.Height << ", " << DestinationDesc.Format << ", " << DestinationDesc.MultiSampleType << ", " << DestinationDesc.Usage << ", " << DestinationDesc.Pool << "]'!" << std::endl;
#endif
			break;
		}
	}

	return hr;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::UpdateTexture(IDirect3DBaseTexture8 *pSourceTexture, IDirect3DBaseTexture8 *pDestinationTexture)
{
	if (pSourceTexture == nullptr || pDestinationTexture == nullptr || pSourceTexture->GetType() != pDestinationTexture->GetType())
		return D3DERR_INVALIDCALL;

	IDirect3DBaseTexture9 *SourceBaseTextureInterface, *DestinationBaseTextureInterface;

	switch (pSourceTexture->GetType())
	{
	case D3DRTYPE_TEXTURE:
		SourceBaseTextureInterface = static_cast<Direct3DTexture8 *>(pSourceTexture)->GetProxyInterface();
		DestinationBaseTextureInterface = static_cast<Direct3DTexture8 *>(pDestinationTexture)->GetProxyInterface();
		break;
	case D3DRTYPE_VOLUMETEXTURE:
		SourceBaseTextureInterface = static_cast<Direct3DVolumeTexture8 *>(pSourceTexture)->GetProxyInterface();
		DestinationBaseTextureInterface = static_cast<Direct3DVolumeTexture8 *>(pDestinationTexture)->GetProxyInterface();
		break;
	case D3DRTYPE_CUBETEXTURE:
		SourceBaseTextureInterface = static_cast<Direct3DCubeTexture8 *>(pSourceTexture)->GetProxyInterface();
		DestinationBaseTextureInterface = static_cast<Direct3DCubeTexture8 *>(pDestinationTexture)->GetProxyInterface();
		break;
	default:
		return D3DERR_INVALIDCALL;
	}

	return ProxyInterface->UpdateTexture(SourceBaseTextureInterface, DestinationBaseTextureInterface);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetFrontBuffer(IDirect3DSurface8 *pDestSurface)
{
	if (pDestSurface == nullptr)
		return D3DERR_INVALIDCALL;

	auto pDestSurfaceImpl = static_cast<Direct3DSurface8 *>(pDestSurface);
	return ProxyInterface->GetFrontBufferData(0, pDestSurfaceImpl->GetProxyInterface());
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::SetRenderTarget(IDirect3DSurface8 *pRenderTarget, IDirect3DSurface8 *pNewZStencil)
{
	HRESULT hr;

	IDirect3DSurface9 *RTInterface = (pRenderTarget != nullptr) ? static_cast<Direct3DSurface8 *>(pRenderTarget)->GetProxyInterface() : nullptr;
	IDirect3DSurface9 *ZStencilInterface = (pNewZStencil != nullptr) ? static_cast<Direct3DSurface8 *>(pNewZStencil)->GetProxyInterface() : nullptr;

	// NV: leaving the offscreen world RT for a z-less helper is the Xbox DOF composite point.
	Dof::OnLeaveWorldRT(ProxyInterface, RTInterface, pRenderTarget != nullptr, pNewZStencil == nullptr); // DOF

	if (pRenderTarget != nullptr)
	{
		hr = ProxyInterface->SetRenderTarget(0, RTInterface);
		if (FAILED(hr))
			return hr;
		Dof::OnRenderTargetSet(RTInterface); // DOF
		if (FrameDumpArmed && FrameDumpDrawCount <= 4000 && RTInterface != nullptr)
		{
			D3DSURFACE_DESC RTDesc = {};
			RTInterface->GetDesc(&RTDesc);
			std::ofstream DumpLog(Settings::Path("sc_frame_dump.log"), std::ios::app);
			if (DumpLog)
				DumpLog << "-- SETRT after draw #" << FrameDumpDrawCount
				        << " rt=" << RTDesc.Width << "x" << RTDesc.Height
				        << " z=" << (pNewZStencil != nullptr ? "set" : "null") << "\n";
		}
	}

	if (pNewZStencil != nullptr)
	{
		auto pNewZStencilImpl = static_cast<Direct3DSurface8 *>(pNewZStencil);

		// While swapped, the scratch is the main z to the game until the frame ends.
		Dof::RedirectZStencil(ZStencilInterface); // DOF

		hr = ProxyInterface->SetDepthStencilSurface(ZStencilInterface);
		if (FAILED(hr))
			return hr;
		Dof::OnZStencilSet(ZStencilInterface); // DOF

		D3DSURFACE_DESC8 Desc = {};
		pNewZStencilImpl->GetDesc(&Desc);

		// INTZ surfaces report 0 bits, which over-biased decals 256x.
		CurrentZBufferBitCount = GetDepthBitCountForBias(Desc.Format); // SHADOW
		if (Debug::DumpEnabled())
		{
			static DWORD LastLogged = 0xFFFFFFFF;
			if (CurrentZBufferBitCount != LastLogged)
			{
				LastLogged = CurrentZBufferBitCount;
				std::ofstream Log(Settings::LogPath(), std::ios::app);
				if (Log)
					Log << "depth-bias precision: main z format=0x" << std::hex << Desc.Format << std::dec
					    << " -> " << CurrentZBufferBitCount << "-bit"
					    << (GetDepthStencilBitCount(Desc.Format) == 0 ? "  (FOURCC depth, resolved)" : "")
					    << "\n";
			}
		}

		// Caster pass = a depth surface owned by a texture (ZBIAS can't mark it: it is 0 when the light's
		// Zbias is). The substituted DOF main z is also INTZ-owned and must be excluded.
		bool CasterPass = false;
		{
			IDirect3DTexture9 *Container = nullptr;
			if (!Dof::MainZBound() && IsShadowMapFormat(Desc.Format) &&
				SUCCEEDED(pNewZStencilImpl->GetProxyInterface()->GetContainer(IID_IDirect3DTexture9, reinterpret_cast<void **>(&Container))) && Container != nullptr)
				CasterPass = true;

			// Light-ID diagnostic: one caster pass per shadow light, in frame order.
			if (CasterPass && !Shadow::InCasterPass()) // SHADOW
			{
				Shadow::FlushBeforeCasterPass(ProxyInterface); // SHADOW
				Shadow::BeginCasterPass(); // SHADOW
				// Seed only; the light view is read at the pass's first draw (state blocks bypass SetTransform).
				Beam::OnCasterPassEnter(LastSetViewMatrix); // BEAM
				if (FrameDumpArmed)
				{
					std::ofstream DumpLog(Settings::Path("sc_frame_dump.log"), std::ios::app);
					if (DumpLog)
						DumpLog << "-- caster pass " << (Shadow::LightPassIndex() - 1) << " ENTER (fmt=0x"
						        << std::hex << Desc.Format << std::dec << ")\n";
				}
			}

			// Leaving a caster pass: its depth map is complete.
			if (!CasterPass && Shadow::InCasterPass() && FrameDumpArmed) // SHADOW
				DumpShadowCasterMapINTZ(Shadow::LightPassIndex() - 1);

			// Snapshot before a later pass overwrites the shared map.
			if (!CasterPass && Shadow::InCasterPass()) // SHADOW
				CaptureBeamSnapshotINTZ(Shadow::LightPassIndex() - 1);

			// Released on leave so it never pins a default-pool texture across Reset.
			Beam::SetCasterMap(CasterPass ? Container : nullptr); // BEAM
			if (!CasterPass && Container != nullptr)
				Container->Release();
		}
		Shadow::SetInCasterPass(CasterPass); // SHADOW

		if (Shadow::SlopeBias() != 0.0f)
		{
			// Slope-scaled bias only while rendering into the shadow map.
			const float Slope = CasterPass ? Shadow::SlopeBias() : 0.0f;
			ProxyInterface->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS, *reinterpret_cast<const DWORD *>(&Slope));
			if (CasterPass)
			{
				const float BiasConstUpload = Shadow::BiasConst();
				ProxyInterface->SetRenderState(D3DRS_DEPTHBIAS, *reinterpret_cast<const DWORD *>(&BiasConstUpload));

				if (Debug::DumpEnabled())
				{
					static bool Logged = false;
					if (!Logged)
					{
						Logged = true;
						std::ofstream Log(Settings::LogPath(), std::ios::app);
						if (Log)
							Log << "shadow caster pass detected: slope=" << Shadow::SlopeBias()
							    << " slopeBSP=" << Shadow::SlopeBiasBSP()
							    << " const=" << Shadow::BiasConst() << " applied\n";
					}
				}
			}
			else
				ProxyInterface->SetRenderState(D3DRS_DEPTHBIAS, CalcDepthBias(CurrentZBiasRenderState, CurrentZBufferBitCount));
		}
		else
			ProxyInterface->SetRenderState(D3DRS_DEPTHBIAS, CalcDepthBias(CurrentZBiasRenderState, CurrentZBufferBitCount));
	}
	else
	{
		ProxyInterface->SetDepthStencilSurface(nullptr);
		// Leaving a caster pass via a z-less bind still completes the map.
		if (Shadow::InCasterPass() && FrameDumpArmed) // SHADOW
			DumpShadowCasterMapINTZ(Shadow::LightPassIndex() - 1);
		if (Shadow::InCasterPass()) // SHADOW
			CaptureBeamSnapshotINTZ(Shadow::LightPassIndex() - 1);
		Beam::SetCasterMap(nullptr); // BEAM
		Shadow::SetInCasterPass(false); // SHADOW
		Dof::OnZStencilUnbound(); // DOF
	}

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetRenderTarget(IDirect3DSurface8 **ppRenderTarget)
{
	if (ppRenderTarget == nullptr)
		return D3DERR_INVALIDCALL;

	IDirect3DSurface9 *SurfaceInterface = nullptr;

	const HRESULT hr = ProxyInterface->GetRenderTarget(0, &SurfaceInterface);
	if (FAILED(hr))
		return hr;

	*ppRenderTarget = ProxyAddressLookupTable->FindAddress<Direct3DSurface8>(SurfaceInterface);

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetDepthStencilSurface(IDirect3DSurface8 **ppZStencilSurface)
{
	if (ppZStencilSurface == nullptr)
		return D3DERR_INVALIDCALL;

	IDirect3DSurface9 *SurfaceInterface = nullptr;

	const HRESULT hr = ProxyInterface->GetDepthStencilSurface(&SurfaceInterface);
	if (FAILED(hr))
		return hr;

	Dof::OnGetDepthStencil(SurfaceInterface); // DOF

	*ppZStencilSurface = ProxyAddressLookupTable->FindAddress<Direct3DSurface8>(SurfaceInterface);

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::BeginScene()
{
	return ProxyInterface->BeginScene();
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::EndScene()
{
	return ProxyInterface->EndScene();
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::Clear(DWORD Count, const D3DRECT *pRects, DWORD Flags, D3DCOLOR Color, float Z, DWORD Stencil)
{
	// Before a game Clear too, or the restore would resurrect the previous frame over it.
	PostFX::RestorePreFXBackBuffer(ProxyInterface); // POSTFX

	if (FrameDumpArmed && FrameDumpDrawCount <= 4000)
	{
		std::ofstream DumpLog(Settings::Path("sc_frame_dump.log"), std::ios::app);
		if (DumpLog)
		{
			D3DSURFACE_DESC RTDesc = {};
			IDirect3DSurface9 *RT = nullptr;
			if (SUCCEEDED(ProxyInterface->GetRenderTarget(0, &RT)) && RT != nullptr)
			{
				RT->GetDesc(&RTDesc);
				RT->Release();
			}
			DumpLog << "-- CLEAR after draw #" << FrameDumpDrawCount
			        << " flags=0x" << std::hex << Flags << std::dec
			        << " rt=" << RTDesc.Width << "x" << RTDesc.Height
			        << " ds=" << (Dof::MainZBound() ? "MAINZ" : "other/none")
			        << " rects=" << Count << "\n";
		}
	}

	// A main-z clear after the world is drawn swaps buffers instead (the driver rejects depth
	// StretchRect), so the world depth survives for the composite.
	Dof::OnClearZ(ProxyInterface, Count, Flags); // DOF

	return ProxyInterface->Clear(Count, pRects, Flags, Color, Z, Stencil);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::SetTransform(D3DTRANSFORMSTATETYPE State, const D3DMATRIX *pMatrix)
{
	// Fixed-function texture transforms generate the projective shadow lookup coordinate.
	if (pMatrix != nullptr && State >= D3DTS_TEXTURE0 && // SHADOW
		State < D3DTS_TEXTURE0 + SHADOW_ADDR_STAGES)
	{
		GameTexMatrix[State - D3DTS_TEXTURE0] = *pMatrix;
		GameTexMatrixSet[State - D3DTS_TEXTURE0] = true;
	}
	// Pass-enter seed only: the game may set the next projector's view before the pass exits,
	// so this must never overwrite the captured light view.
	if (pMatrix != nullptr && State == D3DTS_VIEW)
		std::memcpy(LastSetViewMatrix, pMatrix, sizeof(LastSetViewMatrix));
	return ProxyInterface->SetTransform(State, pMatrix);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetTransform(D3DTRANSFORMSTATETYPE State, D3DMATRIX *pMatrix)
{
	return ProxyInterface->GetTransform(State, pMatrix);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::MultiplyTransform(D3DTRANSFORMSTATETYPE State, const D3DMATRIX *pMatrix)
{
	return ProxyInterface->MultiplyTransform(State, pMatrix);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::SetViewport(const D3DVIEWPORT8 *pViewport)
{
	IDirect3DSurface9 *pCurrentRenderTarget = nullptr;
	if (SUCCEEDED(ProxyInterface->GetRenderTarget(0, &pCurrentRenderTarget)))
	{
		D3DSURFACE_DESC Desc;
		pCurrentRenderTarget->GetDesc(&Desc);

		pCurrentRenderTarget->Release();

		if (pViewport->Y + pViewport->Height > Desc.Height || pViewport->X + pViewport->Width > Desc.Width)
			return D3DERR_INVALIDCALL;
	}

	const HRESULT hr = ProxyInterface->SetViewport(pViewport);
	if (SUCCEEDED(hr))
	{
		Dof::OnSetViewport(pViewport); // DOF
	}
	return hr;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetViewport(D3DVIEWPORT8 *pViewport)
{
	return ProxyInterface->GetViewport(pViewport);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::SetMaterial(const D3DMATERIAL8 *pMaterial)
{
	return ProxyInterface->SetMaterial(pMaterial);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetMaterial(D3DMATERIAL8 *pMaterial)
{
	return ProxyInterface->GetMaterial(pMaterial);
}
// Outlives the device: D3DDrv's light cache survives Reset and device recreation.
static constexpr DWORD MAX_GAME_LIGHTS = 8;
static D3DLIGHT8 LastGameLight[MAX_GAME_LIGHTS] = {};
static bool HaveLastGameLight[MAX_GAME_LIGHTS] = {};

HRESULT STDMETHODCALLTYPE Direct3DDevice8::SetLight(DWORD Index, const D3DLIGHT8 *pLight)
{
	if (pLight == nullptr)
		return D3DERR_INVALIDCALL;

	D3DLIGHT8 Light = *pLight;

	// Make spot light work more like it did in Direct3D 8
	if (Light.Type == D3DLIGHTTYPE::D3DLIGHT_SPOT)
	{
		// Theta must be in the range from 0 through the value specified by Phi
		if (Light.Theta <= Light.Phi)
		{
			Light.Theta /= 1.75f;
		}
	}

	const HRESULT hr = ProxyInterface->SetLight(Index, &Light);
	if (SUCCEEDED(hr) && !IsRecordingState && Index < MAX_GAME_LIGHTS)
	{
		LastGameLight[Index] = Light;
		HaveLastGameLight[Index] = true;
		LightsOnDeviceMask |= 1u << Index;
	}
	return hr;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetLight(DWORD Index, D3DLIGHT8 *pLight)
{
	return ProxyInterface->GetLight(Index, pLight);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::LightEnable(DWORD Index, BOOL Enable)
{
	// D3DDrv skips SetLight for a slot whose cached light is unchanged, even on a new or Reset device;
	// enabling that empty slot gives D3D's default white directional light. Re-send the game's last light.
	if (Enable && !IsRecordingState && Index < MAX_GAME_LIGHTS &&
		!(LightsOnDeviceMask & (1u << Index)) && HaveLastGameLight[Index] &&
		SUCCEEDED(ProxyInterface->SetLight(Index, &LastGameLight[Index])))
		LightsOnDeviceMask |= 1u << Index;

	return ProxyInterface->LightEnable(Index, Enable);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetLightEnable(DWORD Index, BOOL *pEnable)
{
	return ProxyInterface->GetLightEnable(Index, pEnable);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::SetClipPlane(DWORD Index, const float *pPlane)
{
	if (pPlane == nullptr || Index >= MAX_CLIP_PLANES)
		return D3DERR_INVALIDCALL;

	memcpy(StoredClipPlanes[Index], pPlane, sizeof(StoredClipPlanes[0]));
	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetClipPlane(DWORD Index, float *pPlane)
{
	if (pPlane == nullptr || Index >= MAX_CLIP_PLANES)
		return D3DERR_INVALIDCALL;

	memcpy(pPlane, StoredClipPlanes[Index], sizeof(StoredClipPlanes[0]));
	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::SetRenderState(D3DRENDERSTATETYPE State, DWORD Value)
{
	HRESULT hr;

	// SC_FOGDUMP: game writes only (the wrapper's own go straight to the proxy), deduped on (state,value).
	if (Fog::DumpEnabled()) // FOG
	{
		if (const char *const Name = Fog::StateName(State))
		{
			static std::set<std::pair<DWORD, DWORD>> SeenFogWrites;
			static int FogWritesLogged = 0;
			const std::pair<DWORD, DWORD> Key(static_cast<DWORD>(State), Value);
			if (FogWritesLogged < 64 && SeenFogWrites.insert(Key).second)
			{
				++FogWritesLogged;
				std::ofstream Log(Settings::LogPath(), std::ios::app);
				if (Log)
					Log << "SC_FOGDUMP: game set D3DRS_" << Name << " = "
					    << Fog::StateValue(State, Value)
					    << (IsRecordingState ? "  [inside a state block]" : "") << "\n";
			}
		}
	}

	// Mirror the states the per-draw hooks read; not while recording (those writes go into the block).
	if (!IsRecordingState)
	{
		switch (static_cast<DWORD>(State))
		{
		case D3DRS_FOGENABLE:        MirrorFogEnable = Value; break;
		case D3DRS_FOGCOLOR:         MirrorFogColor = Value; break;
		case D3DRS_ALPHABLENDENABLE: MirrorAlphaBlendEnable = Value; break;
		case D3DRS_SRCBLEND:         MirrorSrcBlend = Value; break;
		case D3DRS_DESTBLEND:        MirrorDestBlend = Value; break;
		case D3DRS_ZWRITEENABLE:     MirrorZWriteEnable = Value; break;
		}
	}

	switch (static_cast<DWORD>(State))
	{
	case D3DRS_ZVISIBLE:
	case D3DRS_PATCHSEGMENTS:
	case D3DRS_LINEPATTERN:
		return D3D_OK;
	case D3DRS_ZENABLE:
		// View-Z reconstruction differs for w-buffered (linear) and z-buffered depth.
		if (!IsRecordingState)
			Dof::SetUsesWBuffer(Value == D3DZB_USEW); // DOF
		return ProxyInterface->SetRenderState(State, Value);
	case D3DRS_ZFUNC:
		// UI draws with zfunc=ALWAYS; only z-tested draws count as a rendered world.
		if (!IsRecordingState)
			Dof::SetZFuncAlways(Value == D3DCMP_ALWAYS); // DOF
		return ProxyInterface->SetRenderState(State, Value);
	case D3DRS_SOFTWAREVERTEXPROCESSING:
		// SWVP can be modified by this render state only on devices
		// created with the D3DCREATE_MIXED_VERTEXPROCESSING flag
		if (IsMixedVertexProcessingDevice)
			return ProxyInterface->SetSoftwareVertexProcessing(static_cast<BOOL>(Value));
		return D3D_OK;
	case D3DRS_EDGEANTIALIAS:
		return ProxyInterface->SetRenderState(D3DRS_ANTIALIASEDLINEENABLE, Value);
	case D3DRS_CLIPPLANEENABLE:
		hr = ProxyInterface->SetRenderState(State, Value);
		if (SUCCEEDED(hr))
			ClipPlaneRenderState = Value;
		return hr;
	case D3DRS_ZBIAS:
		CurrentZBiasRenderState = Value;
		// SC_SHADOW_DUMP: shows whether the lights' Zbias property flows through ZBIAS.
		if (Debug::DumpEnabled()) // SHADOW
		{
			static std::set<DWORD> SeenZBias;
			if (SeenZBias.insert(Value).second && SeenZBias.size() <= 32)
			{
				std::ofstream Log(Settings::LogPath(), std::ios::app);
				if (Log)
					Log << "game set D3DRS_ZBIAS = " << Value
					    << " (as float bits: " << *reinterpret_cast<const float *>(&Value) << ")\n";
			}
		}
		// In the caster pass the slope-scaled bias owns the depth offset: swallow the game's ZBIAS.
		if (Shadow::SlopeBias() != 0.0f && Shadow::InCasterPass())
			return D3D_OK;
		Value = CalcDepthBias(Value, CurrentZBufferBitCount);
		State = D3DRS_DEPTHBIAS;
	default:
		return ProxyInterface->SetRenderState(State, Value);
	}
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetRenderState(D3DRENDERSTATETYPE State, DWORD *pValue)
{
	if (pValue == nullptr)
		return D3DERR_INVALIDCALL;

	*pValue = 0;

	switch (static_cast<DWORD>(State))
	{
	case D3DRS_ZVISIBLE:
	case D3DRS_LINEPATTERN:
		*pValue = 0;
		return D3D_OK;
	case D3DRS_EDGEANTIALIAS:
		return ProxyInterface->GetRenderState(D3DRS_ANTIALIASEDLINEENABLE, pValue);
	case D3DRS_ZBIAS:
		*pValue = CurrentZBiasRenderState;
		return D3D_OK;
	case D3DRS_SOFTWAREVERTEXPROCESSING:
		*pValue = static_cast<DWORD>(ProxyInterface->GetSoftwareVertexProcessing());
		return D3D_OK;
	case D3DRS_PATCHSEGMENTS:
		*pValue = 1;
		return D3D_OK;
	default:
		return ProxyInterface->GetRenderState(State, pValue);
	}
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::BeginStateBlock()
{
	if (IsRecordingState)
		return D3DERR_INVALIDCALL;

	HRESULT hr = ProxyInterface->BeginStateBlock();

	if (SUCCEEDED(hr))
		IsRecordingState = true;

	return hr;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::EndStateBlock(DWORD *pToken)
{
	if (pToken == nullptr)
		return D3DERR_INVALIDCALL;

	if (!IsRecordingState)
		return D3DERR_INVALIDCALL;

	HRESULT hr = ProxyInterface->EndStateBlock(reinterpret_cast<IDirect3DStateBlock9**>(pToken));

	if (SUCCEEDED(hr))
	{
		StateBlockTokens.insert(*pToken);
		IsRecordingState = false;
	}

	return hr;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::ApplyStateBlock(DWORD Token)
{
	if (Token == 0)
		return D3DERR_INVALIDCALL;

	if (IsRecordingState)
		return D3DERR_INVALIDCALL;

	if (StateBlockTokens.find(Token) == StateBlockTokens.end())
		return D3D_OK;

	const HRESULT hr = reinterpret_cast<IDirect3DStateBlock9 *>(Token)->Apply();
	// State blocks replay render states without passing through SetRenderState.
	if (SUCCEEDED(hr))
		SyncRenderStateMirror(); // WRAPPER
	return hr;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::CaptureStateBlock(DWORD Token)
{
	if (Token == 0)
		return D3DERR_INVALIDCALL;

	if (IsRecordingState)
		return D3DERR_INVALIDCALL;

	if (StateBlockTokens.find(Token) == StateBlockTokens.end())
		return D3D_OK;

	return reinterpret_cast<IDirect3DStateBlock9 *>(Token)->Capture();
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::DeleteStateBlock(DWORD Token)
{
	if (Token == 0)
		return D3DERR_INVALIDCALL;

	if (IsRecordingState)
		return D3DERR_INVALIDCALL;

	if (StateBlockTokens.find(Token) == StateBlockTokens.end())
		return D3D_OK;

	reinterpret_cast<IDirect3DStateBlock9 *>(Token)->Release();

	StateBlockTokens.erase(Token);

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::CreateStateBlock(D3DSTATEBLOCKTYPE Type, DWORD *pToken)
{
#ifndef D3D8TO9NOLOG
	LOG << "Redirecting '" << "IDirect3DDevice8::CreateStateBlock" << "(" << Type << ", " << pToken << ")' ..." << std::endl;
#endif

	if (pToken == nullptr)
		return D3DERR_INVALIDCALL;

	if (IsRecordingState)
		return D3DERR_INVALIDCALL;

	HRESULT hr = ProxyInterface->CreateStateBlock(Type, reinterpret_cast<IDirect3DStateBlock9 **>(pToken));

	if (SUCCEEDED(hr))
		StateBlockTokens.insert(*pToken);

	return hr;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::SetClipStatus(const D3DCLIPSTATUS8 *pClipStatus)
{
	return ProxyInterface->SetClipStatus(pClipStatus);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetClipStatus(D3DCLIPSTATUS8 *pClipStatus)
{
	return ProxyInterface->GetClipStatus(pClipStatus);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetTexture(DWORD Stage, IDirect3DBaseTexture8 **ppTexture)
{
	if (ppTexture == nullptr)
		return D3DERR_INVALIDCALL;

	*ppTexture = nullptr;

	IDirect3DBaseTexture9 *BaseTextureInterface = nullptr;

	const HRESULT hr = ProxyInterface->GetTexture(Stage, &BaseTextureInterface);
	if (FAILED(hr))
		return hr;

	if (BaseTextureInterface != nullptr)
	{
		IDirect3DTexture9 *TextureInterface = nullptr;
		IDirect3DCubeTexture9 *CubeTextureInterface = nullptr;
		IDirect3DVolumeTexture9 *VolumeTextureInterface = nullptr;

		switch (BaseTextureInterface->GetType())
		{
		case D3DRTYPE_TEXTURE:
			BaseTextureInterface->QueryInterface(IID_PPV_ARGS(&TextureInterface));
			*ppTexture = ProxyAddressLookupTable->FindAddress<Direct3DTexture8>(TextureInterface);
			BaseTextureInterface->Release();
			break;
		case D3DRTYPE_VOLUMETEXTURE:
			BaseTextureInterface->QueryInterface(IID_PPV_ARGS(&VolumeTextureInterface));
			*ppTexture = ProxyAddressLookupTable->FindAddress<Direct3DVolumeTexture8>(VolumeTextureInterface);
			BaseTextureInterface->Release();
			break;
		case D3DRTYPE_CUBETEXTURE:
			BaseTextureInterface->QueryInterface(IID_PPV_ARGS(&CubeTextureInterface));
			*ppTexture = ProxyAddressLookupTable->FindAddress<Direct3DCubeTexture8>(CubeTextureInterface);
			BaseTextureInterface->Release();
			break;
		default:
			BaseTextureInterface->Release();
			return D3DERR_INVALIDCALL;
		}
	}

	return D3D_OK;
}

// Called at create, Reset and ApplyStateBlock: the only points that bypass SetRenderState.
void Direct3DDevice8::SyncRenderStateMirror()
{
	ProxyInterface->GetRenderState(D3DRS_FOGENABLE, &MirrorFogEnable);
	ProxyInterface->GetRenderState(D3DRS_FOGCOLOR, &MirrorFogColor);
	ProxyInterface->GetRenderState(D3DRS_ALPHABLENDENABLE, &MirrorAlphaBlendEnable);
	ProxyInterface->GetRenderState(D3DRS_SRCBLEND, &MirrorSrcBlend);
	ProxyInterface->GetRenderState(D3DRS_DESTBLEND, &MirrorDestBlend);
	ProxyInterface->GetRenderState(D3DRS_ZWRITEENABLE, &MirrorZWriteEnable);
	DWORD ZEnable = 0, ZFunc = 0;
	ProxyInterface->GetRenderState(D3DRS_ZENABLE, &ZEnable);
	ProxyInterface->GetRenderState(D3DRS_ZFUNC, &ZFunc);
	Dof::SetUsesWBuffer(ZEnable == D3DZB_USEW); // DOF
	Dof::SetZFuncAlways(ZFunc == D3DCMP_ALWAYS); // DOF
}

// For the wrapper's own save/restore overrides: keeps the mirror equal to the live device value.
void Direct3DDevice8::SetRenderStateMirrored(D3DRENDERSTATETYPE State, DWORD Value)
{
	ProxyInterface->SetRenderState(State, Value);
	switch (static_cast<DWORD>(State))
	{
	case D3DRS_FOGENABLE:        MirrorFogEnable = Value; break;
	case D3DRS_FOGCOLOR:         MirrorFogColor = Value; break;
	case D3DRS_ALPHABLENDENABLE: MirrorAlphaBlendEnable = Value; break;
	case D3DRS_SRCBLEND:         MirrorSrcBlend = Value; break;
	case D3DRS_DESTBLEND:        MirrorDestBlend = Value; break;
	case D3DRS_ZWRITEENABLE:     MirrorZWriteEnable = Value; break;
	}
}

HRESULT STDMETHODCALLTYPE Direct3DDevice8::SetTexture(DWORD Stage, IDirect3DBaseTexture8 *pTexture)
{
	IDirect3DBaseTexture9 *BaseTextureInterface = nullptr;
	bool IsDepthTexture = false; // SHADOW

	if (pTexture != nullptr)
	{
		switch (pTexture->GetType())
		{
		case D3DRTYPE_TEXTURE:
		{
			Direct3DTexture8 *const TextureWrapper = static_cast<Direct3DTexture8 *>(pTexture);
			BaseTextureInterface = TextureWrapper->GetProxyInterface();

			// Not cacheable on the wrapper: D3D9 can recycle the texture's address under the same wrapper.
			// FOURCC formats report 0 bits and fall back to 24-bit downstream.
			D3DSURFACE_DESC LevelDesc;
			if (SUCCEEDED(TextureWrapper->GetProxyInterface()->GetLevelDesc(0, &LevelDesc)) && IsShadowMapFormat(LevelDesc.Format)) // SHADOW
			{
				IsDepthTexture = true;
				Shadow::SetMapDesc(GetDepthStencilBitCount(LevelDesc.Format), LevelDesc.Width, LevelDesc.Height); // SHADOW
			}
			break;
		}
		case D3DRTYPE_VOLUMETEXTURE:
			BaseTextureInterface = static_cast<Direct3DVolumeTexture8 *>(pTexture)->GetProxyInterface();
			break;
		case D3DRTYPE_CUBETEXTURE:
			BaseTextureInterface = static_cast<Direct3DCubeTexture8 *>(pTexture)->GetProxyInterface();
			break;
		default:
			return D3DERR_INVALIDCALL;
		}
	}

	BaseTextureInterface = GlowResolution::OnBind(ProxyInterface, Stage, BaseTextureInterface); // GLOW

	const HRESULT hr = ProxyInterface->SetTexture(Stage, BaseTextureInterface);

	if (SUCCEEDED(hr))
		Aniso::OnTextureBound(ProxyInterface, Stage, IsDepthTexture); // ANISO

	// Stage 2 carries the depth map during beam volume draws.
	if (Stage == 2 && SUCCEEDED(hr))
		Beam::SetMapOnStage2(IsDepthTexture); // BEAM

	// Only stage 0 decides a shadow-map sampling pass; ReevaluateShadowPS owns the PS and TTFF state.
	if (Stage == 0 && SUCCEEDED(hr))
	{
		if (IsDepthTexture && !Shadow::MapBound())
		{
			Shadow::SetMapBound(true); // SHADOW
			ApplyForcedShadowSampler();
			DumpCurrentShadowShader();
			ReevaluateShadowPS();
		}
		else if (!IsDepthTexture && Shadow::MapBound())
		{
			Shadow::SetMapBound(false); // SHADOW
			RestoreGameShadowSampler();
			ReevaluateShadowPS();
		}
	}

	return hr;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD *pValue)
{
	switch (static_cast<DWORD>(Type))
	{
	case D3DTSS_ADDRESSU:
		return ProxyInterface->GetSamplerState(Stage, D3DSAMP_ADDRESSU, pValue);
	case D3DTSS_ADDRESSV:
		return ProxyInterface->GetSamplerState(Stage, D3DSAMP_ADDRESSV, pValue);
	case D3DTSS_ADDRESSW:
		return ProxyInterface->GetSamplerState(Stage, D3DSAMP_ADDRESSW, pValue);
	case D3DTSS_BORDERCOLOR:
		return ProxyInterface->GetSamplerState(Stage, D3DSAMP_BORDERCOLOR, pValue);
	case D3DTSS_MAGFILTER:
		return ProxyInterface->GetSamplerState(Stage, D3DSAMP_MAGFILTER, pValue);
	case D3DTSS_MINFILTER:
		if (Aniso::OnGetMinFilter(Stage, pValue)) // ANISO
			return D3D_OK;
		return ProxyInterface->GetSamplerState(Stage, D3DSAMP_MINFILTER, pValue);
	case D3DTSS_MIPFILTER:
		return ProxyInterface->GetSamplerState(Stage, D3DSAMP_MIPFILTER, pValue);
	case D3DTSS_MIPMAPLODBIAS:
		return ProxyInterface->GetSamplerState(Stage, D3DSAMP_MIPMAPLODBIAS, pValue);
	case D3DTSS_MAXMIPLEVEL:
		return ProxyInterface->GetSamplerState(Stage, D3DSAMP_MAXMIPLEVEL, pValue);
	case D3DTSS_MAXANISOTROPY:
		if (Aniso::OnGetMaxAnisotropy(Stage, pValue)) // ANISO
			return D3D_OK;
		return ProxyInterface->GetSamplerState(Stage, D3DSAMP_MAXANISOTROPY, pValue);
	case D3DTSS_TEXTURETRANSFORMFLAGS:
		if (Shadow::OnGetTextureTransformFlags(Stage, pValue)) // SHADOW
			return D3D_OK;
		return ProxyInterface->GetTextureStageState(Stage, Type, pValue);
	default:
		return ProxyInterface->GetTextureStageState(Stage, Type, pValue);
	}
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::SetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD Value)
{
	switch (static_cast<DWORD>(Type))
	{
	case D3DTSS_ADDRESSU:
		if (Shadow::OnSetSamplerAddress(Stage, Type, Value)) // SHADOW
			return D3D_OK;
		return ProxyInterface->SetSamplerState(Stage, D3DSAMP_ADDRESSU, Value);
	case D3DTSS_ADDRESSV:
		if (Shadow::OnSetSamplerAddress(Stage, Type, Value)) // SHADOW
			return D3D_OK;
		return ProxyInterface->SetSamplerState(Stage, D3DSAMP_ADDRESSV, Value);
	case D3DTSS_ADDRESSW:
		if (Shadow::OnSetSamplerAddress(Stage, Type, Value)) // SHADOW
			return D3D_OK;
		return ProxyInterface->SetSamplerState(Stage, D3DSAMP_ADDRESSW, Value);
	case D3DTSS_BORDERCOLOR:
		if (Shadow::OnSetSamplerAddress(Stage, Type, Value)) // SHADOW
			return D3D_OK;
		return ProxyInterface->SetSamplerState(Stage, D3DSAMP_BORDERCOLOR, Value);
	case D3DTSS_MAGFILTER:
		if (Value == D3DTEXF_FLATCUBIC || Value == D3DTEXF_GAUSSIANCUBIC)
			Value = D3DTEXF_LINEAR;
		return ProxyInterface->SetSamplerState(Stage, D3DSAMP_MAGFILTER, Value);
	case D3DTSS_MINFILTER:
		return ProxyInterface->SetSamplerState(Stage, D3DSAMP_MINFILTER, Aniso::OnSetMinFilter(Stage, Value)); // ANISO
	case D3DTSS_MIPFILTER:
		return ProxyInterface->SetSamplerState(Stage, D3DSAMP_MIPFILTER, Value);
	case D3DTSS_MIPMAPLODBIAS:
		return ProxyInterface->SetSamplerState(Stage, D3DSAMP_MIPMAPLODBIAS, Value);
	case D3DTSS_MAXMIPLEVEL:
		return ProxyInterface->SetSamplerState(Stage, D3DSAMP_MAXMIPLEVEL, Value);
	case D3DTSS_MAXANISOTROPY:
		return ProxyInterface->SetSamplerState(Stage, D3DSAMP_MAXANISOTROPY, Aniso::OnSetMaxAnisotropy(Stage, Value)); // ANISO
	case D3DTSS_TEXTURETRANSFORMFLAGS:
		if (Shadow::OnSetTextureTransformFlags(Stage, Value)) // SHADOW
			return D3D_OK;
		return ProxyInterface->SetTextureStageState(Stage, D3DTSS_TEXTURETRANSFORMFLAGS, Value);
	default:
		return ProxyInterface->SetTextureStageState(Stage, Type, Value);
	}
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::ValidateDevice(DWORD *pNumPasses)
{
	return ProxyInterface->ValidateDevice(pNumPasses);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetInfo(DWORD DevInfoID, void *pDevInfoStruct, DWORD DevInfoStructSize)
{
#ifndef D3D8TO9NOLOG
	LOG << "Redirecting '" << "IDirect3DDevice8::GetInfo" << "(" << this << ", " << DevInfoID << ", " << pDevInfoStruct << ", " << DevInfoStructSize << ")' ..." << std::endl;
#endif

	if (pDevInfoStruct == nullptr || DevInfoStructSize == 0)
		return D3DERR_INVALIDCALL;

	HRESULT hr;
	IDirect3DQuery9 *pQuery = nullptr;

	switch (DevInfoID)
	{
		case 0:
		case D3DDEVINFOID_TEXTUREMANAGER:
		case D3DDEVINFOID_D3DTEXTUREMANAGER:
		case D3DDEVINFOID_TEXTURING:
			return E_FAIL; // Unsupported query IDs

		case D3DDEVINFOID_VCACHE:
			hr = ProxyInterface->CreateQuery(D3DQUERYTYPE_VCACHE, &pQuery);

			if (FAILED(hr))
			{
				if (DevInfoStructSize != sizeof(D3DDEVINFO_VCACHE))
					return D3DERR_INVALIDCALL;

				// The contents of pDevInfoStruct are zeroed before return
				memset(pDevInfoStruct, 0, sizeof(D3DDEVINFO_VCACHE));
				return S_FALSE;
			}

			break;

		case D3DDEVINFOID_RESOURCEMANAGER:
			hr = ProxyInterface->CreateQuery(D3DQUERYTYPE_RESOURCEMANAGER, &pQuery);
			break;

		case D3DDEVINFOID_VERTEXSTATS:
			hr = ProxyInterface->CreateQuery(D3DQUERYTYPE_VERTEXSTATS, &pQuery);
			break;

		default: // D3DDEVINFOID_UNKNOWN
			return E_FAIL;
	}

	if ((FAILED(hr)))
	{
		if (hr == D3DERR_NOTAVAILABLE)
		{
			return E_FAIL;
		}
		else
		{
			return S_FALSE;
		}
	}

	if (pQuery != nullptr)
	{
		pQuery->Issue(D3DISSUE_END);
		hr = pQuery->GetData(pDevInfoStruct, DevInfoStructSize, D3DGETDATA_FLUSH);

		pQuery->Release();
	}

	return hr;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::SetPaletteEntries(UINT PaletteNumber, const PALETTEENTRY *pEntries)
{
	if (pEntries == nullptr)
		return D3DERR_INVALIDCALL;

	return ProxyInterface->SetPaletteEntries(PaletteNumber, pEntries);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetPaletteEntries(UINT PaletteNumber, PALETTEENTRY *pEntries)
{
	if (pEntries == nullptr)
		return D3DERR_INVALIDCALL;

	return ProxyInterface->GetPaletteEntries(PaletteNumber, pEntries);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::SetCurrentTexturePalette(UINT PaletteNumber)
{
	if (!IsPaletteSupported)
		return D3DERR_INVALIDCALL;

	return ProxyInterface->SetCurrentTexturePalette(PaletteNumber);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetCurrentTexturePalette(UINT *pPaletteNumber)
{
	if (!IsPaletteSupported)
		return D3DERR_INVALIDCALL;

	return ProxyInterface->GetCurrentTexturePalette(pPaletteNumber);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::DrawPrimitive(D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex, UINT PrimitiveCount)
{
	PostFX::RestorePreFXBackBuffer(ProxyInterface); // POSTFX
	Dof::OnDrawGate(ProxyInterface, CurrentPixelShaderHandle); // DOF
	PostFX::MarkFrameDirty(); // POSTFX
	Dof::OnMainZDraw(ProxyInterface, CurrentVertexShaderHandle); // DOF
	ApplyClipPlanes();
	LogFrameDumpDraw("DP", PrimitiveType, PrimitiveCount);
	CaptureCasterPassViewMaybe(); // BEAM
	DWORD SavedBlend = 0, SavedTTFF[SHADOW_ADDR_STAGES] = {};
	const bool BlendOverridden = BeginShadowDraw(SavedBlend);
	bool BeamTTFFOverridden = false, BeamPSOverridden = false;
	BeginBeamDraw(SavedTTFF, BeamTTFFOverridden, BeamPSOverridden);
	// Grazing BSP caster fans get a slope bias that erases them from the map (light leaks
	// through walls); use the BSP slope value for this draw.
	const bool CasterBSPOverridden = BeginCasterBSPDraw();
	SpecFixState SpecSaved;
	SpecSaved.BSPSurface = (PrimitiveType == D3DPT_TRIANGLEFAN);
	BeginSpecFixDraw(SpecSaved);
	if (SpecCaptureArmed)
	{
		SpecCaptureDraw Cap;
		Cap.Func = "DP"; Cap.PrimType = PrimitiveType; Cap.PrimCount = PrimitiveCount;
		Cap.Indexed = false; Cap.StartVertex = StartVertex;
		MaybeCaptureSpecularDraw(Cap);
	}
	// SC_FOGNEUTRAL last in, first out: it must observe the FINAL blend state.
	Fog::State FogSaved; // FOG
	Fog::OnBeginDraw(ProxyInterface, FogSaved, IsRecordingState,
		MirrorFogEnable, MirrorFogColor, MirrorAlphaBlendEnable, MirrorSrcBlend, MirrorDestBlend, CurrentVSIsSpecPass);
	Fog::DrawFogOnly(ProxyInterface, FogSaved, D3DBLENDOP_REVSUBTRACT, PrimitiveType, StartVertex, PrimitiveCount); // FOG
	ProxyInterface->DrawPrimitive(PrimitiveType, StartVertex, PrimitiveCount);
	Fog::DrawFogOnly(ProxyInterface, FogSaved, D3DBLENDOP_ADD, PrimitiveType, StartVertex, PrimitiveCount); // FOG
	Fog::OnEndDraw(ProxyInterface, FogSaved); // FOG
	EndSpecFixDraw(SpecSaved);
	EndCasterBSPDraw(CasterBSPOverridden);
	EndBeamDraw(BeamTTFFOverridden, SavedTTFF, BeamPSOverridden);
	EndShadowDraw(BlendOverridden, SavedBlend);
	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::DrawIndexedPrimitive(D3DPRIMITIVETYPE PrimitiveType, UINT MinIndex, UINT NumVertices, UINT StartIndex, UINT PrimitiveCount)
{
	PostFX::RestorePreFXBackBuffer(ProxyInterface); // POSTFX
	Dof::OnDrawGate(ProxyInterface, CurrentPixelShaderHandle); // DOF
	PostFX::MarkFrameDirty(); // POSTFX
	Dof::OnMainZDraw(ProxyInterface, CurrentVertexShaderHandle); // DOF
	ApplyClipPlanes();
	LogFrameDumpDraw("DIP", PrimitiveType, PrimitiveCount);
	CaptureCasterPassViewMaybe(); // BEAM
	DWORD SavedBlend = 0, SavedTTFF[SHADOW_ADDR_STAGES] = {};
	const bool BlendOverridden = BeginShadowDraw(SavedBlend);
	bool BeamTTFFOverridden = false, BeamPSOverridden = false;
	BeginBeamDraw(SavedTTFF, BeamTTFFOverridden, BeamPSOverridden);
	SpecFixState SpecSaved;
	BeginSpecFixDraw(SpecSaved);
	if (SpecCaptureArmed)
	{
		SpecCaptureDraw Cap;
		Cap.Func = "DIP"; Cap.PrimType = PrimitiveType; Cap.PrimCount = PrimitiveCount;
		Cap.Indexed = true; Cap.MinIndex = MinIndex; Cap.NumVertices = NumVertices;
		Cap.StartIndex = StartIndex; Cap.BaseVertexIndex = CurrentBaseVertexIndex;
		MaybeCaptureSpecularDraw(Cap);
	}
	// SC_FOGNEUTRAL last in, first out: it must observe the FINAL blend state.
	Fog::State FogSaved; // FOG
	Fog::OnBeginDraw(ProxyInterface, FogSaved, IsRecordingState,
		MirrorFogEnable, MirrorFogColor, MirrorAlphaBlendEnable, MirrorSrcBlend, MirrorDestBlend, CurrentVSIsSpecPass);
	ProxyInterface->DrawIndexedPrimitive(PrimitiveType, CurrentBaseVertexIndex, MinIndex, NumVertices, StartIndex, PrimitiveCount);
	Fog::OnEndDraw(ProxyInterface, FogSaved); // FOG
	EndSpecFixDraw(SpecSaved);
	EndBeamDraw(BeamTTFFOverridden, SavedTTFF, BeamPSOverridden);
	EndShadowDraw(BlendOverridden, SavedBlend);
	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::DrawPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType, UINT PrimitiveCount, const void *pVertexStreamZeroData, UINT VertexStreamZeroStride)
{
	PostFX::RestorePreFXBackBuffer(ProxyInterface); // POSTFX
	Dof::OnDrawGate(ProxyInterface, CurrentPixelShaderHandle); // DOF
	PostFX::MarkFrameDirty(); // POSTFX
	Dof::OnMainZDraw(ProxyInterface, CurrentVertexShaderHandle); // DOF
	ApplyClipPlanes();
	LogFrameDumpDraw("DPUP", PrimitiveType, PrimitiveCount);
	CaptureCasterPassViewMaybe(); // BEAM
	DWORD SavedBlend = 0, SavedTTFF[SHADOW_ADDR_STAGES] = {};
	const bool BlendOverridden = BeginShadowDraw(SavedBlend);
	bool BeamTTFFOverridden = false, BeamPSOverridden = false;
	BeginBeamDraw(SavedTTFF, BeamTTFFOverridden, BeamPSOverridden);
	SpecFixState SpecSaved;
	BeginSpecFixDraw(SpecSaved);
	if (SpecCaptureArmed)
	{
		SpecCaptureDraw Cap;
		Cap.Func = "DPUP"; Cap.PrimType = PrimitiveType; Cap.PrimCount = PrimitiveCount;
		Cap.Indexed = false; Cap.UPVertexData = pVertexStreamZeroData; Cap.UPVertexStride = VertexStreamZeroStride;
		MaybeCaptureSpecularDraw(Cap);
	}
	// SC_FOGNEUTRAL last in, first out: it must observe the FINAL blend state.
	Fog::State FogSaved; // FOG
	Fog::OnBeginDraw(ProxyInterface, FogSaved, IsRecordingState,
		MirrorFogEnable, MirrorFogColor, MirrorAlphaBlendEnable, MirrorSrcBlend, MirrorDestBlend, CurrentVSIsSpecPass);
	ProxyInterface->DrawPrimitiveUP(PrimitiveType, PrimitiveCount, pVertexStreamZeroData, VertexStreamZeroStride);
	Fog::OnEndDraw(ProxyInterface, FogSaved); // FOG
	EndSpecFixDraw(SpecSaved);
	EndBeamDraw(BeamTTFFOverridden, SavedTTFF, BeamPSOverridden);
	EndShadowDraw(BlendOverridden, SavedBlend);
	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType, UINT MinVertexIndex, UINT NumVertexIndices, UINT PrimitiveCount, const void *pIndexData, D3DFORMAT IndexDataFormat, const void *pVertexStreamZeroData, UINT VertexStreamZeroStride)
{
	PostFX::RestorePreFXBackBuffer(ProxyInterface); // POSTFX
	Dof::OnDrawGate(ProxyInterface, CurrentPixelShaderHandle); // DOF
	PostFX::MarkFrameDirty(); // POSTFX
	Dof::OnMainZDraw(ProxyInterface, CurrentVertexShaderHandle); // DOF
	ApplyClipPlanes();
	LogFrameDumpDraw("DIPUP", PrimitiveType, PrimitiveCount);
	CaptureCasterPassViewMaybe(); // BEAM
	DWORD SavedBlend = 0, SavedTTFF[SHADOW_ADDR_STAGES] = {};
	const bool BlendOverridden = BeginShadowDraw(SavedBlend);
	bool BeamTTFFOverridden = false, BeamPSOverridden = false;
	BeginBeamDraw(SavedTTFF, BeamTTFFOverridden, BeamPSOverridden);
	SpecFixState SpecSaved;
	BeginSpecFixDraw(SpecSaved);
	if (SpecCaptureArmed)
	{
		SpecCaptureDraw Cap;
		Cap.Func = "DIPUP"; Cap.PrimType = PrimitiveType; Cap.PrimCount = PrimitiveCount;
		Cap.Indexed = true; Cap.MinIndex = MinVertexIndex; Cap.NumVertices = NumVertexIndices;
		Cap.UPIndexData = pIndexData; Cap.UPIndexFormat = IndexDataFormat;
		Cap.UPVertexData = pVertexStreamZeroData; Cap.UPVertexStride = VertexStreamZeroStride;
		MaybeCaptureSpecularDraw(Cap);
	}
	// SC_FOGNEUTRAL last in, first out: it must observe the FINAL blend state.
	Fog::State FogSaved; // FOG
	Fog::OnBeginDraw(ProxyInterface, FogSaved, IsRecordingState,
		MirrorFogEnable, MirrorFogColor, MirrorAlphaBlendEnable, MirrorSrcBlend, MirrorDestBlend, CurrentVSIsSpecPass);
	ProxyInterface->DrawIndexedPrimitiveUP(PrimitiveType, MinVertexIndex, NumVertexIndices, PrimitiveCount, pIndexData, IndexDataFormat, pVertexStreamZeroData, VertexStreamZeroStride);
	Fog::OnEndDraw(ProxyInterface, FogSaved); // FOG
	EndSpecFixDraw(SpecSaved);
	EndBeamDraw(BeamTTFFOverridden, SavedTTFF, BeamPSOverridden);
	EndShadowDraw(BlendOverridden, SavedBlend);
	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::ProcessVertices(UINT SrcStartIndex, UINT DestIndex, UINT VertexCount, IDirect3DVertexBuffer8 *pDestBuffer, DWORD Flags)
{
	if (pDestBuffer == nullptr)
		return D3DERR_INVALIDCALL;

	Direct3DVertexBuffer8 *pDestBufferImpl = static_cast<Direct3DVertexBuffer8 *>(pDestBuffer);
	return ProxyInterface->ProcessVertices(SrcStartIndex, DestIndex, VertexCount, pDestBufferImpl->GetProxyInterface(), nullptr, Flags);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::CreateVertexShader(const DWORD *pDeclaration, const DWORD *pFunction, DWORD *pHandle, DWORD Usage)
{
	UNREFERENCED_PARAMETER(Usage);

#ifndef D3D8TO9NOLOG
	LOG << "Redirecting '" << "IDirect3DDevice8::CreateVertexShader" << "(" << this << ", " << pDeclaration << ", " << pFunction << ", " << pHandle << ", " << Usage << ")' ..." << std::endl;
#endif

	if (pDeclaration == nullptr || pHandle == nullptr)
		return D3DERR_INVALIDCALL;

	*pHandle = 0;

	UINT ElementIndex = 0;
	const UINT ElementLimit = 32;
	std::string ConstantsCode;
	std::vector<VertexShaderInfo::DeclConstant> DeclConstants; // DEBUG
	WORD Stream = 0, Offset = 0;
	DWORD VertexShaderInputs[ElementLimit];
	D3DVERTEXELEMENT9 VertexElements[ElementLimit];

	// Keep a verbatim copy of the D3D8 declaration for the frame-dump diagnostics.
	std::vector<DWORD> DeclTokens; // DEBUG
	for (const DWORD *TokenPtr = pDeclaration; DeclTokens.size() < 128; ++TokenPtr)
	{
		DeclTokens.push_back(*TokenPtr);
		if (*TokenPtr == 0xFFFFFFFF) // D3DVSD_END
			break;
	}

#ifndef D3D8TO9NOLOG
	LOG << "> Translating vertex declaration ..." << std::endl;
#endif

	static const BYTE DeclTypes[][2] =
	{
		{ D3DDECLTYPE_FLOAT1, 4 },
		{ D3DDECLTYPE_FLOAT2, 8 },
		{ D3DDECLTYPE_FLOAT3, 12 },
		{ D3DDECLTYPE_FLOAT4, 16 },
		{ D3DDECLTYPE_D3DCOLOR, 4 },
		{ D3DDECLTYPE_UBYTE4, 4 },
		{ D3DDECLTYPE_SHORT2, 4 },
		{ D3DDECLTYPE_SHORT4, 8 },
		{ D3DDECLTYPE_UBYTE4N, 4 },
		{ D3DDECLTYPE_SHORT2N, 4 },
		{ D3DDECLTYPE_SHORT4N, 8 },
		{ D3DDECLTYPE_USHORT2N, 4 },
		{ D3DDECLTYPE_USHORT4N, 8 },
		{ D3DDECLTYPE_UDEC3, 6 },
		{ D3DDECLTYPE_DEC3N, 6 },
		{ D3DDECLTYPE_FLOAT16_2, 8 },
		{ D3DDECLTYPE_FLOAT16_4, 16 }
	};
	static const BYTE DeclAddressUsages[][2] =
	{
		{ D3DDECLUSAGE_POSITION, 0 },
		{ D3DDECLUSAGE_BLENDWEIGHT, 0 },
		{ D3DDECLUSAGE_BLENDINDICES, 0 },
		{ D3DDECLUSAGE_NORMAL, 0 },
		{ D3DDECLUSAGE_PSIZE, 0 },
		{ D3DDECLUSAGE_COLOR, 0 },
		{ D3DDECLUSAGE_COLOR, 1 },
		{ D3DDECLUSAGE_TEXCOORD, 0 },
		{ D3DDECLUSAGE_TEXCOORD, 1 },
		{ D3DDECLUSAGE_TEXCOORD, 2 },
		{ D3DDECLUSAGE_TEXCOORD, 3 },
		{ D3DDECLUSAGE_TEXCOORD, 4 },
		{ D3DDECLUSAGE_TEXCOORD, 5 },
		{ D3DDECLUSAGE_TEXCOORD, 6 },
		{ D3DDECLUSAGE_TEXCOORD, 7 },
		{ D3DDECLUSAGE_POSITION, 1 },
		{ D3DDECLUSAGE_NORMAL, 1 }
	};

	while (ElementIndex < ElementLimit)
	{
		const DWORD Token = *pDeclaration;
		const DWORD TokenType = (Token & D3DVSD_TOKENTYPEMASK) >> D3DVSD_TOKENTYPESHIFT;

		if (Token == D3DVSD_END())
		{
			break;
		}
		else if (TokenType == D3DVSD_TOKEN_STREAM)
		{
			Stream = static_cast<WORD>((Token & D3DVSD_STREAMNUMBERMASK) >> D3DVSD_STREAMNUMBERSHIFT);
			Offset = 0;
		}
		else if (TokenType == D3DVSD_TOKEN_STREAMDATA && !(Token & 0x10000000))
		{
			VertexElements[ElementIndex].Stream = Stream;
			VertexElements[ElementIndex].Offset = Offset;
			const DWORD type = (Token & D3DVSD_DATATYPEMASK) >> D3DVSD_DATATYPESHIFT;
			VertexElements[ElementIndex].Type = DeclTypes[type][0];
			Offset += DeclTypes[type][1];
			VertexElements[ElementIndex].Method = D3DDECLMETHOD_DEFAULT;
			const DWORD Address = (Token & D3DVSD_VERTEXREGMASK) >> D3DVSD_VERTEXREGSHIFT;
			VertexElements[ElementIndex].Usage = DeclAddressUsages[Address][0];
			VertexElements[ElementIndex].UsageIndex = DeclAddressUsages[Address][1];

			VertexShaderInputs[ElementIndex++] = Address;
		}
		else if (TokenType == D3DVSD_TOKEN_STREAMDATA && (Token & 0x10000000))
		{
			Offset += ((Token & D3DVSD_SKIPCOUNTMASK) >> D3DVSD_SKIPCOUNTSHIFT) * sizeof(DWORD);
		}
		else if (TokenType == D3DVSD_TOKEN_TESSELLATOR && !(Token & 0x10000000))
		{
			VertexElements[ElementIndex].Stream = Stream;
			VertexElements[ElementIndex].Offset = Offset;

			const DWORD UsageType = (Token & D3DVSD_VERTEXREGINMASK) >> D3DVSD_VERTEXREGINSHIFT;

			for (UINT r = 0; r < ElementIndex; ++r)
			{
				if (VertexElements[r].Usage == DeclAddressUsages[UsageType][0] && VertexElements[r].UsageIndex == DeclAddressUsages[UsageType][1])
				{
					VertexElements[ElementIndex].Stream = VertexElements[r].Stream;
					VertexElements[ElementIndex].Offset = VertexElements[r].Offset;
					break;
				}
			}

			VertexElements[ElementIndex].Type = D3DDECLTYPE_FLOAT3;
			VertexElements[ElementIndex].Method = D3DDECLMETHOD_CROSSUV;
			const DWORD Address = (Token & 0xF);
			VertexElements[ElementIndex].Usage = DeclAddressUsages[Address][0];
			VertexElements[ElementIndex].UsageIndex = DeclAddressUsages[Address][1];

			if (VertexElements[ElementIndex].Usage == D3DDECLUSAGE_BLENDINDICES)
			{
				VertexElements[ElementIndex].Method = D3DDECLMETHOD_DEFAULT;
			}

			VertexShaderInputs[ElementIndex++] = Address;
		}
		else if (TokenType == D3DVSD_TOKEN_TESSELLATOR && (Token & 0x10000000))
		{
			VertexElements[ElementIndex].Stream = 0;
			VertexElements[ElementIndex].Offset = 0;
			VertexElements[ElementIndex].Type = D3DDECLTYPE_UNUSED;
			VertexElements[ElementIndex].Method = D3DDECLMETHOD_UV;
			const DWORD Address = (Token & 0xF);
			VertexElements[ElementIndex].Usage = DeclAddressUsages[Address][0];
			VertexElements[ElementIndex].UsageIndex = DeclAddressUsages[Address][1];

			if (VertexElements[ElementIndex].Usage == D3DDECLUSAGE_BLENDINDICES)
			{
				VertexElements[ElementIndex].Method = D3DDECLMETHOD_DEFAULT;
			}

			VertexShaderInputs[ElementIndex++] = Address;
		}
		else if (TokenType == D3DVSD_TOKEN_CONSTMEM)
		{
			const DWORD RegisterCount = 4 * ((Token & D3DVSD_CONSTCOUNTMASK) >> D3DVSD_CONSTCOUNTSHIFT);
			DWORD Address = (Token & D3DVSD_CONSTADDRESSMASK) >> D3DVSD_CONSTADDRESSSHIFT;

			// DEBUG -- not emitted as 'def': SetVertexShader loads them like D3D8 did.
			for (DWORD RegisterIndex = 0; RegisterIndex < RegisterCount; RegisterIndex += 4, ++Address)
			{
				VertexShaderInfo::DeclConstant Constant; // DEBUG
				Constant.Register = Address;
				Constant.Value[0] = *reinterpret_cast<const float *>(&pDeclaration[RegisterIndex + 1]);
				Constant.Value[1] = *reinterpret_cast<const float *>(&pDeclaration[RegisterIndex + 2]);
				Constant.Value[2] = *reinterpret_cast<const float *>(&pDeclaration[RegisterIndex + 3]);
				Constant.Value[3] = *reinterpret_cast<const float *>(&pDeclaration[RegisterIndex + 4]);
				DeclConstants.push_back(Constant);
			}

			pDeclaration += RegisterCount;
		}
		else
		{
#ifndef D3D8TO9NOLOG
			LOG << "> Failed because token type '" << TokenType << "' is not supported!" << std::endl;
#endif

			return D3DERR_INVALIDCALL;
		}

		++pDeclaration;
	}

	const D3DVERTEXELEMENT9 Terminator = D3DDECL_END();
	VertexElements[ElementIndex] = Terminator;

	HRESULT hr;
	VertexShaderInfo *ShaderInfo;
	std::string OriginalShaderSource; // SHADOW

	if (pFunction != nullptr)
	{
#ifndef D3D8TO9NOLOG
		LOG << "> Disassembling shader and translating assembly to Direct3D 9 compatible code ..." << std::endl;
#endif

		if (*pFunction < D3DVS_VERSION(1, 0) || *pFunction > D3DVS_VERSION(1, 1))
		{
#ifndef D3D8TO9NOLOG
			LOG << "> Failed because of version mismatch ('" << std::showbase << std::hex << *pFunction << std::dec << std::noshowbase << "')! Only 'vs_1_x' shaders are supported." << std::endl;
#endif

			return D3DERR_INVALIDCALL;
		}

		ID3DXBuffer *Disassembly = nullptr, *Assembly = nullptr, *ErrorBuffer = nullptr;

		if (D3DXDisassembleShader != nullptr)
		{
			hr = D3DXDisassembleShader(pFunction, FALSE, nullptr, &Disassembly);
		}
		else
		{
			hr = D3DERR_INVALIDCALL;
		}

		if (FAILED(hr))
		{
#ifndef D3D8TO9NOLOG
			LOG << "> Failed to disassemble shader with error code " << std::hex << hr << std::dec << "!" << std::endl;
#endif

			return hr;
		}

		std::string SourceCode;
		{
			const char* raw = static_cast<const char*>(Disassembly->GetBufferPointer());
			size_t rawSize = Disassembly->GetBufferSize();

			SourceCode.reserve(rawSize);

			for (size_t i = 0; i < rawSize; ++i)
			{
				unsigned char c = static_cast<unsigned char>(raw[i]);

				bool isAllowed =
					(c == '\t') ||
					(c == '\n') ||
					(c == '\r') ||
					(c >= ' ' && c <= '~');

				if (!isAllowed)
					continue;

				SourceCode.push_back(static_cast<char>(c));
			}
		}

#ifndef D3D8TO9NOLOG
		LOG << "> Dumping original shader assembly:" << std::endl << std::endl << SourceCode << std::endl;
#endif

		// Keep a copy of the game's original assembly for the shadow-shader dumper.
		OriginalShaderSource = SourceCode; // SHADOW

		const size_t VersionPosition = SourceCode.find("vs_1_");

		assert(VersionPosition != std::string::npos);

		if (SourceCode.at(VersionPosition + 5) == '0')
		{
#ifndef D3D8TO9NOLOG
			LOG << "> Replacing version 'vs_1_0' with 'vs_1_1' ..." << std::endl;
#endif

			SourceCode.replace(VersionPosition, 6, "vs_1_1");
		}

		size_t DeclPosition = VersionPosition + 7;

		for (UINT k = 0; k < ElementIndex; k++)
		{
			std::string DeclCode = "    ";

			switch (VertexElements[k].Usage)
			{
			case D3DDECLUSAGE_POSITION:
				DeclCode += "dcl_position";
				break;
			case D3DDECLUSAGE_BLENDWEIGHT:
				DeclCode += "dcl_blendweight";
				break;
			case D3DDECLUSAGE_BLENDINDICES:
				DeclCode += "dcl_blendindices";
				break;
			case D3DDECLUSAGE_NORMAL:
				DeclCode += "dcl_normal";
				break;
			case D3DDECLUSAGE_PSIZE:
				DeclCode += "dcl_psize";
				break;
			case D3DDECLUSAGE_COLOR:
				DeclCode += "dcl_color";
				break;
			case D3DDECLUSAGE_TEXCOORD:
				DeclCode += "dcl_texcoord";
				break;
			}

			if (VertexElements[k].UsageIndex > 0)
			{
				DeclCode += std::to_string(VertexElements[k].UsageIndex);
			}

			DeclCode += " v" + std::to_string(VertexShaderInputs[k]) + '\n';

			SourceCode.insert(DeclPosition, DeclCode);
			DeclPosition += DeclCode.length();
		}

		#pragma region Fill registers with default value
		SourceCode.insert(DeclPosition, ConstantsCode);

		// Get number of arithmetic instructions used
		const size_t InstructionPosition = SourceCode.find("instruction");
		size_t InstructionCount = InstructionPosition > 2 && InstructionPosition < SourceCode.size() ? strtoul(SourceCode.substr(InstructionPosition - 4, 4).c_str(), nullptr, 10) : 0;

		for (size_t j = 0; j < 8; j++)
		{
			const std::string reg = "oT" + std::to_string(j);

			if (SourceCode.find(reg) != std::string::npos && InstructionCount < 128)
			{
				++InstructionCount;
				SourceCode.insert(DeclPosition + ConstantsCode.size(), "    mov " + reg + ", c0 /* initialize output register " + reg + " */\n");
			}
		}
		for (size_t j = 0; j < 2; j++)
		{
			const std::string reg = "oD" + std::to_string(j);

			if (SourceCode.find(reg) != std::string::npos && InstructionCount < 128)
			{
				++InstructionCount;
				SourceCode.insert(DeclPosition + ConstantsCode.size(), "    mov " + reg + ", c0 /* initialize output register " + reg + " */\n");
			}
		}
		for (size_t j = 0; j < 12; j++)
		{
			const std::string reg = "r" + std::to_string(j);

			if (SourceCode.find(reg) != std::string::npos && InstructionCount < 128)
			{
				++InstructionCount;
				SourceCode.insert(DeclPosition + ConstantsCode.size(), "    mov " + reg + ", c0 /* initialize register " + reg + " */\n");
			}
		}
		#pragma endregion

		SourceCode = std::regex_replace(SourceCode, std::regex("    \\/\\/ vs\\.1\\.1\\n((?! ).+\\n)+"), "");
		SourceCode = std::regex_replace(SourceCode, std::regex("([^\\n]\\n)[\\s]*#line [0123456789]+.*\\n"), "$1");
		SourceCode = std::regex_replace(SourceCode, std::regex("(oFog|oPts)\\.x"), "$1 /* removed swizzle */");
		SourceCode = std::regex_replace(SourceCode, std::regex("(add|sub|mul|min|max) (oFog|oPts), ([cr][0-9]+), (.+)\\n"), "$1 $2, $3.x /* added swizzle */, $4\n");
		SourceCode = std::regex_replace(SourceCode, std::regex("(add|sub|mul|min|max) (oFog|oPts), (.+), ([cr][0-9]+)\\n"), "$1 $2, $3, $4.x /* added swizzle */\n");
		SourceCode = std::regex_replace(SourceCode, std::regex("(mov|mad) (oFog|oPts)(.*), (-?)([crv][0-9]+(?![\\.0-9]))"), "$1 $2$3, $4$5.x /* select single component */");

		// Destination register cannot be the same as first source register for m*x* instructions.
		if (std::regex_search(SourceCode, std::regex("m.x.")))
		{
			// Check for unused register
			size_t r;
			for (r = 0; r < 12; r++)
			{
				if (SourceCode.find("r" + std::to_string(r)) == std::string::npos) break;
			}

			// Check if first source register is the same as the destination register
			for (size_t j = 0; j < 12; j++)
			{
				const std::string reg = "(m.x.) (r" + std::to_string(j) + "), ((-?)r" + std::to_string(j) + "([\\.xyzw]*))(?![0-9])";

				while (std::regex_search(SourceCode, std::regex(reg)))
				{
					// If there is enough remaining instructions and an unused register then update to use a temp register
					if (r < 12 && InstructionCount < 128)
					{
						++InstructionCount;
						SourceCode = std::regex_replace(SourceCode, std::regex(reg),
							"mov r" + std::to_string(r) + ", $2 /* added line */\n    $1 $2, $4r" + std::to_string(r) + "$5 /* changed $3 to r" + std::to_string(r) + " */",
							std::regex_constants::format_first_only);
					}
					// Disable line to prevent assembly error
					else
					{
						SourceCode = std::regex_replace(SourceCode, std::regex("(.*" + reg + ".*)"), "/*$1*/ /* disabled this line */");
						break;
					}
				}
			}
		}

		// Vertex shader must minimally write all four components (xyzw) of oPos output register. (fix error X5350)
		if (std::regex_search(SourceCode, std::regex("    ([a-z2-4]*) oPos\\.")) && !std::regex_search(SourceCode, std::regex("    ([a-z2-4]*) oPos,")))
		{
			bool xReg = std::regex_search(SourceCode, std::regex("    ([a-z2-4]*) oPos\\.[y|z|w]*x"));
			bool yReg = std::regex_search(SourceCode, std::regex("    ([a-z2-4]*) oPos\\.[x|z|w]*y"));
			bool zReg = std::regex_search(SourceCode, std::regex("    ([a-z2-4]*) oPos\\.[x|y|w]*z"));
			bool wReg = std::regex_search(SourceCode, std::regex("    ([a-z2-4]*) oPos\\.[x|y|z]*w"));
			if (!xReg || !yReg || !zReg || !wReg)
			{
				SourceCode = std::regex_replace(SourceCode, std::regex("    ([a-z2-4]*) (oPos\\.[x|y|z|w]*,) ([^\\n]*)\\n"), "    $1 oPos, $3 /* removed oPos swizzles */\n");
			}
		}

#ifndef D3D8TO9NOLOG
		LOG << "> Dumping translated shader assembly:" << std::endl << std::endl << SourceCode << std::endl;
#endif

		if (D3DXAssembleShader != nullptr)
		{
			hr = D3DXAssembleShader(SourceCode.data(), static_cast<UINT>(SourceCode.size()), nullptr, nullptr, D3DXASM_FLAGS, &Assembly, &ErrorBuffer);
		}
		else
		{
			hr = D3DERR_INVALIDCALL;
		}

		Disassembly->Release();

		if (FAILED(hr))
		{
			if (ErrorBuffer != nullptr)
			{
#ifndef D3D8TO9NOLOG
				LOG << "> Failed to reassemble shader:" << std::endl << std::endl << static_cast<const char *>(ErrorBuffer->GetBufferPointer()) << std::endl;
#endif
				ErrorBuffer->Release();
			}
			else
			{
#ifndef D3D8TO9NOLOG
				LOG << "> Failed to reassemble shader with error code " << std::hex << hr << std::dec << "!" << std::endl;
#endif
			}

			return hr;
		}

		ShaderInfo = new VertexShaderInfo();
		ShaderInfo->Source = OriginalShaderSource;
		ShaderInfo->DeclConstants = DeclConstants;
		ShaderInfo->DeclTokens = DeclTokens;
		ShaderInfo->Elements.assign(VertexElements, VertexElements + ElementIndex + 1);
		ShaderInfo->IsBeamShader = IsBeamVSSource(OriginalShaderSource); // BEAM
		if (ShaderInfo->IsBeamShader && Debug::DumpEnabled())
		{
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "fingerprinted light-beam VS\n";
		}
		ShaderInfo->IsSpecPassthrough = IsSpecPassVSSource(OriginalShaderSource);
		if (ShaderInfo->IsSpecPassthrough && Debug::DumpEnabled())
		{
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "fingerprinted multi-pass layer passthrough VS (SC_SPECFIX candidate)\n";
		}

		hr = ProxyInterface->CreateVertexShader(static_cast<const DWORD *>(Assembly->GetBufferPointer()), &ShaderInfo->Shader);
		if (SUCCEEDED(hr) && SpecFixMode == 1)
			ShaderInfo->EnvMapShader = CreateEnvMapVS(SourceCode);

		Assembly->Release();
	}
	else
	{
		ShaderInfo = new VertexShaderInfo();
		ShaderInfo->Shader = nullptr;
		ShaderInfo->DeclConstants = DeclConstants; // DEBUG
		ShaderInfo->DeclTokens = DeclTokens;
		ShaderInfo->Elements.assign(VertexElements, VertexElements + ElementIndex + 1);

		hr = D3D_OK;
	}

	if (SUCCEEDED(hr))
	{
		hr = ProxyInterface->CreateVertexDeclaration(VertexElements, &ShaderInfo->Declaration);

		if (SUCCEEDED(hr))
		{
			// Since 'Shader' is at least 8 byte aligned, we can safely shift it to right and end up not overwriting the top bit
			assert((reinterpret_cast<DWORD>(ShaderInfo) & 1) == 0);
			const DWORD ShaderMagic = reinterpret_cast<DWORD>(ShaderInfo) >> 1;

			*pHandle = ShaderMagic | 0x80000000;

			VertexShaderHandles.insert(*pHandle);
			VertexShaderAndDeclarationCount++;
			if (ShaderInfo->Shader)
			{
				VertexShaderAndDeclarationCount++;
			}
			if (ShaderInfo->EnvMapShader != nullptr)
			{
				VertexShaderAndDeclarationCount++;
			}
		}
		else
		{
#ifndef D3D8TO9NOLOG
			LOG << "> 'IDirect3DDevice9::CreateVertexDeclaration' failed with error code " << std::hex << hr << std::dec << "!" << std::endl;
#endif
			if (ShaderInfo->Shader != nullptr)
			{
				ShaderInfo->Shader->Release();
			}
			if (ShaderInfo->EnvMapShader != nullptr)
			{
				ShaderInfo->EnvMapShader->Release();
			}
		}
	}
	else
	{
#ifndef D3D8TO9NOLOG
		LOG << "> 'IDirect3DDevice9::CreateVertexShader' failed with error code " << std::hex << hr << std::dec << "!" << std::endl;
#endif
	}

	if (FAILED(hr))
	{
		delete ShaderInfo;
	}

	return hr;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::SetVertexShader(DWORD Handle)
{
	HRESULT hr;

	if ((Handle & 0x80000000) == 0)
	{
		ProxyInterface->SetVertexShader(nullptr);
		ProxyInterface->SetVertexDeclaration(nullptr);
		hr = ProxyInterface->SetFVF(Handle);

		CurrentVertexShaderHandle = 0;
		CurrentFVF = Handle;
		Beam::SetVSIsBeam(false); // BEAM
		CurrentVSIsSpecPass = false;
	}
	else
	{
		const DWORD handleMagic = Handle << 1;
		VertexShaderInfo *const ShaderInfo = reinterpret_cast<VertexShaderInfo *>(handleMagic);

		hr = ProxyInterface->SetVertexShader(ShaderInfo->Shader);
		ProxyInterface->SetVertexDeclaration(ShaderInfo->Declaration);

		if (SUCCEEDED(hr))
		{
			CurrentVertexShaderHandle = Handle;
			CurrentFVF = 0;
			Beam::SetVSIsBeam(ShaderInfo->IsBeamShader); // BEAM
			CurrentVSIsSpecPass = ShaderInfo->IsSpecPassthrough;

			// D3D8 reloads declaration constants on every SetVertexShader.
			for (const VertexShaderInfo::DeclConstant &Constant : ShaderInfo->DeclConstants)
				ProxyInterface->SetVertexShaderConstantF(Constant.Register, Constant.Value, 1);
		}
	}

	return hr;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetVertexShader(DWORD *pHandle)
{
	if (pHandle == nullptr)
		return D3DERR_INVALIDCALL;

	if (CurrentVertexShaderHandle == 0)
	{
		return ProxyInterface->GetFVF(pHandle);
	}
	else
	{
		*pHandle = CurrentVertexShaderHandle;
		return D3D_OK;
	}
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::DeleteVertexShader(DWORD Handle)
{
	if ((Handle & 0x80000000) == 0)
		return D3DERR_INVALIDCALL;

	if (VertexShaderHandles.erase(Handle) == 0)
		return D3DERR_INVALIDCALL;

	if (CurrentVertexShaderHandle == Handle)
	{
		ProxyInterface->SetVertexShader(nullptr);
		ProxyInterface->SetVertexDeclaration(nullptr);
		CurrentVertexShaderHandle = 0;
	}

	const DWORD HandleMagic = Handle << 1;
	VertexShaderInfo *const ShaderInfo = reinterpret_cast<VertexShaderInfo *>(HandleMagic);

	if (ShaderInfo->EnvMapShader != nullptr)
	{
		ShaderInfo->EnvMapShader->Release();
		VertexShaderAndDeclarationCount--;
	}
	if (ShaderInfo->Shader != nullptr)
	{
		ShaderInfo->Shader->Release();
		VertexShaderAndDeclarationCount--;
	}
	if (ShaderInfo->Declaration != nullptr)
	{
		ShaderInfo->Declaration->Release();
		VertexShaderAndDeclarationCount--;
	}

	delete ShaderInfo;

	return D3D_OK;
}

HRESULT STDMETHODCALLTYPE Direct3DDevice8::SetVertexShaderConstant(DWORD Register, const void *pConstantData, DWORD ConstantCount)
{
	// Low registers are per-draw transform traffic and would swamp the log.
	if (FrameDumpArmed && Register >= 48) // DEBUG
	{
		std::ofstream Log(Settings::Path("sc_frame_dump.log"), std::ios::app);
		if (Log)
		{
			const float *F = static_cast<const float *>(pConstantData);
			Log << "  SetVSConst c" << Register << " x" << ConstantCount;
			for (DWORD i = 0; i < ConstantCount && i < 4; ++i)
				Log << " (" << F[i * 4] << ", " << F[i * 4 + 1] << ", " << F[i * 4 + 2] << ", " << F[i * 4 + 3] << ")";
			Log << "\n";
		}
	}

	return ProxyInterface->SetVertexShaderConstantF(Register, static_cast<const float *>(pConstantData), ConstantCount);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetVertexShaderConstant(DWORD Register, void *pConstantData, DWORD ConstantCount)
{
	return ProxyInterface->GetVertexShaderConstantF(Register, static_cast<float *>(pConstantData), ConstantCount);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetVertexShaderDeclaration(DWORD Handle, void *pData, DWORD *pSizeOfData)
{
	UNREFERENCED_PARAMETER(Handle);
	UNREFERENCED_PARAMETER(pData);
	UNREFERENCED_PARAMETER(pSizeOfData);

#ifndef D3D8TO9NOLOG
	LOG << "Redirecting '" << "IDirect3DDevice8::GetVertexShaderDeclaration" << "(" << this << ", " << Handle << ", " << pData << ", " << pSizeOfData << ")' ..." << std::endl;
	LOG << "> 'IDirect3DDevice8::GetVertexShaderDeclaration' is not implemented!" << std::endl;
#endif

	return D3DERR_INVALIDCALL;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetVertexShaderFunction(DWORD Handle, void *pData, DWORD *pSizeOfData)
{
#ifndef D3D8TO9NOLOG
	LOG << "Redirecting '" << "IDirect3DDevice8::GetVertexShaderFunction" << "(" << this << ", " << Handle << ", " << pData << ", " << pSizeOfData << ")' ..." << std::endl;
#endif

	if ((Handle & 0x80000000) == 0)
		return D3DERR_INVALIDCALL;

	const DWORD HandleMagic = Handle << 1;
	IDirect3DVertexShader9 *VertexShaderInterface = reinterpret_cast<VertexShaderInfo *>(HandleMagic)->Shader;

	if (VertexShaderInterface == nullptr)
		return D3DERR_INVALIDCALL;

#ifndef D3D8TO9NOLOG
	LOG << "> Returning translated shader byte code." << std::endl;
#endif

	return VertexShaderInterface->GetFunction(pData, reinterpret_cast<UINT *>(pSizeOfData));
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::SetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer8 *pStreamData, UINT Stride)
{
	IDirect3DVertexBuffer9 *pStreamDataImpl = nullptr;
	if (pStreamData != nullptr)
		pStreamDataImpl = static_cast<Direct3DVertexBuffer8 *>(pStreamData)->GetProxyInterface();

	return ProxyInterface->SetStreamSource(StreamNumber, pStreamDataImpl, 0, Stride);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer8 **ppStreamData, UINT *pStride)
{
	if (ppStreamData == nullptr)
		return D3DERR_INVALIDCALL;

	*ppStreamData = nullptr;

	UINT StreamOffset = 0;
	IDirect3DVertexBuffer9 *VertexBufferInterface = nullptr;

	const HRESULT hr = ProxyInterface->GetStreamSource(StreamNumber, &VertexBufferInterface, &StreamOffset, pStride);
	if (FAILED(hr))
		return hr;

	if (VertexBufferInterface != nullptr)
		*ppStreamData = ProxyAddressLookupTable->FindAddress<Direct3DVertexBuffer8>(VertexBufferInterface);

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::SetIndices(IDirect3DIndexBuffer8 *pIndexData, UINT BaseVertexIndex)
{
	if (BaseVertexIndex > 0x7FFFFFFF)
		return D3DERR_INVALIDCALL;

	IDirect3DIndexBuffer9 *pIndexDataImpl = nullptr;
	if (pIndexData != nullptr)
		pIndexDataImpl = static_cast<Direct3DIndexBuffer8 *>(pIndexData)->GetProxyInterface();

	const HRESULT hr = ProxyInterface->SetIndices(pIndexDataImpl);
	if (FAILED(hr))
		return hr;

	CurrentBaseVertexIndex = static_cast<INT>(BaseVertexIndex);

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetIndices(IDirect3DIndexBuffer8 **ppIndexData, UINT *pBaseVertexIndex)
{
	if (ppIndexData == nullptr)
		return D3DERR_INVALIDCALL;

	*ppIndexData = nullptr;

	if (pBaseVertexIndex != nullptr)
		*pBaseVertexIndex = static_cast<UINT>(CurrentBaseVertexIndex);

	IDirect3DIndexBuffer9 *IntexBufferInterface = nullptr;

	const HRESULT hr = ProxyInterface->GetIndices(&IntexBufferInterface);
	if (FAILED(hr))
		return hr;

	if (IntexBufferInterface != nullptr)
		*ppIndexData = ProxyAddressLookupTable->FindAddress<Direct3DIndexBuffer8>(IntexBufferInterface);

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::CreatePixelShader(const DWORD *pFunction, DWORD *pHandle)
{
#ifndef D3D8TO9NOLOG
	LOG << "Redirecting '" << "IDirect3DDevice8::CreatePixelShader" << "(" << this << ", " << pFunction << ", " << pHandle << ")' ..." << std::endl;
#endif

	if (pFunction == nullptr || pHandle == nullptr)
		return D3DERR_INVALIDCALL;

	*pHandle = 0;

#ifndef D3D8TO9NOLOG
	LOG << "> Disassembling shader and translating assembly to Direct3D 9 compatible code ..." << std::endl;
#endif

	if (*pFunction < D3DPS_VERSION(1, 0) || *pFunction > D3DPS_VERSION(1, 4))
	{
#ifndef D3D8TO9NOLOG
		LOG << "> Failed because of version mismatch ('" << std::showbase << std::hex << *pFunction << std::dec << std::noshowbase << "')! Only 'ps_1_x' shaders are supported." << std::endl;
#endif
		return D3DERR_INVALIDCALL;
	}

	// The stock shader is created untouched; the green twin is built at the end.
	const bool NVComposite = NightVision::IsCompositeShader(pFunction); // NIGHTVISION

	ID3DXBuffer *Disassembly = nullptr, *Assembly = nullptr, *ErrorBuffer = nullptr;

	HRESULT hr = D3DERR_INVALIDCALL;

	if (D3DXDisassembleShader != nullptr)
		hr = D3DXDisassembleShader(pFunction, FALSE, nullptr, &Disassembly);

	if (FAILED(hr))
	{
#ifndef D3D8TO9NOLOG
		LOG << "> Failed to disassemble shader with error code " << std::hex << hr << std::dec << "!" << std::endl;
#endif
		return hr;
	}

	std::string SourceCode;
	{
		const char* raw = static_cast<const char*>(Disassembly->GetBufferPointer());
		size_t rawSize = Disassembly->GetBufferSize();

		SourceCode.reserve(rawSize);

		for (size_t i = 0; i < rawSize; ++i)
		{
			unsigned char c = static_cast<unsigned char>(raw[i]);

			bool isAllowed =
				(c == '\t') ||
				(c == '\n') ||
				(c == '\r') ||
				(c >= ' ' && c <= '~');

			if (!isAllowed)
				continue;

			SourceCode.push_back(static_cast<char>(c));
		}
	}

	const size_t VersionPosition = SourceCode.find("ps_1_");

	assert(VersionPosition != std::string::npos);

	if (SourceCode.at(VersionPosition + 5) == '0')
	{
#ifndef D3D8TO9NOLOG
		LOG << "> Replacing version 'ps_1_0' with 'ps_1_1' ..." << std::endl;
#endif

		SourceCode.replace(VersionPosition, 6, "ps_1_1");
	}

	// Get number of arithmetic instructions used
	const size_t ArithmeticPosition = SourceCode.find("arithmetic");
	size_t ArithmeticCount = ArithmeticPosition > 2 && ArithmeticPosition < SourceCode.size() ? strtoul(SourceCode.substr(ArithmeticPosition - 2, 2).c_str(), nullptr, 10) : 0;
	ArithmeticCount = (ArithmeticCount != 0) ? ArithmeticCount : 10;	// Default to 10

	// Remove lines when "    // ps.1.1" string is found and the next line does not start with a space
	SourceCode = std::regex_replace(SourceCode,
		std::regex("    \\/\\/ ps\\.1\\.[1-4]\\n((?! ).+\\n)+"),
		"");

	// Remove debug lines
	SourceCode = std::regex_replace(SourceCode,
		std::regex("([^\\n]\\n)[\\s]*#line [0123456789]+.*\\n"),
		"$1");

	// Fix '-' modifier for constant values when using 'add' arithmetic by changing it to use 'sub'
	SourceCode = std::regex_replace(SourceCode,
		std::regex("(add)([_satxd248]*) (r[0-9][\\.wxyz]*), ((1-|)[crtv][0-9][\\.wxyz_abdis2]*), (-)(c[0-9][\\.wxyz]*)(_bx2|_bias|_x2|_d[zbwa]|)(?![_\\.wxyz])"),
		"sub$2 $3, $4, $7$8 /* changed 'add' to 'sub' removed modifier $6 */");

	// Omni-atten ps_1_1 relies on GeForce combiners clamping add r1 to [-1,1]; at float range 1-r1
	// goes negative and subtracts the light color (blue halo on meshes).
	if (SourceCode.find("1-r1") != std::string::npos && // BEAM
	    SourceCode.find("add r1, t0, t1") != std::string::npos)
	{
		SourceCode = std::regex_replace(SourceCode,
			std::regex("add (r1, t0, t1)"),
			"add_sat $1 /* SC omni-atten: restore the GF-era [-1,1] combiner clamp */");
		if (Debug::DumpEnabled())
		{
			std::ofstream ShadowLog(Settings::LogPath(), std::ios::app);
			if (ShadowLog)
				ShadowLog << "SC_OMNIATTEN: saturated the attenuation add in an omni ps_1_1 shader (1-r1 range fix)\n";
		}
	}

	// Create temporary varables for ps_1_4
	std::string SourceCode14 = SourceCode;
	int ArithmeticCount14 = ArithmeticCount;

	// Fix modifiers for constant values by using any remaining arithmetic places to add an instruction to move the constant value to a temporary register
	while (std::regex_search(SourceCode, std::regex("-c[0-9]|c[0-9][\\.wxyz]*_")) && ArithmeticCount < 8)
	{
		// Make sure that the dest register is not already being used
		const std::string normalizedSourceCode =
			std::regex_replace(
				std::regex_replace(SourceCode,
					std::regex("1?-(c[0-9])[\\._a-z0-9]*"), "-$1"),    // Find negative modifiers
				std::regex("(c[0-9])[\\.wxyz]*_[a-z0-9]*"), "-$1");    // Find swizzle modifiers
		std::string tmpLine = "\n" + normalizedSourceCode + "\n";
		size_t start = tmpLine.substr(0, tmpLine.find("-c")).rfind("\n") + 1;
		tmpLine = tmpLine.substr(start, tmpLine.find("\n", start) - start);
		const std::string destReg = std::regex_replace(tmpLine, std::regex("[ \\+]+[a-z_\\.0-9]+ (r[0-9]).*-c[0-9].*"),"$1");
		const std::string sourceReg = std::regex_replace(tmpLine, std::regex("[ \\+]+[a-z_\\.0-9]+ r[0-9][\\._a-z0-9]*, (.*)-c[0-9](.*)"), "$1$2");
		if (sourceReg.find(destReg) != std::string::npos)
		{
			break;
		}

		// Replace one constant modifier using the dest register as a temporary register
		size_t SourceSize = SourceCode.size();
		SourceCode = std::regex_replace(SourceCode,
			std::regex("    (...)(_[_satxd248]*|) (r[0-9])([\\.wxyz]*), (1?-?[crtv][0-9][\\.wxyz_abdis2]*, )?(1?-?[crtv][0-9][\\.wxyz_abdis2]*, )?(1?-?[crtv][0-9][\\.wxyz_abdis2]*, )?((1?-)(c[0-9])([\\.wxyz]*)(_bx2|_bias|_x2|_d[zbwa]|)|(1?-?)(c[0-9])([\\.wxyz]*)(_bx2|_bias|_x2|_d[zbwa]))(?![_\\.wxyz])"),
			"    mov $3$4, $10$11$14$15 /* added line */\n    $1$2 $3$4, $5$6$9$13$3$12$16 /* changed $10$11$14$15 to $3 */", std::regex_constants::format_first_only);
		// Replace one constant modifier on coissued commands using the dest register as a temporary register
		if (SourceSize == SourceCode.size())
		{
			SourceCode = std::regex_replace(SourceCode,
				std::regex("(    .*\\n)  \\+ (...)(_[_satxd248]*|) (r[0-9])([\\.wxyz]*), (1?-?[crtv][0-9][\\.wxyz_abdis2]*, )?(1?-?[crtv][0-9][\\.wxyz_abdis2]*, )?(1?-?[crtv][0-9][\\.wxyz_abdis2]*, )?((1?-)(c[0-9])([\\.wxyz]*)(_bx2|_bias|_x2|_d[zbwa]|)|(1?-?)(c[0-9])([\\.wxyz]*)(_bx2|_bias|_x2|_d[zbwa]))(?![_\\.wxyz])"),
				"    mov $4$5, $11$12$15$16 /* added line */\n$1  + $2$3 $4$5, $6$7$10$14$4$13$17 /* changed $11$12$15$16 to $4 */", std::regex_constants::format_first_only);
		}

		if (SourceSize == SourceCode.size())
			break;

		ArithmeticCount++;
	}

	// Check if this should be converted to ps_1_4
	if (std::regex_search(SourceCode, std::regex("-c[0-9]|c[0-9][\\.wxyz]*_")) &&	// Check for modifiers on constants
		!std::regex_search(SourceCode, std::regex("tex[bcdmr]")) &&					// Verify unsupported instructions are not used
		std::regex_search(SourceCode, std::regex("ps_1_[0-3]")))					// Verify PixelShader is using version 1.0 to 1.3
	{
		bool ConvertError = false;
		bool RegisterUsed[7] = { false, false, false, false, false, false, true };

		struct MyStrings
		{
			std::string dest;
			std::string source;
		};

		std::vector<MyStrings> ReplaceReg;
		std::string NewSourceCode = "    ps_1_4 /* converted */\n";

		// Ensure at least one command will be above the phase marker
		bool PhaseMarkerSet = (ArithmeticCount14 >= 8);
		if (SourceCode14.find("def c") == std::string::npos && !PhaseMarkerSet)
		{
			for (size_t j = 0; j < 8; j++)
			{
				const std::string reg = "c" + std::to_string(j);

				if (SourceCode14.find(reg) == std::string::npos)
				{
					PhaseMarkerSet = true;
					NewSourceCode.append("    def " + reg + ", 0, 0, 0, 0 /* added line */\n");
					break;
				}
			}
		}

		// Update registers to use different numbers from textures
		size_t FirstReg = 0;
		for (size_t j = 0; j < 2; j++)
		{
			const std::string reg = "r" + std::to_string(j);

			if (SourceCode14.find(reg) != std::string::npos)
			{
				while (SourceCode14.find("t" + std::to_string(FirstReg)) != std::string::npos ||
					(SourceCode14.find("r" + std::to_string(FirstReg)) != std::string::npos && j != FirstReg))
				{
					FirstReg++;
				}
				SourceCode14 = std::regex_replace(SourceCode14, std::regex(reg), "r" + std::to_string(FirstReg));
				FirstReg++;
			}
		}

		// Set phase location
		size_t PhasePosition = NewSourceCode.length();
		size_t TexturePosition = 0;

		// Loop through each line
		size_t LinePosition = 1;
		std::string NewLine = SourceCode14;
		while (true)
		{
			// Get next line
			size_t tmpLinePos = SourceCode14.find("\n", LinePosition) + 1;
			if (tmpLinePos == std::string::npos || tmpLinePos < LinePosition)
			{
				break;
			}
			LinePosition = tmpLinePos;
			NewLine = SourceCode14.substr(LinePosition, SourceCode14.length());
			tmpLinePos = NewLine.find("\n");
			if (tmpLinePos != std::string::npos)
			{
				NewLine.resize(tmpLinePos);
			}

			// Skip 'ps_x_x' lines
			if (std::regex_search(NewLine, std::regex("ps_._.")))
			{
				// Do nothing
			}

			// Check for 'def' and add before 'phase' statement
			else if (NewLine.find("def c") != std::string::npos)
			{
				PhaseMarkerSet = true;
				const std::string tmpLine = NewLine + "\n";
				NewSourceCode.insert(PhasePosition, tmpLine);
				PhasePosition += tmpLine.length();
			}

			// Check for 'tex' and update to 'texld'
			else if (NewLine.find("tex t") != std::string::npos)
			{
				const std::string regNum = std::regex_replace(NewLine, std::regex(".*tex t([0-9]).*"), "$1");
				const std::string tmpLine = "    texld r" + regNum + ", t" + regNum + "\n";

				// Mark as a texture register and add 'texld' statement before or after the 'phase' statement
				const unsigned long Num = strtoul(regNum.c_str(), nullptr, 10);
				RegisterUsed[(Num < 6) ? Num : 6] = true;
				NewSourceCode.insert(PhasePosition, tmpLine);
				if (PhaseMarkerSet)
				{
					TexturePosition += tmpLine.length();
				}
				else
				{
					PhaseMarkerSet = true;
					PhasePosition += tmpLine.length();
				}
			}

			// Other instructions
			else
			{
				// Check for constant modifiers and update them to use unused temp register
				if (std::regex_search(NewLine, std::regex("-c[0-9]|c[0-9][\\.wxyz]*_")))
				{
					for (size_t j = 0; j < 6; j++)
					{
						std::string reg = "r" + std::to_string(j);

						if (NewSourceCode.find(reg) == std::string::npos)
						{
							const std::string constReg = std::regex_replace(NewLine, std::regex(".*-(c[0-9]).*|.*(c[0-9])[\\.wxyz]*_.*"), "$1$2");

							// Check if this constant has modifiers in more than one line
							if (std::regex_search(SourceCode14.substr(LinePosition + NewLine.length(), SourceCode14.length()), std::regex("-" + constReg + "|" + constReg + "[\\.wxyz]*_")))
							{
								// Find an unused register
								while (j < 6 &&
									(NewSourceCode.find("r" + std::to_string(j)) != std::string::npos ||
										SourceCode14.find("r" + std::to_string(j)) != std::string::npos))
								{
									j++;
								}
								// Replace all constants with the unused register
								if (j < 6)
								{
									reg = "r" + std::to_string(j);
									SourceCode14 = std::regex_replace(SourceCode14, std::regex(constReg), reg);
								}
							}

							const std::string tmpLine = "    mov " + reg + ", " + constReg + "\n";

							// Update the constant in this line and add 'mov' statement before or after the 'phase' statement
							NewLine = std::regex_replace(NewLine, std::regex(constReg), reg);
							if (ArithmeticCount14 < 8)
							{
								NewSourceCode.insert(PhasePosition + TexturePosition, tmpLine);
								ArithmeticCount14++;
							}
							else
							{
								PhaseMarkerSet = true;
								NewSourceCode.insert(PhasePosition, tmpLine);
								PhasePosition += tmpLine.length();
							}
							break;
						}
					}
				}

				// Update register from vector once it is used for the last time
				if (ReplaceReg.size() > 0)
				{
					for (size_t x = 0; x < ReplaceReg.size(); x++)
					{
						// Check if register is used in this line
						if (NewLine.find(ReplaceReg[x].dest) != std::string::npos)
						{
							// Get position of all lines after this line
							size_t start = LinePosition + NewLine.length();
							// Move position to next line if the first line is a co-issed command
							start = (SourceCode14.substr(start, 4).find("+") == std::string::npos) ? start : SourceCode14.find("\n", start + 1);

							// Check if register is used in the code after this position
							if (SourceCode14.find(ReplaceReg[x].dest, start) == std::string::npos)
							{
								// Update dest register using source register from the vector
								NewLine = std::regex_replace(NewLine, std::regex("([ \\+]+[a-z_\\.0-9]+ )r[0-9](.*)"), "$1" + ReplaceReg[x].source + "$2");
								ReplaceReg.erase(ReplaceReg.begin() + x);
								break;
							}
						}
					}
				}

				// Check if texture is no longer being used and update the dest register
				if (std::regex_search(NewLine, std::regex("t[0-9]")))
				{
					const std::string texNum = std::regex_replace(NewLine, std::regex(".*t([0-9]).*"), "$1");

					// Get position of all lines after this line
					size_t start = LinePosition + NewLine.length();
					// Move position to next line if the first line is a co-issed command
					start = (SourceCode14.substr(start, 4).find("+") == std::string::npos) ? start : SourceCode14.find("\n", start + 1);

					// Check if texture is used in the code after this position
					if (SourceCode14.find("t" + texNum, start) == std::string::npos)
					{
						const std::string destRegNum = std::regex_replace(NewLine, std::regex("[ \\+]+[a-z_\\.0-9]+ r([0-9]).*"), "$1");

						// Check if destination register is already being used by a texture register
						const unsigned long Num = strtoul(destRegNum.c_str(), nullptr, 10);
						if (!RegisterUsed[(Num < 6) ? Num : 6])
						{
							// Check if line is using more than one texture and error out
							if (std::regex_search(std::regex_replace(NewLine, std::regex("t" + texNum), "r" + texNum), std::regex("t[0-9]")))
							{
								ConvertError = true;
								break;
							}
							// Check if this is the first or last time the register is used
							if (NewSourceCode.find("r" + destRegNum) == std::string::npos ||
								SourceCode14.find("r" + destRegNum, start) == std::string::npos)
							{
								// Update dest register using texture register
								NewLine = std::regex_replace(NewLine, std::regex("([ \\+]+[a-z_\\.0-9]+ )r[0-9](.*)"), "$1r" + texNum + "$2");
								// Update code replacing all regsiters after the marked position with the texture register
								const std::string tempSourceCode = std::regex_replace(SourceCode14.substr(start, SourceCode14.length()), std::regex("r" + destRegNum), "r" + texNum);
								SourceCode14.resize(start);
								SourceCode14.append(tempSourceCode);
							}
							else
							{
								// If register is still being used then add registers to vector to be replaced later
								RegisterUsed[(Num < 6) ? Num : 6] = true;
								MyStrings tempReplaceReg;
								tempReplaceReg.dest = "r" + destRegNum;
								tempReplaceReg.source = "r" + texNum;
								ReplaceReg.push_back(tempReplaceReg);
							}
						}
					}
				}

				// Add line to SourceCode
				NewLine = std::regex_replace(NewLine, std::regex("t([0-9])"), "r$1") + "\n";
				NewSourceCode.append(NewLine);
			}
		}

		// Add 'phase' instruction
		NewSourceCode.insert(PhasePosition, "    phase\n");

		// If no errors were encountered then check if code assembles
		if (!ConvertError && D3DXAssembleShader != nullptr)
		{
			// Test if ps_1_4 assembles
			if (SUCCEEDED(D3DXAssembleShader(NewSourceCode.data(), static_cast<UINT>(NewSourceCode.size()), nullptr, nullptr, 0, &Assembly, &ErrorBuffer)))
			{
				SourceCode = NewSourceCode;
				Assembly->Release();
				Assembly = nullptr;
			}
			else
			{
#ifndef D3D8TO9NOLOG
				LOG << "> Failed to convert shader to ps_1_4" << std::endl;
				LOG << "> Dumping translated shader assembly:" << std::endl << std::endl << NewSourceCode << std::endl;
#endif
				if (ErrorBuffer != nullptr)
				{
#ifndef D3D8TO9NOLOG
					LOG << "> Failed to reassemble shader:" << std::endl << std::endl << static_cast<const char*>(ErrorBuffer->GetBufferPointer()) << std::endl;
#endif
					ErrorBuffer->Release();
					ErrorBuffer = nullptr;
				}
			}
		}
	}

	// Change '-' modifier for constant values when using 'mad' arithmetic by changing it to use 'sub'
	SourceCode = std::regex_replace(SourceCode,
		std::regex("(mad)([_satxd248]*) (r[0-9][\\.wxyz]*), (1?-?[crtv][0-9][\\.wxyz_abdis2]*), (1?-?[crtv][0-9][\\.wxyz_abdis2]*), (-)(c[0-9][\\.wxyz]*)(_bx2|_bias|_x2|_d[zbwa]|)(?![_\\.wxyz])"),
		"sub$2 $3, $4, $7$8 /* changed 'mad' to 'sub' removed $5 removed modifier $6 */");

	// Remove trailing modifiers for constant values
	SourceCode = std::regex_replace(SourceCode,
		std::regex("(c[0-9][\\.wxyz]*)(_bx2|_bias|_x2|_d[zbwa])"),
		"$1 /* removed modifier $2 */");

	// Remove remaining modifiers for constant values
	SourceCode = std::regex_replace(SourceCode,
		std::regex("(1?-)(c[0-9][\\.wxyz]*(?![\\.wxyz]))"),
		"$2 /* removed modifier $1 */");

#ifndef D3D8TO9NOLOG
	LOG << "> Dumping translated shader assembly:" << std::endl << std::endl << SourceCode << std::endl;
#endif

	if (D3DXAssembleShader != nullptr)
	{
		hr = D3DXAssembleShader(SourceCode.data(), static_cast<UINT>(SourceCode.size()), nullptr, nullptr, D3DXASM_FLAGS, &Assembly, &ErrorBuffer);
	}
	else
	{
		hr = D3DERR_INVALIDCALL;
	}

	Disassembly->Release();

	if (FAILED(hr))
	{
		if (ErrorBuffer != nullptr)
		{
#ifndef D3D8TO9NOLOG
			LOG << "> Failed to reassemble shader:" << std::endl << std::endl << static_cast<const char *>(ErrorBuffer->GetBufferPointer()) << std::endl;
#endif
			ErrorBuffer->Release();
		}
		else
		{
#ifndef D3D8TO9NOLOG
			LOG << "> Failed to reassemble shader with error code " << std::hex << hr << std::dec << "!" << std::endl;
#endif
		}

		return hr;
	}

	hr = ProxyInterface->CreatePixelShader(static_cast<const DWORD *>(Assembly->GetBufferPointer()), reinterpret_cast<IDirect3DPixelShader9 **>(pHandle));

	Assembly->Release();

	if (FAILED(hr))
	{
#ifndef D3D8TO9NOLOG
		LOG << "> 'IDirect3DDevice9::CreatePixelShader' failed with error code " << std::hex << hr << std::dec << "!" << std::endl;
#endif
	}
	else
	{
		PixelShaderHandles.insert(*pHandle);

		// Fingerprint the shadow-receive shaders so draws can be redirected to the ps_2_0 replacements.
		const unsigned char Kind = ClassifyShadowPS(SourceCode);
		Shadow::OnPSCreated(*pHandle, Kind); // SHADOW
		PixelShaderSources[*pHandle] = SourceCode;

		if (Debug::DumpEnabled() && Kind != ShadowPS_None)
		{
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "fingerprinted shadow PS: " << ShadowPSKindName(Kind)
				<< " (handle 0x" << std::hex << *pHandle << std::dec << ")\n";
		}

		if (NVComposite)
			NightVision::OnCompositeCreated(ProxyInterface, *pHandle); // NIGHTVISION
	}

	return hr;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::SetPixelShader(DWORD Handle)
{
	// The game-visible handle bookkeeping below is untouched by the substitution.
	IDirect3DPixelShader9 *Bind = NightVision::OnBind(Handle, reinterpret_cast<IDirect3DPixelShader9 *>(Handle)); // NIGHTVISION

	const HRESULT hr = ProxyInterface->SetPixelShader(Bind);
	if (FAILED(hr))
		return hr;

	CurrentPixelShaderHandle = Handle;

	// A fingerprinted shadow-receive shader with a map bound gets our override.
	Shadow::SetPSOverrideActive(false); // SHADOW
	ReevaluateShadowPS();

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetPixelShader(DWORD *pHandle)
{
	if (pHandle == nullptr)
		return D3DERR_INVALIDCALL;

	*pHandle = CurrentPixelShaderHandle;

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::DeletePixelShader(DWORD Handle)
{
	if (Handle == 0)
		return D3DERR_INVALIDCALL;

	if (PixelShaderHandles.erase(Handle) == 0)
		return D3DERR_INVALIDCALL;

	if (CurrentPixelShaderHandle == Handle)
		SetPixelShader(0);

	Shadow::OnPSDeleted(Handle); // SHADOW
	PixelShaderSources.erase(Handle);

	NightVision::OnShaderDeleted(Handle); // NIGHTVISION

	reinterpret_cast<IDirect3DPixelShader9 *>(Handle)->Release();

	return D3D_OK;
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::SetPixelShaderConstant(DWORD Register, const void *pConstantData, DWORD ConstantCount)
{
	return ProxyInterface->SetPixelShaderConstantF(Register, static_cast<const float *>(pConstantData), ConstantCount);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetPixelShaderConstant(DWORD Register, void *pConstantData, DWORD ConstantCount)
{
	return ProxyInterface->GetPixelShaderConstantF(Register, static_cast<float *>(pConstantData), ConstantCount);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::GetPixelShaderFunction(DWORD Handle, void *pData, DWORD *pSizeOfData)
{
#ifndef D3D8TO9NOLOG
	LOG << "Redirecting '" << "IDirect3DDevice8::GetPixelShaderFunction" << "(" << this << ", " << Handle << ", " << pData << ", " << pSizeOfData << ")' ..." << std::endl;
#endif

	if (Handle == 0)
		return D3DERR_INVALIDCALL;

	IDirect3DPixelShader9 *const PixelShaderInterface = reinterpret_cast<IDirect3DPixelShader9 *>(Handle);

#ifndef D3D8TO9NOLOG
	LOG << "> Returning translated shader byte code." << std::endl;
#endif

	return PixelShaderInterface->GetFunction(pData, reinterpret_cast<UINT *>(pSizeOfData));
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::DrawRectPatch(UINT Handle, const float *pNumSegs, const D3DRECTPATCH_INFO *pRectPatchInfo)
{
	return ProxyInterface->DrawRectPatch(Handle, pNumSegs, pRectPatchInfo);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::DrawTriPatch(UINT Handle, const float *pNumSegs, const D3DTRIPATCH_INFO *pTriPatchInfo)
{
	return ProxyInterface->DrawTriPatch(Handle, pNumSegs, pTriPatchInfo);
}
HRESULT STDMETHODCALLTYPE Direct3DDevice8::DeletePatch(UINT Handle)
{
	return ProxyInterface->DeletePatch(Handle);
}

void Direct3DDevice8::ApplyClipPlanes()
{
	DWORD index = 0;
	for (const auto plane : StoredClipPlanes)
	{
		if ((ClipPlaneRenderState & (1 << index)) != 0)
			ProxyInterface->SetClipPlane(index, plane);

		index++;
	}
}

void Direct3DDevice8::ReleaseShadersAndStateBlocks()
{
	while (!PixelShaderHandles.empty())
	{
		DWORD Handle = *PixelShaderHandles.begin();
		DeletePixelShader(Handle);
	}

	while (!VertexShaderHandles.empty())
	{
		DWORD Handle = *VertexShaderHandles.begin();
		DeleteVertexShader(Handle);
	}

	VertexShaderAndDeclarationCount = 0;

	while (!StateBlockTokens.empty())
	{
		DWORD Token = *StateBlockTokens.begin();
		DeleteStateBlock(Token);
	}
}
