/**
 * Copyright (C) 2015 Patrick Mours. All rights reserved.
 * License: https://github.com/crosire/d3d8to9#license
 */

// Feature hooks below are called in place and in order; where each sits in the build sequence is load-bearing.

#include "d3dx9.hpp"
#include "d3d8to9.hpp"
#include "postfx.hpp"
#include "dof.hpp"
#include "bloom.hpp"
#include "settings.hpp"
#include "smaa.hpp"
#include "glow.hpp" // GLOW
#include "glow_resolution.hpp" // GLOW

#include <cstring>
#include <fstream>

namespace
{
	IDirect3DTexture9 *PostSceneCopy = nullptr;      // DEFAULT, backbuffer format
	// The game doesn't redraw every pixel of the preserved backbuffer (menus), so additive passes
	// would re-add onto their own output each Present; this is restored on the next frame's first draw.
	IDirect3DTexture9 *PostPreFXCopy = nullptr;      // DEFAULT
	bool PostFXRestorePending = false;
	IDirect3DVertexDeclaration9 *PostVertexDecl = nullptr;
	IDirect3DStateBlock9 *PostStateBlock = nullptr;  // must be released before Reset like DEFAULT-pool resources
	UINT PostWidth = 0, PostHeight = 0;
	bool PostFXFrameDirty = true;
}

IDirect3DStateBlock9        *PostFX::StateBlock()  { return PostStateBlock; }
IDirect3DVertexDeclaration9 *PostFX::QuadDecl()    { return PostVertexDecl; }
IDirect3DTexture9           *PostFX::SceneCopy()   { return PostSceneCopy; }
bool PostFX::FrameDirty()      { return PostFXFrameDirty; }
void PostFX::MarkFrameDirty()  { PostFXFrameDirty = true; }
void PostFX::ClearFrameDirty() { PostFXFrameDirty = false; }

// SMAA's and DOF's references are counted by their own features.
DWORD PostFX::InternalDeviceRefs()
{
	DWORD Refs = 0;
	if (PostSceneCopy != nullptr)
		++Refs;
	if (PostPreFXCopy != nullptr)
		++Refs;
	if (PostVertexDecl != nullptr)
		++Refs;
	if (PostStateBlock != nullptr)
		++Refs;
	return Refs;
}

void PostFX::OnDeviceLost()
{
	if (PostSceneCopy != nullptr)
	{
		PostSceneCopy->Release();
		PostSceneCopy = nullptr;
	}
	if (PostPreFXCopy != nullptr)
	{
		PostPreFXCopy->Release();
		PostPreFXCopy = nullptr;
	}
	PostFXRestorePending = false;
	Smaa::OnDeviceLost(); // SMAA
	if (PostStateBlock != nullptr)
	{
		PostStateBlock->Release();
		PostStateBlock = nullptr;
	}
	Dof::OnDeviceLost(); // DOF
	Bloom::OnDeviceLost(); // BLOOM
	Glow::OnDeviceLost(); // GLOW
	GlowResolution::OnDeviceLost(); // GLOW
	PostWidth = PostHeight = 0;
}

void PostFX::Shutdown()
{
	OnDeviceLost();

	Smaa::Shutdown(); // SMAA
	Dof::Shutdown(); // DOF
	Bloom::Shutdown(); // BLOOM
	if (PostVertexDecl != nullptr)
	{
		PostVertexDecl->Release();
		PostVertexDecl = nullptr;
	}
}
// The per-feature hooks early-out, so each feature's resources are created where its hook sits.
bool PostFX::EnsureResources(IDirect3DDevice9 *Device, UINT Width, UINT Height, D3DFORMAT BackBufferFormat)
{
	// Windowed resize changes the size without a Reset.
	if (PostWidth != 0 && (PostWidth != Width || PostHeight != Height))
		OnDeviceLost();

	if (Smaa::NeedsCompile() || Dof::NeedsCompile()) // SMAA // DOF
	{
		if (D3DXCompileShader == nullptr || D3DXCreateTextureFromFileInMemoryEx == nullptr)
		{
			Smaa::MarkInitFailed(); // SMAA
			Dof::MarkInitFailed(); // DOF
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "SC_POSTFX ERROR: D3DXCompileShader/D3DXCreateTextureFromFileInMemoryEx not exported by d3dx9_43.dll -- SMAA/DOF disabled\n";
			return false;
		}
		D3DCAPS9 Caps = {};
		if (SUCCEEDED(Device->GetDeviceCaps(&Caps)) &&
			(Caps.PixelShaderVersion < D3DPS_VERSION(3, 0) || Caps.VertexShaderVersion < D3DVS_VERSION(3, 0)))
		{
			Smaa::MarkInitFailed(); // SMAA
			Dof::MarkInitFailed(); // DOF
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "SC_POSTFX ERROR: device lacks shader model 3.0 -- SMAA/DOF disabled\n";
			return false;
		}
	}

	if (!Smaa::EnsureShaders(Device)) // SMAA
	{
		Shutdown(); // drop any partially created set
		return false;
	}

	if (!Dof::EnsureShaders(Device) && !Smaa::Want()) // DOF
		return false;

	if (!Dof::EnsureChain(Device, Width, Height, BackBufferFormat)) // DOF
		return false;

	// The DX9_*VS shaders pass POSITION through untouched, so the quad is fed in clip space.
	if (PostVertexDecl == nullptr)
	{
		static const D3DVERTEXELEMENT9 DeclElements[] =
		{
			{ 0, 0,  D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
			{ 0, 12, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
			D3DDECL_END()
		};
		if (FAILED(Device->CreateVertexDeclaration(DeclElements, &PostVertexDecl)))
			return false;
	}

	if (!Smaa::EnsureLookups(Device)) // SMAA
		return false;

	// Backbuffer format so the StretchRect into it is a plain copy.
	if (PostSceneCopy == nullptr &&
		FAILED(Device->CreateTexture(Width, Height, 1, D3DUSAGE_RENDERTARGET, BackBufferFormat, D3DPOOL_DEFAULT, &PostSceneCopy, nullptr)))
	{
		static bool Logged = false;
		if (!Logged)
		{
			Logged = true;
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "SC_POSTFX ERROR: scene-copy RT texture creation failed " << Width << "x" << Height << " (retrying; further failures not logged)\n";
		}
		return false;
	}
	if (PostPreFXCopy == nullptr &&
		FAILED(Device->CreateTexture(Width, Height, 1, D3DUSAGE_RENDERTARGET, BackBufferFormat, D3DPOOL_DEFAULT, &PostPreFXCopy, nullptr)))
	{
		static bool Logged = false;
		if (!Logged)
		{
			Logged = true;
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "SC_POSTFX ERROR: pre-FX snapshot RT texture creation failed " << Width << "x" << Height << " (retrying; further failures not logged)\n";
		}
		return false;
	}
	if (!Smaa::EnsureTargets(Device, Width, Height)) // SMAA
		return false;

	if (PostStateBlock == nullptr &&
		FAILED(Device->CreateStateBlock(D3DSBT_ALL, &PostStateBlock)))
	{
		static bool Logged = false;
		if (!Logged)
		{
			Logged = true;
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "SC_POSTFX ERROR: state block creation failed (retrying; further failures not logged)\n";
		}
		return false;
	}

	PostWidth = Width;
	PostHeight = Height;

	Smaa::LogReadyOnce(Width, Height); // SMAA
	return true;
}

// Everything set here is undone by the state block's Apply().
void PostFX::ApplyInvariantState(IDirect3DDevice9 *Device, UINT Width, UINT Height)
{
	Device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
	Device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
	Device->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
	Device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
	Device->SetRenderState(D3DRS_STENCILENABLE, FALSE);
	Device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
	Device->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
	Device->SetRenderState(D3DRS_COLORWRITEENABLE, 0x0000000F);
	Device->SetRenderState(D3DRS_FOGENABLE, FALSE);
	Device->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
	Device->SetRenderState(D3DRS_CLIPPLANEENABLE, 0);
	// Cylindrical-wrap flags would corrupt the interpolated SMAA offsets (TEXCOORD0..4).
	for (DWORD i = 0; i < 5; ++i)
		Device->SetRenderState(static_cast<D3DRENDERSTATETYPE>(D3DRS_WRAP0 + i), 0);

	Device->SetVertexDeclaration(PostVertexDecl);

	// SMAA_RT_METRICS is c44 in both stages: (w, h, 1/w, 1/h), read as .zwxy.
	const float Metrics[4] =
	{
		static_cast<float>(Width),
		static_cast<float>(Height),
		1.0f / static_cast<float>(Width),
		1.0f / static_cast<float>(Height)
	};
	Device->SetVertexShaderConstantF(44, Metrics, 1);
	Device->SetPixelShaderConstantF(44, Metrics, 1);

	// FusionFix sampler assignment: s0 scene, s1 edges, s2 area, s3 search (POINT), s4 blend.
	for (DWORD s = 0; s <= 4; ++s)
	{
		const DWORD Filter = (s == 3) ? D3DTEXF_POINT : D3DTEXF_LINEAR;
		Device->SetSamplerState(s, D3DSAMP_MINFILTER, Filter);
		Device->SetSamplerState(s, D3DSAMP_MAGFILTER, Filter);
		Device->SetSamplerState(s, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
		Device->SetSamplerState(s, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
		Device->SetSamplerState(s, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
		Device->SetSamplerState(s, D3DSAMP_SRGBTEXTURE, 0);
	}
	Device->SetRenderState(D3DRS_SRGBWRITEENABLE, 0); // pipeline is not sRGB-managed
}

// DOF first: it is scene content, so it must land before SMAA encodes the frame.
void PostFX::ApplyPresent(IDirect3DDevice9 *Device)
{
	// On a lost device every create fails, and transient failures would look permanent.
	if (Device->TestCooperativeLevel() != D3D_OK)
		return;

	IDirect3DSurface9 *BackBuffer = nullptr;
	if (FAILED(Device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &BackBuffer)) || BackBuffer == nullptr)
		return;

	D3DSURFACE_DESC BBDesc;
	BackBuffer->GetDesc(&BBDesc);

	if (!EnsureResources(Device, BBDesc.Width, BBDesc.Height, BBDesc.Format))
	{
		BackBuffer->Release();
		return;
	}

	const bool DoSMAA = Smaa::Ready(); // SMAA
	float DOFFocusByte = -1.0f;
	const bool DoDOFDepth = Dof::PresentReady(DOFFocusByte); // DOF
	if ((!DoSMAA && !DoDOFDepth) ||
		PostSceneCopy == nullptr || PostStateBlock == nullptr || PostVertexDecl == nullptr)
	{
		BackBuffer->Release();
		return;
	}

	IDirect3DSurface9 *SceneSurf = nullptr;
	if (FAILED(PostSceneCopy->GetSurfaceLevel(0, &SceneSurf)) || SceneSurf == nullptr)
	{
		BackBuffer->Release();
		return;
	}

	// Without the snapshot the additive DOF pass must not run: it would feed back on itself.
	bool PreFXSnapshotOK = false;
	if (PostPreFXCopy != nullptr)
	{
		IDirect3DSurface9 *PreFXSurf = nullptr;
		if (SUCCEEDED(PostPreFXCopy->GetSurfaceLevel(0, &PreFXSurf)) && PreFXSurf != nullptr)
		{
			PreFXSnapshotOK = SUCCEEDED(Device->StretchRect(BackBuffer, nullptr, PreFXSurf, nullptr, D3DTEXF_NONE));
			PreFXSurf->Release();
		}
	}
	if (!PreFXSnapshotOK)
	{
		static bool Logged = false;
		if (!Logged)
		{
			Logged = true;
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "SC_POSTFX ERROR: pre-FX backbuffer snapshot failed -- DOF skipped this frame (further failures not logged)\n";
		}
	}
	PostFXRestorePending = PreFXSnapshotOK;

	IDirect3DSurface9 *EdgesSurf = nullptr, *BlendSurf = nullptr;
	if (DoSMAA && !Smaa::AcquireTargets(EdgesSurf, BlendSurf)) // SMAA
	{
		SceneSurf->Release();
		BackBuffer->Release();
		return;
	}

	// State blocks don't cover the render target and depth-stencil binding.
	IDirect3DSurface9 *SavedRT = nullptr, *SavedDS = nullptr;
	Device->GetRenderTarget(0, &SavedRT);
	Device->GetDepthStencilSurface(&SavedDS);
	PostStateBlock->Capture();

	// The 1x work RTs must never pair with the (possibly multisampled) main z.
	Device->SetDepthStencilSurface(nullptr);

	ApplyInvariantState(Device, BBDesc.Width, BBDesc.Height);

	// Present runs outside the game's Begin/EndScene; D3D9 allows several pairs per frame.
	Device->BeginScene();

	// Fallback for frames without a qualifying mid-frame DOF hook; this path also blurs the HUD.
	if (DoDOFDepth && PreFXSnapshotOK)
		Dof::OnPresentFallback(Device, BackBuffer, BBDesc.Width, BBDesc.Height, DOFFocusByte); // DOF

	if (DoSMAA) // SMAA
		Smaa::ApplyPasses(Device, BackBuffer, SceneSurf, PostSceneCopy,
			EdgesSurf, BlendSurf, BBDesc.Width, BBDesc.Height);

	Device->EndScene();

	// RT first: SetRenderTarget resets the viewport, which the state block then restores.
	Device->SetRenderTarget(0, SavedRT != nullptr ? SavedRT : BackBuffer);
	Device->SetDepthStencilSurface(SavedDS);
	PostStateBlock->Apply();

	if (SavedRT != nullptr)
		SavedRT->Release();
	if (SavedDS != nullptr)
		SavedDS->Release();
	if (BlendSurf != nullptr)
		BlendSurf->Release();
	if (EdgesSurf != nullptr)
		EdgesSurf->Release();
	SceneSurf->Release();
	BackBuffer->Release();
}

// Partial redraws (menus over the last presented frame) must not build on FX'd pixels; idle
// re-presents never get here, so the FX'd frame stays up without flicker.
void PostFX::RestorePreFXBackBuffer(IDirect3DDevice9 *Device)
{
	if (!PostFXRestorePending)
		return;
	PostFXRestorePending = false;

	if (PostPreFXCopy == nullptr)
		return;
	IDirect3DSurface9 *BackBuffer = nullptr;
	if (FAILED(Device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &BackBuffer)) || BackBuffer == nullptr)
		return;
	IDirect3DSurface9 *PreFXSurf = nullptr;
	if (SUCCEEDED(PostPreFXCopy->GetSurfaceLevel(0, &PreFXSurf)) && PreFXSurf != nullptr)
	{
		if (FAILED(Device->StretchRect(PreFXSurf, nullptr, BackBuffer, nullptr, D3DTEXF_NONE)))
		{
			static bool Logged = false;
			if (!Logged)
			{
				Logged = true;
				std::ofstream Log(Settings::LogPath(), std::ios::app);
				if (Log)
					Log << "SC_POSTFX ERROR: pre-FX backbuffer restore failed (multisampled backbuffer?) -- additive passes may accumulate\n";
			}
		}
		PreFXSurf->Release();
	}
	BackBuffer->Release();
}
