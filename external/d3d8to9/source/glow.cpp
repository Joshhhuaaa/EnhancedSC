/**
 * Copyright (C) 2015 Patrick Mours. All rights reserved.
 * License: https://github.com/crosire/d3d8to9#license
 */

#include "glow.hpp"
#include "d3dx9.hpp"
#include "settings.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace
{
	int  GlowPrefilterMode = 4;                       // SC_GLOW_PREFILTER
	float GlowGain = 1.0f;                            // SC_GLOW_GAIN (baked into the phase-2 PS)
	float GlowBias = 0.0f;                            // SC_GLOW_BIAS (ditto)
	int  GlowSoftCnd = 1;                             // SC_GLOW_SOFTCND: 0 = stock hard cnd, 1 = 1/16 skirt, 2 = 1/8 skirt

	IDirect3DPixelShader9 *GlowPassthroughPS = nullptr; // mode 4 phase 2: sat((t0 - bias) * gain)
	std::unordered_set<DWORD> GlowExtractPSHandles;
	std::unordered_map<DWORD, IDirect3DPixelShader9 *> GlowExtractSoftPS; // stock handle -> soft twin (owning)
	bool CurrentPSIsGlowExtract = false;

	constexpr int GLOW_PREFILTER_LEVELS = 4;
	IDirect3DTexture9 *GlowPrefilterTex[GLOW_PREFILTER_LEVELS] = {}; // default pool
	UINT GlowPrefilterW = 0, GlowPrefilterH = 0;

	void ReleasePrefilterChain()
	{
		for (IDirect3DTexture9 *&Tex : GlowPrefilterTex)
		{
			if (Tex != nullptr)
			{
				Tex->Release();
				Tex = nullptr;
			}
		}
	}

	// Token count up to the end token; 0 if missing within the cap.
	size_t ShaderTokenCount(const DWORD *pFunction)
	{
		size_t Len = 0;
		while (Len < 4096 && pFunction[Len] != 0x0000FFFF)
			++Len;
		return Len == 4096 ? 0 : Len;
	}

	// Ramp that saturates AT the stock 0.5 cutoff, so near-threshold texels fade instead of
	// popping and nothing that glowed dims. nullptr keeps the stock shader.
	IDirect3DPixelShader9 *BuildGlowSoftExtractPS(IDirect3DDevice9 *Proxy, const DWORD *pFunction, int Mode)
	{
		if (D3DXAssembleShader == nullptr)
			return nullptr;

		const size_t Len = ShaderTokenCount(pFunction);
		if (Len == 0)
			return nullptr;

		// Copy c4..c6 from the stock bytecode: the vision-mode variants use different colours.
		float C[3][4] = {};
		bool Found[3] = {};
		for (size_t i = 0; i + 6 <= Len; ++i)
		{
			if (pFunction[i] != 0x00000051)
				continue;
			const DWORD Dest = pFunction[i + 1];
			if ((Dest & 0xFFFFFFF0) != 0xA00F0000 || (Dest & 0xF) < 4 || (Dest & 0xF) > 6)
				continue;
			std::memcpy(C[(Dest & 0xF) - 4], pFunction + i + 2, 4 * sizeof(float));
			Found[(Dest & 0xF) - 4] = true;
		}
		if (!Found[0] || !Found[1] || !Found[2])
			return nullptr;

		// Foot 0.4375 x16 (mode 1) or 0.375 x8 (mode 2): both reach exactly 1.0 at the 0.5 cutoff.
		const bool Wide = Mode >= 2;
		char Source[768];
		std::snprintf(Source, sizeof(Source),
			"    ps_1_1\n"
			"    def c4, %.9g, %.9g, %.9g, %.9g\n"
			"    def c5, %.9g, %.9g, %.9g, %.9g\n"
			"    def c6, %.9g, %.9g, %.9g, %.9g\n"
			"    def c7, %.9g, %.9g, %.9g, %.9g\n" // ramp foot
			"    tex t0\n"
			"    dp3 r0, t0, c4\n"
			"    sub_x4_sat r0, r0, c7\n"
			"%s"                                   // x2 (wide) or x4 (narrow) more
			"    lrp r0, r0, c6, c5\n",
			C[0][0], C[0][1], C[0][2], C[0][3],
			C[1][0], C[1][1], C[1][2], C[1][3],
			C[2][0], C[2][1], C[2][2], C[2][3],
			Wide ? 0.375 : 0.4375, Wide ? 0.375 : 0.4375,
			Wide ? 0.375 : 0.4375, Wide ? 0.375 : 0.4375,
			Wide ? "    add_sat r0, r0, r0\n" : "    add_x2_sat r0, r0, r0\n");

		ID3DXBuffer *Asm = nullptr;
		IDirect3DPixelShader9 *PS = nullptr;
		if (SUCCEEDED(D3DXAssembleShader(Source, static_cast<UINT>(std::strlen(Source)),
				nullptr, nullptr, D3DXASM_FLAGS, &Asm, nullptr)))
		{
			Proxy->CreatePixelShader(static_cast<const DWORD *>(Asm->GetBufferPointer()), &PS);
			Asm->Release();
		}
		return PS;
	}
}

void Glow::Configure()
{
	if (const char *Val = Settings::Get("SC_GLOW_PREFILTER"))
	{
		GlowPrefilterMode = std::atoi(Val);
		if (Val[0] == 'o' || Val[0] == 'O') // "off"
			GlowPrefilterMode = 0;
		if (GlowPrefilterMode < 0)
			GlowPrefilterMode = 0;
		else if (GlowPrefilterMode > 4)
			GlowPrefilterMode = 4;
	}
	if (const char *Val = Settings::Get("SC_GLOW_GAIN"))
	{
		const float Gain = static_cast<float>(std::atof(Val));
		if (Gain >= 1.0f && Gain <= 4.0f)
			GlowGain = Gain;
	}
	if (const char *Val = Settings::Get("SC_GLOW_BIAS"))
	{
		const float Bias = static_cast<float>(std::atof(Val));
		if (Bias >= 0.0f && Bias <= 0.75f)
			GlowBias = Bias;
	}
	if (const char *Val = Settings::Get("SC_GLOW_SOFTCND"))
	{
		GlowSoftCnd = std::atoi(Val);
		if (Val[0] == 'o' || Val[0] == 'O') // "off"
			GlowSoftCnd = 0;
		if (GlowSoftCnd < 0)
			GlowSoftCnd = 0;
		else if (GlowSoftCnd > 2)
			GlowSoftCnd = 2;
	}
}

// Matched on def c4 (the lum weights) plus a cnd; the NV composite has other weights and no cnd.
bool Glow::IsExtractShader(const DWORD *pFunction)
{
	if (pFunction == nullptr || *pFunction != 0xFFFF0101)
		return false;

	size_t Len = ShaderTokenCount(pFunction);
	if (Len == 0)
		return false;
	++Len;

	// def c4, 0.2, 0.393, 0.0733, 0
	DWORD Seq[6] = { 0x51, 0xA00F0004, 0, 0, 0, 0 };
	static const float Weights[3] = { 0.2f, 0.393f, 0.0733f };
	std::memcpy(Seq + 2, Weights, sizeof(Weights));

	bool DefFound = false, CndFound = false;
	for (size_t i = 0; i + 6 <= Len && !DefFound; ++i)
		DefFound = std::memcmp(pFunction + i, Seq, 6 * sizeof(DWORD)) == 0;
	for (size_t i = 0; i < Len && !CndFound; ++i)
		CndFound = pFunction[i] == 0x00000050 || pFunction[i] == 0x40000050; // D3DSIO_CND (plain / co-issued)
	return DefFound && CndFound;
}

// SetRes re-creates shaders, so a reused handle may still carry a stale twin.
void Glow::OnExtractCreated(IDirect3DDevice9 *Device, DWORD Handle, const DWORD *pFunction)
{
	GlowExtractPSHandles.insert(Handle);
	const auto Stale = GlowExtractSoftPS.find(Handle);
	if (Stale != GlowExtractSoftPS.end())
	{
		if (Stale->second != nullptr)
			Stale->second->Release();
		GlowExtractSoftPS.erase(Stale);
	}
	IDirect3DPixelShader9 *const Soft = BuildGlowSoftExtractPS(Device, pFunction,
		GlowSoftCnd >= 2 ? 2 : 1); // built even while disabled so the toggle stays armed
	if (Soft != nullptr)
		GlowExtractSoftPS[Handle] = Soft;
	static bool Logged = false;
	if (!Logged)
	{
		Logged = true;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << "SC_GLOW_PREFILTER: extraction shader fingerprinted (handle 0x"
			    << std::hex << Handle << std::dec << ", redirect "
			    << (GlowPrefilterMode != 0 ? "ARMED" : "disabled by ini")
			    << "); soft-cnd twin "
			    << (Soft != nullptr ? (GlowSoftCnd != 0 ? "ready (ACTIVE)" : "ready (disabled by ini)")
			                        : "FAILED -- stock hard cnd stays") << "\n";
	}
}

IDirect3DPixelShader9 *Glow::OnBind(DWORD Handle, IDirect3DPixelShader9 *Stock)
{
	if (Handle != 0 && GlowSoftCnd != 0)
	{
		const auto It = GlowExtractSoftPS.find(Handle);
		if (It != GlowExtractSoftPS.end() && It->second != nullptr)
			return It->second;
	}
	return Stock;
}

void Glow::OnBound(DWORD Handle)
{
	CurrentPSIsGlowExtract = Handle != 0 && GlowExtractPSHandles.count(Handle) != 0;
}

void Glow::OnShaderDeleted(DWORD Handle)
{
	GlowExtractPSHandles.erase(Handle);
	{
		const auto SoftIt = GlowExtractSoftPS.find(Handle);
		if (SoftIt != GlowExtractSoftPS.end())
		{
			if (SoftIt->second != nullptr)
				SoftIt->second->Release();
			GlowExtractSoftPS.erase(SoftIt);
		}
	}
}

// The swaps are proxy-level only; the game's own SetTexture/SetPixelShader state never sees them.
bool Glow::OnBeginDraw(IDirect3DDevice9 *Device, D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex,
	UINT PrimitiveCount, bool Indexed, IDirect3DBaseTexture9 *&SavedTex, IDirect3DPixelShader9 *&SavedPS)
{
	SavedTex = nullptr;
	SavedPS = nullptr;
	if (GlowPrefilterMode == 0 || !CurrentPSIsGlowExtract)
		return false;
	// Mode 4 re-issues the quad via DrawPrimitive, so indexed draws only get the modes 1-3 redirect.
	if (Indexed && GlowPrefilterMode >= 4)
		return false;

	IDirect3DBaseTexture9 *Base = nullptr;
	if (FAILED(Device->GetTexture(0, &Base)) || Base == nullptr)
		return false;
	if (Base->GetType() != D3DRTYPE_TEXTURE)
	{
		Base->Release();
		return false;
	}
	IDirect3DTexture9 *const Src = static_cast<IDirect3DTexture9 *>(Base);
	D3DSURFACE_DESC SrcDesc;
	if (FAILED(Src->GetLevelDesc(0, &SrcDesc)))
	{
		Src->Release();
		return false;
	}

	// Only the decimating extraction (backbuffer -> 256x256 or 640x480); the 1:1 sniper-scope one passes.
	D3DSURFACE_DESC RTDesc = {};
	IDirect3DSurface9 *RT = nullptr;
	if (SUCCEEDED(Device->GetRenderTarget(0, &RT)) && RT != nullptr)
	{
		RT->GetDesc(&RTDesc);
		RT->Release();
	}
	if (RTDesc.Width == 0 || RTDesc.Height == 0 ||
		(SrcDesc.Width * 2 <= RTDesc.Width * 5 && SrcDesc.Height * 2 <= RTDesc.Height * 5))
	{
		Src->Release();
		return false;
	}

	if (GlowPrefilterMode >= 4)
	{
		// mul_x4 with c1 = gain/4 keeps the def inside ps_1_1's [-1,1] range for the whole gain span.
		if (GlowPassthroughPS == nullptr && D3DXAssembleShader != nullptr)
		{
			const double Quarter = GlowGain * 0.25;
			char PassSource[320];
			std::snprintf(PassSource, sizeof(PassSource),
				"    ps_1_1\n"
				"    def c0, %.9g, %.9g, %.9g, %.9g\n" // bias
				"    def c1, %.9g, %.9g, %.9g, %.9g\n" // gain / 4
				"    tex t0\n"
				"    sub r0, t0, c0\n"
				"    mul_x4_sat r0, r0, c1\n",
				GlowBias, GlowBias, GlowBias, GlowBias,
				Quarter, Quarter, Quarter, Quarter);
			ID3DXBuffer *Asm = nullptr;
			if (SUCCEEDED(D3DXAssembleShader(PassSource, static_cast<UINT>(std::strlen(PassSource)),
					nullptr, nullptr, D3DXASM_FLAGS, &Asm, nullptr)))
			{
				Device->CreatePixelShader(
					static_cast<const DWORD *>(Asm->GetBufferPointer()), &GlowPassthroughPS);
				Asm->Release();
			}
		}
		IDirect3DPixelShader9 *CurPS = nullptr;
		Device->GetPixelShader(&CurPS); // stock or soft twin
		if (GlowPassthroughPS == nullptr || CurPS == nullptr)
		{
			if (CurPS != nullptr)
				CurPS->Release();
			Src->Release();
			return false;
		}

		// Level 0 = full source size (phase 1 target), level i = source >> i; bind the first level
		// within 1.25:1 of the game RT.
		int BindLevel = 1;
		{
			UINT W = (SrcDesc.Width + 1) / 2, H = (SrcDesc.Height + 1) / 2;
			while (BindLevel < GLOW_PREFILTER_LEVELS - 1 &&
			       (W * 4 > RTDesc.Width * 5 || H * 4 > RTDesc.Height * 5) &&
			       W > 3 && H > 3)
			{
				W = (W + 1) / 2;
				H = (H + 1) / 2;
				++BindLevel;
			}
		}
		if (GlowPrefilterW != SrcDesc.Width || GlowPrefilterH != SrcDesc.Height)
		{
			ReleasePrefilterChain();
			GlowPrefilterW = SrcDesc.Width;
			GlowPrefilterH = SrcDesc.Height;
		}
		UINT LevelW = SrcDesc.Width, LevelH = SrcDesc.Height;
		for (int i = 0; i <= BindLevel; ++i)
		{
			if (i > 0)
			{
				LevelW = (LevelW + 1) / 2;
				LevelH = (LevelH + 1) / 2;
			}
			if (GlowPrefilterTex[i] == nullptr &&
				FAILED(Device->CreateTexture(LevelW, LevelH, 1, D3DUSAGE_RENDERTARGET,
					SrcDesc.Format, D3DPOOL_DEFAULT, &GlowPrefilterTex[i], nullptr)))
			{
				GlowPrefilterTex[i] = nullptr;
				CurPS->Release();
				Src->Release();
				return false;
			}
		}

		// Phase 1: re-issue the game's extraction quad at full res into level 0. The F2D ortho maps
		// the canvas to NDC, so the quad fills any RT.
		IDirect3DSurface9 *Level0 = nullptr;
		if (FAILED(GlowPrefilterTex[0]->GetSurfaceLevel(0, &Level0)))
		{
			CurPS->Release();
			Src->Release();
			return false;
		}
		IDirect3DSurface9 *SavedRT = nullptr, *SavedDS = nullptr;
		D3DVIEWPORT9 SavedVP = {};
		Device->GetRenderTarget(0, &SavedRT);
		Device->GetDepthStencilSurface(&SavedDS);
		Device->GetViewport(&SavedVP);
		DWORD SavedZEnable = D3DZB_FALSE;
		Device->GetRenderState(D3DRS_ZENABLE, &SavedZEnable);
		bool Phase1OK = SUCCEEDED(Device->SetRenderTarget(0, Level0));
		Level0->Release();
		if (Phase1OK)
		{
			Device->SetDepthStencilSurface(nullptr);
			Device->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
			Phase1OK = SUCCEEDED(Device->DrawPrimitive(PrimitiveType, StartVertex, PrimitiveCount));
			Device->SetRenderState(D3DRS_ZENABLE, SavedZEnable);
		}
		if (SavedRT != nullptr)
		{
			Device->SetRenderTarget(0, SavedRT);
			SavedRT->Release();
		}
		Device->SetDepthStencilSurface(SavedDS);
		if (SavedDS != nullptr)
			SavedDS->Release();
		Device->SetViewport(&SavedVP);
		if (!Phase1OK)
		{
			CurPS->Release();
			Src->Release();
			return false;
		}

		// Phase 2: box-average the binary field down; the game's draw then runs the remap PS on it.
		for (int i = 1; i <= BindLevel; ++i)
		{
			IDirect3DSurface9 *From = nullptr, *To = nullptr;
			const bool Hopped =
				SUCCEEDED(GlowPrefilterTex[i - 1]->GetSurfaceLevel(0, &From)) &&
				SUCCEEDED(GlowPrefilterTex[i]->GetSurfaceLevel(0, &To)) &&
				SUCCEEDED(Device->StretchRect(From, nullptr, To, nullptr, D3DTEXF_LINEAR));
			if (From != nullptr)
				From->Release();
			if (To != nullptr)
				To->Release();
			if (!Hopped)
			{
				CurPS->Release();
				Src->Release();
				return false;
			}
		}
		if (FAILED(Device->SetPixelShader(GlowPassthroughPS)))
		{
			CurPS->Release();
			Src->Release();
			return false;
		}
		if (FAILED(Device->SetTexture(0, GlowPrefilterTex[BindLevel])))
		{
			Device->SetPixelShader(CurPS);
			CurPS->Release();
			Src->Release();
			return false;
		}
		SavedTex = Src;  // OnEndDraw restores and releases
		SavedPS = CurPS;

		static bool LoggedSS = false;
		if (!LoggedSS)
		{
			LoggedSS = true;
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "SC_GLOW_PREFILTER: mode 4 supersampled threshold active -- cnd at "
				    << SrcDesc.Width << "x" << SrcDesc.Height << ", averaged to "
				    << LevelW << "x" << LevelH << ", passthrough into "
				    << RTDesc.Width << "x" << RTDesc.Height << " RT\n";
		}

		// Calibration one-shot for tools/fit_glow_remap.py: an empty sc_glow_calib.txt next to the exe
		// dumps the pre-remap coverage and the full-res threshold as PNGs.
		{
			const std::string CalibTrigger = Settings::Path("sc_glow_calib.txt");
			if (GetFileAttributesA(CalibTrigger.c_str()) != INVALID_FILE_ATTRIBUTES)
			{
				DeleteFileA(CalibTrigger.c_str());
				bool SavedCov = false, SavedFull = false;
				if (D3DXSaveTextureToFile != nullptr)
				{
					SavedCov = SUCCEEDED(D3DXSaveTextureToFile(
						Settings::Path("sc_glow_calib_coverage.png").c_str(),
						D3DXIFF_PNG, GlowPrefilterTex[BindLevel], nullptr));
					SavedFull = SUCCEEDED(D3DXSaveTextureToFile(
						Settings::Path("sc_glow_calib_threshold_fullres.png").c_str(),
						D3DXIFF_PNG, GlowPrefilterTex[0], nullptr));
				}
				std::ofstream Log(Settings::LogPath(), std::ios::app);
				if (Log)
					Log << "SC_GLOW_CALIB: coverage (" << LevelW << "x" << LevelH << ") "
					    << (SavedCov ? "saved" : "FAILED") << ", full-res threshold "
					    << (SavedFull ? "saved" : "FAILED")
					    << "; current remap gain=" << GlowGain << " bias=" << GlowBias << "\n";
			}
		}
		return true;
	}

	// Max remaining hop: mode 1 = 2.5:1 (Xbox source ratio), 2 = 1.25:1 (full bilinear coverage), 3 = 0.625:1.
	const UINT HopNum = GlowPrefilterMode >= 3 ? 8 : (GlowPrefilterMode == 2 ? 4 : 2);
	int Levels = 0;
	UINT W = SrcDesc.Width, H = SrcDesc.Height;
	while (Levels < GLOW_PREFILTER_LEVELS && RTDesc.Width != 0 && RTDesc.Height != 0 &&
	       (W * HopNum > RTDesc.Width * 5 || H * HopNum > RTDesc.Height * 5) &&
	       W > 3 && H > 3)
	{
		W = (W + 1) / 2;
		H = (H + 1) / 2;
		++Levels;
	}
	if (Levels == 0)
	{
		Src->Release();
		return false;
	}

	if (GlowPrefilterW != SrcDesc.Width || GlowPrefilterH != SrcDesc.Height)
	{
		ReleasePrefilterChain();
		GlowPrefilterW = SrcDesc.Width;
		GlowPrefilterH = SrcDesc.Height;
	}
	UINT LevelW = SrcDesc.Width, LevelH = SrcDesc.Height;
	for (int i = 0; i < Levels; ++i)
	{
		LevelW = (LevelW + 1) / 2;
		LevelH = (LevelH + 1) / 2;
		if (GlowPrefilterTex[i] == nullptr &&
			FAILED(Device->CreateTexture(LevelW, LevelH, 1, D3DUSAGE_RENDERTARGET,
				SrcDesc.Format, D3DPOOL_DEFAULT, &GlowPrefilterTex[i], nullptr)))
		{
			GlowPrefilterTex[i] = nullptr;
			Src->Release();
			return false;
		}
	}

	// Each StretchRect halves, so every source pixel lands inside a bilinear footprint.
	IDirect3DSurface9 *Prev = nullptr;
	if (FAILED(Src->GetSurfaceLevel(0, &Prev)))
	{
		Src->Release();
		return false;
	}
	for (int i = 0; i < Levels; ++i)
	{
		IDirect3DSurface9 *Next = nullptr;
		if (FAILED(GlowPrefilterTex[i]->GetSurfaceLevel(0, &Next)) ||
			FAILED(Device->StretchRect(Prev, nullptr, Next, nullptr, D3DTEXF_LINEAR)))
		{
			if (Next != nullptr)
				Next->Release();
			Prev->Release();
			Src->Release();
			return false;
		}
		Prev->Release();
		Prev = Next;
	}
	Prev->Release();

	if (FAILED(Device->SetTexture(0, GlowPrefilterTex[Levels - 1])))
	{
		Src->Release();
		return false;
	}
	SavedTex = Src; // keeps the GetTexture reference; OnEndDraw releases

	static bool Logged = false;
	if (!Logged)
	{
		Logged = true;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << "SC_GLOW_PREFILTER: extraction redirected " << SrcDesc.Width << "x" << SrcDesc.Height
			    << " -> " << LevelW << "x" << LevelH << " (" << Levels << " box hops)"
			    << " -> " << RTDesc.Width << "x" << RTDesc.Height << " RT\n";
	}
	return true;
}

void Glow::OnEndDraw(IDirect3DDevice9 *Device, IDirect3DBaseTexture9 *SavedTex, IDirect3DPixelShader9 *SavedPS)
{
	if (SavedTex != nullptr)
	{
		Device->SetTexture(0, SavedTex);
		SavedTex->Release();
	}
	if (SavedPS != nullptr)
	{
		Device->SetPixelShader(SavedPS);
		SavedPS->Release();
	}
}

void Glow::OnDeviceLost()
{
	ReleasePrefilterChain();
	GlowPrefilterW = GlowPrefilterH = 0;
}

DWORD Glow::InternalRefs()
{
	DWORD Refs = 0;
	for (const auto &Soft : GlowExtractSoftPS)
	{
		if (Soft.second != nullptr)
			++Refs;
	}
	if (GlowPassthroughPS != nullptr)
		++Refs;
	for (IDirect3DTexture9 *const Tex : GlowPrefilterTex)
	{
		if (Tex != nullptr)
			++Refs;
	}
	return Refs;
}

void Glow::Shutdown()
{
	// Normally released by OnShaderDeleted; this is the teardown backstop.
	for (auto &Soft : GlowExtractSoftPS)
	{
		if (Soft.second != nullptr)
			Soft.second->Release();
	}
	GlowExtractSoftPS.clear();
	if (GlowPassthroughPS != nullptr)
	{
		GlowPassthroughPS->Release();
		GlowPassthroughPS = nullptr;
	}
}

// SC_EGLOW_SELFLIT: the skeletal render lights the glow pass (GetMode()==10) like any other, so
// glow sections go black in unlit rooms; make that pass unlit as UStaticMesh::Render_Impl does.
#ifndef _M_IX86
// The hook writes x86 machine code into a code cave; 32-bit game only.
void ApplyEGlowSelfLitPatch()
{
	std::ofstream Log(Settings::LogPath(), std::ios::app);
	if (Log) Log << "SC_EGLOW_SELFLIT: unsupported on this architecture -- skipped\n";
}
#else
static bool EGlowPatchWrite(BYTE *P, const void *Repl, size_t Len)
{
	DWORD Old = 0;
	if (!VirtualProtect(P, Len, PAGE_EXECUTE_READWRITE, &Old))
		return false;
	std::memcpy(P, Repl, Len);
	VirtualProtect(P, Len, Old, &Old);
	FlushInstructionCache(GetCurrentProcess(), P, Len);
	return true;
}
void ApplyEGlowSelfLitPatch()
{
	static bool Attempted = false;
	if (Attempted)
		return;
	Attempted = true;

	std::ofstream Log(Settings::LogPath(), std::ios::app);
	const HMODULE Eng = GetModuleHandleA("Engine.dll");
	if (Eng == nullptr)
	{
		if (Log) Log << "SC_EGLOW_SELFLIT: Engine.dll not loaded -- patch skipped\n";
		return;
	}
	BYTE *const E = reinterpret_cast<BYTE *>(Eng);

	// Hook site: MOV ECX,[EBP+0xC]; MOV EDX,[ECX+4]; MOV EAX,[EDX+0x34]
	static const BYTE HookOrig[9] = { 0x8B, 0x4D, 0x0C, 0x8B, 0x51, 0x04, 0x8B, 0x42, 0x34 };
	bool Ok = (std::memcmp(E + 0x199CC9, HookOrig, sizeof(HookOrig)) == 0);
	for (int i = 0; i < 0x2E && Ok; ++i)      // cave must be untouched CC padding
		Ok = (E[0x19AD30 + i] == 0xCC);
	if (!Ok)
	{
		if (Log)
			Log << "SC_EGLOW_SELFLIT: byte verification FAILED (unexpected game build?) -- not applied\n";
		return;
	}

	static const BYTE Cave[0x2E] = {
		0x8B, 0x16,                                     // MOV  EDX,[ESI]      ; ESI = RenderInterface
		0x8B, 0xCE,                                     // MOV  ECX,ESI
		0xFF, 0x52, 0x7C,                               // CALL [EDX+0x7C]     ; RI->GetMode()
		0x83, 0xF8, 0x0A,                               // CMP  EAX,0x0A       ; glow-extraction pass?
		0x74, 0x0E,                                     // JZ   glow
		0x8B, 0x4D, 0x0C,                               // displaced originals
		0x8B, 0x51, 0x04,
		0x8B, 0x42, 0x34,
		0xE9, 0x88, 0xEF, 0xFF, 0xFF,                   // JMP  0x199CD2       ; resume normal path
		0x6A, 0x00, 0x6A, 0x00, 0x6A, 0x00, 0x6A, 0x00, // glow: PUSH 0 x4
		0x8B, 0x16,                                     // MOV  EDX,[ESI]
		0x8B, 0xCE,                                     // MOV  ECX,ESI
		0xFF, 0x52, 0x3C,                               // CALL [EDX+0x3C]     ; SetLightingState(0,0,0,0)
		0xE9, 0x9B, 0xF0, 0xFF, 0xFF,                   // JMP  0x199DF9       ; skip SetLight/SetAmbient
	};
	static const BYTE Hook[9] = { 0xE9, 0x62, 0x10, 0x00, 0x00, 0x90, 0x90, 0x90, 0x90 };

	// Cave first, hook last: never expose a jump into an unwritten cave.
	Ok = EGlowPatchWrite(E + 0x19AD30, Cave, sizeof(Cave)) &&
	     EGlowPatchWrite(E + 0x199CC9, Hook, sizeof(Hook));
	if (Log)
		Log << (Ok ? "SC_EGLOW_SELFLIT: skeletal glow-pass unlit patch applied (hook+cave)\n"
		           : "SC_EGLOW_SELFLIT: VirtualProtect/write FAILED mid-patch -- state inconsistent, report this\n");
}
#endif // _M_IX86
