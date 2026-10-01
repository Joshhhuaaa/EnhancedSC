#include "smaa.hpp"
#include "smaa_resources.hpp"
#include "d3dx9.hpp"
#include "settings.hpp"

#include <fstream>

// Samplers and c44 match FusionFix; its pass-3 sRGB states are omitted (SC is not sRGB-managed).
namespace
{
	int  ActiveMode = 0;                          // SC_SMAA: 0 = off (default), 1 = on
	bool InitFailed = false;
	bool LoggedActive = false;

	IDirect3DTexture9 *EdgesTex = nullptr;        // DEFAULT pool
	IDirect3DTexture9 *BlendTex = nullptr;        // DEFAULT pool
	IDirect3DTexture9 *AreaTex = nullptr;         // MANAGED
	IDirect3DTexture9 *SearchTex = nullptr;       // MANAGED
	IDirect3DPixelShader9  *PS[3] = {};           // edge / weights / neighborhood
	IDirect3DVertexShader9 *VS[3] = {};
}

void Smaa::Configure()
{
	if (const char *Val = Settings::Get("SC_SMAA"))
		ActiveMode = (Val[0] == '0' || Val[0] == 'o' || Val[0] == 'O') ? 0 : 1;
}

// The editor's viewports present through additional swapchains and stay untouched.
void Smaa::Disable()
{
	ActiveMode = 0;
}

int Smaa::Mode()
{
	return ActiveMode;
}

bool Smaa::Want()
{
	return ActiveMode == 1 && !InitFailed;
}

// -1 means EnhancedSC has not spoken, so whatever SC_SMAA seeded at create stands.
void Smaa::OnLiveMode(long Requested)
{
	if (Requested >= 0)
		ActiveMode = (Requested != 0) ? 1 : 0;
}

bool Smaa::NeedsCompile()
{
	return Want() && PS[0] == nullptr;
}

void Smaa::MarkInitFailed()
{
	InitFailed = true;
}

// Compile errors disable SMAA for good; resource-creation failures stay retryable.
bool Smaa::EnsureShaders(IDirect3DDevice9 *Device)
{
	if (!Want() || (PS[0] != nullptr && VS[0] != nullptr))
		return true;

	static const char *const PSEntries[3] = { "DX9_SMAALumaEdgeDetectionPS", "DX9_SMAABlendingWeightCalculationPS", "DX9_SMAANeighborhoodBlendingPS" };
	static const char *const VSEntries[3] = { "DX9_SMAAEdgeDetectionVS", "DX9_SMAABlendingWeightCalculationVS", "DX9_SMAANeighborhoodBlendingVS" };
	for (int i = 0; i < 3; ++i)
	{
		for (int IsVS = 0; IsVS < 2; ++IsVS)
		{
			const char *const Entry = IsVS ? VSEntries[i] : PSEntries[i];
			const char *const Profile = IsVS ? "vs_3_0" : "ps_3_0";
			LPD3DXBUFFER Bytecode = nullptr, Errors = nullptr;
			HRESULT hr = D3DXCompileShader(reinterpret_cast<const char *>(SMAA_HLSL), SMAA_HLSL_len,
				nullptr, nullptr, Entry, Profile, 0, &Bytecode, &Errors, nullptr);
			if (SUCCEEDED(hr) && Bytecode != nullptr)
			{
				hr = IsVS
					? Device->CreateVertexShader(static_cast<const DWORD *>(Bytecode->GetBufferPointer()), &VS[i])
					: Device->CreatePixelShader(static_cast<const DWORD *>(Bytecode->GetBufferPointer()), &PS[i]);
			}
			if (FAILED(hr) || (IsVS ? static_cast<void *>(VS[i]) : static_cast<void *>(PS[i])) == nullptr)
			{
				InitFailed = true;
				std::ofstream Log(Settings::LogPath(), std::ios::app);
				if (Log)
				{
					Log << "SC_SMAA ERROR: " << Entry << " (" << Profile << ") failed hr=0x"
					    << std::hex << static_cast<unsigned long>(hr) << std::dec << " -- SMAA disabled\n";
					if (Errors != nullptr)
						Log << "  D3DX: " << static_cast<const char *>(Errors->GetBufferPointer()) << "\n";
				}
			}
			if (Bytecode != nullptr)
				Bytecode->Release();
			if (Errors != nullptr)
				Errors->Release();
			if (InitFailed)
				return false; // the caller drops the partially created pool
		}
	}
	return true;
}

bool Smaa::EnsureLookups(IDirect3DDevice9 *Device)
{
	if (Want() && AreaTex == nullptr &&
		FAILED(D3DXCreateTextureFromFileInMemoryEx(Device, SMAA_AREATEX_DDS, SMAA_AREATEX_DDS_len,
			160, 560, 1, 0, D3DFMT_UNKNOWN, D3DPOOL_MANAGED, D3DX_FILTER_NONE, D3DX_FILTER_NONE, 0, nullptr, nullptr, &AreaTex)))
	{
		InitFailed = true; // decode failures are not transient
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << "SC_SMAA ERROR: embedded AreaTex DDS failed to load -- SMAA disabled\n";
		return false;
	}
	if (Want() && SearchTex == nullptr &&
		FAILED(D3DXCreateTextureFromFileInMemoryEx(Device, SMAA_SEARCHTEX_DDS, SMAA_SEARCHTEX_DDS_len,
			64, 16, 1, 0, D3DFMT_UNKNOWN, D3DPOOL_MANAGED, D3DX_FILTER_NONE, D3DX_FILTER_NONE, 0, nullptr, nullptr, &SearchTex)))
	{
		InitFailed = true;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << "SC_SMAA ERROR: embedded SearchTex DDS failed to load -- SMAA disabled\n";
		return false;
	}
	return true;
}

bool Smaa::EnsureTargets(IDirect3DDevice9 *Device, UINT Width, UINT Height)
{
	if (Want() && EdgesTex == nullptr &&
		FAILED(Device->CreateTexture(Width, Height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &EdgesTex, nullptr)))
	{
		static bool Logged = false;
		if (!Logged)
		{
			Logged = true;
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "SC_SMAA ERROR: edges RT texture creation failed (retrying; further failures not logged)\n";
		}
		return false;
	}
	if (Want() && BlendTex == nullptr &&
		FAILED(Device->CreateTexture(Width, Height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &BlendTex, nullptr)))
	{
		static bool Logged = false;
		if (!Logged)
		{
			Logged = true;
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "SC_SMAA ERROR: blend RT texture creation failed (retrying; further failures not logged)\n";
		}
		return false;
	}
	return true;
}

void Smaa::LogReadyOnce(UINT Width, UINT Height)
{
	if (Want() && !LoggedActive && PS[2] != nullptr)
	{
		LoggedActive = true;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << "SC_SMAA: passes initialized " << Width << "x" << Height
			    << " (shaders compiled, lookup textures loaded)\n";
	}
}

bool Smaa::Ready()
{
	return Want() &&
		PS[0] != nullptr && PS[1] != nullptr && PS[2] != nullptr &&
		VS[0] != nullptr && VS[1] != nullptr && VS[2] != nullptr &&
		AreaTex != nullptr && SearchTex != nullptr &&
		EdgesTex != nullptr && BlendTex != nullptr;
}

bool Smaa::AcquireTargets(IDirect3DSurface9 *&Edges, IDirect3DSurface9 *&Blend)
{
	Edges = Blend = nullptr;
	if (EdgesTex == nullptr || BlendTex == nullptr)
		return false;
	EdgesTex->GetSurfaceLevel(0, &Edges);
	BlendTex->GetSurfaceLevel(0, &Blend);
	if (Edges == nullptr || Blend == nullptr)
	{
		if (Edges != nullptr)
		{
			Edges->Release();
			Edges = nullptr;
		}
		if (Blend != nullptr)
		{
			Blend->Release();
			Blend = nullptr;
		}
		return false;
	}
	return true;
}

// The scene-copy StretchRect doubles as an MSAA resolve, so SMAA input is always 1x.
void Smaa::ApplyPasses(IDirect3DDevice9 *Device, IDirect3DSurface9 *BackBuffer,
	IDirect3DSurface9 *SceneSurf, IDirect3DTexture9 *SceneCopy,
	IDirect3DSurface9 *EdgesSurf, IDirect3DSurface9 *BlendSurf, UINT Width, UINT Height)
{
	// The DX9_*VS entries pass POSITION through, so bake in the D3D9 half-pixel offset.
	struct SMAAVertex { float x, y, z, u, v; };
	const float ox = -1.0f / static_cast<float>(Width);
	const float oy = 1.0f / static_cast<float>(Height);
	const SMAAVertex Quad[4] =
	{
		{ -1.0f + ox,  1.0f + oy, 0.0f, 0.0f, 0.0f },
		{  1.0f + ox,  1.0f + oy, 0.0f, 1.0f, 0.0f },
		{ -1.0f + ox, -1.0f + oy, 0.0f, 0.0f, 1.0f },
		{  1.0f + ox, -1.0f + oy, 0.0f, 1.0f, 1.0f },
	};

	if (SUCCEEDED(Device->StretchRect(BackBuffer, nullptr, SceneSurf, nullptr, D3DTEXF_NONE)))
	{
		// SMAA requires both intermediate targets cleared every frame, alpha included.
		Device->SetRenderTarget(0, EdgesSurf);
		Device->Clear(0, nullptr, D3DCLEAR_TARGET, 0, 1.0f, 0);
		Device->SetVertexShader(VS[0]);
		Device->SetPixelShader(PS[0]);
		Device->SetTexture(0, SceneCopy);
		Device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, Quad, sizeof(SMAAVertex));

		Device->SetRenderTarget(0, BlendSurf);
		Device->Clear(0, nullptr, D3DCLEAR_TARGET, 0, 1.0f, 0);
		Device->SetVertexShader(VS[1]);
		Device->SetPixelShader(PS[1]);
		Device->SetTexture(1, EdgesTex);
		Device->SetTexture(2, AreaTex);
		Device->SetTexture(3, SearchTex);
		Device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, Quad, sizeof(SMAAVertex));

		Device->SetRenderTarget(0, BackBuffer);
		Device->SetVertexShader(VS[2]);
		Device->SetPixelShader(PS[2]);
		Device->SetTexture(0, SceneCopy);
		Device->SetTexture(4, BlendTex);
		Device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, Quad, sizeof(SMAAVertex));
	}
	else
	{
		static bool Logged = false;
		if (!Logged)
		{
			Logged = true;
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "SC_SMAA ERROR: backbuffer -> scene-copy StretchRect failed; SMAA skipped (further failures not logged)\n";
		}
	}
}

DWORD Smaa::InternalDeviceRefs()
{
	DWORD Refs = 0;
	if (EdgesTex != nullptr)
		++Refs;
	if (BlendTex != nullptr)
		++Refs;
	if (AreaTex != nullptr)
		++Refs;
	if (SearchTex != nullptr)
		++Refs;
	for (IDirect3DPixelShader9 *const Shader : PS)
	{
		if (Shader != nullptr)
			++Refs;
	}
	for (IDirect3DVertexShader9 *const Shader : VS)
	{
		if (Shader != nullptr)
			++Refs;
	}
	return Refs;
}

void Smaa::OnDeviceLost()
{
	if (EdgesTex != nullptr)
	{
		EdgesTex->Release();
		EdgesTex = nullptr;
	}
	if (BlendTex != nullptr)
	{
		BlendTex->Release();
		BlendTex = nullptr;
	}
}

void Smaa::Shutdown()
{
	if (AreaTex != nullptr)
	{
		AreaTex->Release();
		AreaTex = nullptr;
	}
	if (SearchTex != nullptr)
	{
		SearchTex->Release();
		SearchTex = nullptr;
	}
	for (IDirect3DPixelShader9 *&Shader : PS)
	{
		if (Shader != nullptr)
		{
			Shader->Release();
			Shader = nullptr;
		}
	}
	for (IDirect3DVertexShader9 *&Shader : VS)
	{
		if (Shader != nullptr)
		{
			Shader->Release();
			Shader = nullptr;
		}
	}
}
