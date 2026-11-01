// Xbox pyramid bloom (ApplyScreenBlurDOF branch 1): per-channel bright-pass into 512^2, blurred down
// 256/128/64/32, the four levels added ONE:ONE before the HUD. The Xbox skips it in night vision.

#include "d3dx9.hpp"
#include "d3d8to9.hpp"
#include "settings.hpp"

#include "bloom.hpp"
#include "dof.hpp"
#include "postfx.hpp"

#include <cstring>
#include <fstream>

// The Xbox LUT (FUN_00105cb0(0xF0, 0, 0xFF, 0x20)): each channel 240..255 -> 0..32, 0 below.
static const char SC_BLOOM_HLSL[] =
	"uniform float4 bloomTap : register(c40);\n"
	"sampler tex0 : register(s0);\n"
	"sampler tex1 : register(s1);\n"
	"sampler tex2 : register(s2);\n"
	"sampler tex3 : register(s3);\n"
	"float3 BrightPass(float3 c)\n"
	"{\n"
	"    return saturate((c - 240.0 / 255.0) * (32.0 / 15.0));\n"
	"}\n"
	"float4 BloomDownPS(float2 uv : TEXCOORD0) : COLOR\n"
	"{\n"
	"    float3 sum = 0.0;\n"
	"    [unroll] for (int y = 0; y < 4; ++y)\n"
	"        [unroll] for (int x = 0; x < 4; ++x)\n"
	"            sum += tex2D(tex0, uv + (float2(x, y) - 1.5) * bloomTap.xy).rgb;\n"
	"    return float4(sum * (1.0 / 16.0), 1.0);\n"
	"}\n"
	"float4 BloomBrightPassPS(float2 uv : TEXCOORD0) : COLOR\n"
	"{\n"
	"    return float4(BrightPass(tex2D(tex0, uv).rgb), 1.0);\n"
	"}\n"
	"float4 BloomCombinePS(float2 uv : TEXCOORD0) : COLOR\n"
	"{\n"
	"    return float4(tex2D(tex0, uv).rgb + tex2D(tex1, uv).rgb + tex2D(tex2, uv).rgb + tex2D(tex3, uv).rgb, 1.0);\n"
	"}\n";

namespace
{
	bool BloomEnabled = true;
	bool BloomInitFailed = false;
	bool BloomAppliedThisFrame = false;
	bool BloomLoggedActive = false;
	IDirect3DPixelShader9 *DownPS = nullptr;
	IDirect3DPixelShader9 *BrightPassPS = nullptr;
	IDirect3DPixelShader9 *CombinePS = nullptr;
	IDirect3DTexture9 *XboxResTex = nullptr;     // the frame at the Xbox's 480 lines
	UINT XboxResW = 0, XboxResH = 0;
	IDirect3DTexture9 *LevelTex[8] = {};         // V/H pairs: 256, 128, 64, 32
	const UINT LevelSize[4] = { 256, 128, 64, 32 };

	bool EnsureShaders(IDirect3DDevice9 *Device)
	{
		struct Entry { const char *Name; IDirect3DPixelShader9 **Target; };
		const Entry Entries[] =
		{
			{ "BloomDownPS",       &DownPS },
			{ "BloomBrightPassPS", &BrightPassPS },
			{ "BloomCombinePS",    &CombinePS },
		};
		for (const Entry &E : Entries)
		{
			if (*E.Target != nullptr)
				continue;
			if (D3DXCompileShader == nullptr)
			{
				BloomInitFailed = true;
				return false;
			}
			LPD3DXBUFFER Bytecode = nullptr, Errors = nullptr;
			HRESULT hr = D3DXCompileShader(SC_BLOOM_HLSL, static_cast<UINT>(std::strlen(SC_BLOOM_HLSL)),
				nullptr, nullptr, E.Name, "ps_3_0", 0, &Bytecode, &Errors, nullptr);
			if (SUCCEEDED(hr) && Bytecode != nullptr)
				hr = Device->CreatePixelShader(static_cast<const DWORD *>(Bytecode->GetBufferPointer()), E.Target);
			if (FAILED(hr) || *E.Target == nullptr)
			{
				BloomInitFailed = true;
				std::ofstream Log(Settings::LogPath(), std::ios::app);
				if (Log)
				{
					Log << "SC_BLOOM ERROR: " << E.Name << " failed hr=0x" << std::hex
					    << static_cast<unsigned long>(hr) << std::dec << " -- bloom disabled\n";
					if (Errors != nullptr)
						Log << "  D3DX: " << static_cast<const char *>(Errors->GetBufferPointer()) << "\n";
				}
			}
			if (Bytecode != nullptr)
				Bytecode->Release();
			if (Errors != nullptr)
				Errors->Release();
			if (BloomInitFailed)
				return false;
		}
		return true;
	}

	bool EnsureTargets(IDirect3DDevice9 *Device, UINT Width, UINT Height, D3DFORMAT Format)
	{
		const UINT ResH = (Height < 480) ? Height : 480;
		const UINT ResW = (Width * ResH + Height / 2) / Height;
		if (XboxResTex != nullptr && (XboxResW != ResW || XboxResH != ResH))
		{
			XboxResTex->Release();
			XboxResTex = nullptr;
		}
		if (XboxResTex == nullptr)
		{
			if (FAILED(Device->CreateTexture(ResW, ResH, 1, D3DUSAGE_RENDERTARGET, Format,
				D3DPOOL_DEFAULT, &XboxResTex, nullptr)))
			{
				XboxResTex = nullptr;
				return false;
			}
			XboxResW = ResW;
			XboxResH = ResH;
		}
		for (int i = 0; i < 8; ++i)
		{
			if (LevelTex[i] != nullptr)
				continue;
			const UINT Size = LevelSize[i / 2];
			if (FAILED(Device->CreateTexture(Size, Size, 1, D3DUSAGE_RENDERTARGET, Format,
				D3DPOOL_DEFAULT, &LevelTex[i], nullptr)))
			{
				LevelTex[i] = nullptr;
				static bool Logged = false;
				if (!Logged)
				{
					Logged = true;
					std::ofstream Log(Settings::LogPath(), std::ios::app);
					if (Log)
						Log << "SC_BLOOM ERROR: level RT " << Size << "^2 creation failed (retrying; further failures not logged)\n";
				}
				return false;
			}
		}
		return true;
	}

	void DrawQuad(IDirect3DDevice9 *Device, UINT DstW, UINT DstH)
	{
		struct QuadVertex { float x, y, z, u, v; };
		const float ox = -1.0f / static_cast<float>(DstW);
		const float oy = 1.0f / static_cast<float>(DstH);
		const QuadVertex Quad[4] =
		{
			{ -1.0f + ox,  1.0f + oy, 0.0f, 0.0f, 0.0f },
			{  1.0f + ox,  1.0f + oy, 0.0f, 1.0f, 0.0f },
			{ -1.0f + ox, -1.0f + oy, 0.0f, 0.0f, 1.0f },
			{  1.0f + ox, -1.0f + oy, 0.0f, 1.0f, 1.0f },
		};
		Device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, Quad, sizeof(QuadVertex));
	}

	bool BindTarget(IDirect3DDevice9 *Device, IDirect3DTexture9 *Tex)
	{
		IDirect3DSurface9 *Surf = nullptr;
		if (FAILED(Tex->GetSurfaceLevel(0, &Surf)) || Surf == nullptr)
			return false;
		const bool Ok = SUCCEEDED(Device->SetRenderTarget(0, Surf));
		Surf->Release();
		return Ok;
	}

	void BlurPass(IDirect3DDevice9 *Device, IDirect3DTexture9 *Src, UINT SrcSize, IDirect3DTexture9 *Dst, UINT DstSize, bool Horizontal, float HorizScale)
	{
		if (!BindTarget(Device, Dst))
			return;
		const float Offset[4] =
		{
			Horizontal ? HorizScale / static_cast<float>(SrcSize) : 0.0f,
			Horizontal ? 0.0f : 1.0f / static_cast<float>(SrcSize),
			0.0f, 0.0f
		};
		Device->SetPixelShaderConstantF(40, Offset, 1);
		Device->SetTexture(0, Src);
		DrawQuad(Device, DstSize, DstSize);
	}

	bool NightVisionNow()
	{
		return (SCDOFPhase2Active & 2) != 0 && GetTickCount64() - SCDOFLastParamMs <= 10000;
	}

	bool ApplyChain(IDirect3DDevice9 *Device, IDirect3DSurface9 *BackBuffer, UINT Width, UINT Height, const RECT *Corner)
	{
		IDirect3DTexture9 *const Scene = PostFX::SceneCopy();
		IDirect3DTexture9 *const Pass512 = Dof::BlurTarget(0);
		IDirect3DVertexShader9 *const VS = Dof::BlurVertexShader();
		IDirect3DPixelShader9 *const TapPS = Dof::BlurTapShader();
		if (Scene == nullptr || Pass512 == nullptr || VS == nullptr || TapPS == nullptr)
			return false;

		IDirect3DSurface9 *SceneSurf = nullptr;
		if (FAILED(Scene->GetSurfaceLevel(0, &SceneSurf)) || SceneSurf == nullptr)
			return false;
		const bool Copied = SUCCEEDED(Device->StretchRect(BackBuffer, Corner, SceneSurf, nullptr, D3DTEXF_NONE));
		SceneSurf->Release();
		if (!Copied)
			return false;

		Device->SetVertexShader(VS);

		// The Xbox thresholds a bilinear tap of its 640x480 frame, so thin highlights are averaged out first.
		if (!BindTarget(Device, XboxResTex))
			return false;
		const float Tap[4] = { 0.25f / static_cast<float>(XboxResW), 0.25f / static_cast<float>(XboxResH), 0.0f, 0.0f };
		Device->SetPixelShaderConstantF(40, Tap, 1);
		Device->SetPixelShader(DownPS);
		Device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
		Device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
		Device->SetTexture(0, Scene);
		DrawQuad(Device, XboxResW, XboxResH);
		Device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
		Device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);

		if (!BindTarget(Device, Pass512))
			return false;
		Device->SetPixelShader(BrightPassPS);
		Device->SetTexture(0, XboxResTex);
		DrawQuad(Device, 512, 512);

		// Keeps the Xbox's 4:3 angular kernel under Hor+ widescreen.
		float HorizScale = (static_cast<float>(Height) * (4.0f / 3.0f)) / static_cast<float>(Width);
		if (HorizScale > 1.0f)
			HorizScale = 1.0f;

		Device->SetPixelShader(TapPS);
		IDirect3DTexture9 *Src = Pass512;
		UINT SrcSize = 512;
		for (int Level = 0; Level < 4; ++Level)
		{
			IDirect3DTexture9 *const V = LevelTex[Level * 2];
			IDirect3DTexture9 *const H = LevelTex[Level * 2 + 1];
			const UINT Size = LevelSize[Level];
			BlurPass(Device, Src, SrcSize, V, Size, false, HorizScale);
			BlurPass(Device, V, Size, H, Size, true, HorizScale);
			Src = H;
			SrcSize = Size;
		}

		if (FAILED(Device->SetRenderTarget(0, BackBuffer)))
			return false;
		if (Corner != nullptr)
		{
			const D3DVIEWPORT9 Viewport = { static_cast<DWORD>(Corner->left), static_cast<DWORD>(Corner->top), Width, Height, 0.0f, 1.0f };
			Device->SetViewport(&Viewport);
		}
		Device->SetPixelShader(CombinePS);
		Device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
		Device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
		Device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
		Device->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
		Device->SetRenderState(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE);
		for (DWORD s = 0; s < 4; ++s)
			Device->SetTexture(s, LevelTex[s * 2 + 1]);
		// Override SMAA's point sampling to avoid drawing the 32^2 level as a block grid.
		Device->SetSamplerState(3, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
		Device->SetSamplerState(3, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
		DrawQuad(Device, Width, Height);
		Device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
		for (DWORD s = 0; s < 4; ++s)
			Device->SetTexture(s, nullptr);
		return true;
	}
}

void Bloom::Configure()
{
	if (const char *Val = Settings::Get("SC_BLOOM"))
		BloomEnabled = !(Val[0] == '0' || Val[0] == 'o' || Val[0] == 'O');
}

void Bloom::DisableForEditorHost()
{
	BloomEnabled = false;
}

void Bloom::OnMidFrame(IDirect3DDevice9 *Device, const UINT *WorldRect)
{
	if (!BloomEnabled || BloomInitFailed || BloomAppliedThisFrame || NightVisionNow())
		return;
	if (Device->TestCooperativeLevel() != D3D_OK)
		return;

	IDirect3DSurface9 *BackBuffer = nullptr;
	if (FAILED(Device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &BackBuffer)) || BackBuffer == nullptr)
		return;
	D3DSURFACE_DESC BBDesc;
	BackBuffer->GetDesc(&BBDesc);
	// Windowed non-native presents only the world's corner. Nothing redraws the rest, so bloom added there
	// builds up frame after frame and the blur carries it back over the corner's edges.
	const RECT World = { static_cast<LONG>(WorldRect[0]), static_cast<LONG>(WorldRect[1]),
		static_cast<LONG>(WorldRect[2]), static_cast<LONG>(WorldRect[3]) };
	const bool Corner = Display::Mode() >= 1 && WorldRect[2] > WorldRect[0] && WorldRect[3] > WorldRect[1] &&
		(WorldRect[2] - WorldRect[0] < BBDesc.Width || WorldRect[3] - WorldRect[1] < BBDesc.Height);
	const UINT Width = Corner ? WorldRect[2] - WorldRect[0] : BBDesc.Width;
	const UINT Height = Corner ? WorldRect[3] - WorldRect[1] : BBDesc.Height;
	if (!PostFX::EnsureResources(Device, BBDesc.Width, BBDesc.Height, BBDesc.Format) ||
		PostFX::StateBlock() == nullptr || PostFX::QuadDecl() == nullptr ||
		!EnsureShaders(Device) || !EnsureTargets(Device, Width, Height, BBDesc.Format))
	{
		BackBuffer->Release();
		return;
	}

	IDirect3DSurface9 *SavedRT = nullptr, *SavedDS = nullptr;
	Device->GetRenderTarget(0, &SavedRT);
	Device->GetDepthStencilSurface(&SavedDS);
	PostFX::StateBlock()->Capture();
	Device->SetDepthStencilSurface(nullptr);
	PostFX::ApplyInvariantState(Device, BBDesc.Width, BBDesc.Height);

	// Nested BeginScene fails harmlessly; only end a scene we opened.
	const bool OpenedScene = SUCCEEDED(Device->BeginScene());
	const bool Applied = ApplyChain(Device, BackBuffer, Width, Height, Corner ? &World : nullptr);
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

	BloomAppliedThisFrame = true;
	if (Applied && !BloomLoggedActive)
	{
		BloomLoggedActive = true;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << "SC_BLOOM: pre-HUD pyramid bloom engaged (" << Width << "x" << Height << (Corner ? " corner" : "") << ")\n";
	}
}

void Bloom::OnPresentFrameReset()
{
	BloomAppliedThisFrame = false;
}

void Bloom::OnDeviceLost()
{
	if (XboxResTex != nullptr)
	{
		XboxResTex->Release();
		XboxResTex = nullptr;
	}
	for (IDirect3DTexture9 *&Tex : LevelTex)
	{
		if (Tex != nullptr)
		{
			Tex->Release();
			Tex = nullptr;
		}
	}
}

void Bloom::Shutdown()
{
	OnDeviceLost();
	if (DownPS != nullptr)
	{
		DownPS->Release();
		DownPS = nullptr;
	}
	if (BrightPassPS != nullptr)
	{
		BrightPassPS->Release();
		BrightPassPS = nullptr;
	}
	if (CombinePS != nullptr)
	{
		CombinePS->Release();
		CombinePS = nullptr;
	}
}

DWORD Bloom::InternalDeviceRefs()
{
	DWORD Refs = 0;
	for (IDirect3DTexture9 *const Tex : LevelTex)
	{
		if (Tex != nullptr)
			++Refs;
	}
	if (XboxResTex != nullptr)
		++Refs;
	if (DownPS != nullptr)
		++Refs;
	if (BrightPassPS != nullptr)
		++Refs;
	if (CombinePS != nullptr)
		++Refs;
	return Refs;
}
