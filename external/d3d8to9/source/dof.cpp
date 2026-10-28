// Xbox depth-LUT depth of field (SC_DOFDEPTH): the main z is swapped for a sampleable INTZ texture,
// and a CPU-built 256x1 LUT indexed by depth byte lerps a blurred copy of the frame over the sharp one.

#include "d3dx9.hpp"
#include "d3d8to9.hpp"
#include "settings.hpp"

#include "dof.hpp"
#include "postfx.hpp"
#include "bloom.hpp"

#include <cstdlib>
#include <cmath>
#include <cstring>
#include <fstream>

// dofDepthK = (A, B, w-buffer flag, overlay mask); dofRangeK = (near, far - near, focus byte, -).
static const char SC_BLURDOF_HLSL[] =
	"uniform float4 blurOffset : register(c40);\n"
	"uniform float4 dofUVScale : register(c41);\n"
	"uniform float4 dofDepthK  : register(c42);\n"
	"uniform float4 dofRangeK  : register(c43);\n"
	"uniform float4 dofOvlUV   : register(c44);\n"
	"uniform float4 dofBlurUV  : register(c45);\n"
	"sampler tex0 : register(s0);\n"
	"sampler tex1 : register(s1);\n"
	"sampler tex2 : register(s2);\n"
	"sampler tex3 : register(s3);\n"
	"void BlurVS(inout float4 position : POSITION, inout float2 texcoord : TEXCOORD0)\n"
	"{\n"
	"}\n"
	// Xbox blur pass (PS 0x66ac), offScale 2.
	"float4 BlurTapPS(float2 uv : TEXCOORD0) : COLOR\n"
	"{\n"
	"    return (tex2D(tex0, uv - 3.0 * blurOffset.xy) + tex2D(tex0, uv + 3.0 * blurOffset.xy)) * (1.0 / 6.0)\n"
	"         + (tex2D(tex0, uv - blurOffset.xy) + tex2D(tex0, uv + blurOffset.xy)) * (1.0 / 3.0);\n"
	"}\n"
	// 0.00778 is the game's view-Z to Xbox depth-byte scale (DAT_00275494).
	"float DepthByte01(float2 uv)\n"
	"{\n"
	"    float d = tex2D(tex0, uv * dofUVScale.xy + dofUVScale.zw).r;\n"
	"    float zpersp = dofDepthK.y / min(d - dofDepthK.x, -1.0e-6);\n"
	"    float zlin = dofRangeK.x + d * dofRangeK.y;\n"
	"    float viewZ = lerp(zpersp, zlin, dofDepthK.z);\n"
	"    return saturate(viewZ * (0.00778 / 255.0));\n"
	"}\n"
	// Pixels the overlay drew stay sharp: the Xbox draws them after the composite, NV bakes them in.
	"float4 DOFCompositePS(float2 uv : TEXCOORD0) : COLOR\n"
	"{\n"
	"    float b = DepthByte01(uv);\n"
	"    float a = tex2D(tex1, float2(b * (255.0 / 256.0) + (0.5 / 256.0), 0.5)).a;\n"
	"    if (dofDepthK.w > 0.5 && tex2D(tex3, uv * dofOvlUV.xy + dofOvlUV.zw).r < 0.9999)\n"
	"        a = 0.0;\n"
	"    return float4(tex2D(tex2, uv * dofBlurUV.xy).rgb, a);\n"
	"}\n"
	// Debug view: R = depth byte / 64, G = LUT alpha, B = focus shell.
	"float4 DOFVizPS(float2 uv : TEXCOORD0) : COLOR\n"
	"{\n"
	"    float byte255 = DepthByte01(uv) * 255.0;\n"
	"    if (uv.y < 0.015)\n"
	"        return float4(saturate(dofRangeK.z / 255.0), 0.0, 1.0, 1.0);\n"
	"    if (uv.y < 0.03)\n"
	"    {\n"
	"        float cb = DepthByte01(float2(0.5, 0.5) / dofBlurUV.xy) * 255.0;\n"
	"        return float4(saturate(cb / 255.0), 1.0, 1.0, 1.0);\n"
	"    }\n"
	"    float a = tex2D(tex1, float2(byte255 / 256.0 + (0.5 / 256.0), 0.5)).a;\n"
	"    float shell = (abs(byte255 - dofRangeK.z) < 1.0) ? 1.0 : 0.0;\n"
	"    return float4(saturate(byte255 / 64.0), a, shell, 1.0);\n"
	"}\n";

namespace
{
	bool  DOFDepthLoggedActive = false;
	bool  GameUsesWBuffer = false;
	IDirect3DTexture9 *DOFDepthScratch = nullptr;    // post-swap stand-in the game z-works on
	IDirect3DSurface9 *DOFDepthSurfMain = nullptr;
	IDirect3DSurface9 *DOFDepthSurfScratch = nullptr;
	bool DOFDepthLiveIsScratch = false;
	IDirect3DTexture9 *DOFDepthWorldTex = nullptr;   // null = the live main z
	bool DOFCurrentDSMainZ = false;
	int  DOFDrawsSinceZClear = 0;
	int  DOFZClearDiagCount = 0;
	float DOFViewRow[4] = {};                        // world->clip w-row (view axis, -dot(axis,camPos))
	bool  DOFViewRowValid = false;
	bool DOFPendingSawFirstDraw = false;
	D3DVIEWPORT9 DOFCachedVP = {};
	bool DOFCachedVPValid = false;
	UINT DOFWorldRect[4] = {};                       // x0, y0, x1, y1 (exclusive); x1==0 -> empty
	float DOFLUTState[256] = {};
	long long DOFLUTLastQpc = 0;
	long long DOFQpcFreq = 0;

	bool DOFDepthInitFailed = false;
	IDirect3DTexture9 *BlurTex[2] = {};              // 512^2, the Xbox blur size
	IDirect3DVertexShader9 *BlurVS = nullptr;
	IDirect3DPixelShader9  *BlurTapPS = nullptr;     // Xbox PS 0x66ac
	IDirect3DTexture9 *DOFChainTex[4] = {};
	IDirect3DTexture9 *DOFLUTTex = nullptr;
	IDirect3DPixelShader9 *DOFCompositePS = nullptr; // Xbox PS 0x66b0
	IDirect3DPixelShader9 *DOFVizPS = nullptr;
	bool  DOFLUTValid = false;
	int   DOFDepthMode = 1;
	float DOFDepthForce = 0.0f;                      // SC_DOFDEPTH_FORCE: 0 = off, -1 = linear LUT, >0 = focus byte
	int   DOFDepthViz = 0;
	float DOFDepthNear = 2.0f;
	float DOFDepthFar = 24554.0f;                    // effective far: calibrated against stored depth (game z bias)

		IDirect3DTexture9 *DOFDepthTex = nullptr;        // INTZ stand-in for the game's main z
		int  DOFMainZDrawsThisFrame = 0;
		int  DOFMainZTestedDrawsThisFrame = 0;
		bool CurrentZFuncIsAlways = false;
		bool DOFAppliedThisFrame = false;
		// NV: the Xbox blurs after the grain composite, so ours is deferred to just before the HUD.
		bool DOFPendingPostVision = false;
		UINT DOFPendingVisionW = 0, DOFPendingVisionH = 0;
		UINT DOFPendingVisionX = 0, DOFPendingVisionY = 0;
		UINT DOFWorldRectSnap[4] = {};                   // frozen at world-leave; the live rect picks up the HUD tail by Present
}

// A bound depth-stencil blocks Reset; SubstituteAutoDepthStencil re-binds afterwards.
void Dof::ReleaseDepthStandIn(IDirect3DDevice9 *Device)
{
	if (DOFDepthTex == nullptr)
		return;
	IDirect3DSurface9 *CurrentDS = nullptr;
	if (SUCCEEDED(Device->GetDepthStencilSurface(&CurrentDS)) && CurrentDS != nullptr)
	{
		const bool Ours = (CurrentDS == DOFDepthSurfMain || CurrentDS == DOFDepthSurfScratch);
		CurrentDS->Release();
		if (Ours)
			Device->SetDepthStencilSurface(nullptr);
	}
	if (DOFDepthSurfMain != nullptr)
	{
		DOFDepthSurfMain->Release();
		DOFDepthSurfMain = nullptr;
	}
	if (DOFDepthSurfScratch != nullptr)
	{
		DOFDepthSurfScratch->Release();
		DOFDepthSurfScratch = nullptr;
	}
	DOFDepthTex->Release();
	DOFDepthTex = nullptr;
	if (DOFDepthScratch != nullptr)
	{
		DOFDepthScratch->Release();
		DOFDepthScratch = nullptr;
	}
	DOFDepthLiveIsScratch = false;
	DOFDepthWorldTex = nullptr;
	DOFCurrentDSMainZ = false;
}

bool Dof::DepthActiveNow(float &FocusByte)
{
	FocusByte = -1.0f;
	if (DOFDepthMode != 1 || DOFDepthInitFailed)
		return false;
	if (DOFDepthForce != 0.0f)
	{
		FocusByte = (DOFDepthForce < 0.0f) ? -1.0f : DOFDepthForce;
		return true;
	}
	// Viz self-activation must follow the live check so it shows the real focus.
	if (DOFDepthViz != 0 &&
		(GetTickCount64() - SCDOFLastParamMs > 10000 || (SCDOFPhase2Active & 1) == 0))
		return true; // self-activate (focus -1) only when nothing live drives it
	// 10s, not shorter: keeps the first frame after a quickload blurred until EnhancedSC re-arms.
	if (GetTickCount64() - SCDOFLastParamMs > 10000)
		return false;
	if ((SCDOFPhase2Active & 1) == 0) // bit0 = active (bit1 = NV hint, below)
		return false;
	FocusByte = SCDOFFocusDepthByte;
	// Sniper: exact camera-space focus from this frame's view row; the scalar byte is the fallback.
	if ((SCDOFPhase2Active & 4) != 0 && DOFViewRowValid)
	{
		const float ViewZ = DOFViewRow[0] * SCDOFFocusWorld[0] +
		                    DOFViewRow[1] * SCDOFFocusWorld[1] +
		                    DOFViewRow[2] * SCDOFFocusWorld[2] + DOFViewRow[3];
		if (ViewZ > 0.0f)
		{
			static bool LoggedCamSpace = false;
			if (!LoggedCamSpace)
			{
				LoggedCamSpace = true;
				std::ofstream Log(Settings::LogPath(), std::ios::app);
				if (Log)
					Log << "SC_DOFDEPTH: camera-space focus engaged (viewZ=" << ViewZ
					    << ", euclid fallback byte=" << FocusByte << ")\n";
			}
			FocusByte = (ViewZ * 0.00778f < 255.0f) ? ViewZ * 0.00778f : 255.0f;
		}
	}
	return true;
}
// NV overwrites the backbuffer with its processed snapshot, so the composite is deferred past it.
static bool DOFDepthNVHintNow()
{
	if (DOFDepthMode != 1 || DOFDepthInitFailed)
		return false;
	if (DOFDepthForce != 0.0f || DOFDepthViz != 0)
		return false;
	if (GetTickCount64() - SCDOFLastParamMs > 10000)
		return false; // matches Dof::DepthActiveNow (quickload latch)
	return (SCDOFPhase2Active & 3) == 3;
}
// The Xbox (FUN_00105ef0) rebuilds per frame at 30fps; the 75/25 smoothing is the blur fade-in.
static void UpdateDOFLUT(float FocusByte)
{
	if (DOFLUTTex == nullptr)
		return;

	if (DOFQpcFreq == 0)
	{
		LARGE_INTEGER Freq;
		QueryPerformanceFrequency(&Freq);
		DOFQpcFreq = Freq.QuadPart;
	}
	LARGE_INTEGER Now;
	QueryPerformanceCounter(&Now);
	const long long TickLen = DOFQpcFreq / 30;
	if (DOFLUTValid && Now.QuadPart - DOFLUTLastQpc < TickLen)
		return;
	DOFLUTLastQpc = (DOFLUTValid && Now.QuadPart - DOFLUTLastQpc < DOFQpcFreq)
		? DOFLUTLastQpc + TickLen * ((Now.QuadPart - DOFLUTLastQpc) / TickLen)
		: Now.QuadPart; // resync after a stall / first build

	for (int i = 0; i < 256; ++i)
	{
		float Target;
		if (FocusByte >= 0.0f)
		{
			// ftol(focus) under default x87 rounding = round to nearest.
			const float p2 = std::floor(FocusByte + 0.5f);
			const float d = static_cast<float>(i) - p2;
			Target = d * d * 0.25f * 255.0f; // coef = (1-p5)/(p4-p2)^2 = 0.25
		}
		else
		{
			Target = static_cast<float>(i) * 40.0f; // p5/p4 = 80/2
		}
		if (Target > 255.0f)
			Target = 255.0f;
		DOFLUTState[i] = DOFLUTValid ? (Target * 0.75f + DOFLUTState[i] * 0.25f) : Target;
		if (DOFLUTState[i] > 255.0f)
			DOFLUTState[i] = 255.0f;
	}
	DOFLUTValid = true;

	D3DSURFACE_DESC LUTDesc;
	DOFLUTTex->GetLevelDesc(0, &LUTDesc);
	D3DLOCKED_RECT Locked;
	if (SUCCEEDED(DOFLUTTex->LockRect(0, &Locked, nullptr, 0)))
	{
		if (LUTDesc.Format == D3DFMT_A8)
		{
			BYTE *Row = static_cast<BYTE *>(Locked.pBits);
			for (int i = 0; i < 256; ++i)
				Row[i] = static_cast<BYTE>(DOFLUTState[i] + 0.5f);
		}
		else
		{
			DWORD *Row = static_cast<DWORD *>(Locked.pBits);
			for (int i = 0; i < 256; ++i)
			{
				const DWORD V = static_cast<DWORD>(DOFLUTState[i] + 0.5f);
				Row[i] = (V << 24) | (V << 16) | (V << 8) | V;
			}
		}
		DOFLUTTex->UnlockRect(0);
	}
}

// Expects post-FX state captured, invariant state applied and the DS unbound.
static bool ApplyDOFDepthChainAndComposite(IDirect3DDevice9 *Device, IDirect3DSurface9 *BackBuffer, UINT Width, UINT Height, float FocusByte, UINT DepthW = 0, UINT DepthH = 0, UINT DepthX = 0, UINT DepthY = 0)
{
	if (BlurVS == nullptr || BlurTapPS == nullptr || DOFCompositePS == nullptr || DOFVizPS == nullptr ||
		DOFDepthTex == nullptr || DOFLUTTex == nullptr ||
		BlurTex[0] == nullptr || BlurTex[1] == nullptr ||
		DOFChainTex[0] == nullptr || DOFChainTex[1] == nullptr || DOFChainTex[2] == nullptr || DOFChainTex[3] == nullptr)
		return false;

	UpdateDOFLUT(FocusByte);

	// Corner-present (windowed non-native): the game renders into the backbuffer's top-left corner,
	// so depth maps 1:1 and only the corner is blurred.
	RECT ChainSrcRect = {};
	const RECT *ChainSrc = nullptr;
	float BlurUV[4] = { 1.0f, 1.0f, 0.0f, 0.0f };
	UINT KernelW = Width, KernelH = Height;
	if (Display::Mode() >= 1 && DepthW != 0 && DepthH != 0 &&
		(DepthW < Width || DepthH < Height))
	{
		ChainSrcRect.left = static_cast<LONG>(DepthX);
		ChainSrcRect.top = static_cast<LONG>(DepthY);
		ChainSrcRect.right = static_cast<LONG>(DepthX + DepthW);
		ChainSrcRect.bottom = static_cast<LONG>(DepthY + DepthH);
		ChainSrc = &ChainSrcRect;
		BlurUV[0] = static_cast<float>(Width) / static_cast<float>(DepthW);
		BlurUV[1] = static_cast<float>(Height) / static_cast<float>(DepthH);
		KernelW = DepthW;
		KernelH = DepthH;
		DepthW = DepthH = DepthX = DepthY = 0; // identity depth mapping
	}

	const auto DrawSizedQuad = [&](UINT DstW, UINT DstH)
	{
		struct QuadVertex { float x, y, z, u, v; };
		const float qox = -1.0f / static_cast<float>(DstW);
		const float qoy = 1.0f / static_cast<float>(DstH);
		const QuadVertex SizedQuad[4] =
		{
			{ -1.0f + qox,  1.0f + qoy, 0.0f, 0.0f, 0.0f },
			{  1.0f + qox,  1.0f + qoy, 0.0f, 1.0f, 0.0f },
			{ -1.0f + qox, -1.0f + qoy, 0.0f, 0.0f, 1.0f },
			{  1.0f + qox, -1.0f + qoy, 0.0f, 1.0f, 1.0f },
		};
		Device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, SizedQuad, sizeof(QuadVertex));
	};
	// OffsetTexels 1.0 = the Xbox kernel, 0.5 = the smoothing upsample.
	const auto BlurPass = [&](IDirect3DTexture9 *Src, UINT SrcW, UINT SrcH, IDirect3DTexture9 *Dst, UINT DstW, UINT DstH, bool Horizontal, float OffsetTexels)
	{
		IDirect3DSurface9 *DstSurf = nullptr;
		if (FAILED(Dst->GetSurfaceLevel(0, &DstSurf)) || DstSurf == nullptr)
			return;
		Device->SetRenderTarget(0, DstSurf);
		DstSurf->Release();
		const float Offset[4] =
		{
			Horizontal ? OffsetTexels / static_cast<float>(SrcW) : 0.0f,
			Horizontal ? 0.0f : OffsetTexels / static_cast<float>(SrcH),
			0.0f, 0.0f
		};
		Device->SetPixelShaderConstantF(40, Offset, 1);
		Device->SetTexture(0, Src);
		DrawSizedQuad(DstW, DstH);
	};

	// At most 2x per step: a direct 5x LINEAR downsample aliases.
	IDirect3DSurface9 *HalfSurf = nullptr, *QuarterSurf = nullptr, *Blur512Surf = nullptr;
	DOFChainTex[0]->GetSurfaceLevel(0, &HalfSurf);
	DOFChainTex[1]->GetSurfaceLevel(0, &QuarterSurf);
	BlurTex[0]->GetSurfaceLevel(0, &Blur512Surf);
	bool ChainOK = HalfSurf != nullptr && QuarterSurf != nullptr && Blur512Surf != nullptr;
	if (ChainOK)
	{
		if (KernelW <= 1024)
			ChainOK = SUCCEEDED(Device->StretchRect(BackBuffer, ChainSrc, Blur512Surf, nullptr, D3DTEXF_LINEAR));
		else
			ChainOK =
				SUCCEEDED(Device->StretchRect(BackBuffer, ChainSrc, HalfSurf, nullptr, D3DTEXF_LINEAR)) &&
				SUCCEEDED(Device->StretchRect(HalfSurf, nullptr, QuarterSurf, nullptr, D3DTEXF_LINEAR)) &&
				SUCCEEDED(Device->StretchRect(QuarterSurf, nullptr, Blur512Surf, nullptr, D3DTEXF_LINEAR));
	}
	if (HalfSurf != nullptr)
		HalfSurf->Release();
	if (QuarterSurf != nullptr)
		QuarterSurf->Release();
	if (Blur512Surf != nullptr)
		Blur512Surf->Release();
	if (!ChainOK)
		return false;

	Device->SetVertexShader(BlurVS);
	Device->SetPixelShader(BlurTapPS);
	// Scale the horizontal taps to keep the Xbox's 4:3 angular blur under Hor+ widescreen.
	float AspectComp = 1.0f;
	if (KernelW > 0 && KernelH > 0)
	{
		AspectComp = (static_cast<float>(KernelH) * (4.0f / 3.0f)) / static_cast<float>(KernelW);
		if (AspectComp > 1.0f)
			AspectComp = 1.0f; // never blur MORE than the Xbox kernel
	}
	BlurPass(BlurTex[0], 512, 512, BlurTex[1], 512, 512, true, 1.0f * AspectComp);
	BlurPass(BlurTex[1], 512, 512, BlurTex[0], 512, 512, false, 1.0f);
	// The 1024^2 smoothing upsample hides bilinear diamonds when stretched to full frame.
	BlurPass(BlurTex[0], 512, 512, DOFChainTex[2], 1024, 1024, true, 0.5f * AspectComp);
	BlurPass(DOFChainTex[2], 1024, 1024, DOFChainTex[3], 1024, 1024, false, 0.5f);

	const float A = DOFDepthFar / (DOFDepthFar - DOFDepthNear);
	const float B = -DOFDepthFar * DOFDepthNear / (DOFDepthFar - DOFDepthNear);
	const bool OverlayMask = DOFDepthWorldTex != nullptr && DOFDepthLiveIsScratch &&
		DOFDepthScratch != nullptr && DOFDepthWorldTex != DOFDepthScratch;
	const float DepthK[4] = { A, B, GameUsesWBuffer ? 1.0f : 0.0f, OverlayMask ? 1.0f : 0.0f };
	const float RangeK[4] = { DOFDepthNear, DOFDepthFar - DOFDepthNear, FocusByte, 0.0f };
	Device->SetPixelShaderConstantF(42, DepthK, 1);
	Device->SetPixelShaderConstantF(43, RangeK, 1);
	D3DSURFACE_DESC ZDesc = {};
	DOFDepthTex->GetLevelDesc(0, &ZDesc);
	const UINT DW = (DepthW != 0) ? DepthW : Width;
	const UINT DH = (DepthH != 0) ? DepthH : Height;
	const float UVScale[4] =
	{
		ZDesc.Width != 0 ? static_cast<float>(DW) / static_cast<float>(ZDesc.Width) : 1.0f,
		ZDesc.Height != 0 ? static_cast<float>(DH) / static_cast<float>(ZDesc.Height) : 1.0f,
		ZDesc.Width != 0 ? static_cast<float>(DepthX) / static_cast<float>(ZDesc.Width) : 0.0f,
		ZDesc.Height != 0 ? static_cast<float>(DepthY) / static_cast<float>(ZDesc.Height) : 0.0f
	};
	Device->SetPixelShaderConstantF(41, UVScale, 1);
	// The overlay draws at composite-target scale, independent of the world depth rect.
	const float OvlUV[4] =
	{
		ZDesc.Width != 0 ? static_cast<float>(Width) / static_cast<float>(ZDesc.Width) : 1.0f,
		ZDesc.Height != 0 ? static_cast<float>(Height) / static_cast<float>(ZDesc.Height) : 1.0f,
		0.0f, 0.0f
	};
	Device->SetPixelShaderConstantF(44, OvlUV, 1);
	Device->SetPixelShaderConstantF(45, BlurUV, 1);
	{
		static UINT LastGeo[10] = { ~0u, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
		const UINT Geo[10] = { Width, Height, ZDesc.Width, ZDesc.Height, DW, DH, DepthX, DepthY, KernelW, KernelH };
		if (std::memcmp(Geo, LastGeo, sizeof(Geo)) != 0)
		{
			std::memcpy(LastGeo, Geo, sizeof(Geo));
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
			{
				Log << "[DOFGEO] target=" << Width << "x" << Height
				    << " intz=" << ZDesc.Width << "x" << ZDesc.Height
				    << " depthRect=" << DW << "x" << DH << "@" << DepthX << "," << DepthY
				    << " uvScale=(" << UVScale[0] << "," << UVScale[1]
				    << ") uvOff=(" << UVScale[2] << "," << UVScale[3] << ")";
				if (ChainSrc != nullptr)
					Log << " cornerPresent=" << KernelW << "x" << KernelH
					    << "@" << ChainSrcRect.left << "," << ChainSrcRect.top;
				Log << "\n";
			}
		}
	}

	Device->SetRenderTarget(0, BackBuffer);
	if (DOFDepthViz == 0)
	{
		Device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
		Device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		Device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
		Device->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
	}
	Device->SetPixelShader(DOFDepthViz != 0 ? DOFVizPS : DOFCompositePS);
	IDirect3DTexture9 *const DepthSrc =
		(DOFDepthWorldTex != nullptr) ? DOFDepthWorldTex : DOFDepthTex;
	// Filtered depth is garbage at silhouettes.
	Device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
	Device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
	Device->SetTexture(0, DepthSrc);
	Device->SetTexture(1, DOFLUTTex);
	Device->SetTexture(2, DOFChainTex[3]);
	if (OverlayMask)
		Device->SetTexture(3, DOFDepthScratch);
	DrawSizedQuad(Width, Height);
	Device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
	Device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
	Device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
	for (DWORD s = 0; s < 4; ++s)
		Device->SetTexture(s, nullptr);

	// Log the center pixel now: the scope overlay corrupts anything left on the backbuffer.
	if (DOFDepthViz != 0)
	{
		static ULONGLONG LastVizLogMs = 0;
		const ULONGLONG NowMs = GetTickCount64();
		if (NowMs - LastVizLogMs >= 500)
		{
			LastVizLogMs = NowMs;
			IDirect3DSurface9 *Tiny = nullptr, *Sys = nullptr;
			if (SUCCEEDED(Device->CreateRenderTarget(1, 1, D3DFMT_A8R8G8B8,
					D3DMULTISAMPLE_NONE, 0, FALSE, &Tiny, nullptr)) &&
				SUCCEEDED(Device->CreateOffscreenPlainSurface(1, 1, D3DFMT_A8R8G8B8,
					D3DPOOL_SYSTEMMEM, &Sys, nullptr)))
			{
				const LONG CX = (ChainSrc != nullptr)
					? ChainSrcRect.left + static_cast<LONG>(KernelW / 2) : static_cast<LONG>(Width / 2);
				const LONG CY = (ChainSrc != nullptr)
					? ChainSrcRect.top + static_cast<LONG>(KernelH / 2) : static_cast<LONG>(Height / 2);
				const RECT Src = { CX, CY, CX + 1, CY + 1 };
				D3DLOCKED_RECT LR = {};
				if (SUCCEEDED(Device->StretchRect(BackBuffer, &Src, Tiny, nullptr, D3DTEXF_POINT)) &&
					SUCCEEDED(Device->GetRenderTargetData(Tiny, Sys)) &&
					SUCCEEDED(Sys->LockRect(&LR, nullptr, D3DLOCK_READONLY)))
				{
					const DWORD Px = *static_cast<const DWORD *>(LR.pBits);
					Sys->UnlockRect();
					const float CenterByte = static_cast<float>((Px >> 16) & 0xff) * (64.0f / 255.0f);
					std::ofstream Log(Settings::LogPath(), std::ios::app);
					if (Log)
						Log << "[DOFVIZ] focusByte=" << FocusByte
						    << " centerDepthByte=" << CenterByte
						    << "  (focus " << FocusByte / 0.00778f / 100.0f
						    << "m, center " << CenterByte / 0.00778f / 100.0f << "m)"
						    << (((Px >> 16) & 0xff) == 255 ? " [R saturated >41m -- ignore]" : "") << "\n";
				}
			}
			if (Tiny != nullptr) Tiny->Release();
			if (Sys != nullptr) Sys->Release();
		}
	}

	DOFAppliedThisFrame = true;
	if (!DOFDepthLoggedActive)
	{
		DOFDepthLoggedActive = true;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << "SC_DOFDEPTH: composite first activation (focusByte=" << FocusByte
			    << (DOFDepthForce != 0.0f ? ", SC_DOFDEPTH_FORCE" : ", EnhancedSC")
			    << (GameUsesWBuffer ? ", w-buffer" : ", z-buffer")
			    << (DOFDepthViz != 0 ? ", VIZ mode" : "") << ")\n";
	}
	return true;
}

// Composites at the Xbox point: world done, depth intact, HUD still to come.
static void ApplyDOFDepthMidFrame(IDirect3DDevice9 *Device)
{
	if (DOFAppliedThisFrame)
		return;
	float FocusByte = -1.0f;
	if (!Dof::DepthActiveNow(FocusByte))
		return;
	if (DOFDepthTex == nullptr)
		return;
	if (Device->TestCooperativeLevel() != D3D_OK)
		return;

	IDirect3DSurface9 *BackBuffer = nullptr;
	if (FAILED(Device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &BackBuffer)) || BackBuffer == nullptr)
		return;
	// The backbuffer need not be bound: the regular-vision mid-frame clear comes from the glow pass.
	IDirect3DSurface9 *Target = BackBuffer;
	D3DSURFACE_DESC BBDesc, TargetDesc;
	BackBuffer->GetDesc(&BBDesc);
	Target->GetDesc(&TargetDesc);
	if (!PostFX::EnsureResources(Device, BBDesc.Width, BBDesc.Height, BBDesc.Format) ||
		PostFX::StateBlock() == nullptr || PostFX::QuadDecl() == nullptr)
	{
		BackBuffer->Release();
		return;
	}

	IDirect3DSurface9 *SavedRT = nullptr, *SavedDS = nullptr;
	Device->GetRenderTarget(0, &SavedRT);
	Device->GetDepthStencilSurface(&SavedDS);
	PostFX::StateBlock()->Capture();
	Device->SetDepthStencilSurface(nullptr); // about to SAMPLE the depth
	PostFX::ApplyInvariantState(Device, TargetDesc.Width, TargetDesc.Height);

	// Nested BeginScene fails harmlessly; only end a scene we opened.
	const bool OpenedScene = SUCCEEDED(Device->BeginScene());

	if (DOFPendingVisionW != 0)
		ApplyDOFDepthChainAndComposite(Device, Target, TargetDesc.Width, TargetDesc.Height, FocusByte,
			DOFPendingVisionW, DOFPendingVisionH, DOFPendingVisionX, DOFPendingVisionY);
	// On the NV swap path the rect tracks the overlay, not the preserved world depth.
	else if (DOFDepthWorldTex == nullptr &&
		DOFWorldRect[2] > DOFWorldRect[0] && DOFWorldRect[3] > DOFWorldRect[1])
		ApplyDOFDepthChainAndComposite(Device, Target, TargetDesc.Width, TargetDesc.Height, FocusByte,
			DOFWorldRect[2] - DOFWorldRect[0], DOFWorldRect[3] - DOFWorldRect[1],
			DOFWorldRect[0], DOFWorldRect[1]);
	else
		ApplyDOFDepthChainAndComposite(Device, Target, TargetDesc.Width, TargetDesc.Height, FocusByte);

	if (OpenedScene)
		Device->EndScene();

	Device->SetRenderTarget(0, SavedRT != nullptr ? SavedRT : BackBuffer);
	Device->SetDepthStencilSurface(SavedDS);
	PostFX::StateBlock()->Apply();
	if (SavedRT != nullptr)
		SavedRT->Release();
	if (SavedDS != nullptr)
		SavedDS->Release();
	BackBuffer->Release();
}

// The game's main z is the auto depth-stencil (never CreateDepthStencilSurface), so the
// stand-in is created and bound here. INTZ cannot be multisampled.
void Dof::SubstituteAutoDepthStencil(IDirect3DDevice9 *Device, const char *When)
{
	if (DOFDepthMode != 1 || DOFDepthInitFailed || DOFDepthTex != nullptr)
		return;

	IDirect3DSurface9 *CurrentDS = nullptr;
	if (FAILED(Device->GetDepthStencilSurface(&CurrentDS)) || CurrentDS == nullptr)
		return; // no auto depth-stencil: the explicit-create substitution handles it
	D3DSURFACE_DESC DSDesc;
	CurrentDS->GetDesc(&DSDesc);
	CurrentDS->Release();

	if (DSDesc.MultiSampleType != D3DMULTISAMPLE_NONE)
	{
		static bool Logged = false;
		if (!Logged)
		{
			Logged = true;
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "SC_DOFDEPTH: auto depth-stencil is multisampled -- INTZ substitution skipped, depth-LUT DOF unavailable\n";
		}
		return;
	}

	IDirect3DTexture9 *DepthTex = nullptr;
	if (FAILED(Device->CreateTexture(DSDesc.Width, DSDesc.Height, 1, D3DUSAGE_DEPTHSTENCIL,
		static_cast<D3DFORMAT>(MAKEFOURCC('I', 'N', 'T', 'Z')), D3DPOOL_DEFAULT, &DepthTex, nullptr)) || DepthTex == nullptr)
	{
		DOFDepthInitFailed = true; // no INTZ -- not transient
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << "SC_DOFDEPTH ERROR: INTZ depth texture creation failed (no driver support?) -- depth-LUT DOF disabled\n";
		return;
	}
	IDirect3DSurface9 *DepthSurf = nullptr;
	if (FAILED(DepthTex->GetSurfaceLevel(0, &DepthSurf)) || DepthSurf == nullptr ||
		FAILED(Device->SetDepthStencilSurface(DepthSurf)))
	{
		if (DepthSurf != nullptr)
			DepthSurf->Release();
		DepthTex->Release();
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << "SC_DOFDEPTH ERROR: INTZ depth-stencil bind failed (" << When << ") -- auto z kept\n";
		return;
	}
	DOFDepthTex = DepthTex;
	DOFDepthSurfMain = DepthSurf;
	// A scratch failure only loses the depth-swap rescue.
	if (DOFDepthScratch == nullptr)
	{
		if (SUCCEEDED(Device->CreateTexture(DSDesc.Width, DSDesc.Height, 1, D3DUSAGE_DEPTHSTENCIL,
			static_cast<D3DFORMAT>(MAKEFOURCC('I', 'N', 'T', 'Z')), D3DPOOL_DEFAULT, &DOFDepthScratch, nullptr)) &&
			DOFDepthScratch != nullptr)
		{
			if (FAILED(DOFDepthScratch->GetSurfaceLevel(0, &DOFDepthSurfScratch)) || DOFDepthSurfScratch == nullptr)
			{
				DOFDepthSurfScratch = nullptr;
				DOFDepthScratch->Release();
				DOFDepthScratch = nullptr;
			}
		}
		else
			DOFDepthScratch = nullptr;
		if (DOFDepthScratch == nullptr)
		{
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "SC_DOFDEPTH WARNING: scratch depth texture creation failed -- mid-frame z-clears will blur everything\n";
		}
	}
	DOFDepthLiveIsScratch = false;
	DOFDepthWorldTex = nullptr;
	DOFCurrentDSMainZ = true;
	DOFDrawsSinceZClear = 0;
	DOFWorldRect[0] = DOFWorldRect[1] = DOFWorldRect[2] = DOFWorldRect[3] = 0;
	DOFCachedVPValid = false;
	{
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << "SC_DOFDEPTH: auto depth-stencil " << DSDesc.Width << "x" << DSDesc.Height
			    << " replaced with a bound INTZ depth texture (" << When << ")\n";
	}
}

// Sniper focus: bank the view row (w-row of model->clip) from a WORLD == identity draw.
static void DOFCaptureViewRowMaybe(IDirect3DDevice9 *Device, DWORD CurrentVertexShaderHandle)
{
	if (DOFViewRowValid || (SCDOFPhase2Active & 4) == 0)
		return;
	// Some scope FOVs draw BSP fixed-function (no c5); D3DTS_VIEW column 3 carries the same row.
	const bool FFDraw = CurrentVertexShaderHandle == 0 ||
		(CurrentVertexShaderHandle & 0x80000000) != 0; // 0 = pure FF, bit31 = decl-only
	if (!FFDraw)
	{
		float C[8] = {}; // c4 = z-row, c5 = w-row of the current model->clip
		if (FAILED(Device->GetVertexShaderConstantF(4, C, 2)))
			return;
		const float L2 = C[4] * C[4] + C[5] * C[5] + C[6] * C[6];
		if (L2 < 0.9996f || L2 > 1.0004f)
			return;
		DOFViewRow[0] = C[4];
		DOFViewRow[1] = C[5];
		DOFViewRow[2] = C[6];
		DOFViewRow[3] = C[7];
		DOFViewRowValid = true;
		return;
	}
	D3DMATRIX W = {}, V = {};
	if (FAILED(Device->GetTransform(D3DTS_WORLD, &W)) ||
		FAILED(Device->GetTransform(D3DTS_VIEW, &V)))
		return;
	for (int r = 0; r < 4; ++r)
		for (int c = 0; c < 4; ++c)
			if (std::fabs(W.m[r][c] - (r == c ? 1.0f : 0.0f)) > 1.0e-4f)
				return;
	const float Axis[3] = { V.m[0][2], V.m[1][2], V.m[2][2] }; // _13, _23, _33
	const float L2 = Axis[0] * Axis[0] + Axis[1] * Axis[1] + Axis[2] * Axis[2];
	if (L2 < 0.9996f || L2 > 1.0004f)
		return;
	DOFViewRow[0] = Axis[0];
	DOFViewRow[1] = Axis[1];
	DOFViewRow[2] = Axis[2];
	DOFViewRow[3] = V.m[3][2]; // _43 = -dot(axis, camPos)
	DOFViewRowValid = true;
}

// Deferred NV composite: let the vision/grain composite draw, then run before the first HUD draw.
static void DOFPostVisionDrawGate(IDirect3DDevice9 *Device, DWORD CurrentPixelShaderHandle)
{
	IDirect3DSurface9 *CurRT = nullptr;
	if (FAILED(Device->GetRenderTarget(0, &CurRT)) || CurRT == nullptr)
		return;
	IDirect3DSurface9 *BB = nullptr;
	bool OnBackBuffer = false;
	if (SUCCEEDED(Device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &BB)) && BB != nullptr)
	{
		OnBackBuffer = (CurRT == BB);
		BB->Release();
	}
	CurRT->Release();
	if (!OnBackBuffer)
		return;

	if (!DOFPendingSawFirstDraw)
	{
		// The grain composite is the first backbuffer draw with a game pixel shader; HUD draws are FF.
		if (CurrentPixelShaderHandle != 0)
			DOFPendingSawFirstDraw = true;
		return;
	}
	DOFPendingPostVision = false;
	ApplyDOFDepthMidFrame(Device);
	DOFPendingVisionW = DOFPendingVisionH = 0;
	DOFPendingVisionX = DOFPendingVisionY = 0;
}

static void DOFAccumWorldRect(IDirect3DDevice9 *Device)
{
	if (!DOFCachedVPValid)
	{
		if (FAILED(Device->GetViewport(&DOFCachedVP)))
			return;
		DOFCachedVPValid = true;
	}
	const UINT X1 = DOFCachedVP.X + DOFCachedVP.Width;
	const UINT Y1 = DOFCachedVP.Y + DOFCachedVP.Height;
	if (DOFWorldRect[2] == 0)
	{
		DOFWorldRect[0] = DOFCachedVP.X;
		DOFWorldRect[1] = DOFCachedVP.Y;
		DOFWorldRect[2] = X1;
		DOFWorldRect[3] = Y1;
		return;
	}
	if (DOFCachedVP.X < DOFWorldRect[0]) DOFWorldRect[0] = DOFCachedVP.X;
	if (DOFCachedVP.Y < DOFWorldRect[1]) DOFWorldRect[1] = DOFCachedVP.Y;
	if (X1 > DOFWorldRect[2]) DOFWorldRect[2] = X1;
	if (Y1 > DOFWorldRect[3]) DOFWorldRect[3] = Y1;
}

namespace Dof
{
	void ConfigureDepth()
	{
		if (const char *Val = Settings::Get("SC_DOFDEPTH"))
			DOFDepthMode = (Val[0] == '0' || Val[0] == 'o' || Val[0] == 'O') ? 0 : 1;
		// -1 = the Xbox no-focus linear LUT, 1..255 = a fixed focus byte.
		if (const char *Val = Settings::Get("SC_DOFDEPTH_FORCE"))
		{
			const float Force = static_cast<float>(std::atof(Val));
			if (Force == -1.0f || (Force > 0.0f && Force <= 255.0f))
				DOFDepthForce = Force;
		}
		if (const char *Val = Settings::Get("SC_DOFDEPTH_VIZ"))
			DOFDepthViz = (Val[0] == '0' || Val[0] == 'o' || Val[0] == 'O') ? 0 : 1;
		if (const char *Val = Settings::Get("SC_DOFDEPTH_NEAR"))
		{
			const float Near = static_cast<float>(std::atof(Val));
			if (Near > 0.0f)
				DOFDepthNear = Near;
		}
		if (const char *Val = Settings::Get("SC_DOFDEPTH_FAR"))
		{
			const float Far = static_cast<float>(std::atof(Val));
			if (Far > DOFDepthNear)
				DOFDepthFar = Far;
		}
	}

	void LogConfig(std::ostream &Log)
	{
		Log << "  DOFDepthMode=" << DOFDepthMode
		    << (DOFDepthMode == 1 ? " (SC_DOFDEPTH ARMED: INTZ main-z substitution at device create/Reset" : " (off")
		    << (DOFDepthForce != 0.0f ? "; SC_DOFDEPTH_FORCE set)" : ")")
		    << " Viz=" << DOFDepthViz
		    << " Near=" << DOFDepthNear << " Far=" << DOFDepthFar
		    << "\n";
	}

	void DisableForEditorHost()
	{
		DOFDepthMode = 0;
	}

	int   DepthMode()  { return DOFDepthMode; }

	bool NeedsCompile() { return DOFDepthMode == 1 && !DOFDepthInitFailed && DOFCompositePS == nullptr; }
	bool InitFailed()   { return DOFDepthInitFailed; }
	void MarkInitFailed() { DOFDepthInitFailed = true; }

	// false only on a shader compile failure; a LUT failure disables DOF but the pool still builds.
	bool EnsureShaders(IDirect3DDevice9 *Device)
	{
		if (DOFDepthMode != 1 || DOFDepthInitFailed)
			return true;

		if (BlurVS == nullptr || BlurTapPS == nullptr || DOFCompositePS == nullptr || DOFVizPS == nullptr)
		{
			struct BlurEntry { const char *Entry; bool IsVS; void **Target; };
			const BlurEntry Entries[] =
			{
				{ "BlurVS",         true,  reinterpret_cast<void **>(&BlurVS) },
				{ "BlurTapPS",      false, reinterpret_cast<void **>(&BlurTapPS) },
				{ "DOFCompositePS", false, reinterpret_cast<void **>(&DOFCompositePS) },
				{ "DOFVizPS",       false, reinterpret_cast<void **>(&DOFVizPS) },
			};
			for (const BlurEntry &E : Entries)
			{
				if (*E.Target != nullptr)
					continue;
				LPD3DXBUFFER Bytecode = nullptr, Errors = nullptr;
				HRESULT hr = D3DXCompileShader(SC_BLURDOF_HLSL, static_cast<UINT>(std::strlen(SC_BLURDOF_HLSL)),
					nullptr, nullptr, E.Entry, E.IsVS ? "vs_3_0" : "ps_3_0", 0, &Bytecode, &Errors, nullptr);
				if (SUCCEEDED(hr) && Bytecode != nullptr)
				{
					hr = E.IsVS
						? Device->CreateVertexShader(static_cast<const DWORD *>(Bytecode->GetBufferPointer()), reinterpret_cast<IDirect3DVertexShader9 **>(E.Target))
						: Device->CreatePixelShader(static_cast<const DWORD *>(Bytecode->GetBufferPointer()), reinterpret_cast<IDirect3DPixelShader9 **>(E.Target));
				}
				if (FAILED(hr) || *E.Target == nullptr)
				{
					DOFDepthInitFailed = true;
					std::ofstream Log(Settings::LogPath(), std::ios::app);
					if (Log)
					{
						Log << "SC_DOFDEPTH ERROR: " << E.Entry << " failed hr=0x"
						    << std::hex << static_cast<unsigned long>(hr) << std::dec << " -- depth-LUT DOF disabled\n";
						if (Errors != nullptr)
							Log << "  D3DX: " << static_cast<const char *>(Errors->GetBufferPointer()) << "\n";
					}
				}
				if (Bytecode != nullptr)
					Bytecode->Release();
				if (Errors != nullptr)
					Errors->Release();
				if (DOFDepthInitFailed)
					break;
			}

			if (DOFDepthInitFailed)
				return false;
		}

		// MANAGED so it survives Reset; A8R8G8B8 if the driver lacks A8.
		if (!DOFDepthInitFailed && DOFLUTTex == nullptr)
		{
			if (FAILED(Device->CreateTexture(256, 1, 1, 0, D3DFMT_A8, D3DPOOL_MANAGED, &DOFLUTTex, nullptr)) &&
				FAILED(Device->CreateTexture(256, 1, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &DOFLUTTex, nullptr)))
			{
				DOFDepthInitFailed = true;
				std::ofstream Log(Settings::LogPath(), std::ios::app);
				if (Log)
					Log << "SC_DOFDEPTH ERROR: 256x1 focus LUT texture creation failed -- depth-LUT DOF disabled\n";
			}
			DOFLUTValid = false;
		}

		return true;
	}

	bool EnsureChain(IDirect3DDevice9 *Device, UINT Width, UINT Height, D3DFORMAT BackBufferFormat)
	{
		if (DOFDepthMode != 1 || DOFDepthInitFailed)
			return true;

		// Backbuffer format so the downsample StretchRect is a plain copy.
		if (!DOFDepthInitFailed)
		{
			static const UINT ChainSize[2] = { 512, 512 };
			for (int i = 0; i < 2; ++i)
			{
				if (BlurTex[i] != nullptr)
					continue;
				if (FAILED(Device->CreateTexture(ChainSize[i], ChainSize[i], 1, D3DUSAGE_RENDERTARGET,
					BackBufferFormat, D3DPOOL_DEFAULT, &BlurTex[i], nullptr)))
				{
					static bool Logged = false;
					if (!Logged)
					{
						Logged = true;
						std::ofstream Log(Settings::LogPath(), std::ios::app);
						if (Log)
							Log << "SC_DOFDEPTH ERROR: blur-chain RT " << ChainSize[i] << "^2 creation failed (retrying; further failures not logged)\n";
					}
					return false;
				}
			}
		}
		if (!DOFDepthInitFailed)
		{
			const UINT ChainW[4] = { Width / 2, Width / 4, 1024, 1024 };
			const UINT ChainH[4] = { Height / 2, Height / 4, 1024, 1024 };
			for (int i = 0; i < 4; ++i)
			{
				if (DOFChainTex[i] != nullptr)
					continue;
				if (FAILED(Device->CreateTexture(ChainW[i], ChainH[i], 1, D3DUSAGE_RENDERTARGET,
					BackBufferFormat, D3DPOOL_DEFAULT, &DOFChainTex[i], nullptr)))
				{
					static bool Logged = false;
					if (!Logged)
					{
						Logged = true;
						std::ofstream Log(Settings::LogPath(), std::ios::app);
						if (Log)
							Log << "SC_DOFDEPTH ERROR: quality-chain RT creation failed (retrying; further failures not logged)\n";
					}
					return false;
				}
			}
		}

		return true;
	}

	bool ResourcesReady()
	{
		return BlurVS != nullptr && BlurTapPS != nullptr && DOFCompositePS != nullptr &&
			DOFVizPS != nullptr && DOFLUTTex != nullptr &&
			BlurTex[0] != nullptr && BlurTex[1] != nullptr;
	}

	// DOFDepthTex is not released here: on a windowed resize it is still bound.
	void OnDeviceLost()
	{
		for (IDirect3DTexture9 *&Tex : BlurTex)
		{
			if (Tex != nullptr)
			{
				Tex->Release();
				Tex = nullptr;
			}
		}
		for (IDirect3DTexture9 *&Tex : DOFChainTex)
		{
			if (Tex != nullptr)
			{
				Tex->Release();
				Tex = nullptr;
			}
		}
	}

	void Shutdown()
	{
		if (BlurVS != nullptr)
		{
			BlurVS->Release();
			BlurVS = nullptr;
		}
		if (BlurTapPS != nullptr)
		{
			BlurTapPS->Release();
			BlurTapPS = nullptr;
		}
		if (DOFCompositePS != nullptr)
		{
			DOFCompositePS->Release();
			DOFCompositePS = nullptr;
		}
		if (DOFVizPS != nullptr)
		{
			DOFVizPS->Release();
			DOFVizPS = nullptr;
		}
		if (DOFLUTTex != nullptr)
		{
			DOFLUTTex->Release();
			DOFLUTTex = nullptr;
		}
		DOFLUTValid = false;
	}
}

bool Dof::PresentReady(float &FocusByte)
{
	return DepthActiveNow(FocusByte) && DOFDepthTex != nullptr && ResourcesReady();
}

// Present-time fallback (blurs the HUD); only fires if this frame drew a world into our depth.
void Dof::OnPresentFallback(IDirect3DDevice9 *Device, IDirect3DSurface9 *BackBuffer, UINT Width, UINT Height, float FocusByte)
{
	if (DOFAppliedThisFrame ||
		(DOFMainZTestedDrawsThisFrame < 64 && !DOFPendingPostVision))
		return;

	static bool FallbackLogged = false;
	if (!FallbackLogged)
	{
		FallbackLogged = true;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << "SC_DOFDEPTH: PRESENT FALLBACK composite fired (mainZDraws=" << DOFMainZDrawsThisFrame
			    << ", zTested=" << DOFMainZTestedDrawsThisFrame
			    << ", pendingVision=" << (DOFPendingPostVision ? 1 : 0)
			    << ") -- HUD blurred this frame; if unexpected, capture sc_dump_frame.txt here\n";
	}
	if (DOFPendingVisionW != 0)
		ApplyDOFDepthChainAndComposite(Device, BackBuffer, Width, Height, FocusByte,
			DOFPendingVisionW, DOFPendingVisionH, DOFPendingVisionX, DOFPendingVisionY);
	else if (DOFWorldRectSnap[2] > DOFWorldRectSnap[0] && DOFWorldRectSnap[3] > DOFWorldRectSnap[1])
		ApplyDOFDepthChainAndComposite(Device, BackBuffer, Width, Height, FocusByte,
			DOFWorldRectSnap[2] - DOFWorldRectSnap[0], DOFWorldRectSnap[3] - DOFWorldRectSnap[1],
			DOFWorldRectSnap[0], DOFWorldRectSnap[1]);
	else
		ApplyDOFDepthChainAndComposite(Device, BackBuffer, Width, Height, FocusByte);
}

DWORD Dof::InternalDeviceRefs()
{
	DWORD Refs = 0;
	for (IDirect3DTexture9 *const Tex : DOFChainTex)
	{
		if (Tex != nullptr)
			++Refs;
	}
	if (DOFDepthTex != nullptr)
		++Refs;
	if (DOFDepthScratch != nullptr)
		++Refs;
	if (DOFLUTTex != nullptr)
		++Refs;
	if (DOFCompositePS != nullptr)
		++Refs;
	if (DOFVizPS != nullptr)
		++Refs;
	for (IDirect3DTexture9 *const Tex : BlurTex)
	{
		if (Tex != nullptr)
			++Refs;
	}
	if (BlurVS != nullptr)
		++Refs;
	if (BlurTapPS != nullptr)
		++Refs;
	return Refs;
}

void Dof::OnDrawGate(IDirect3DDevice9 *Device, DWORD CurrentPixelShaderHandle)
{
	if (DOFPendingPostVision)
		DOFPostVisionDrawGate(Device, CurrentPixelShaderHandle);
}

void Dof::OnMainZDraw(IDirect3DDevice9 *Device, DWORD CurrentVertexShaderHandle)
{
	if (DOFCurrentDSMainZ)
	{
		++DOFDrawsSinceZClear;
		++DOFMainZDrawsThisFrame;
		if (!CurrentZFuncIsAlways)
			++DOFMainZTestedDrawsThisFrame; // world geometry z-tests; zfunc=ALWAYS UI does not count
		DOFAccumWorldRect(Device);
		DOFCaptureViewRowMaybe(Device, CurrentVertexShaderHandle);
	}
}

void Dof::OnClearZ(IDirect3DDevice9 *Device, DWORD Count, DWORD Flags)
{
	if ((Flags & D3DCLEAR_ZBUFFER) != 0 && DOFDepthTex != nullptr && DOFCurrentDSMainZ)
	{
		if (DOFZClearDiagCount < 40)
		{
			++DOFZClearDiagCount;
			D3DVIEWPORT9 VP = {};
			Device->GetViewport(&VP);
			D3DSURFACE_DESC RTDesc = {};
			IDirect3DSurface9 *RT = nullptr;
			if (SUCCEEDED(Device->GetRenderTarget(0, &RT)) && RT != nullptr)
			{
				RT->GetDesc(&RTDesc);
				RT->Release();
			}
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "SC_DOFDEPTH DIAG: zclear #" << DOFZClearDiagCount
				    << " rt=" << RTDesc.Width << "x" << RTDesc.Height
				    << " vp=" << VP.Width << "x" << VP.Height << "@" << VP.X << "," << VP.Y
				    << " rects=" << Count
				    << " mainZDrawsSincePrevZClear=" << DOFDrawsSinceZClear
				    << " liveIsScratch=" << (DOFDepthLiveIsScratch ? 1 : 0)
				    << " dirty=" << (PostFX::FrameDirty() ? 1 : 0) << "\n";
		}

		// A world's worth of draws, or one of the composite-point signatures below for sparse rooms.
		bool FireMidFrame = PostFX::FrameDirty() && DOFDrawsSinceZClear >= 64;
		// Z-only clear: the interaction overlay pass (frame-start clears are 0x7).
		if (!FireMidFrame && PostFX::FrameDirty() && DOFDrawsSinceZClear >= 8 &&
			(Flags & D3DCLEAR_TARGET) == 0)
			FireMidFrame = true;
		if (!FireMidFrame && PostFX::FrameDirty() && DOFDrawsSinceZClear >= 8)
		{
			// Offscreen RT bound = glow/vision extraction. Compare identity: the scope's is full-size.
			IDirect3DSurface9 *RT = nullptr, *BB = nullptr;
			if (SUCCEEDED(Device->GetRenderTarget(0, &RT)) && RT != nullptr)
			{
				if (SUCCEEDED(Device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &BB)) && BB != nullptr)
				{
					FireMidFrame = (RT != BB);
					BB->Release();
				}
				RT->Release();
			}
		}
		if (FireMidFrame && DOFDepthNVHintNow() &&
			DOFDepthSurfMain != nullptr && DOFDepthSurfScratch != nullptr && !DOFDepthLiveIsScratch)
		{
			// NV would erase this composite: swap to the scratch to keep the world depth, and defer.
			DOFDepthWorldTex = DOFDepthTex;
			DOFDepthLiveIsScratch = true;
			Device->SetDepthStencilSurface(DOFDepthSurfScratch);
			DOFPendingPostVision = true;
			DOFPendingSawFirstDraw = false;
			if (DOFWorldRect[2] > DOFWorldRect[0] && DOFWorldRect[3] > DOFWorldRect[1])
			{
				DOFPendingVisionX = DOFWorldRect[0];
				DOFPendingVisionY = DOFWorldRect[1];
				DOFPendingVisionW = DOFWorldRect[2] - DOFWorldRect[0];
				DOFPendingVisionH = DOFWorldRect[3] - DOFWorldRect[1];
			}
			static bool Logged = false;
			if (!Logged)
			{
				Logged = true;
				std::ofstream Log(Settings::LogPath(), std::ios::app);
				if (Log)
					Log << "SC_DOFDEPTH: NV frame -- depth swap engaged at the mid-frame z-clear, composite deferred past the vision overwrite\n";
			}
		}
		else if (FireMidFrame)
		{
			Bloom::OnMidFrame(Device, DOFWorldRect); // BLOOM
			ApplyDOFDepthMidFrame(Device);
			static bool Logged = false;
			if (!Logged && DOFAppliedThisFrame)
			{
				Logged = true;
				std::ofstream Log(Settings::LogPath(), std::ios::app);
				if (Log)
					Log << "SC_DOFDEPTH: pre-HUD mid-frame composite engaged (at the post-world z-clear)\n";
			}
		}
		DOFDrawsSinceZClear = 0;
		DOFWorldRect[0] = DOFWorldRect[1] = DOFWorldRect[2] = DOFWorldRect[3] = 0;
	}
}

void Dof::OnPresentFrameReset(IDirect3DDevice9 *Device)
{
	DOFAppliedThisFrame = false;
	DOFMainZDrawsThisFrame = 0;
	DOFMainZTestedDrawsThisFrame = 0;
	DOFViewRowValid = false;
	DOFPendingPostVision = false; // stale pending (HUD-less frame) dies here
	DOFPendingSawFirstDraw = false;
	DOFPendingVisionW = DOFPendingVisionH = 0;
	DOFPendingVisionX = DOFPendingVisionY = 0;
	DOFWorldRect[0] = DOFWorldRect[1] = DOFWorldRect[2] = DOFWorldRect[3] = 0;
	DOFWorldRectSnap[0] = DOFWorldRectSnap[1] = DOFWorldRectSnap[2] = DOFWorldRectSnap[3] = 0;
	DOFDepthWorldTex = nullptr;
	if (DOFDepthLiveIsScratch && DOFDepthSurfMain != nullptr)
	{
		IDirect3DSurface9 *CurrentDS = nullptr;
		if (SUCCEEDED(Device->GetDepthStencilSurface(&CurrentDS)) && CurrentDS != nullptr)
		{
			if (CurrentDS == DOFDepthSurfScratch)
			{
				Device->SetDepthStencilSurface(DOFDepthSurfMain);
				DOFCurrentDSMainZ = true;
			}
			CurrentDS->Release();
		}
		DOFDepthLiveIsScratch = false;
	}
}

void Dof::OnLeaveWorldRT(IDirect3DDevice9 *Device, IDirect3DSurface9 *RTInterface, bool HasRenderTarget, bool NoNewZStencil)
{
	if (!DOFAppliedThisFrame && DOFCurrentDSMainZ && PostFX::FrameDirty() &&
		DOFDrawsSinceZClear >= 8 && DOFDepthTex != nullptr &&
		HasRenderTarget && NoNewZStencil && RTInterface != nullptr)
	{
		IDirect3DSurface9 *CurRT = nullptr;
		if (SUCCEEDED(Device->GetRenderTarget(0, &CurRT)) && CurRT != nullptr)
		{
			if (CurRT != RTInterface)
			{
				IDirect3DSurface9 *BB = nullptr;
				if (SUCCEEDED(Device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &BB)) && BB != nullptr)
				{
					if (CurRT != BB)
					{
						// Snapshot for the Present fallback: by then the HUD tail pollutes the live rect.
						if (DOFWorldRect[2] > DOFWorldRect[0] && DOFWorldRect[3] > DOFWorldRect[1])
						{
							DOFWorldRectSnap[0] = DOFWorldRect[0];
							DOFWorldRectSnap[1] = DOFWorldRect[1];
							DOFWorldRectSnap[2] = DOFWorldRect[2];
							DOFWorldRectSnap[3] = DOFWorldRect[3];
						}
					}
					if (CurRT != BB && !DOFPendingPostVision)
					{
						// The RT being left may be the NV snapshot buffer, not the world buffer, so use the tracked rect.
						D3DSURFACE_DESC CurDesc;
						CurRT->GetDesc(&CurDesc);
						DOFPendingPostVision = true;
						DOFPendingSawFirstDraw = false;
						if (DOFWorldRect[2] > DOFWorldRect[0] && DOFWorldRect[3] > DOFWorldRect[1])
						{
							DOFPendingVisionX = DOFWorldRect[0];
							DOFPendingVisionY = DOFWorldRect[1];
							DOFPendingVisionW = DOFWorldRect[2] - DOFWorldRect[0];
							DOFPendingVisionH = DOFWorldRect[3] - DOFWorldRect[1];
						}
						else
						{
							DOFPendingVisionX = DOFPendingVisionY = 0;
							DOFPendingVisionW = CurDesc.Width;
							DOFPendingVisionH = CurDesc.Height;
						}
						static bool Logged = false;
						if (!Logged)
						{
							Logged = true;
							std::ofstream Log(Settings::LogPath(), std::ios::app);
							if (Log)
								Log << "SC_DOFDEPTH: night vision composite deferred past the vision/grain composite (left RT "
								    << CurDesc.Width << "x" << CurDesc.Height
								    << ", world depth rect " << DOFPendingVisionW << "x" << DOFPendingVisionH
								    << "@" << DOFPendingVisionX << "," << DOFPendingVisionY << ")\n";
						}
					}
					BB->Release();
				}
			}
			CurRT->Release();
		}
	}
}

void Dof::OnRenderTargetSet(IDirect3DSurface9 *RTInterface)
{
	if (RTInterface != nullptr)
	{
		D3DSURFACE_DESC VPDesc = {};
		if (SUCCEEDED(RTInterface->GetDesc(&VPDesc)))
		{
			DOFCachedVP.X = 0;
			DOFCachedVP.Y = 0;
			DOFCachedVP.Width = VPDesc.Width;
			DOFCachedVP.Height = VPDesc.Height;
			DOFCachedVP.MinZ = 0.0f;
			DOFCachedVP.MaxZ = 1.0f;
			DOFCachedVPValid = true;
		}
	}
}

void Dof::RedirectZStencil(IDirect3DSurface9 *&ZStencilInterface)
{
	if (ZStencilInterface == DOFDepthSurfMain && DOFDepthLiveIsScratch && DOFDepthSurfScratch != nullptr)
		ZStencilInterface = DOFDepthSurfScratch;
}

void Dof::OnZStencilSet(IDirect3DSurface9 *ZStencilInterface)
{
	DOFCurrentDSMainZ = (ZStencilInterface == DOFDepthSurfMain || (DOFDepthSurfScratch != nullptr && ZStencilInterface == DOFDepthSurfScratch));
}

void Dof::OnGetDepthStencil(IDirect3DSurface9 *&SurfaceInterface)
{
	if (SurfaceInterface != nullptr && SurfaceInterface == DOFDepthSurfScratch && DOFDepthSurfMain != nullptr)
	{
		SurfaceInterface->Release();
		SurfaceInterface = DOFDepthSurfMain;
		SurfaceInterface->AddRef();
	}
}

void Dof::OnSetViewport(const D3DVIEWPORT9 *pViewport)
{
	DOFCachedVP.X = pViewport->X;
	DOFCachedVP.Y = pViewport->Y;
	DOFCachedVP.Width = pViewport->Width;
	DOFCachedVP.Height = pViewport->Height;
	DOFCachedVP.MinZ = pViewport->MinZ;
	DOFCachedVP.MaxZ = pViewport->MaxZ;
	DOFCachedVPValid = true;
}

// INTZ lets the composite sample the main z; it carries the same D24S8 semantics.
IDirect3DSurface9 *Dof::OnCreateDepthStencil(IDirect3DDevice9 *Device, UINT Width, UINT Height, D3DFORMAT Format, D3DMULTISAMPLE_TYPE MultiSample)
{
	if (Dof::DepthMode() == 1 && !Dof::InitFailed() && MultiSample == D3DMULTISAMPLE_NONE)
	{
		IDirect3DSurface9 *BackBuffer = nullptr;
		bool IsMainZ = false;
		if (SUCCEEDED(Device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &BackBuffer)) && BackBuffer != nullptr)
		{
			D3DSURFACE_DESC BBDesc;
			BackBuffer->GetDesc(&BBDesc);
			BackBuffer->Release();
			IsMainZ = (Width == BBDesc.Width && Height == BBDesc.Height);
		}
		if (!IsMainZ && Width > 256 && Height > 256)
		{
			static UINT LoggedW = 0, LoggedH = 0;
			if (Width != LoggedW || Height != LoggedH)
			{
				LoggedW = Width; LoggedH = Height;
				std::ofstream Log(Settings::LogPath(), std::ios::app);
				if (Log)
					Log << "[DOFGEO] explicit depth-stencil " << Width << "x" << Height
					    << " != backbuffer -- NOT substituted (INTZ misses any depth rendered here)\n";
			}
		}
		if (IsMainZ)
		{
			ReleaseDepthStandIn(Device);
			IDirect3DTexture9 *DepthTex = nullptr;
			if (SUCCEEDED(Device->CreateTexture(Width, Height, 1, D3DUSAGE_DEPTHSTENCIL,
				static_cast<D3DFORMAT>(MAKEFOURCC('I', 'N', 'T', 'Z')), D3DPOOL_DEFAULT, &DepthTex, nullptr)) && DepthTex != nullptr)
			{
				IDirect3DSurface9 *DepthSurf = nullptr;
				if (SUCCEEDED(DepthTex->GetSurfaceLevel(0, &DepthSurf)) && DepthSurf != nullptr)
				{
					DOFDepthTex = DepthTex;
					static bool Logged = false;
					if (!Logged)
					{
						Logged = true;
						std::ofstream Log(Settings::LogPath(), std::ios::app);
						if (Log)
							Log << "SC_DOFDEPTH: main z-buffer " << Width << "x" << Height
							    << " substituted with an INTZ depth texture (game format was 0x"
							    << std::hex << Format << std::dec << ")\n";
					}
					return DepthSurf;
				}
				DepthTex->Release();
			}
			else
			{
				Dof::MarkInitFailed();
				std::ofstream Log(Settings::LogPath(), std::ios::app);
				if (Log)
					Log << "SC_DOFDEPTH ERROR: INTZ depth texture creation failed (no driver support?) -- depth-LUT DOF disabled\n";
			}
		}
	}
	else if (Dof::DepthMode() == 1 && !Dof::InitFailed() && MultiSample != D3DMULTISAMPLE_NONE)
	{
		static bool Logged = false;
		if (!Logged)
		{
			Logged = true;
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "SC_DOFDEPTH: main z-buffer is multisampled -- INTZ substitution skipped, depth-LUT DOF unavailable\n";
		}
	}

	return nullptr;
}

namespace Dof
{
	bool MainZBound()             { return DOFCurrentDSMainZ; }
	void SetUsesWBuffer(bool On)  { GameUsesWBuffer = On; }
	void SetZFuncAlways(bool On)  { CurrentZFuncIsAlways = On; }
	void OnZStencilUnbound()      { DOFCurrentDSMainZ = false; }

	const char *DescribeBoundDepth(IDirect3DSurface9 *CurrentDS)
	{
		if (CurrentDS == DOFDepthSurfMain)
			return " ds=OURS";
		if (DOFDepthSurfScratch != nullptr && CurrentDS == DOFDepthSurfScratch)
			return " ds=SCRATCH";
		return " ds=other";
	}

	IDirect3DVertexShader9 *BlurVertexShader() { return BlurVS; }
	IDirect3DPixelShader9  *BlurTapShader()    { return BlurTapPS; }
	IDirect3DTexture9      *BlurTarget(int Index) { return (Index == 0 || Index == 1) ? BlurTex[Index] : nullptr; }
}
