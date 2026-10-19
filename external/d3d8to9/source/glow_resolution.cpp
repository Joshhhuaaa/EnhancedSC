#include "glow_resolution.hpp"
#include "d3dx9.hpp"
#include "settings.hpp"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <utility>

// The stock chain is 256 at every resolution. This one starts at the power of two at or above 0.4x the source
// width (256 at 640, capped at 2048) and keeps the stock blur width: before each level's stock 3x3 taps, a tent
// as wide as one stock texel stands in for the coarse texels they used to land on.
namespace
{
	constexpr UINT StockSize = 256;
	constexpr UINT MaxSize = 2048;
	constexpr float StockWidthRatio = 256.0f / 640.0f;
	constexpr int Levels = 4;
	constexpr float StockTapWeight = 28.0f / 255.0f; // D3DDrv truncates each tap's 1/9 to a vertex color byte

	const char ShaderSource[] = R"(
sampler2D S0 : register(s0);
sampler2D S1 : register(s1);
sampler2D S2 : register(s2);
sampler2D S3 : register(s3);
float4 Tap[9] : register(c0);

float4 Mean4PS(float2 UV : TEXCOORD0) : COLOR
{
	float4 C = 0;
	for (int i = 0; i < 4; i++)
		C += tex2D(S0, UV + Tap[i].xy) * Tap[i].z;
	return C;
}

float4 Box9PS(float2 UV : TEXCOORD0) : COLOR
{
	float4 C = 0;
	for (int i = 0; i < 9; i++)
		C += tex2D(S0, UV + Tap[i].xy) * Tap[i].z;
	return C;
}

float4 SumPS(float2 UV : TEXCOORD0) : COLOR
{
	return saturate((tex2D(S0, UV) + tex2D(S1, UV) + tex2D(S2, UV) + tex2D(S3, UV)) * Tap[0].x);
}

// The Xbox night vision extraction LUT: each channel passes at 0.5 and ramps from 100/255 to 126/255.
// Thresholding every tap before the mean gives coverage, which the point-sampled stock flickers around.
float4 ExtractPS(float2 UV : TEXCOORD0) : COLOR
{
	float4 C = 0;
	for (int i = 0; i < 4; i++)
	{
		float4 T = tex2D(S0, UV + Tap[i].xy);
		C += step(0.5, T) * (0.2868 + 0.2092 * T) * Tap[i].z;
	}
	return C;
}
)";

	IDirect3DTexture9 *ChainSource = nullptr; // the game's, valid for one GlowPostProcessing
	IDirect3DTexture9 *ChainSum = nullptr;
	bool ChainNV = false;
	bool ChainRan = false;
	bool ChainReady = false;

	IDirect3DPixelShader9 *Mean4PS = nullptr;
	IDirect3DPixelShader9 *Box9PS = nullptr;
	IDirect3DPixelShader9 *SumPS = nullptr;
	IDirect3DPixelShader9 *ExtractPS = nullptr;
	bool ShadersFailed = false;

	IDirect3DTexture9 *Work[Levels][2] = {}; // DEFAULT pool
	IDirect3DTexture9 *Total = nullptr;
	IDirect3DStateBlock9 *StateBlock = nullptr;
	UINT Size = 0;
	UINT MaxTextureSize = 0;
	UINT LoggedSize = 0;
	bool LoggedNV = false;
	bool TargetsFailed = false;

	template <typename T>
	void Drop(T *&Object)
	{
		if (Object != nullptr)
			Object->Release();
		Object = nullptr;
	}

	void LogChain(const char *What, UINT N)
	{
		std::ofstream File(Settings::LogPath(), std::ios::app);
		if (File)
			File << "SC_GLOWRES: " << What << " " << N << " -> " << (N >> (Levels - 1)) << " (stock 256 -> 32)\n";
	}

	// The composite leaves the sum bound in place of the game's texture, and a bound DEFAULT-pool texture fails Reset
	void UnbindTotal()
	{
		IDirect3DDevice9 *Device = nullptr;
		if (Total == nullptr || FAILED(Total->GetDevice(&Device)))
			return;
		for (DWORD S = 0; S < 8; S++)
		{
			IDirect3DBaseTexture9 *Bound = nullptr;
			if (SUCCEEDED(Device->GetTexture(S, &Bound)) && Bound != nullptr)
			{
				if (Bound == Total)
					Device->SetTexture(S, nullptr);
				Bound->Release();
			}
		}
		Device->Release();
	}

	void ReleaseTargets()
	{
		UnbindTotal();
		for (auto &Pair : Work)
		{
			Drop(Pair[0]);
			Drop(Pair[1]);
		}
		Drop(Total);
		Drop(StateBlock);
		Size = 0;
	}

	bool EnsureShaders(IDirect3DDevice9 *Device)
	{
		if (Mean4PS != nullptr && Box9PS != nullptr && SumPS != nullptr && ExtractPS != nullptr)
			return true;
		if (ShadersFailed || D3DXCompileShader == nullptr)
			return false;

		struct Entry { const char *Name; IDirect3DPixelShader9 **Target; };
		const Entry Entries[] = { { "Mean4PS", &Mean4PS }, { "Box9PS", &Box9PS }, { "SumPS", &SumPS }, { "ExtractPS", &ExtractPS } };
		for (const Entry &E : Entries)
		{
			LPD3DXBUFFER Bytecode = nullptr, Errors = nullptr;
			HRESULT hr = D3DXCompileShader(ShaderSource, static_cast<UINT>(std::strlen(ShaderSource)), nullptr, nullptr,
				E.Name, "ps_2_0", 0, &Bytecode, &Errors, nullptr);
			if (SUCCEEDED(hr))
				hr = Device->CreatePixelShader(static_cast<const DWORD *>(Bytecode->GetBufferPointer()), E.Target);
			if (FAILED(hr))
			{
				std::ofstream File(Settings::LogPath(), std::ios::app);
				if (File)
				{
					File << "SC_GLOWRES ERROR: " << E.Name << " failed hr=0x" << std::hex << static_cast<unsigned long>(hr)
					     << std::dec << " -- the stock glow chain stays\n";
					if (Errors != nullptr)
						File << "  D3DX: " << static_cast<const char *>(Errors->GetBufferPointer()) << "\n";
				}
				ShadersFailed = true;
			}
			Drop(Bytecode);
			Drop(Errors);
			if (ShadersFailed)
			{
				Drop(Mean4PS);
				Drop(Box9PS);
				Drop(SumPS);
				Drop(ExtractPS);
				return false;
			}
		}
		return true;
	}

	UINT ChainSize(IDirect3DDevice9 *Device, UINT SourceWidth)
	{
		if (MaxTextureSize == 0)
		{
			D3DCAPS9 Caps = {};
			MaxTextureSize = SUCCEEDED(Device->GetDeviceCaps(&Caps))
				? (std::min)({ MaxSize, static_cast<UINT>(Caps.MaxTextureWidth), static_cast<UINT>(Caps.MaxTextureHeight) })
				: StockSize;
		}

		UINT N = StockSize;
		while (N < SourceWidth * StockWidthRatio && N * 2 <= MaxTextureSize)
			N *= 2;
		return N;
	}

	bool CreateTarget(IDirect3DDevice9 *Device, UINT N, IDirect3DTexture9 *&Texture)
	{
		return SUCCEEDED(Device->CreateTexture(N, N, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &Texture, nullptr));
	}

	bool EnsureTargets(IDirect3DDevice9 *Device, UINT N)
	{
		if (Size == N)
			return true;
		if (TargetsFailed)
			return false;

		ReleaseTargets();
		bool Ok = CreateTarget(Device, N, Total);
		for (int i = 0; Ok && i < Levels; i++)
			Ok = CreateTarget(Device, N >> i, Work[i][0]) && CreateTarget(Device, N >> i, Work[i][1]);
		Ok = Ok && SUCCEEDED(Device->CreateStateBlock(D3DSBT_ALL, &StateBlock));
		if (!Ok)
		{
			ReleaseTargets();
			TargetsFailed = true;
			LogChain("could not create the glow chain", N);
			return false;
		}

		Size = N;
		if (LoggedSize != N)
		{
			LogChain("glow chain", N);
			LoggedSize = N;
		}
		return true;
	}

	void SetInvariantState(IDirect3DDevice9 *Device)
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
		Device->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);

		for (DWORD S = 0; S < Levels; S++)
		{
			Device->SetRenderState(static_cast<D3DRENDERSTATETYPE>(D3DRS_WRAP0 + S), 0);
			Device->SetSamplerState(S, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
			Device->SetSamplerState(S, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
			Device->SetSamplerState(S, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
			Device->SetSamplerState(S, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
			Device->SetSamplerState(S, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
			Device->SetSamplerState(S, D3DSAMP_SRGBTEXTURE, FALSE);
		}

		Device->SetVertexShader(nullptr);
		Device->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);
	}

	// Pre-transformed, so each pixel centre samples its own uv point
	void Draw(IDirect3DDevice9 *Device, IDirect3DTexture9 *Target, UINT N)
	{
		IDirect3DSurface9 *Surface = nullptr;
		if (FAILED(Target->GetSurfaceLevel(0, &Surface)))
			return;
		Device->SetRenderTarget(0, Surface);
		Surface->Release();

		struct Vertex { float X, Y, Z, RHW, U, V; };
		const float E = static_cast<float>(N) - 0.5f;
		const Vertex Quad[4] =
		{
			{ -0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 0.0f },
			{ E,     -0.5f, 0.0f, 1.0f, 1.0f, 0.0f },
			{ -0.5f, E,     0.0f, 1.0f, 0.0f, 1.0f },
			{ E,     E,     0.0f, 1.0f, 1.0f, 1.0f },
		};
		Device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, Quad, sizeof(Vertex));
	}

	// The mean of four taps D target texels out on both axes
	void Diagonal(IDirect3DDevice9 *Device, IDirect3DTexture9 *Target, UINT N, IDirect3DTexture9 *Source, float D,
		IDirect3DPixelShader9 *Shader = Mean4PS)
	{
		const float O = D / N;
		const float Taps[4][4] = { { -O, -O, 0.25f, 0.0f }, { O, -O, 0.25f, 0.0f }, { -O, O, 0.25f, 0.0f }, { O, O, 0.25f, 0.0f } };
		Device->SetPixelShader(Shader);
		Device->SetPixelShaderConstantF(0, &Taps[0][0], 4);
		Device->SetTexture(0, Source);
		Draw(Device, Target, N);
	}

	// The stock blur: 3x3 taps one stock texel apart
	void StockBlur(IDirect3DDevice9 *Device, IDirect3DTexture9 *Target, UINT N, IDirect3DTexture9 *Source, UINT K)
	{
		const float O = static_cast<float>(K) / N;
		float Taps[9][4] = {};
		for (int i = 0; i < 9; i++)
		{
			Taps[i][0] = O * static_cast<float>(i % 3 - 1);
			Taps[i][1] = O * static_cast<float>(i / 3 - 1);
			Taps[i][2] = StockTapWeight;
		}
		Device->SetPixelShader(Box9PS);
		Device->SetPixelShaderConstantF(0, &Taps[0][0], 9);
		Device->SetTexture(0, Source);
		Draw(Device, Target, N);
	}

	// From the source, the taps cover the 1.25 to 2.5 source texels per texel; from the level above, its 2x2 block.
	// The tent is two boxes K texels wide: a 2-texel pair twice, then the 1, 2, .. K/4 offsets twice each.
	IDirect3DTexture9 *Level(IDirect3DDevice9 *Device, int I, IDirect3DTexture9 *From)
	{
		const UINT N = Size >> I;
		const UINT K = Size / StockSize;
		IDirect3DTexture9 *Current = Work[I][0];
		IDirect3DTexture9 *Spare = Work[I][1];

		Diagonal(Device, Current, N, From, 0.25f, I == 0 && ChainNV ? ExtractPS : Mean4PS);
		Diagonal(Device, Spare, N, Current, 0.5f);
		std::swap(Current, Spare);
		for (UINT D = 1; D * 4 <= K; D *= 2)
		{
			for (int Twice = 0; Twice < 2; Twice++)
			{
				Diagonal(Device, Spare, N, Current, static_cast<float>(D));
				std::swap(Current, Spare);
			}
		}
		StockBlur(Device, Spare, N, Current, K);
		return Spare;
	}

	bool Run(IDirect3DDevice9 *Device)
	{
		D3DSURFACE_DESC Desc = {};
		if (FAILED(ChainSource->GetLevelDesc(0, &Desc)))
			return false;

		const UINT N = ChainSize(Device, Desc.Width);
		if (N <= StockSize || Device->TestCooperativeLevel() != D3D_OK || !EnsureShaders(Device) || !EnsureTargets(Device, N))
			return false;

		IDirect3DSurface9 *SavedTarget = nullptr;
		IDirect3DSurface9 *SavedDepth = nullptr;
		if (FAILED(Device->GetRenderTarget(0, &SavedTarget)) || SavedTarget == nullptr)
			return false;
		Device->GetDepthStencilSurface(&SavedDepth);
		StateBlock->Capture();

		Device->SetDepthStencilSurface(nullptr);
		SetInvariantState(Device);

		IDirect3DTexture9 *Results[Levels] = {};
		IDirect3DTexture9 *From = ChainSource;
		for (int i = 0; i < Levels; i++)
			From = Results[i] = Level(Device, i, From);

		// The Xbox night vision sum averages its levels at 64/255 each
		const float Weight[4] = { ChainNV ? 64.0f / 255.0f : 1.0f, 0.0f, 0.0f, 0.0f };
		Device->SetPixelShader(SumPS);
		Device->SetPixelShaderConstantF(0, Weight, 1);
		for (DWORD S = 0; S < Levels; S++)
			Device->SetTexture(S, Results[S]);
		Draw(Device, Total, N);

		// Render target first, since it resets the viewport, then the game's remaining state
		Device->SetRenderTarget(0, SavedTarget);
		Device->SetDepthStencilSurface(SavedDepth);
		StateBlock->Apply();
		Drop(SavedTarget);
		Drop(SavedDepth);
		if (ChainNV && !LoggedNV)
		{
			LogChain("night vision glow chain", N);
			LoggedNV = true;
		}
		return true;
	}
}

void GlowResolution::SetChain(IDirect3DTexture9 *Source, IDirect3DTexture9 *Sum, bool NightVision)
{
	ChainSource = Source;
	ChainSum = Sum;
	ChainNV = NightVision;
	ChainRan = false;
	ChainReady = false;
}

IDirect3DBaseTexture9 *GlowResolution::OnBind(IDirect3DDevice9 *Device, DWORD Stage, IDirect3DBaseTexture9 *Texture)
{
	// In night vision the blurs read the sum's target on stage 0 first; only the composite binds it on stage 2
	if (Texture == nullptr || ChainSource == nullptr || Texture != ChainSum || (ChainNV && Stage != 2))
		return Texture;

	if (!ChainRan)
	{
		ChainRan = true;
		ChainReady = Run(Device);
	}
	return ChainReady ? Total : Texture;
}

void GlowResolution::OnDeviceLost()
{
	ReleaseTargets();
	SetChain(nullptr, nullptr, false);
	TargetsFailed = false;
}

DWORD GlowResolution::InternalRefs()
{
	DWORD Refs = 0;
	for (const auto &Pair : Work)
		Refs += (Pair[0] != nullptr) + (Pair[1] != nullptr);
	Refs += (Total != nullptr) + (StateBlock != nullptr);
	Refs += (Mean4PS != nullptr) + (Box9PS != nullptr) + (SumPS != nullptr) + (ExtractPS != nullptr);
	return Refs;
}

void GlowResolution::Shutdown()
{
	OnDeviceLost();
	Drop(Mean4PS);
	Drop(Box9PS);
	Drop(SumPS);
	Drop(ExtractPS);
}
