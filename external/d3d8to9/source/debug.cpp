/**
 * Copyright (C) 2015 Patrick Mours. All rights reserved.
 * License: https://github.com/crosire/d3d8to9#license
 */

// Diagnostics gated by SC_SHADOW_DUMP; none of it changes rendering. Kept as
// Direct3DDevice8 members because they read deep into shadow/specfix state.

#include "d3dx9.hpp"
#include "d3d8to9.hpp"
#include "shaderinfo.hpp"
#include "shadow.hpp"
#include "beam.hpp"
#include "dof.hpp"
#include "debug.hpp"
#include "settings.hpp"
#include "fog.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <unordered_set>
#include <utility>

namespace Debug
{
bool DumpEnabled()
{
	static int Enabled = -1;
	if (Enabled < 0)
	{
		const char *Val = Settings::Get("SC_SHADOW_DUMP");
		Enabled = (Val != nullptr && Val[0] != '0' && Val[0] != '\0') ? 1 : 0;
	}
	return Enabled == 1;
}

}

void Direct3DDevice8::LogDrawSignatureCensus()
{
	if ((BSPSpecTest == 3 && Debug::DumpEnabled() && !IsRecordingState) ||
	    (Fog::DumpEnabled() && !IsRecordingState))
	{
		DWORD Blend = 0, Src = 0, Dst = 0, ZW = 0, Lit = 0;
		ProxyInterface->GetRenderState(D3DRS_ALPHABLENDENABLE, &Blend);
		ProxyInterface->GetRenderState(D3DRS_SRCBLEND, &Src);
		ProxyInterface->GetRenderState(D3DRS_DESTBLEND, &Dst);
		ProxyInterface->GetRenderState(D3DRS_ZWRITEENABLE, &ZW);
		ProxyInterface->GetRenderState(D3DRS_LIGHTING, &Lit);
		const bool DeclOnly = (CurrentVertexShaderHandle & 0x80000000) != 0;
		VertexShaderInfo *const VInfo = DeclOnly ? reinterpret_cast<VertexShaderInfo *>(CurrentVertexShaderHandle << 1) : nullptr;
		const char *VsKind = CurrentVertexShaderHandle == 0 ? "ff"
			: (VInfo != nullptr && VInfo->Shader == nullptr) ? "decl"
			: (CurrentVSIsSpecPass ? "specpassVS" : "progVS");
		char Sig[1024];
		int Pos = std::snprintf(Sig, sizeof(Sig), "vs=%s ps=%lx blend=%lu:%lu:%lu zw=%lu lit=%lu",
			VsKind, CurrentPixelShaderHandle, Blend, Src, Dst, ZW, Lit);
		// Before the stage loop so a long stage chain can't truncate it. SC_FOGDUMP-only
		// so SC_BSPSPEC_TEST=3 signatures stay byte-identical to older logs.
		if (Fog::DumpEnabled() && Pos > 0 && Pos < static_cast<int>(sizeof(Sig)))
		{
			DWORD FogEn = 0, FogCol = 0, FogTbl = 0, FogVtx = 0, FogS = 0, FogE = 0, FogRange = 0;
			ProxyInterface->GetRenderState(D3DRS_FOGENABLE, &FogEn);
			ProxyInterface->GetRenderState(D3DRS_FOGCOLOR, &FogCol);
			ProxyInterface->GetRenderState(D3DRS_FOGTABLEMODE, &FogTbl);
			ProxyInterface->GetRenderState(D3DRS_FOGVERTEXMODE, &FogVtx);
			ProxyInterface->GetRenderState(D3DRS_FOGSTART, &FogS);
			ProxyInterface->GetRenderState(D3DRS_FOGEND, &FogE);
			ProxyInterface->GetRenderState(D3DRS_RANGEFOGENABLE, &FogRange);
			float FogStartF = 0.0f, FogEndF = 0.0f;
			std::memcpy(&FogStartF, &FogS, sizeof(FogStartF));
			std::memcpy(&FogEndF, &FogE, sizeof(FogEndF));
			Pos += std::snprintf(Sig + Pos, sizeof(Sig) - Pos,
				" | fog=%lu col=0x%06lX tbl=%lu vtx=%lu range=%lu start=%g end=%g",
				FogEn, FogCol & 0xFFFFFF, FogTbl, FogVtx, FogRange, FogStartF, FogEndF);
			const int Neutral = Fog::NeutralColorForBlend(Blend, Src, Dst);
			if (FogEn && Neutral >= 0 && Pos > 0 && Pos < static_cast<int>(sizeof(Sig)))
			{
				const bool Ok = ((FogCol & 0xFFFFFF) == static_cast<DWORD>(Neutral));
				Pos += std::snprintf(Sig + Pos, sizeof(Sig) - Pos,
					"  <<< %s: this blend needs FOGCOLOR=0x%06X, has 0x%06lX >>>",
					Ok ? "ok" : "FOG-BRIGHTENS", static_cast<unsigned>(Neutral), FogCol & 0xFFFFFF);
			}
		}
		for (DWORD i = 0; i < 4 && Pos > 0 && Pos < static_cast<int>(sizeof(Sig)); ++i)
		{
			DWORD Op = 0, A1 = 0, A2 = 0, AOp = 0, Tci = 0, Ttff = 0;
			ProxyInterface->GetTextureStageState(i, D3DTSS_COLOROP, &Op);
			if (Op == D3DTOP_DISABLE)
				break;
			ProxyInterface->GetTextureStageState(i, D3DTSS_COLORARG1, &A1);
			ProxyInterface->GetTextureStageState(i, D3DTSS_COLORARG2, &A2);
			ProxyInterface->GetTextureStageState(i, D3DTSS_ALPHAOP, &AOp);
			ProxyInterface->GetTextureStageState(i, D3DTSS_TEXCOORDINDEX, &Tci);
			ProxyInterface->GetTextureStageState(i, D3DTSS_TEXTURETRANSFORMFLAGS, &Ttff);
			IDirect3DBaseTexture9 *T = nullptr;
			ProxyInterface->GetTexture(i, &T);
			if (T != nullptr)
				T->Release();
			Pos += std::snprintf(Sig + Pos, sizeof(Sig) - Pos,
				" | st%lu op=%lu a=%lx/%lx aop=%lu tci=%lx ttff=%lu tex=%c",
				i, Op, A1, A2, AOp, Tci, Ttff, T != nullptr ? 'y' : 'n');
		}
		static std::unordered_set<std::string> Seen;
		const size_t Cap = Fog::DumpEnabled() ? 400u : 150u;
		if (Seen.size() < Cap && Seen.insert(Sig).second)
		{
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "SC_DRAWSIG: " << Sig << "\n";
		}
	}
}

void Direct3DDevice8::LogShadowDrawState()
{
	if (!Debug::DumpEnabled())
		return;

	std::ostringstream Sig;

	const bool HasVS = (CurrentVertexShaderHandle & 0x80000000) != 0;
	unsigned char PSKind = ShadowPS_None;
	bool PSKnown = false;
	if (CurrentPixelShaderHandle != 0)
	{
		PSKind = Shadow::PSKind(CurrentPixelShaderHandle); // SHADOW
		PSKnown = (PSKind != ShadowPS_None);
	}

	Sig << "vs=" << (HasVS ? "prog" : "ff");
	Sig << " ps=";
	if (CurrentPixelShaderHandle == 0)
		Sig << "none";
	else if (PSKnown && PSKind != ShadowPS_None)
		Sig << ShadowPSKindName(PSKind);
	else
		Sig << "other(0x" << std::hex << CurrentPixelShaderHandle << std::dec << ")";
	Sig << " override=" << (Shadow::PSOverrideActive() ? 1 : 0); // SHADOW
	Sig << " ttff_game=" << Shadow::GameTTFF(0) << "/" << Shadow::GameTTFF(1);

	DWORD BlendEnable = 0, SrcBlend = 0, DestBlend = 0;
	ProxyInterface->GetRenderState(D3DRS_ALPHABLENDENABLE, &BlendEnable);
	ProxyInterface->GetRenderState(D3DRS_SRCBLEND, &SrcBlend);
	ProxyInterface->GetRenderState(D3DRS_DESTBLEND, &DestBlend);
	Sig << " blend=" << BlendEnable << ":" << SrcBlend << ":" << DestBlend;

	// Combiner setup only matters for draws without a programmable PS.
	if (CurrentPixelShaderHandle == 0)
	{
		for (DWORD s = 0; s < SHADOW_ADDR_STAGES; ++s)
		{
			DWORD ColorOp = 0, ColorA1 = 0, ColorA2 = 0, AlphaOp = 0;
			ProxyInterface->GetTextureStageState(s, D3DTSS_COLOROP, &ColorOp);
			ProxyInterface->GetTextureStageState(s, D3DTSS_COLORARG1, &ColorA1);
			ProxyInterface->GetTextureStageState(s, D3DTSS_COLORARG2, &ColorA2);
			ProxyInterface->GetTextureStageState(s, D3DTSS_ALPHAOP, &AlphaOp);
			Sig << " st" << s << "=" << ColorOp << ",0x" << std::hex << ColorA1 << ",0x" << ColorA2 << std::dec << "," << AlphaOp;
		}
	}

	static std::set<std::string> Seen;
	static std::set<DWORD> DumpedUnknownPS;
	if (Seen.size() >= 128)
		return; // runaway guard
	const std::string Signature = Sig.str();
	if (!Seen.insert(Signature).second)
		return;

	std::ofstream Log(Settings::LogPath(), std::ios::app);
	if (!Log)
		return;
	Log << "shadow draw state: " << Signature << "\n";

	if (CurrentPixelShaderHandle != 0 && (!PSKnown || PSKind == ShadowPS_None) &&
	    DumpedUnknownPS.insert(CurrentPixelShaderHandle).second)
	{
		const auto It = PixelShaderSources.find(CurrentPixelShaderHandle);
		if (It != PixelShaderSources.end())
			Log << "  unrecognized shadow-draw PS 0x" << std::hex << CurrentPixelShaderHandle << std::dec
			    << " assembly:\n" << It->second << "\n";
	}
}
void Direct3DDevice8::UpdateFrameDumpTrigger()
{
	if (FrameDumpArmed)
	{
		FrameDumpArmed = false;
		std::ofstream Log(Settings::Path("sc_frame_dump.log"), std::ios::app);
		if (Log)
			Log << "=== end of frame (" << FrameDumpDrawCount << " draws) ===\n";
	}

	const std::string Trigger = Settings::Path("sc_dump_frame.txt");
	if (GetFileAttributesA(Trigger.c_str()) == INVALID_FILE_ATTRIBUTES)
		return;
	DeleteFileA(Trigger.c_str());

	FrameDumpArmed = true;
	FrameDumpDrawCount = 0;
	FrameDumpSeenVS.clear();
	FrameDumpSeenPS.clear();

	std::ofstream Log(Settings::Path("sc_frame_dump.log"), std::ios::trunc);
	if (!Log)
		return;
	Log << "=== frame dump ===\n";

	D3DVIEWPORT9 VP = {};
	if (SUCCEEDED(ProxyInterface->GetViewport(&VP)))
		Log << "viewport " << VP.Width << "x" << VP.Height
		    << " z=[" << VP.MinZ << ".." << VP.MaxZ << "]\n";
	D3DMATRIX M;
	for (int t = 0; t < 2; ++t)
	{
		const D3DTRANSFORMSTATETYPE State = (t == 0) ? D3DTS_VIEW : D3DTS_PROJECTION;
		if (SUCCEEDED(ProxyInterface->GetTransform(State, &M)))
		{
			Log << (t == 0 ? "view" : "proj") << ":\n";
			const float *F = &M._11;
			for (int r = 0; r < 4; ++r)
				Log << "  [" << F[r * 4] << ", " << F[r * 4 + 1] << ", " << F[r * 4 + 2] << ", " << F[r * 4 + 3] << "]\n";
		}
	}
}
// INTZ only: texld on INTZ returns raw depth, which the hw-compare path can't read back.
void Direct3DDevice8::DumpShadowCasterMapINTZ(int PassIndex)
{
	// Every bail-out is logged: a silent skip already cost a test cycle once.
	const auto Bail = [&](const char *Why)
	{
		std::ofstream Log(Settings::Path("sc_frame_dump.log"), std::ios::app);
		if (Log)
			Log << "-- caster map dump pass " << PassIndex << " SKIPPED: " << Why << "\n";
	};
	if (!Shadow::UseINTZ())                    { Bail("SC_SHADOW_INTZ is off (raw depth unreadable on the hw-compare path)"); return; }
	if (Beam::CasterMap() == nullptr)      { Bail("no caster map texture captured at pass entry"); return; }
	if (D3DXAssembleShader == nullptr)     { Bail("D3DXAssembleShader unavailable"); return; }
	if (D3DXSaveTextureToFile == nullptr)  { Bail("D3DXSaveTextureToFile unavailable"); return; }

	if (ShadowMapDumpPS == nullptr)
	{
		static const char Src[] =
			"ps_2_0\n"
			"dcl t0\n"
			"dcl_2d s0\n"
			"def c1, 20, -19, 0, 1\n"
			"def c2, 4, -3, 0, 0\n"
			"texld r0, t0, s0\n"
			"mad_sat r1.x, r0.x, c1.x, c1.y\n"  // 0.95..1 window
			"mov r1.y, r0.x\n"                  // raw
			"mad_sat r1.z, r0.x, c2.x, c2.y\n"  // 0.75..1 window
			"mov r1.w, c1.w\n"
			"mov oC0, r1\n";
		ID3DXBuffer *Assembly = nullptr, *ErrorBuffer = nullptr;
		if (SUCCEEDED(D3DXAssembleShader(Src, sizeof(Src) - 1, nullptr, nullptr, D3DXASM_FLAGS, &Assembly, &ErrorBuffer)))
		{
			ProxyInterface->CreatePixelShader(static_cast<const DWORD *>(Assembly->GetBufferPointer()), &ShadowMapDumpPS);
			Assembly->Release();
		}
		if (ErrorBuffer != nullptr)
			ErrorBuffer->Release();
		if (ShadowMapDumpPS == nullptr)
		{
			Bail("remap pixel shader failed to assemble/create");
			return;
		}
	}

	D3DSURFACE_DESC MapDesc = {};
	if (FAILED(Beam::CasterMap()->GetLevelDesc(0, &MapDesc)))
	{
		Bail("GetLevelDesc failed on the caster map");
		return;
	}

	IDirect3DTexture9 *RT = nullptr;
	if (FAILED(ProxyInterface->CreateTexture(MapDesc.Width, MapDesc.Height, 1,
			D3DUSAGE_RENDERTARGET, D3DFMT_X8R8G8B8, D3DPOOL_DEFAULT, &RT, nullptr)) || RT == nullptr)
	{
		Bail("readback render-target creation failed");
		return;
	}

	// State blocks don't capture RT/DS bindings, so those are saved by hand.
	IDirect3DStateBlock9 *SB = nullptr;
	IDirect3DSurface9 *SavedRT = nullptr, *SavedDS = nullptr, *RTSurf = nullptr;
	ProxyInterface->CreateStateBlock(D3DSBT_ALL, &SB);
	ProxyInterface->GetRenderTarget(0, &SavedRT);
	ProxyInterface->GetDepthStencilSurface(&SavedDS);

	if (SUCCEEDED(RT->GetSurfaceLevel(0, &RTSurf)) && RTSurf != nullptr)
	{
		ProxyInterface->SetRenderTarget(0, RTSurf);
		ProxyInterface->SetDepthStencilSurface(nullptr);
		ProxyInterface->SetPixelShader(ShadowMapDumpPS);
		ProxyInterface->SetVertexShader(nullptr);
		ProxyInterface->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);
		ProxyInterface->SetTexture(0, Beam::CasterMap());
		ProxyInterface->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
		ProxyInterface->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
		ProxyInterface->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
		ProxyInterface->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
		ProxyInterface->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
		ProxyInterface->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
		ProxyInterface->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
		ProxyInterface->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
		ProxyInterface->SetRenderState(D3DRS_STENCILENABLE, FALSE);
		ProxyInterface->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
		ProxyInterface->SetRenderState(D3DRS_COLORWRITEENABLE, 0xF);
		ProxyInterface->SetRenderState(D3DRS_FOGENABLE, FALSE);

		const float W = static_cast<float>(MapDesc.Width), H = static_cast<float>(MapDesc.Height);
		const float Quad[4][6] = {
			{ -0.5f,     -0.5f,     0.0f, 1.0f, 0.0f, 0.0f },
			{ W - 0.5f,  -0.5f,     0.0f, 1.0f, 1.0f, 0.0f },
			{ -0.5f,     H - 0.5f,  0.0f, 1.0f, 0.0f, 1.0f },
			{ W - 0.5f,  H - 0.5f,  0.0f, 1.0f, 1.0f, 1.0f },
		};
		ProxyInterface->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, Quad, sizeof(Quad[0]));

		char File[64];
		std::snprintf(File, sizeof(File), "sc_shadow_map_pass%02d.png", PassIndex);
		const std::string Path = Settings::Path(File);
		const HRESULT SaveHr = D3DXSaveTextureToFile(Path.c_str(), D3DXIFF_PNG, RT, nullptr);

		std::ofstream Log(Settings::Path("sc_frame_dump.log"), std::ios::app);
		if (Log)
			Log << "-- caster map dump pass " << PassIndex << " " << MapDesc.Width << "x" << MapDesc.Height
			    << " -> " << File << (SUCCEEDED(SaveHr) ? "" : " (SAVE FAILED)") << "\n";
		RTSurf->Release();
	}

	ProxyInterface->SetRenderTarget(0, SavedRT);
	ProxyInterface->SetDepthStencilSurface(SavedDS);
	if (SavedRT != nullptr) SavedRT->Release();
	if (SavedDS != nullptr) SavedDS->Release();
	if (SB != nullptr)
	{
		SB->Apply();
		SB->Release();
	}
	RT->Release();
}
void Direct3DDevice8::LogFrameDumpDraw(const char *Func, UINT PrimitiveType, UINT PrimCount)
{
	if (!FrameDumpArmed)
		return;
	if (++FrameDumpDrawCount > 4000)
		return; // runaway guard

	std::ofstream Log(Settings::Path("sc_frame_dump.log"), std::ios::app);
	if (!Log)
		return;

	Log << "#" << FrameDumpDrawCount << " " << Func
	    << " prim=" << PrimitiveType << " n=" << PrimCount;

	// A handle with no Shader object is decl-only: the fixed-function vertex pipeline.
	const bool HasVS = (CurrentVertexShaderHandle & 0x80000000) != 0;
	VertexShaderInfo *const VSInfo = HasVS
		? reinterpret_cast<VertexShaderInfo *>(CurrentVertexShaderHandle << 1) : nullptr;
	if (HasVS && VSInfo != nullptr && VSInfo->Shader == nullptr)
		Log << " vs=ffdecl(0x" << std::hex << CurrentVertexShaderHandle << std::dec << ")";
	else if (HasVS)
		Log << " vs=prog(0x" << std::hex << CurrentVertexShaderHandle << std::dec << ")";
	else
		Log << " vs=fvf(0x" << std::hex << CurrentFVF << std::dec
		    << ((CurrentFVF & D3DFVF_POSITION_MASK) == D3DFVF_XYZRHW ? ",XYZRHW" : "") << ")";
	Log << " ps=";
	if (CurrentPixelShaderHandle == 0)
		Log << "none";
	else
	{
		const unsigned char Kind = Shadow::PSKind(CurrentPixelShaderHandle); // SHADOW
		if (Kind != ShadowPS_None)
			Log << ShadowPSKindName(Kind);
		else
			Log << "0x" << std::hex << CurrentPixelShaderHandle << std::dec;
	}

	DWORD BlendEnable = 0, SrcBlend = 0, DestBlend = 0, ZEnable = 0, ZWrite = 0, AlphaTest = 0, Cull = 0;
	ProxyInterface->GetRenderState(D3DRS_ALPHABLENDENABLE, &BlendEnable);
	ProxyInterface->GetRenderState(D3DRS_SRCBLEND, &SrcBlend);
	ProxyInterface->GetRenderState(D3DRS_DESTBLEND, &DestBlend);
	ProxyInterface->GetRenderState(D3DRS_ZENABLE, &ZEnable);
	ProxyInterface->GetRenderState(D3DRS_ZWRITEENABLE, &ZWrite);
	ProxyInterface->GetRenderState(D3DRS_ALPHATESTENABLE, &AlphaTest);
	ProxyInterface->GetRenderState(D3DRS_CULLMODE, &Cull);
	Log << " blend=" << BlendEnable << ":" << SrcBlend << ":" << DestBlend
	    << " z=" << ZEnable << "/" << ZWrite << " atest=" << AlphaTest << " cull=" << Cull;
	{
		DWORD StEnable = 0, ColorWrite = 0xF, ZFunc = 0;
		ProxyInterface->GetRenderState(D3DRS_STENCILENABLE, &StEnable);
		ProxyInterface->GetRenderState(D3DRS_COLORWRITEENABLE, &ColorWrite);
		ProxyInterface->GetRenderState(D3DRS_ZFUNC, &ZFunc);
		if (StEnable != 0)
		{
			DWORD Func = 0, Ref = 0, Mask = 0, WMask = 0, Fail = 0, ZFail = 0, Pass = 0;
			ProxyInterface->GetRenderState(D3DRS_STENCILFUNC, &Func);
			ProxyInterface->GetRenderState(D3DRS_STENCILREF, &Ref);
			ProxyInterface->GetRenderState(D3DRS_STENCILMASK, &Mask);
			ProxyInterface->GetRenderState(D3DRS_STENCILWRITEMASK, &WMask);
			ProxyInterface->GetRenderState(D3DRS_STENCILFAIL, &Fail);
			ProxyInterface->GetRenderState(D3DRS_STENCILZFAIL, &ZFail);
			ProxyInterface->GetRenderState(D3DRS_STENCILPASS, &Pass);
			Log << " STENCIL=f" << Func << ":r" << Ref << ":m" << std::hex << Mask
			    << ":w" << WMask << std::dec << ":ops" << Fail << "/" << ZFail << "/" << Pass;
		}
		if (ColorWrite != 0xF)
			Log << " cwrite=0x" << std::hex << ColorWrite << std::dec;
		if (ZFunc != D3DCMP_LESSEQUAL)
			Log << " zfunc=" << ZFunc;
	}
	if (Beam::VSIsBeam()) // BEAM
		Log << " beam=1";
	if (Shadow::PSOverrideActive()) // SHADOW
		Log << " ovr=1";
	{
		IDirect3DSurface9 *CurrentDS = nullptr;
		if (SUCCEEDED(ProxyInterface->GetDepthStencilSurface(&CurrentDS)) && CurrentDS != nullptr)
		{
			Log << Dof::DescribeBoundDepth(CurrentDS); // DOF
			CurrentDS->Release();
		}
		else
			Log << " ds=none";
		IDirect3DSurface9 *RT = nullptr;
		if (SUCCEEDED(ProxyInterface->GetRenderTarget(0, &RT)) && RT != nullptr)
		{
			D3DSURFACE_DESC RTDesc;
			RT->GetDesc(&RTDesc);
			RT->Release();
			Log << " rt=" << RTDesc.Width << "x" << RTDesc.Height;
		}
		D3DVIEWPORT9 VP = {};
		if (SUCCEEDED(ProxyInterface->GetViewport(&VP)))
			Log << " vpz=[" << VP.MinZ << ".." << VP.MaxZ << "]";
	}
	Log << "\n";

	// Row scales expose collapsed matrices.
	D3DMATRIX W;
	if (SUCCEEDED(ProxyInterface->GetTransform(D3DTS_WORLD, &W)))
	{
		const float *F = &W._11;
		auto RowLen = [F](int r) {
			return std::sqrt(F[r * 4] * F[r * 4] + F[r * 4 + 1] * F[r * 4 + 1] + F[r * 4 + 2] * F[r * 4 + 2]);
		};
		Log << "  world scale=(" << RowLen(0) << ", " << RowLen(1) << ", " << RowLen(2)
		    << ") pos=(" << F[12] << ", " << F[13] << ", " << F[14] << ")"
		    << (HasVS ? " [stale: prog vs]" : "") << "\n";
	}

	if (HasVS && VSInfo != nullptr && VSInfo->Shader == nullptr)
	{
		D3DMATRIX V;
		for (int t = 0; t < 2; ++t)
		{
			D3DMATRIX *M = (t == 0) ? &W : &V;
			if (FAILED(ProxyInterface->GetTransform(t == 0 ? D3DTS_WORLD : D3DTS_VIEW, M)))
				continue;
			const float *F = &M->_11;
			Log << (t == 0 ? "  ff world:" : "  ff view:");
			for (int r = 0; r < 4; ++r)
				Log << " [" << F[r * 4] << "," << F[r * 4 + 1] << "," << F[r * 4 + 2] << "," << F[r * 4 + 3] << "]";
			Log << "\n";
		}
		// These decls have no COLOR usage: diffuse is 1.0 unlit, else FF-lit from the
		// decl's fake UV normal.
		DWORD Lighting = 0, NormNorm = 0, Ambient = 0, ColorVtx = 0;
		ProxyInterface->GetRenderState(D3DRS_LIGHTING, &Lighting);
		ProxyInterface->GetRenderState(D3DRS_NORMALIZENORMALS, &NormNorm);
		ProxyInterface->GetRenderState(D3DRS_AMBIENT, &Ambient);
		ProxyInterface->GetRenderState(D3DRS_COLORVERTEX, &ColorVtx);
		Log << "  ff state: lighting=" << Lighting << " normalizenormals=" << NormNorm
		    << " colorvertex=" << ColorVtx << " ambient=0x" << std::hex << Ambient << std::dec << "\n";
	}

	// Live proxy state; forced-TTFF stages append the game's requested value.
	for (DWORD s = 0; s < 8; ++s)
	{
		IDirect3DBaseTexture9 *Base = nullptr;
		ProxyInterface->GetTexture(s, &Base);

		DWORD Tci = s, Ttff = 0, ColorOp = D3DTOP_DISABLE, ColorA1 = 0, ColorA2 = 0;
		ProxyInterface->GetTextureStageState(s, D3DTSS_TEXCOORDINDEX, &Tci);
		ProxyInterface->GetTextureStageState(s, D3DTSS_TEXTURETRANSFORMFLAGS, &Ttff);
		ProxyInterface->GetTextureStageState(s, D3DTSS_COLOROP, &ColorOp);
		ProxyInterface->GetTextureStageState(s, D3DTSS_COLORARG1, &ColorA1);
		ProxyInterface->GetTextureStageState(s, D3DTSS_COLORARG2, &ColorA2);

		D3DMATRIX TexM = {};
		bool HasTexM = SUCCEEDED(ProxyInterface->GetTransform(
			static_cast<D3DTRANSFORMSTATETYPE>(D3DTS_TEXTURE0 + s), &TexM));
		if (HasTexM)
		{
			const float *M = &TexM._11;
			bool Identity = true;
			for (int i = 0; i < 16 && Identity; ++i)
				Identity = (M[i] == ((i % 5 == 0) ? 1.0f : 0.0f));
			HasTexM = !Identity;
		}

		if (Base == nullptr && Ttff == 0 && Tci == s && !HasTexM &&
			(CurrentPixelShaderHandle != 0 || ColorOp == D3DTOP_DISABLE))
			continue;

		Log << "  st" << s << ": tci=0x" << std::hex << Tci << std::dec << " ttff=" << Ttff;
		if (s < SHADOW_FORCED_STAGES && Ttff != Shadow::GameTTFF(s))
			Log << "(game=" << Shadow::GameTTFF(s) << ")";
		if (Base != nullptr)
		{
			DWORD MinF = 0, MagF = 0, MipF = 0, Bias = 0;
			ProxyInterface->GetSamplerState(s, D3DSAMP_MINFILTER, &MinF);
			ProxyInterface->GetSamplerState(s, D3DSAMP_MAGFILTER, &MagF);
			ProxyInterface->GetSamplerState(s, D3DSAMP_MIPFILTER, &MipF);
			ProxyInterface->GetSamplerState(s, D3DSAMP_MIPMAPLODBIAS, &Bias);
			Log << " smp=" << MinF << "/" << MagF << "/" << MipF;
			if (Bias != 0)
				Log << " lodbias=0x" << std::hex << Bias << std::dec;
		}
		if (CurrentPixelShaderHandle == 0)
		{
			DWORD ColorA0 = 0, ResultArg = 0, AlphaOp = 0, AlphaA1 = 0, AlphaA2 = 0;
			ProxyInterface->GetTextureStageState(s, D3DTSS_COLORARG0, &ColorA0);
			ProxyInterface->GetTextureStageState(s, D3DTSS_RESULTARG, &ResultArg);
			ProxyInterface->GetTextureStageState(s, D3DTSS_ALPHAOP, &AlphaOp);
			ProxyInterface->GetTextureStageState(s, D3DTSS_ALPHAARG1, &AlphaA1);
			ProxyInterface->GetTextureStageState(s, D3DTSS_ALPHAARG2, &AlphaA2);
			Log << " op=" << ColorOp << " a1=0x" << std::hex << ColorA1
			    << " a2=0x" << ColorA2 << " a0=0x" << ColorA0
			    << " res=0x" << ResultArg << std::dec
			    << " aop=" << AlphaOp << " aa1=0x" << std::hex << AlphaA1
			    << " aa2=0x" << AlphaA2 << std::dec;
		}
		if (Base != nullptr)
		{
			D3DSURFACE_DESC Desc = {};
			const D3DRESOURCETYPE RType = Base->GetType();
			if (RType == D3DRTYPE_TEXTURE &&
				SUCCEEDED(static_cast<IDirect3DTexture9 *>(Base)->GetLevelDesc(0, &Desc)))
				Log << " tex=2d fmt=0x" << std::hex << Desc.Format << std::dec
				    << " " << Desc.Width << "x" << Desc.Height;
			else if (RType == D3DRTYPE_CUBETEXTURE &&
				SUCCEEDED(static_cast<IDirect3DCubeTexture9 *>(Base)->GetLevelDesc(0, &Desc)))
				Log << " tex=CUBE fmt=0x" << std::hex << Desc.Format << std::dec
				    << " " << Desc.Width << "x" << Desc.Height;
			else if (RType != D3DRTYPE_TEXTURE && RType != D3DRTYPE_CUBETEXTURE)
				Log << " tex=type" << RType;
			Log << " (0x" << std::hex << reinterpret_cast<uintptr_t>(Base) << std::dec << ")";
			Base->Release();
		}
		Log << "\n";
		if (HasTexM)
		{
			const float *M = &TexM._11;
			Log << "    texm=[" << M[0] << "," << M[1] << "," << M[2] << "," << M[3]
			    << " | " << M[4] << "," << M[5] << "," << M[6] << "," << M[7]
			    << " | " << M[8] << "," << M[9] << "," << M[10] << "," << M[11]
			    << " | " << M[12] << "," << M[13] << "," << M[14] << "," << M[15] << "]\n";
		}
	}

	// Beam volume shaders keep their extrusion parameters in the higher registers.
	if (HasVS)
	{
		float C[96 * 4] = {};
		if (SUCCEEDED(ProxyInterface->GetVertexShaderConstantF(0, C, 96)))
		{
			for (int r = 0; r < 96; r += 2)
				Log << "  c" << r << "=(" << C[r * 4] << ", " << C[r * 4 + 1] << ", " << C[r * 4 + 2] << ", " << C[r * 4 + 3] << ")"
				    << "  c" << (r + 1) << "=(" << C[r * 4 + 4] << ", " << C[r * 4 + 5] << ", " << C[r * 4 + 6] << ", " << C[r * 4 + 7] << ")\n";
		}

		if (FrameDumpSeenVS.insert(CurrentVertexShaderHandle).second)
		{
			VertexShaderInfo *const Info = VSInfo;
			if (Info != nullptr)
			{
				if (!Info->Source.empty())
					Log << "  vs assembly (first sighting of 0x" << std::hex << CurrentVertexShaderHandle << std::dec << "):\n"
					    << Info->Source << "\n";
				else
					Log << "  first sighting of 0x" << std::hex << CurrentVertexShaderHandle << std::dec
					    << ": DECL-ONLY handle, no shader function (fixed-function vertex pipeline)\n";
				if (!Info->DeclTokens.empty())
				{
					Log << "  d3d8 decl tokens:" << std::hex;
					for (const DWORD Token : Info->DeclTokens)
						Log << " 0x" << Token;
					Log << std::dec << "\n";
				}
				if (!Info->Elements.empty())
				{
					Log << "  d3d9 elements:";
					for (const D3DVERTEXELEMENT9 &E : Info->Elements)
					{
						if (E.Stream == 0xFF)
							break; // D3DDECL_END
						Log << " [s" << E.Stream << " o" << E.Offset << " t" << static_cast<int>(E.Type)
						    << " m" << static_cast<int>(E.Method)
						    << " u" << static_cast<int>(E.Usage) << "." << static_cast<int>(E.UsageIndex) << "]";
					}
					Log << "\n";
				}
			}
		}

		for (UINT s = 0; s < 3; ++s)
		{
			IDirect3DVertexBuffer9 *Buffer = nullptr;
			UINT OffsetInBytes = 0, Stride = 0;
			if (SUCCEEDED(ProxyInterface->GetStreamSource(s, &Buffer, &OffsetInBytes, &Stride)) && Buffer != nullptr)
			{
				Log << "  stream" << s << ": stride=" << Stride << " offset=" << OffsetInBytes << "\n";
				Buffer->Release();
			}
		}
	}

	if (CurrentPixelShaderHandle != 0 &&
		FrameDumpSeenPS.insert(CurrentPixelShaderHandle).second)
	{
		const auto It = PixelShaderSources.find(CurrentPixelShaderHandle);
		if (It != PixelShaderSources.end())
			Log << "  ps assembly (first sighting of 0x" << std::hex << CurrentPixelShaderHandle << std::dec << "):\n"
			    << It->second << "\n";
	}
}
// Camera-invariant inputs for tools/analyze_specular_capture.py. Read-only: no
// persistent proxy object is created.
namespace {
// NaN/Inf would make the JSON unparseable.
void WJ(std::ostream &J, float X)
{
	if (std::isfinite(X)) J << X; else J << "null";
}
void WVec(std::ostream &J, const float *V, int N)
{
	J << "[";
	for (int i = 0; i < N; ++i) { if (i) J << ", "; WJ(J, V[i]); }
	J << "]";
}
void WColor(std::ostream &J, const D3DCOLORVALUE &C)
{
	J << "[";  WJ(J, C.r); J << ", "; WJ(J, C.g); J << ", "; WJ(J, C.b); J << ", "; WJ(J, C.a); J << "]";
}
UINT SpecScalarCount(D3DPRIMITIVETYPE T, UINT PrimCount)
{
	switch (T)
	{
	case D3DPT_POINTLIST:     return PrimCount;
	case D3DPT_LINELIST:      return PrimCount * 2;
	case D3DPT_LINESTRIP:     return PrimCount + 1;
	case D3DPT_TRIANGLELIST:  return PrimCount * 3;
	case D3DPT_TRIANGLESTRIP: return PrimCount + 2;
	case D3DPT_TRIANGLEFAN:   return PrimCount + 2;
	default:                  return PrimCount * 3;
	}
}
float DecodeHalf(unsigned short H)
{
	const unsigned Sign = (H >> 15) & 1, Exp = (H >> 10) & 0x1F, Mant = H & 0x3FF;
	unsigned Bits;
	if (Exp == 0)
	{
		if (Mant == 0) Bits = Sign << 31;
		else { int E = -1; unsigned M = Mant; do { M <<= 1; ++E; } while ((M & 0x400) == 0);
			M &= 0x3FF; Bits = (Sign << 31) | ((127 - 15 - E) << 23) | (M << 13); }
	}
	else if (Exp == 0x1F) Bits = (Sign << 31) | (0xFF << 23) | (Mant << 13);
	else Bits = (Sign << 31) | ((Exp - 15 + 127) << 23) | (Mant << 13);
	float F; std::memcpy(&F, &Bits, 4); return F;
}
// Don't interpret usages here: the FF and programmable decls tag the same data differently.
void DecodeVertexElement(std::ostream &J, const BYTE *P, size_t Avail, const D3DVERTEXELEMENT9 &E)
{
	auto F32 = [&](int i) { float v; std::memcpy(&v, P + i * 4, 4); return v; };
	auto I16 = [&](int i) { short v; std::memcpy(&v, P + i * 2, 2); return (float)v; };
	switch (E.Type)
	{
	case D3DDECLTYPE_FLOAT1:  if (Avail >= 4)  { J << "["; WJ(J, F32(0)); J << "]"; } else J << "null"; break;
	case D3DDECLTYPE_FLOAT2:  if (Avail >= 8)  { float a[2] = { F32(0), F32(1) }; WVec(J, a, 2); } else J << "null"; break;
	case D3DDECLTYPE_FLOAT3:  if (Avail >= 12) { float a[3] = { F32(0), F32(1), F32(2) }; WVec(J, a, 3); } else J << "null"; break;
	case D3DDECLTYPE_FLOAT4:  if (Avail >= 16) { float a[4] = { F32(0), F32(1), F32(2), F32(3) }; WVec(J, a, 4); } else J << "null"; break;
	case D3DDECLTYPE_D3DCOLOR: if (Avail >= 4) { // in memory: B,G,R,A -> emit r,g,b,a normalised
			float a[4] = { P[2] / 255.0f, P[1] / 255.0f, P[0] / 255.0f, P[3] / 255.0f }; WVec(J, a, 4); } else J << "null"; break;
	case D3DDECLTYPE_UBYTE4:  if (Avail >= 4)  { float a[4] = { (float)P[0], (float)P[1], (float)P[2], (float)P[3] }; WVec(J, a, 4); } else J << "null"; break;
	case D3DDECLTYPE_UBYTE4N: if (Avail >= 4)  { float a[4] = { P[0] / 255.0f, P[1] / 255.0f, P[2] / 255.0f, P[3] / 255.0f }; WVec(J, a, 4); } else J << "null"; break;
	case D3DDECLTYPE_SHORT2:  if (Avail >= 4)  { float a[2] = { I16(0), I16(1) }; WVec(J, a, 2); } else J << "null"; break;
	case D3DDECLTYPE_SHORT4:  if (Avail >= 8)  { float a[4] = { I16(0), I16(1), I16(2), I16(3) }; WVec(J, a, 4); } else J << "null"; break;
	case D3DDECLTYPE_SHORT2N: if (Avail >= 4)  { float a[2] = { I16(0) / 32767.0f, I16(1) / 32767.0f }; WVec(J, a, 2); } else J << "null"; break;
	case D3DDECLTYPE_SHORT4N: if (Avail >= 8)  { float a[4] = { I16(0) / 32767.0f, I16(1) / 32767.0f, I16(2) / 32767.0f, I16(3) / 32767.0f }; WVec(J, a, 4); } else J << "null"; break;
	case D3DDECLTYPE_FLOAT16_2: if (Avail >= 4) { unsigned short h0, h1; std::memcpy(&h0, P, 2); std::memcpy(&h1, P + 2, 2);
			float a[2] = { DecodeHalf(h0), DecodeHalf(h1) }; WVec(J, a, 2); } else J << "null"; break;
	case D3DDECLTYPE_FLOAT16_4: if (Avail >= 8) { unsigned short h[4]; std::memcpy(h, P, 8);
			float a[4] = { DecodeHalf(h[0]), DecodeHalf(h[1]), DecodeHalf(h[2]), DecodeHalf(h[3]) }; WVec(J, a, 4); } else J << "null"; break;
	default: J << "null"; break;
	}
}
} // namespace
// Cube/compressed formats go to DDS, the only container D3DX writes for them.
void Direct3DDevice8::WriteSpecCaptureTexture(std::ostream &J, DWORD Stage)
{
	IDirect3DBaseTexture9 *Base = nullptr;
	ProxyInterface->GetTexture(Stage, &Base);
	if (Base == nullptr) { J << "null"; return; }

	const D3DRESOURCETYPE RType = Base->GetType();
	const bool IsCube = (RType == D3DRTYPE_CUBETEXTURE);
	const uintptr_t Key = reinterpret_cast<uintptr_t>(Base);

	D3DSURFACE_DESC Desc = {};
	if (RType == D3DRTYPE_TEXTURE)
		static_cast<IDirect3DTexture9 *>(Base)->GetLevelDesc(0, &Desc);
	else if (RType == D3DRTYPE_CUBETEXTURE)
		static_cast<IDirect3DCubeTexture9 *>(Base)->GetLevelDesc(0, &Desc);

	char File[64];
	std::snprintf(File, sizeof(File), "sc_spec_tex_%p.%s",
		reinterpret_cast<void *>(Key), IsCube ? "dds" : "png");

	bool Saved = false, Attempted = false;
	if (SpecCaptureDumpedTex.insert(Key).second)
	{
		Attempted = true;
		if (D3DXSaveTextureToFile != nullptr && (RType == D3DRTYPE_TEXTURE || RType == D3DRTYPE_CUBETEXTURE))
		{
			const std::string Path = Settings::Path(File);
			Saved = SUCCEEDED(D3DXSaveTextureToFile(Path.c_str(),
				IsCube ? D3DXIFF_DDS : D3DXIFF_PNG, Base, nullptr));
		}
	}

	J << "{ \"file\": \"" << File << "\", \"type\": \"" << (IsCube ? "cube" : (RType == D3DRTYPE_TEXTURE ? "2d" : "other"))
	  << "\", \"format\": \"0x" << std::hex << Desc.Format << std::dec << "\", \"w\": " << Desc.Width
	  << ", \"h\": " << Desc.Height;
	if (Attempted) J << ", \"dumped\": " << (Saved ? "true" : "false");
	J << " }";
	Base->Release();
}
void Direct3DDevice8::UpdateSpecCaptureTrigger()
{
	if (SpecCaptureArmed)
	{
		SpecCaptureArmed = false;
		std::ofstream J(Settings::Path("sc_specular_capture.json"), std::ios::app);
		if (J)
			J << "\n ],\n \"recordCount\": " << SpecCaptureRecordCount << "\n}\n";
	}

	const std::string Trigger = Settings::Path("sc_dump_specular.txt");
	if (GetFileAttributesA(Trigger.c_str()) == INVALID_FILE_ATTRIBUTES)
		return;
	DeleteFileA(Trigger.c_str());

	SpecCaptureArmed = true;
	SpecCaptureDrawIndex = 0;
	SpecCaptureRecordCount = 0;
	SpecCaptureFirst = true;
	SpecCaptureDumpedTex.clear();

	std::ofstream J(Settings::Path("sc_specular_capture.json"), std::ios::trunc);
	if (!J)
		return;
	J << "{\n";
	J << " \"tool\": \"sc_specular_capture\",\n \"version\": 1,\n";
	J << " \"knobs\": { \"specfix\": " << SpecFixMode << ", \"scale\": ";
	WJ(J, SpecFixScale);
	J << ", \"flip\": " << SpecFixFlip << ", \"nsrc\": " << SpecFixNormalSrc << " },\n";

	D3DVIEWPORT9 VP = {};
	if (SUCCEEDED(ProxyInterface->GetViewport(&VP)))
		J << " \"viewport\": { \"w\": " << VP.Width << ", \"h\": " << VP.Height << " },\n";
	D3DMATRIX M;
	if (SUCCEEDED(ProxyInterface->GetTransform(D3DTS_VIEW, &M)))       { J << " \"view\": "; WVec(J, &M._11, 16); J << ",\n"; }
	if (SUCCEEDED(ProxyInterface->GetTransform(D3DTS_PROJECTION, &M))) { J << " \"proj\": "; WVec(J, &M._11, 16); J << ",\n"; }

	J << " \"records\": [";
}
void Direct3DDevice8::MaybeCaptureSpecularDraw(const SpecCaptureDraw &Draw)
{
	if (!SpecCaptureArmed || IsRecordingState)
		return;
	++SpecCaptureDrawIndex;
	if (SpecCaptureRecordCount >= 48)
		return; // runaway guard

	const bool HasVS = (CurrentVertexShaderHandle & 0x80000000) != 0;
	VertexShaderInfo *const Info = HasVS
		? reinterpret_cast<VertexShaderInfo *>(CurrentVertexShaderHandle << 1) : nullptr;
	const bool DeclOnly = (Info != nullptr && Info->Shader == nullptr);

	// Camera-space reflection texgen on a textured stage marks the FF reference draw.
	int TexgenStage = -1;
	for (DWORD s = 0; s < 8; ++s)
	{
		DWORD Tci = s;
		ProxyInterface->GetTextureStageState(s, D3DTSS_TEXCOORDINDEX, &Tci);
		if ((Tci & 0xFFFF0000) != 0)
		{
			IDirect3DBaseTexture9 *T = nullptr;
			ProxyInterface->GetTexture(s, &T);
			if (T != nullptr) { T->Release(); TexgenStage = (int)s; break; }
		}
	}

	const char *PathHint;
	if (CurrentVSIsSpecPass)
		PathHint = "specfix_ours";
	else if (DeclOnly && TexgenStage >= 0)
		PathHint = "ff_reference";
	else
		return;

	std::ofstream J(Settings::Path("sc_specular_capture.json"), std::ios::app);
	if (!J)
		return;
	J << (SpecCaptureFirst ? "\n" : ",\n");
	SpecCaptureFirst = false;
	++SpecCaptureRecordCount;

	J << "  {\n";
	J << "   \"index\": " << SpecCaptureDrawIndex << ", \"func\": \"" << Draw.Func
	  << "\", \"pathHint\": \"" << PathHint << "\",\n";
	J << "   \"primType\": " << Draw.PrimType << ", \"primCount\": " << Draw.PrimCount << ",\n";

	if (DeclOnly)      J << "   \"vs\": \"ffdecl(0x" << std::hex << CurrentVertexShaderHandle << std::dec << ")\",\n";
	else if (HasVS)    J << "   \"vs\": \"prog(0x" << std::hex << CurrentVertexShaderHandle << std::dec << ")\",\n";
	else               J << "   \"vs\": \"fvf(0x" << std::hex << CurrentFVF << std::dec << ")\",\n";
	J << "   \"ps\": " << (CurrentPixelShaderHandle == 0 ? "\"none\"" : "\"prog\"") << ",\n";

	DWORD BlendEnable = 0, Src = 0, Dst = 0, ZWrite = 0;
	ProxyInterface->GetRenderState(D3DRS_ALPHABLENDENABLE, &BlendEnable);
	ProxyInterface->GetRenderState(D3DRS_SRCBLEND, &Src);
	ProxyInterface->GetRenderState(D3DRS_DESTBLEND, &Dst);
	ProxyInterface->GetRenderState(D3DRS_ZWRITEENABLE, &ZWrite);
	J << "   \"blend\": { \"enable\": " << BlendEnable << ", \"src\": " << Src << ", \"dst\": " << Dst
	  << " }, \"zwrite\": " << ZWrite << ",\n";

	{
		DWORD Lighting = 0, NormNorm = 0, Ambient = 0, ColorVtx = 0;
		DWORD DiffSrc = 0, AmbSrc = 0, EmisSrc = 0, SpecSrc = 0;
		ProxyInterface->GetRenderState(D3DRS_LIGHTING, &Lighting);
		ProxyInterface->GetRenderState(D3DRS_NORMALIZENORMALS, &NormNorm);
		ProxyInterface->GetRenderState(D3DRS_AMBIENT, &Ambient);
		ProxyInterface->GetRenderState(D3DRS_COLORVERTEX, &ColorVtx);
		ProxyInterface->GetRenderState(D3DRS_DIFFUSEMATERIALSOURCE, &DiffSrc);
		ProxyInterface->GetRenderState(D3DRS_AMBIENTMATERIALSOURCE, &AmbSrc);
		ProxyInterface->GetRenderState(D3DRS_EMISSIVEMATERIALSOURCE, &EmisSrc);
		ProxyInterface->GetRenderState(D3DRS_SPECULARMATERIALSOURCE, &SpecSrc);
		J << "   \"ff\": {\n";
		J << "    \"lighting\": " << Lighting << ", \"normalizeNormals\": " << NormNorm
		  << ", \"colorVertex\": " << ColorVtx << ",\n";
		J << "    \"ambient\": \"0x" << std::hex << Ambient << std::dec << "\",\n";
		const float AmbF[4] = { ((Ambient >> 16) & 0xFF) / 255.0f, ((Ambient >> 8) & 0xFF) / 255.0f,
			(Ambient & 0xFF) / 255.0f, ((Ambient >> 24) & 0xFF) / 255.0f };
		J << "    \"ambientRGBA\": "; WVec(J, AmbF, 4); J << ",\n";
		J << "    \"materialSource\": { \"diffuse\": " << DiffSrc << ", \"ambient\": " << AmbSrc
		  << ", \"emissive\": " << EmisSrc << ", \"specular\": " << SpecSrc << " },\n";
		D3DMATERIAL9 Mat = {};
		if (SUCCEEDED(ProxyInterface->GetMaterial(&Mat)))
		{
			J << "    \"material\": { \"diffuse\": "; WColor(J, Mat.Diffuse);
			J << ", \"ambient\": "; WColor(J, Mat.Ambient);
			J << ", \"specular\": "; WColor(J, Mat.Specular);
			J << ", \"emissive\": "; WColor(J, Mat.Emissive);
			J << ", \"power\": "; WJ(J, Mat.Power); J << " },\n";
		}
		J << "    \"lights\": [";
		bool FirstLight = true;
		for (DWORD i = 0; i < 64; ++i)
		{
			BOOL Enabled = FALSE;
			if (FAILED(ProxyInterface->GetLightEnable(i, &Enabled)) || !Enabled)
				continue;
			D3DLIGHT9 L = {};
			if (FAILED(ProxyInterface->GetLight(i, &L)))
				continue;
			J << (FirstLight ? "\n     " : ",\n     ");
			FirstLight = false;
			J << "{ \"index\": " << i << ", \"type\": " << (int)L.Type
			  << ", \"diffuse\": ";  WColor(J, L.Diffuse);
			J << ", \"specular\": "; WColor(J, L.Specular);
			J << ", \"ambient\": ";  WColor(J, L.Ambient);
			J << ", \"position\": [";  WJ(J, L.Position.x);  J << ", "; WJ(J, L.Position.y);  J << ", "; WJ(J, L.Position.z);  J << "]";
			J << ", \"direction\": ["; WJ(J, L.Direction.x); J << ", "; WJ(J, L.Direction.y); J << ", "; WJ(J, L.Direction.z); J << "]";
			J << ", \"range\": ";      WJ(J, L.Range);
			J << ", \"falloff\": ";    WJ(J, L.Falloff);
			J << ", \"attenuation\": ["; WJ(J, L.Attenuation0); J << ", "; WJ(J, L.Attenuation1); J << ", "; WJ(J, L.Attenuation2); J << "]";
			J << ", \"theta\": ";      WJ(J, L.Theta);
			J << ", \"phi\": ";        WJ(J, L.Phi); J << " }";
		}
		J << (FirstLight ? "]" : "\n    ]") << "\n   },\n";
	}

	J << "   \"stages\": [";
	bool FirstStage = true;
	for (DWORD s = 0; s < 8; ++s)
	{
		DWORD Tci = s, Ttff = 0;
		DWORD COp = 0, CA0 = 0, CA1 = 0, CA2 = 0, CRes = 0, AOp = 0, AA0 = 0, AA1 = 0, AA2 = 0;
		ProxyInterface->GetTextureStageState(s, D3DTSS_TEXCOORDINDEX, &Tci);
		ProxyInterface->GetTextureStageState(s, D3DTSS_TEXTURETRANSFORMFLAGS, &Ttff);
		ProxyInterface->GetTextureStageState(s, D3DTSS_COLOROP, &COp);
		ProxyInterface->GetTextureStageState(s, D3DTSS_COLORARG0, &CA0);
		ProxyInterface->GetTextureStageState(s, D3DTSS_COLORARG1, &CA1);
		ProxyInterface->GetTextureStageState(s, D3DTSS_COLORARG2, &CA2);
		ProxyInterface->GetTextureStageState(s, D3DTSS_RESULTARG, &CRes);
		ProxyInterface->GetTextureStageState(s, D3DTSS_ALPHAOP, &AOp);
		ProxyInterface->GetTextureStageState(s, D3DTSS_ALPHAARG0, &AA0);
		ProxyInterface->GetTextureStageState(s, D3DTSS_ALPHAARG1, &AA1);
		ProxyInterface->GetTextureStageState(s, D3DTSS_ALPHAARG2, &AA2);

		IDirect3DBaseTexture9 *T = nullptr;
		ProxyInterface->GetTexture(s, &T);
		const bool HasTex = (T != nullptr);
		if (T != nullptr) T->Release();

		if (!HasTex && COp == D3DTOP_DISABLE && Tci == s && Ttff == 0)
			continue;

		J << (FirstStage ? "\n    " : ",\n    ");
		FirstStage = false;
		J << "{ \"stage\": " << s << ", \"tci\": \"0x" << std::hex << Tci << std::dec << "\", \"ttff\": " << Ttff << ",\n";
		J << "     \"color\": { \"op\": " << COp << ", \"arg0\": \"0x" << std::hex << CA0 << "\", \"arg1\": \"0x" << CA1
		  << "\", \"arg2\": \"0x" << CA2 << "\", \"result\": \"0x" << CRes << std::dec << "\" },\n";
		J << "     \"alpha\": { \"op\": " << AOp << ", \"arg0\": \"0x" << std::hex << AA0 << "\", \"arg1\": \"0x" << AA1
		  << "\", \"arg2\": \"0x" << AA2 << std::dec << "\" },\n";
		DWORD MinF = 0, MagF = 0, MipF = 0, Bias = 0, AddrU = 0, AddrV = 0;
		ProxyInterface->GetSamplerState(s, D3DSAMP_MINFILTER, &MinF);
		ProxyInterface->GetSamplerState(s, D3DSAMP_MAGFILTER, &MagF);
		ProxyInterface->GetSamplerState(s, D3DSAMP_MIPFILTER, &MipF);
		ProxyInterface->GetSamplerState(s, D3DSAMP_MIPMAPLODBIAS, &Bias);
		ProxyInterface->GetSamplerState(s, D3DSAMP_ADDRESSU, &AddrU);
		ProxyInterface->GetSamplerState(s, D3DSAMP_ADDRESSV, &AddrV);
		J << "     \"sampler\": { \"min\": " << MinF << ", \"mag\": " << MagF << ", \"mip\": " << MipF
		  << ", \"lodbias\": \"0x" << std::hex << Bias << std::dec << "\", \"addrU\": " << AddrU << ", \"addrV\": " << AddrV << " },\n";
		D3DMATRIX TexM = {};
		if (SUCCEEDED(ProxyInterface->GetTransform(static_cast<D3DTRANSFORMSTATETYPE>(D3DTS_TEXTURE0 + s), &TexM)))
		{
			bool Ident = true;
			for (int i = 0; i < 16 && Ident; ++i) Ident = ((&TexM._11)[i] == ((i % 5 == 0) ? 1.0f : 0.0f));
			if (!Ident) { J << "     \"texMatrix\": "; WVec(J, &TexM._11, 16); J << ",\n"; }
		}
		J << "     \"texture\": ";
		WriteSpecCaptureTexture(J, s);
		J << " }";
	}
	J << (FirstStage ? "]" : "\n   ]") << ",\n";

	D3DMATRIX W;
	if (SUCCEEDED(ProxyInterface->GetTransform(D3DTS_WORLD, &W))) { J << "   \"world\": "; WVec(J, &W._11, 16); J << ",\n"; }
	if (HasVS)
	{
		float C[96 * 4] = {};
		if (SUCCEEDED(ProxyInterface->GetVertexShaderConstantF(0, C, 96)))
		{
			// c0 fog, c1 layer colour, c2-c5 model->clip, c41 light diffuse, c88-c95 model->camera.
			static const int Regs[] = { 0, 1, 2, 3, 4, 5, 41, 88, 89, 90, 91, 92, 93, 94, 95 };
			J << "   \"constants\": {";
			bool Fc = true;
			for (int r : Regs) { J << (Fc ? "\n    " : ",\n    "); Fc = false;
				J << "\"c" << r << "\": "; WVec(J, &C[r * 4], 4); }
			J << "\n   },\n";
		}
	}

	WriteSpecCaptureVertexSample(J, Draw, Info);

	J << "\n  }";
}
void Direct3DDevice8::WriteSpecCaptureVertexSample(std::ostream &J, const SpecCaptureDraw &Draw, void *InfoPtr)
{
	VertexShaderInfo *const Info = reinterpret_cast<VertexShaderInfo *>(InfoPtr);
	J << "   \"vertexSample\": ";
	if (Info == nullptr || Info->Elements.empty())
	{
		J << "{ \"error\": \"no vertex declaration (FVF or decl-less draw)\" }";
		return;
	}

	std::vector<D3DVERTEXELEMENT9> Elems;
	for (const D3DVERTEXELEMENT9 &E : Info->Elements)
	{
		if (E.Stream == 0xFF) break;
		Elems.push_back(E);
	}

	struct StreamSrc { const BYTE *Base = nullptr; UINT Stride = 0; size_t Size = 0;
		IDirect3DVertexBuffer9 *Buf = nullptr; bool Locked = false; };
	StreamSrc Streams[3];
	bool StreamLockFailed = false;

	if (Draw.UPVertexData != nullptr)
	{
		Streams[0].Base = static_cast<const BYTE *>(Draw.UPVertexData);
		Streams[0].Stride = Draw.UPVertexStride;
		Streams[0].Size = SIZE_MAX; // unknown length; per-element guards apply
	}
	else
	{
		for (UINT s = 0; s < 3; ++s)
		{
			IDirect3DVertexBuffer9 *Buf = nullptr; UINT Off = 0, Stride = 0;
			if (SUCCEEDED(ProxyInterface->GetStreamSource(s, &Buf, &Off, &Stride)) && Buf != nullptr)
			{
				D3DVERTEXBUFFER_DESC VBD = {};
				Buf->GetDesc(&VBD);
				void *Ptr = nullptr;
				if (SUCCEEDED(Buf->Lock(0, 0, &Ptr, D3DLOCK_READONLY)) && Ptr != nullptr)
				{
					Streams[s].Base = static_cast<const BYTE *>(Ptr) + Off;
					Streams[s].Stride = Stride;
					Streams[s].Size = (VBD.Size > Off) ? (VBD.Size - Off) : 0;
					Streams[s].Buf = Buf;
					Streams[s].Locked = true;
				}
				else
				{
					StreamLockFailed = true;
					Buf->Release();
				}
			}
		}
	}

	const UINT ScalarCount = SpecScalarCount(Draw.PrimType, Draw.PrimCount);
	// 64 resolves the per-vertex D gradient against the gloss mask; 16 was too thin.
	const UINT SampleN = ScalarCount < 64 ? ScalarCount : 64;
	const UINT Step = SampleN > 0 ? (ScalarCount / SampleN) : 1;

	IDirect3DIndexBuffer9 *IB = nullptr;
	const BYTE *IdxBase = nullptr; bool Idx32 = false; bool IdxLocked = false;
	if (Draw.Indexed && Draw.UPIndexData == nullptr)
	{
		if (SUCCEEDED(ProxyInterface->GetIndices(&IB)) && IB != nullptr)
		{
			D3DINDEXBUFFER_DESC IBD = {};
			IB->GetDesc(&IBD);
			Idx32 = (IBD.Format == D3DFMT_INDEX32);
			void *Ptr = nullptr;
			if (SUCCEEDED(IB->Lock(0, 0, &Ptr, D3DLOCK_READONLY)) && Ptr != nullptr)
			{
				IdxBase = static_cast<const BYTE *>(Ptr);
				IdxLocked = true;
			}
		}
	}
	else if (Draw.Indexed && Draw.UPIndexData != nullptr)
	{
		IdxBase = static_cast<const BYTE *>(Draw.UPIndexData);
		Idx32 = (Draw.UPIndexFormat == D3DFMT_INDEX32);
	}

	auto ReadIndex = [&](UINT Scalar) -> INT {
		if (Draw.Indexed && IdxBase != nullptr)
		{
			const UINT At = Draw.StartIndex + Scalar;
			const UINT Raw = Idx32 ? reinterpret_cast<const UINT *>(IdxBase)[At]
			                       : reinterpret_cast<const unsigned short *>(IdxBase)[At];
			return (Draw.UPIndexData == nullptr) ? (INT)Raw + Draw.BaseVertexIndex : (INT)Raw;
		}
		return (INT)(Draw.StartVertex + Scalar);
	};

	if (Streams[0].Base == nullptr)
	{
		J << "{ \"error\": \"stream 0 unavailable" << (StreamLockFailed ? " (lock failed -- WRITEONLY buffer?)" : "") << "\" }";
	}
	else
	{
		J << "{\n    \"count\": " << SampleN << ", \"indexed\": " << (Draw.Indexed ? "true" : "false") << ",\n";
		J << "    \"elements\": [";
		for (size_t e = 0; e < Elems.size(); ++e)
		{
			const D3DVERTEXELEMENT9 &E = Elems[e];
			J << (e ? ", " : "") << "{ \"stream\": " << (int)E.Stream << ", \"offset\": " << (int)E.Offset
			  << ", \"type\": " << (int)E.Type << ", \"method\": " << (int)E.Method
			  << ", \"usage\": " << (int)E.Usage << ", \"usageIndex\": " << (int)E.UsageIndex << " }";
		}
		J << "],\n    \"vertices\": [";
		for (UINT k = 0; k < SampleN; ++k)
		{
			const UINT Scalar = k * Step;
			const INT VIndex = ReadIndex(Scalar);
			J << (k ? ",\n     " : "\n     ") << "{ \"vertexIndex\": " << VIndex << ", \"attrs\": [";
			bool Fa = true;
			for (const D3DVERTEXELEMENT9 &E : Elems)
			{
				if (E.Stream >= 3 || Streams[E.Stream].Base == nullptr)
					continue;
				const StreamSrc &S = Streams[E.Stream];
				const size_t ByteOff = (size_t)VIndex * S.Stride + E.Offset;
				const size_t Avail = (S.Size == SIZE_MAX) ? 16 : (ByteOff < S.Size ? S.Size - ByteOff : 0);
				J << (Fa ? "" : ", ") << "{ \"usage\": " << (int)E.Usage << ", \"usageIndex\": " << (int)E.UsageIndex
				  << ", \"type\": " << (int)E.Type << ", \"values\": ";
				DecodeVertexElement(J, S.Base + ByteOff, Avail, E);
				J << " }";
				Fa = false;
			}
			J << "] }";
		}
		J << "\n    ]\n   }";
	}

	if (IdxLocked) IB->Unlock();
	if (IB != nullptr) IB->Release();
	for (UINT s = 0; s < 3; ++s)
	{
		if (Streams[s].Locked) Streams[s].Buf->Unlock();
		if (Streams[s].Buf != nullptr) Streams[s].Buf->Release();
	}
}
void Direct3DDevice8::DumpCurrentShadowShader()
{
	if (!Debug::DumpEnabled())
		return;

	static int BindCount = 0;
	const bool HasShader = (CurrentVertexShaderHandle & 0x80000000) != 0;
	if (BindCount < 8)
	{
		++BindCount;
		std::ofstream DebugLog(Settings::LogPath(), std::ios::app);
		if (DebugLog)
		{
			DebugLog << "shadow-map bound (#" << BindCount << "); current vertex shader = "
			         << (HasShader ? "programmable" : "fixed-function/none") << "\n";
			for (DWORD s = 0; s < SHADOW_ADDR_STAGES; ++s)
			{
				DWORD Tci = 0xFFFFFFFF;
				ProxyInterface->GetTextureStageState(s, D3DTSS_TEXCOORDINDEX, &Tci);
				DebugLog << "  stage " << s << " TTFF=";
				if (s < SHADOW_FORCED_STAGES)
					DebugLog << Shadow::GameTTFF(s);
				else
					DebugLog << "(untracked)";
				DebugLog << " texcoordindex=0x" << std::hex << Tci << std::dec
				         << " texmatrix=" << (GameTexMatrixSet[s] ? "set" : "(none)") << "\n";
				if (GameTexMatrixSet[s])
				{
					const float *M = &GameTexMatrix[s]._11;
					for (int row = 0; row < 4; ++row)
						DebugLog << "      [" << M[row * 4 + 0] << ", " << M[row * 4 + 1]
						         << ", " << M[row * 4 + 2] << ", " << M[row * 4 + 3] << "]\n";
				}
				DWORD ColorOp = 0, ColorA1 = 0, ColorA2 = 0, AlphaOp = 0, AlphaA1 = 0, AlphaA2 = 0;
				ProxyInterface->GetTextureStageState(s, D3DTSS_COLOROP, &ColorOp);
				ProxyInterface->GetTextureStageState(s, D3DTSS_COLORARG1, &ColorA1);
				ProxyInterface->GetTextureStageState(s, D3DTSS_COLORARG2, &ColorA2);
				ProxyInterface->GetTextureStageState(s, D3DTSS_ALPHAOP, &AlphaOp);
				ProxyInterface->GetTextureStageState(s, D3DTSS_ALPHAARG1, &AlphaA1);
				ProxyInterface->GetTextureStageState(s, D3DTSS_ALPHAARG2, &AlphaA2);
				DebugLog << "      colorop=" << ColorOp << " carg1=0x" << std::hex << ColorA1
				         << " carg2=0x" << ColorA2 << std::dec
				         << " alphaop=" << AlphaOp << " aarg1=0x" << std::hex << AlphaA1
				         << " aarg2=0x" << AlphaA2 << std::dec << "\n";
			}
			DWORD BlendEnable = 0, SrcBlend = 0, DestBlend = 0;
			ProxyInterface->GetRenderState(D3DRS_ALPHABLENDENABLE, &BlendEnable);
			ProxyInterface->GetRenderState(D3DRS_SRCBLEND, &SrcBlend);
			ProxyInterface->GetRenderState(D3DRS_DESTBLEND, &DestBlend);
			DebugLog << "  blend: enable=" << BlendEnable << " src=" << SrcBlend
			         << " dest=" << DestBlend
			         << " pixelshader=" << (CurrentPixelShaderHandle != 0 ? "programmable" : "fixed-function/none");
			if (CurrentPixelShaderHandle != 0)
			{
				const unsigned char Kind = Shadow::PSKind(CurrentPixelShaderHandle); // SHADOW
				DebugLog << " (" << (Kind != ShadowPS_None ? ShadowPSKindName(Kind) : "unrecognized") << ")";
			}
			DebugLog << "\n";
			// Fires at bind time; the dedup'd "shadow draw state:" lines are the ground truth.
		}
	}

	if (!HasShader)
		return;

	VertexShaderInfo *const ShaderInfo = reinterpret_cast<VertexShaderInfo *>(CurrentVertexShaderHandle << 1);
	if (ShaderInfo == nullptr || ShaderInfo->Source.empty())
		return;

	static std::set<VertexShaderInfo *> Dumped;
	if (!Dumped.insert(ShaderInfo).second)
		return;

	std::ofstream File(Settings::Path("sc_wrapper_shaders.txt"), std::ios::app);
	if (!File)
		return;

	File << "; ==== shadow-bound vertex shader #" << Dumped.size()
	     << " (handle " << std::hex << CurrentVertexShaderHandle << std::dec << ") ====\n"
	     << ShaderInfo->Source << "\n\n";
}
