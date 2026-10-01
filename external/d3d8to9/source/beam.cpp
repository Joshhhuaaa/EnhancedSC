/**
 * Copyright (C) 2015 Patrick Mours. All rights reserved.
 * License: https://github.com/crosire/d3d8to9#license
 */

#include "d3dx9.hpp"
#include "d3d8to9.hpp"
#include "shaderinfo.hpp"
#include "settings.hpp"
#include "debug.hpp"
#include "shadow.hpp"

#include "beam.hpp"

#include <assert.h>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <utility>

namespace
{

	IDirect3DTexture9 *CasterMapTexture = nullptr;           // held only between caster-pass enter and leave
	bool CurrentVSIsBeam = false;
	bool ShadowMapOnStage2 = false;
	float CasterPassLightView[16] = {};
	bool  CasterPassViewCaptured = false;
	int  BeamFixMode = 2;                          // SC_BEAM_FIX
	int  BeamOcclMode = 0;                         // SC_BEAM_OCCL
	int OmniCullGates = 7;   // SC_OMNI_CULLFIX_GATES: bit0 G1/G2, bit1 omni zone, bit2 beam-family zone

	struct BeamProjCacheEntry
	{
		float TexGen[16]; // c18-c21
		float Proj[16];   // c22-c25
	};
	std::unordered_map<void *, BeamProjCacheEntry> BeamProjCache; // key: stage-0 texture identity (non-owning)
	bool  BeamProjOverridden = false;
	float BeamSavedProj[16] = {};
	IDirect3DBaseTexture9 *LastBeamOcclTex = nullptr; // identity only, never dereferenced

	IDirect3DPixelShader9 *BeamPS = nullptr;
	static constexpr int BEAM_SNAPSHOT_RING = 4;           // engine light cap (cmp eax,3)
	IDirect3DTexture9     *BeamSnapshotTex[BEAM_SNAPSHOT_RING] = {}; // default pool
	float BeamSnapshotLightView[BEAM_SNAPSHOT_RING][16] = {};
	bool  BeamSnapshotSlotValid[BEAM_SNAPSHOT_RING] = {};
	IDirect3DPixelShader9 *BeamSnapshotCopyPS = nullptr;
	bool BeamSnapshotBound = false;
	IDirect3DBaseTexture9 *BeamSnapshotSavedTex = nullptr; // owning ref while bound

	std::unordered_map<void *, std::array<float, 16>> BeamLightViewCache; // stage-0 texture -> learned light view
	bool   BeamAnchorValid = false;
	double BeamClipToWorld[16] = {};                       // inverse of receiver world->clip (row-major)
	float  BeamSnapshotLightPos[BEAM_SNAPSHOT_RING][3] = {};
}

static bool InvertMatrix4x4(const double In[16], double Out[16])
{
	double A[4][8] = {};
	for (int i = 0; i < 4; ++i)
	{
		for (int j = 0; j < 4; ++j)
			A[i][j] = In[i * 4 + j];
		A[i][4 + i] = 1.0;
	}
	for (int c = 0; c < 4; ++c)
	{
		int Pivot = c;
		for (int r = c + 1; r < 4; ++r)
			if (std::fabs(A[r][c]) > std::fabs(A[Pivot][c]))
				Pivot = r;
		if (std::fabs(A[Pivot][c]) < 1e-12)
			return false;
		if (Pivot != c)
			for (int j = 0; j < 8; ++j)
				std::swap(A[c][j], A[Pivot][j]);
		const double Inv = 1.0 / A[c][c];
		for (int j = 0; j < 8; ++j)
			A[c][j] *= Inv;
		for (int r = 0; r < 4; ++r)
		{
			if (r == c)
				continue;
			const double F = A[r][c];
			for (int j = 0; j < 8; ++j)
				A[r][j] -= F * A[c][j];
		}
	}
	for (int i = 0; i < 4; ++i)
		for (int j = 0; j < 4; ++j)
			Out[i * 4 + j] = A[i][4 + j];
	return true;
}
// The first shadow-receiver draw renders world-space BSP, so its c2-c5 are world->clip.
void Direct3DDevice8::MaybeCaptureBeamAnchor()
{
	if (BeamAnchorValid || !Shadow::UseINTZ() || BeamFixMode != 2 || Shadow::InCasterPass()) // SHADOW
		return;
	if (CurrentPixelShaderHandle == 0)
		return;
	if (Shadow::PSKind(CurrentPixelShaderHandle) == ShadowPS_None) // SHADOW
		return;
	float C[16] = {};
	if (FAILED(ProxyInterface->GetVertexShaderConstantF(2, C, 4)))
		return;
	// c2..c5 are columns: M[i][j] = C[j*4 + i].
	double M[16];
	for (int i = 0; i < 4; ++i)
		for (int j = 0; j < 4; ++j)
			M[i * 4 + j] = C[j * 4 + i];
	if (InvertMatrix4x4(M, BeamClipToWorld))
		BeamAnchorValid = true;
}
// Read from live state: state-block applies bypass the SetTransform hook.
void Direct3DDevice8::CaptureCasterPassViewMaybe()
{
	if (!Shadow::InCasterPass() || CasterPassViewCaptured) // SHADOW
		return;
	static bool Logged = false;
	if (!Logged)
	{
		Logged = true;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << "beam snapshot v3: lamp-position matching (no learning) + learned-view fallback\n";
	}
	D3DMATRIX V = {};
	if (SUCCEEDED(ProxyInterface->GetTransform(D3DTS_VIEW, &V)))
	{
		std::memcpy(CasterPassLightView, &V._11, sizeof(CasterPassLightView));
		CasterPassViewCaptured = true;
	}
}

// Replacement for the beam's fixed-function combiner. On the native path texldp on s2 already
// returns the hardware depth compare, so a manual compare on top would erase the streaks.
static const char ShadowBeamPSSource[] =
	"ps_2_0\n"
	"dcl t0\n"
	"dcl t2\n"
	"dcl v0\n"
	"dcl_2d s0\n"
	"dcl_2d s1\n"
	"dcl_2d s2\n"
	"def c0, 0, 0, 0, 0\n"
	"def c1, 1, 1, 1, 1\n"
	"texldp r0, t0, s0\n"
	"texldp r1, t0, s1\n"        // flipbook via t0: not every beam VS writes oT1
	"mov r6, c1\n"               // one distinct constant register per instruction (X5213)
	"sub r5, r1, r6\n"
	"mad r1, r5, c13.x, r6\n"    // c13.x gates the flipbook
	"mov r10, t2\n"
	"mul r10.z, r10.z, c15.x\n"  // rescale depth reference into 0..1
	"add r10.z, r10.z, c15.w\n"  // SC_SHADOW_UNBIAS: undo baked Zbias
	"texldp r2, r10, s2\n"       // native: HW compare result
	"rcp r11.w, t2.w\n"
	"mul r11.z, r10.z, r11.w\n"  // refS
	"add r11.x, r11.z, -c15.z\n" // refS - 1
	"cmp r8, -r11.x, r2, c16\n"  // out-of-range refS -> c16 fallback
	"cmp r2, r11.z, r8, c16\n"
	"mul r3, r0, r2\n"
	"mul r3, r3, v0\n"
	"mul r3, r3, r1\n"
	"add r3.xyz, r3, c17\n"
	"mov oC0, r3\n";

// INTZ texldp returns raw depth, which has ~1% contrast here, so compare manually like the
// native path's hardware compare does.
static const char ShadowBeamPSSourceINTZ[] =
	"ps_2_0\n"
	"dcl t0\n"
	"dcl t2\n"
	"dcl v0\n"
	"dcl_2d s0\n"
	"dcl_2d s1\n"
	"dcl_2d s2\n"
	"def c0, 0, 0, 0, 0\n"
	"def c1, 1, 1, 1, 1\n"
	"texldp r0, t0, s0\n"
	"texldp r1, t0, s1\n"
	"mov r6, c1\n"
	"sub r5, r1, r6\n"
	"mad r1, r5, c13.x, r6\n"
	"mov r10, t2\n"
	"mul r10.z, r10.z, c15.x\n"
	"add r10.z, r10.z, c15.w\n"
	"texldp r2, r10, s2\n"       // INTZ: RAW stored occluder depth (.r)
	"rcp r11.w, t2.w\n"
	"mul r11.z, r10.z, r11.w\n"
	"mov r9, c15.z\n"            // via a temp (X5213)
	"add r8.x, r2.x, -r11.z\n"
	"cmp r2, r8.x, r9, c0\n"     // occlusion = stored >= refS ? 1 : 0
	"add r11.x, r11.z, -c15.z\n"
	"cmp r8, -r11.x, r2, c16\n"
	"cmp r2, r11.z, r8, c16\n"
	"mul r3, r0, r2\n"
	"mul r3, r3, v0\n"
	"mul r3, r3, r1\n"
	"add r3.xyz, r3, c17\n"
	"mov oC0, r3\n";

IDirect3DPixelShader9 *Direct3DDevice8::GetBeamPS()
{
	if (BeamPS != nullptr)
		return BeamPS;

	static bool Failed = false;
	if (Failed || D3DXAssembleShader == nullptr)
		return nullptr;

	// INTZ is a launch-time setting, so one cached variant per session is enough.
	const char *const Source = Shadow::UseINTZ() ? ShadowBeamPSSourceINTZ : ShadowBeamPSSource;

	ID3DXBuffer *Assembly = nullptr, *ErrorBuffer = nullptr;
	HRESULT hr = D3DXAssembleShader(Source, static_cast<UINT>(std::strlen(Source)), nullptr, nullptr, D3DXASM_FLAGS, &Assembly, &ErrorBuffer);
	if (SUCCEEDED(hr))
	{
		hr = ProxyInterface->CreatePixelShader(static_cast<const DWORD *>(Assembly->GetBufferPointer()), &BeamPS);
		Assembly->Release();
	}
	if (SUCCEEDED(hr))
	{
		if (Debug::DumpEnabled())
		{
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "beam PS built: " << (Shadow::UseINTZ() ? "INTZ manual-compare variant" : "native hw-compare variant") << "\n";
		}
	}
	else
	{
		Failed = true;
		BeamPS = nullptr;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
		{
			Log << "ERROR: failed to create beam PS (hr=0x" << std::hex << hr << std::dec << ")";
			if (ErrorBuffer != nullptr)
				Log << ": " << static_cast<const char *>(ErrorBuffer->GetBufferPointer());
			Log << "\n";
		}
	}
	if (ErrorBuffer != nullptr)
		ErrorBuffer->Release();

	return BeamPS;
}
// The beam VS's 4-component texcoords rely on a projective divide the fixed-function path must be told to do.
void Direct3DDevice8::BeginBeamDraw(DWORD SavedTTFF[SHADOW_ADDR_STAGES], bool &TTFFOverridden, bool &PSOverridden)
{
	TTFFOverridden = false;
	PSOverridden = false;

	if (BeamFixMode == 0 || !CurrentVSIsBeam || CurrentPixelShaderHandle != 0 || IsRecordingState)
		return;

	for (DWORD Stage = 0; Stage < SHADOW_ADDR_STAGES; ++Stage)
	{
		ProxyInterface->GetTextureStageState(Stage, D3DTSS_TEXTURETRANSFORMFLAGS, &SavedTTFF[Stage]);
		ProxyInterface->SetTextureStageState(Stage, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT4 | D3DTTFF_PROJECTED);
	}
	TTFFOverridden = true;

	if (BeamFixMode == 2 && ShadowMapOnStage2)
	{
		// Engage only when the stage-2 alpha op consumes the map: it is often left bound with the stage disabled.
		// SC_BEAM_OCCL forces it for beams that lost the engine's single projector slot (Xbox always occludes).
		DWORD Stage2AlphaOp = D3DTOP_DISABLE;
		ProxyInterface->GetTextureStageState(2, D3DTSS_ALPHAOP, &Stage2AlphaOp);
		bool ForcedOccl = false;
		{
			IDirect3DBaseTexture9 *Stage2Tex = nullptr;
			ProxyInterface->GetTexture(2, &Stage2Tex);
			if (Stage2Tex != nullptr)
				Stage2Tex->Release();
			// The stage-0 gradient texture (managed, stable) identifies the beam across frames.
			IDirect3DBaseTexture9 *Stage0Tex = nullptr;
			ProxyInterface->GetTexture(0, &Stage0Tex);
			if (Stage0Tex != nullptr)
				Stage0Tex->Release();

			// xyz only: .w carries per-draw half-texel jitter.
			auto TexGenMatches = [](const float *A, const float *B) {
				for (int Row = 0; Row < 4; ++Row)
					for (int Comp = 0; Comp < 3; ++Comp)
					{
						const float a = A[Row * 4 + Comp], b = B[Row * 4 + Comp];
						const float Mag = (std::fabs(a) > 1.0f) ? std::fabs(a) : 1.0f;
						if (std::fabs(a - b) > 0.001f * Mag)
							return false;
					}
				return true;
			};

			const char *SkipWhy = nullptr;
			if (Stage2AlphaOp != D3DTOP_DISABLE)
			{
				LastBeamOcclTex = Stage2Tex;
				// On a game-enabled draw the frame's c22-c25 belongs to this beam; cache it for forced draws.
				if (Stage0Tex != nullptr)
				{
					float C[32] = {}; // c18-c21 texgen, c22-c25 projector
					if (SUCCEEDED(ProxyInterface->GetVertexShaderConstantF(18, C, 8)))
					{
						BeamProjCacheEntry &E = BeamProjCache[Stage0Tex];
						std::memcpy(E.TexGen, C, sizeof(E.TexGen));
						std::memcpy(E.Proj, C + 16, sizeof(E.Proj));
					}
				}
			}
			else
			{
				// The current c22-c25 usually belongs to another beam, so force only with this beam's cached one.
				if (BeamOcclMode == 0)
					return;
				if (Stage2Tex == nullptr || Stage2Tex != LastBeamOcclTex)
					SkipWhy = "stage2-map-guard";
				else if (Stage0Tex == nullptr)
					SkipWhy = "no-stage0-texture";
				else
				{
					const auto It = BeamProjCache.find(Stage0Tex);
					float Cur[32] = {};
					if (It == BeamProjCache.end())
						SkipWhy = "no-cached-projector";
					else if (FAILED(ProxyInterface->GetVertexShaderConstantF(18, Cur, 8)))
						SkipWhy = "getconst-failed";
					else if (!TexGenMatches(It->second.TexGen, Cur))
						SkipWhy = "texgen-mismatch (light moved?)";
					else
					{
						std::memcpy(BeamSavedProj, Cur + 16, sizeof(BeamSavedProj));
						ProxyInterface->SetVertexShaderConstantF(22, It->second.Proj, 4);
						BeamProjOverridden = true;
						ForcedOccl = true;
						static bool Logged = false;
						if (!Logged)
						{
							Logged = true;
							std::ofstream Log(Settings::LogPath(), std::ios::app);
							if (Log)
								Log << "SC_BEAM_OCCL: forced occlusion ENGAGED with CACHED projector\n";
						}
					}
				}
				if (SkipWhy != nullptr)
				{
					if (FrameDumpArmed)
					{
						std::ofstream Log(Settings::Path("sc_frame_dump.log"), std::ios::app);
						if (Log)
							Log << "  beam-occl: skip-force (" << SkipWhy << ")\n";
					}
					static bool Logged = false;
					if (!Logged)
					{
						Logged = true;
						std::ofstream Log(Settings::LogPath(), std::ios::app);
						if (Log)
							Log << "SC_BEAM_OCCL: force skipped on a beam draw: " << SkipWhy << "\n";
					}
					return;
				}
			}
			if (FrameDumpArmed)
			{
				std::ofstream Log(Settings::Path("sc_frame_dump.log"), std::ios::app);
				if (Log)
					Log << "  beam-occl: " << (ForcedOccl ? "FORCED (cached projector)" : "game-enabled") << "\n";
			}
		}

		IDirect3DPixelShader9 *Shader = GetBeamPS();
		if (Shader != nullptr)
		{
			const float Scale = (Shadow::ZScaleOverride() > 0.0f) ? Shadow::ZScaleOverride() :
				(Shadow::MapBits() == 16) ? 65535.0f :
				(Shadow::MapBits() == 15) ? 32767.0f : 16777215.0f;
			const float C15[4] = { 1.0f / Scale, Scale, 1.0f, Shadow::EffectiveUnbias() };
			ProxyInterface->SetPixelShaderConstantF(15, C15, 1);
			// Sample stage 1 only if its color op consumes a bound texture: leaked or unbound ones black the beam out.
			DWORD Stage1ColorOp = D3DTOP_DISABLE, Stage1Arg1 = 0, Stage1Arg2 = 0;
			ProxyInterface->GetTextureStageState(1, D3DTSS_COLOROP, &Stage1ColorOp);
			ProxyInterface->GetTextureStageState(1, D3DTSS_COLORARG1, &Stage1Arg1);
			ProxyInterface->GetTextureStageState(1, D3DTSS_COLORARG2, &Stage1Arg2);
			const bool Stage1UsesTexture = (Stage1ColorOp != D3DTOP_DISABLE) &&
				((Stage1Arg1 & D3DTA_SELECTMASK) == D3DTA_TEXTURE ||
				 (Stage1Arg2 & D3DTA_SELECTMASK) == D3DTA_TEXTURE);
			bool Stage1TexBound = false;
			if (Stage1UsesTexture)
			{
				IDirect3DBaseTexture9 *Stage1Tex = nullptr;
				if (SUCCEEDED(ProxyInterface->GetTexture(1, &Stage1Tex)) && Stage1Tex != nullptr)
				{
					Stage1TexBound = true;
					Stage1Tex->Release();
				}
			}
			const float C13[4] = { (Stage1UsesTexture && Stage1TexBound) ? 1.0f : 0.0f, 0.0f, 0.0f, 0.0f };
			ProxyInterface->SetPixelShaderConstantF(13, C13, 1);
			// c16: out-of-range refS fallback (occluded).
			const float C16[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			ProxyInterface->SetPixelShaderConstantF(16, C16, 1);
			// c17: viz tint (mode 2 only) -- red = forced, green = game-enabled.
			const float V = (BeamOcclMode == 2) ? 0.6f : 0.0f;
			const float C17[4] = { ForcedOccl ? V : 0.0f, ForcedOccl ? 0.0f : V, 0.0f, 0.0f };
			ProxyInterface->SetPixelShaderConstantF(17, C17, 1);
			// The shared shadow map holds only the last caster pass, so in multi-pass frames bind the
			// ring snapshot of this beam's own light.
			if (!ForcedOccl && Shadow::UseINTZ())
			{
				const auto ViewMatches = [](const float *A, const float *B) {
					for (int i = 0; i < 16; ++i)
					{
						const float Mag = (std::fabs(A[i]) > 1.0f) ? std::fabs(A[i]) : 1.0f;
						if (std::fabs(A[i] - B[i]) > 0.001f * Mag)
							return false;
					}
					return true;
				};
				IDirect3DBaseTexture9 *Stage0Key = nullptr;
				ProxyInterface->GetTexture(0, &Stage0Key);
				if (Stage0Key != nullptr)
					Stage0Key->Release(); // identity only, never dereferenced
				const char *Note = nullptr;
				if (Stage0Key != nullptr && Shadow::LightPassIndex() == 1 && BeamSnapshotSlotValid[0])
				{
					std::array<float, 16> V;
					std::memcpy(V.data(), BeamSnapshotLightView[0], sizeof(float) * 16);
					BeamLightViewCache[Stage0Key] = V;
					Note = "single-pass frame: light view learned (live map)";
				}
				else if (Shadow::LightPassIndex() > 1)
				{
					int Match = -1;
					const char *How = nullptr;
					float MatchDist = -1.0f;
					// c2-c5 (light-local->clip) times the clip->world anchor gives the lamp's world transform.
					if (BeamAnchorValid)
					{
						float C[16] = {};
						if (SUCCEEDED(ProxyInterface->GetVertexShaderConstantF(2, C, 4)))
						{
							double L[4][4];
							for (int i = 0; i < 4; ++i)
								for (int j = 0; j < 4; ++j)
								{
									double S = 0.0;
									for (int k = 0; k < 4; ++k)
										S += static_cast<double>(C[k * 4 + i]) * BeamClipToWorld[k * 4 + j];
									L[i][j] = S;
								}
							const double W = L[3][3];
							bool Rigid = std::fabs(W - 1.0) < 0.1;
							for (int i = 0; Rigid && i < 3; ++i)
							{
								const double N = std::sqrt(L[i][0] * L[i][0] + L[i][1] * L[i][1] + L[i][2] * L[i][2]);
								Rigid = std::fabs(N - 1.0) < 0.05;
							}
							if (Rigid)
							{
								const double Lamp[3] = { L[3][0] / W, L[3][1] / W, L[3][2] / W };
								double Best = 64.0; // units: matches land <1u, distinct lights 100s away
								for (int i = 0; i < BEAM_SNAPSHOT_RING; ++i)
								{
									if (!BeamSnapshotSlotValid[i] || BeamSnapshotTex[i] == nullptr)
										continue;
									const double DX = Lamp[0] - BeamSnapshotLightPos[i][0];
									const double DY = Lamp[1] - BeamSnapshotLightPos[i][1];
									const double DZ = Lamp[2] - BeamSnapshotLightPos[i][2];
									const double D = std::sqrt(DX * DX + DY * DY + DZ * DZ);
									if (D < Best)
									{
										Best = D;
										Match = i;
									}
								}
								if (Match >= 0)
								{
									How = "lamp-position";
									MatchDist = static_cast<float>(Best);
								}
							}
						}
					}
					// Fallback: the light view learned in single-pass frames.
					if (Match < 0 && Stage0Key != nullptr)
					{
						const auto It = BeamLightViewCache.find(Stage0Key);
						if (It != BeamLightViewCache.end())
						{
							for (int i = 0; i < BEAM_SNAPSHOT_RING; ++i)
							{
								if (BeamSnapshotSlotValid[i] && BeamSnapshotTex[i] != nullptr &&
									ViewMatches(It->second.data(), BeamSnapshotLightView[i]))
								{
									Match = i;
									How = "learned light-view";
									break;
								}
							}
						}
					}
					if (Match < 0)
						Note = "no pass matched (position + learned view failed; live map)";
					else
					{
						ProxyInterface->GetTexture(2, &BeamSnapshotSavedTex); // owning ref until restore
						ProxyInterface->SetTexture(2, BeamSnapshotTex[Match]);
						BeamSnapshotBound = true;
						if (FrameDumpArmed)
						{
							std::ofstream Log(Settings::Path("sc_frame_dump.log"), std::ios::app);
							if (Log)
							{
								Log << "  beam-occl: SNAPSHOT pass " << Match << " bound (" << How << " match";
								if (MatchDist >= 0.0f)
									Log << ", d=" << MatchDist;
								Log << ", " << Shadow::LightPassIndex() << " passes this frame)\n";
							}
						}
					}
				}
				if (Note != nullptr && FrameDumpArmed)
				{
					std::ofstream Log(Settings::Path("sc_frame_dump.log"), std::ios::app);
					if (Log)
						Log << "  beam-occl: " << Note << "\n";
				}
			}
			ProxyInterface->SetPixelShader(Shader);
			PSOverridden = true;
		}
	}
}
void Direct3DDevice8::EndBeamDraw(bool TTFFOverridden, const DWORD SavedTTFF[SHADOW_ADDR_STAGES], bool PSOverridden)
{
	if (PSOverridden)
		ProxyInterface->SetPixelShader(nullptr); // beam draws run with no game PS

	if (BeamSnapshotBound)
	{
		BeamSnapshotBound = false;
		ProxyInterface->SetTexture(2, BeamSnapshotSavedTex);
		if (BeamSnapshotSavedTex != nullptr)
		{
			BeamSnapshotSavedTex->Release();
			BeamSnapshotSavedTex = nullptr;
		}
	}

	if (BeamProjOverridden)
	{
		BeamProjOverridden = false;
		ProxyInterface->SetVertexShaderConstantF(22, BeamSavedProj, 4);
	}

	if (TTFFOverridden)
		for (DWORD Stage = 0; Stage < SHADOW_ADDR_STAGES; ++Stage)
			ProxyInterface->SetTextureStageState(Stage, D3DTSS_TEXTURETRANSFORMFLAGS, SavedTTFF[Stage]);
}

// SC_BEAM_CULLFIX: skip Engine.dll's light-relevance culls so a visible beam keeps its shadow buffer.
// Use mode 1 only: P2 disables zone culling for every shadow light (cross-zone leaks).
void ApplyBeamCullFixPatch(int Mode)
{
	static bool Attempted = false;
	if (Attempted)
		return;
	Attempted = true;

	std::ofstream Log(Settings::LogPath(), std::ios::app);
	const HMODULE Eng = GetModuleHandleA("Engine.dll");
	if (Eng == nullptr)
	{
		if (Log) Log << "SC_BEAM_CULLFIX: Engine.dll not loaded -- patch skipped\n";
		return;
	}
	BYTE *const E = reinterpret_cast<BYTE *>(Eng);

	struct PatchSite
	{
		DWORD Rva;
		BYTE  Orig[6];
		BYTE  Repl[6];
		BYTE  Len;
		const char *Name;
	};
	static const PatchSite Sites[3] = {
		{ 0x168A85, { 0x75, 0x12 }, { 0xEB, 0x12 }, 2, "P1 frustum cull" },
		{ 0x168B27, { 0x0F, 0x84, 0xA3, 0x00, 0x00, 0x00 },
		            { 0xE9, 0xA4, 0x00, 0x00, 0x00, 0x90 }, 6, "P2 zone/PVS cull" },
		{ 0x168AF4, { 0x7B, 0x2A }, { 0xEB, 0x2A }, 2, "P3 distance cull" },
	};
	const int Count = (Mode < 1) ? 0 : (Mode > 3) ? 3 : Mode;

	// Verify every requested site before writing any (all-or-nothing).
	for (int i = 0; i < Count; ++i)
		if (std::memcmp(E + Sites[i].Rva, Sites[i].Orig, Sites[i].Len) != 0)
		{
			if (Log)
				Log << "SC_BEAM_CULLFIX: byte verification FAILED at " << Sites[i].Name
				    << " (unexpected game build?) -- no patches applied\n";
			return;
		}
	auto Write = [](BYTE *P, const BYTE *Repl, size_t Len) {
		DWORD Old = 0;
		if (!VirtualProtect(P, Len, PAGE_EXECUTE_READWRITE, &Old))
			return false;
		std::memcpy(P, Repl, Len);
		VirtualProtect(P, Len, Old, &Old);
		FlushInstructionCache(GetCurrentProcess(), P, Len);
		return true;
	};
	bool Ok = true;
	for (int i = 0; i < Count && Ok; ++i)
		Ok = Write(E + Sites[i].Rva, Sites[i].Repl, Sites[i].Len);
	if (Log)
	{
		if (Ok)
		{
			Log << "SC_BEAM_CULLFIX: applied";
			for (int i = 0; i < Count; ++i)
				Log << " [" << Sites[i].Name << "]";
			Log << "\n";
		}
		else
			Log << "SC_BEAM_CULLFIX: VirtualProtect/write FAILED mid-patch -- state inconsistent, report this\n";
	}
}

// SC_OMNI_CULLFIX: omni lights get a meaningless cone frustum that the view-relevance gates cull at
// some camera angles; route those calls through a shim that never culls omni (Xbox behaviour).
static int(__cdecl *RealIntersectFrustumWithFrustum)(const void *, const void *) = nullptr;

static int __cdecl OmniAwareIntersectFrustum(const void *LightFrustum, const void *ViewFrustum)
{
	// Pushed frustum is FDynamicLight+0x80; the AActor* is at +0x00, LightEffect at actor+0x1C4.
	const BYTE *const Light = static_cast<const BYTE *>(LightFrustum) - 0x80;
	const BYTE *const Actor = *reinterpret_cast<const BYTE *const *>(Light);
	if (Actor != nullptr && Actor[0x1C4] == 0x1F)
		return 1;
	return RealIntersectFrustumWithFrustum(LightFrustum, ViewFrustum);
}

void ApplyOmniCullFixPatch(int Gates)
{
	static bool Attempted = false;
	if (Attempted)
		return;
	Attempted = true;

	std::ofstream Log(Settings::LogPath(), std::ios::app);
	const HMODULE Eng = GetModuleHandleA("Engine.dll");
	if (Eng == nullptr)
	{
		if (Log) Log << "SC_OMNI_CULLFIX: Engine.dll not loaded -- patch skipped\n";
		return;
	}
	BYTE *const E = reinterpret_cast<BYTE *>(Eng);

	// Both gates call through the same IAT slot: FF 15 <abs VA of E+0x2F00D4>.
	const DWORD IatVA = reinterpret_cast<DWORD>(E) + 0x2F00D4;
	BYTE Expect[6] = { 0xFF, 0x15, 0, 0, 0, 0 };
	std::memcpy(Expect + 2, &IatVA, 4);

	static const DWORD SiteRVAs[2] = { 0x168C92, 0x168A7A }; // G2 (verdict writer), G1
	static const char *const SiteNames[2] = { "G2 actor-relevance gate", "G1 shadow-buffer gate" };

	// Bits 1 and 2 drop the zone/PVS cull for that class, which reopens cross-zone light leaks.
	const bool WantFrustum = (Gates & 1) != 0;
	const bool WantZoneOmni = (Gates & 2) != 0;
	const bool WantZoneBeam = (Gates & 4) != 0;

	// Verify every site, even for a disabled half: a foreign build must abort the whole patch.
	for (int i = 0; i < 2; ++i)
		if (std::memcmp(E + SiteRVAs[i], Expect, 6) != 0)
		{
			if (Log)
				Log << "SC_OMNI_CULLFIX: byte verification FAILED at " << SiteNames[i]
				    << " (unexpected game build?) -- no patches applied\n";
			return;
		}

	// Gate Z: an omni/beam light's zone list comes from a walk down its bogus cone, so it zone-culls wrongly.
	// The 7-byte TEST at 0x168B20 becomes a CALL to a shim that sets ZF=1 for exempt classes (AL is dead here).
	static const BYTE ZoneOrig[7] = { 0xF6, 0x86, 0xF4, 0x01, 0x00, 0x00, 0x01 };
	const DWORD ZoneRva = 0x168B20;
	const bool WantZone = WantZoneOmni || WantZoneBeam;
	if (std::memcmp(E + ZoneRva, ZoneOrig, 7) != 0)
	{
		if (Log)
			Log << "SC_OMNI_CULLFIX: byte verification FAILED at Z zone/PVS gate "
			       "(unexpected game build?) -- no patches applied\n";
		return;
	}

	// je rel8 counts from the end of the je: entry i of N skips (N-1-i)*4 + 8 bytes to "exempt".
	BYTE ExemptClasses[5];
	int NumExempt = 0;
	if (WantZoneOmni)
		ExemptClasses[NumExempt++] = 0x1F;                  // LE_EOmniAtten
	if (WantZoneBeam)
	{
		ExemptClasses[NumExempt++] = 0x17;                  // beam family
		ExemptClasses[NumExempt++] = 0x1A;
		ExemptClasses[NumExempt++] = 0x22;
		ExemptClasses[NumExempt++] = 0x25;
	}
	BYTE ZoneShim[6 + 5 * 4 + 7 + 1 + 2 + 1];
	const int ShimLen = 6 + NumExempt * 4 + 11;
	{
		int p = 0;
		const BYTE Head[6] = { 0x8A, 0x86, 0xC4, 0x01, 0x00, 0x00 };
		std::memcpy(ZoneShim, Head, 6);
		p = 6;
		for (int i = 0; i < NumExempt; ++i)
		{
			ZoneShim[p++] = 0x3C;                            // cmp al, imm8
			ZoneShim[p++] = ExemptClasses[i];
			ZoneShim[p++] = 0x74;                            // je rel8
			ZoneShim[p++] = static_cast<BYTE>((NumExempt - 1 - i) * 4 + 8);
		}
		const BYTE Tail[11] = {
			0xF6, 0x86, 0xF4, 0x01, 0x00, 0x00, 0x01,        // test byte [esi+0x1F4], 1
			0xC3,                                            // ret
			0x39, 0xF6,                                      // exempt: cmp esi, esi
			0xC3                                             // ret
		};
		std::memcpy(ZoneShim + p, Tail, 11);
		p += 11;
		assert(p == ShimLen && ShimLen <= static_cast<int>(sizeof(ZoneShim)));
	}

	RealIntersectFrustumWithFrustum =
		*reinterpret_cast<int(__cdecl **)(const void *, const void *)>(E + 0x2F00D4);

	bool Ok = true;
	for (int i = 0; i < 2 && Ok && WantFrustum; ++i)
	{
		BYTE *const Site = E + SiteRVAs[i];
		BYTE Repl[6];
		Repl[0] = 0xE8; // CALL rel32
		const DWORD Rel = reinterpret_cast<DWORD>(&OmniAwareIntersectFrustum) -
		                  (reinterpret_cast<DWORD>(Site) + 5);
		std::memcpy(Repl + 1, &Rel, 4);
		Repl[5] = 0x90;
		DWORD Old = 0;
		Ok = VirtualProtect(Site, 6, PAGE_EXECUTE_READWRITE, &Old) != 0;
		if (Ok)
		{
			std::memcpy(Site, Repl, 6);
			VirtualProtect(Site, 6, Old, &Old);
			FlushInstructionCache(GetCurrentProcess(), Site, 6);
		}
	}
	// Never freed: the patched CALL targets it for the rest of the process.
	BYTE *ShimMem = nullptr;
	if (Ok && WantZone)
	{
		ShimMem = static_cast<BYTE *>(VirtualAlloc(nullptr, static_cast<SIZE_T>(ShimLen),
			MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
		if (ShimMem == nullptr)
		{
			if (Log)
				Log << "SC_OMNI_CULLFIX: shim allocation FAILED"
				    << (WantFrustum ? " -- frustum half already applied, state inconsistent\n"
				                    : " -- no patches applied\n");
			return;
		}
		std::memcpy(ShimMem, ZoneShim, static_cast<size_t>(ShimLen));
		DWORD ShimOld = 0;
		VirtualProtect(ShimMem, static_cast<SIZE_T>(ShimLen), PAGE_EXECUTE_READ, &ShimOld);
		FlushInstructionCache(GetCurrentProcess(), ShimMem, static_cast<SIZE_T>(ShimLen));
	}
	if (Ok && WantZone)
	{
		BYTE *const Site = E + ZoneRva;
		BYTE Repl[7];
		Repl[0] = 0xE8;
		const DWORD Rel = reinterpret_cast<DWORD>(ShimMem) -
		                  (reinterpret_cast<DWORD>(Site) + 5);
		std::memcpy(Repl + 1, &Rel, 4);
		Repl[5] = 0x90;
		Repl[6] = 0x90;
		DWORD Old = 0;
		Ok = VirtualProtect(Site, 7, PAGE_EXECUTE_READWRITE, &Old) != 0;
		if (Ok)
		{
			std::memcpy(Site, Repl, 7);
			VirtualProtect(Site, 7, Old, &Old);
			FlushInstructionCache(GetCurrentProcess(), Site, 7);
		}
	}
	if (Log)
	{
		if (Ok)
		{
			Log << "SC_OMNI_CULLFIX: applied (SC_OMNI_CULLFIX_GATES=" << Gates << ")\n"
			    << "  G1+G2 view-frustum cone cull, omni 0x1F exempt : "
			    << (WantFrustum ? "ON" : "off") << "\n"
			    << "  Z zone/PVS cull, omni 0x1F exempt              : "
			    << (WantZoneOmni ? "ON" : "off") << "\n"
			    << "  Z zone/PVS cull, beam 0x17/0x1A/0x22/0x25 exempt: "
			    << (WantZoneBeam ? "ON" : "off") << "\n";
			if (WantZone)
			{
				Log << "  gate-Z shim: " << ShimLen << " bytes, " << NumExempt << " exempt class(es) [";
				for (int i = 0; i < NumExempt; ++i)
					Log << (i ? " " : "") << "0x" << std::hex << static_cast<unsigned>(ExemptClasses[i]) << std::dec;
				Log << "]\n";
			}
		}
		else
			Log << "SC_OMNI_CULLFIX: VirtualProtect/write FAILED mid-patch -- state inconsistent, report this\n";
	}
}

// SC_BEAM_MULTI: D3DDrv gives occlusion only to beam slot 0; relax the test to slot >= 0.
void ApplyBeamMultiPatch()
{
	static bool Attempted = false;
	if (Attempted)
		return;
	Attempted = true;

	std::ofstream Log(Settings::LogPath(), std::ios::app);
	const HMODULE Drv = GetModuleHandleA("D3DDrv.dll");
	if (Drv == nullptr)
	{
		if (Log) Log << "SC_BEAM_MULTI: D3DDrv.dll not loaded -- patch skipped\n";
		return;
	}
	BYTE *const D = reinterpret_cast<BYTE *>(Drv);
	static const BYTE Orig[2] = { 0x75, 0x0B }; // JNZ +0xB (slot != 0 -> skip occlusion)
	static const BYTE Repl[2] = { 0x78, 0x0B }; // JS  +0xB (slot <  0 -> skip occlusion)
	if (std::memcmp(D + 0x1F14B, Orig, sizeof(Orig)) != 0)
	{
		if (Log) Log << "SC_BEAM_MULTI: byte verification FAILED at D3DDrv+0x1F14B (unexpected build?) -- not applied\n";
		return;
	}
	DWORD Old = 0;
	bool Ok = VirtualProtect(D + 0x1F14B, sizeof(Repl), PAGE_EXECUTE_READWRITE, &Old) != 0;
	if (Ok)
	{
		std::memcpy(D + 0x1F14B, Repl, sizeof(Repl));
		VirtualProtect(D + 0x1F14B, sizeof(Repl), Old, &Old);
		FlushInstructionCache(GetCurrentProcess(), D + 0x1F14B, sizeof(Repl));
	}
	if (Log)
		Log << (Ok ? "SC_BEAM_MULTI: applied [P4 multi-beam occlusion slots]\n"
		           : "SC_BEAM_MULTI: VirtualProtect FAILED -- not applied\n");
}

// SC_BEAM_GLOWFIX: glowing lamp actors also draw their own beam volume, which washes out the main
// beam (the Xbox never draws them). Skip actors whose FDynamicActor glow bit is set.
void ApplyBeamGlowFixPatch()
{
	static bool Attempted = false;
	if (Attempted)
		return;
	Attempted = true;

	std::ofstream Log(Settings::LogPath(), std::ios::app);
	const HMODULE Eng = GetModuleHandleA("Engine.dll");
	if (Eng == nullptr)
	{
		if (Log) Log << "SC_BEAM_GLOWFIX: Engine.dll not loaded -- patch skipped\n";
		return;
	}
	BYTE *const E = reinterpret_cast<BYTE *>(Eng);

	// Hook site: MOV EAX,[ECX+0xC8] / TEST EAX,EAX / JZ +0x3F  (10 bytes)
	static const BYTE HookOrig[10] = { 0x8B, 0x81, 0xC8, 0x00, 0x00, 0x00, 0x85, 0xC0, 0x74, 0x3F };
	// -> JMP rel32 to the cave (0x1045d086+5+0x5C = 0x1045d0e7) + 5 NOPs
	static const BYTE HookRepl[10] = { 0xE9, 0x5C, 0x00, 0x00, 0x00, 0x90, 0x90, 0x90, 0x90, 0x90 };
	// Cave (29 bytes at 0x1045d0e7, inside the function's own padding):
	//   TEST byte [ESI+0x94],1   ; FDA DoesActorGlow bit
	//   JNZ  skip                ; glow-beam -> next list node
	//   MOV  EAX,[ECX+0xC8]      ; original: the actor's FDynamicLight
	//   TEST EAX,EAX
	//   JZ   skip
	//   JMP  0x1045d090          ; continue the original render path
	// skip: JMP 0x1045d0cf       ; original next-node code
	static const BYTE Cave[29] = {
		0xF6, 0x86, 0x94, 0x00, 0x00, 0x00, 0x01,
		0x75, 0x0F,
		0x8B, 0x81, 0xC8, 0x00, 0x00, 0x00,
		0x85, 0xC0,
		0x74, 0x05,
		0xE9, 0x91, 0xFF, 0xFF, 0xFF,
		0xE9, 0xCB, 0xFF, 0xFF, 0xFF,
	};
	const DWORD HookRva = 0x15D086, CaveRva = 0x15D0E7;

	bool Ok = (std::memcmp(E + HookRva, HookOrig, sizeof(HookOrig)) == 0);
	for (size_t i = 0; i < sizeof(Cave) && Ok; ++i)
		Ok = (E[CaveRva + i] == 0x90 || E[CaveRva + i] == 0xCC); // must be padding
	if (!Ok)
	{
		if (Log) Log << "SC_BEAM_GLOWFIX: byte verification FAILED (unexpected game build?) -- not applied\n";
		return;
	}
	auto Write = [](BYTE *P, const BYTE *Repl, size_t Len) {
		DWORD Old = 0;
		if (!VirtualProtect(P, Len, PAGE_EXECUTE_READWRITE, &Old))
			return false;
		std::memcpy(P, Repl, Len);
		VirtualProtect(P, Len, Old, &Old);
		FlushInstructionCache(GetCurrentProcess(), P, Len);
		return true;
	};
	// Cave first, hook last: the jump must never land on unwritten padding.
	Ok = Write(E + CaveRva, Cave, sizeof(Cave)) && Write(E + HookRva, HookRepl, sizeof(HookRepl));
	if (Log)
		Log << (Ok ? "SC_BEAM_GLOWFIX: applied [P5 glow-beam volume suppression]\n"
		           : "SC_BEAM_GLOWFIX: VirtualProtect/write FAILED mid-patch -- state inconsistent, report this\n");
}

// At each caster-pass exit, copy the INTZ map into that pass's ring slot so a later pass
// overwriting the shared map cannot take a beam's occlusion with it.
void Direct3DDevice8::CaptureBeamSnapshotINTZ(int PassIndex)
{
	if (!Shadow::UseINTZ() || BeamFixMode != 2 || CasterMapTexture == nullptr ||
		PassIndex < 0 || PassIndex >= BEAM_SNAPSHOT_RING)
		return;

	static bool Failed = false;
	if (Failed || D3DXAssembleShader == nullptr)
		return;

	const auto Disable = [&](const char *Why)
	{
		Failed = true;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << "SC_BEAM_FIX: snapshot DISABLED: " << Why << "\n";
	};

	if (BeamSnapshotCopyPS == nullptr)
	{
		static const char Src[] =
			"ps_2_0\n"
			"dcl t0\n"
			"dcl_2d s0\n"
			"texld r0, t0, s0\n"   // INTZ: raw stored depth in .r
			"mov oC0, r0\n";
		ID3DXBuffer *Assembly = nullptr, *ErrorBuffer = nullptr;
		if (SUCCEEDED(D3DXAssembleShader(Src, sizeof(Src) - 1, nullptr, nullptr, D3DXASM_FLAGS, &Assembly, &ErrorBuffer)))
		{
			ProxyInterface->CreatePixelShader(static_cast<const DWORD *>(Assembly->GetBufferPointer()), &BeamSnapshotCopyPS);
			Assembly->Release();
		}
		if (ErrorBuffer != nullptr)
			ErrorBuffer->Release();
		if (BeamSnapshotCopyPS == nullptr)
		{
			Disable("copy pixel shader failed to assemble/create");
			return;
		}
	}

	D3DSURFACE_DESC MapDesc = {};
	if (FAILED(CasterMapTexture->GetLevelDesc(0, &MapDesc)))
		return;

	IDirect3DTexture9 *&Slot = BeamSnapshotTex[PassIndex];
	if (Slot != nullptr)
	{
		D3DSURFACE_DESC SnapDesc = {};
		if (FAILED(Slot->GetLevelDesc(0, &SnapDesc)) ||
			SnapDesc.Width != MapDesc.Width || SnapDesc.Height != MapDesc.Height)
		{
			Slot->Release();
			Slot = nullptr;
		}
	}
	if (Slot == nullptr &&
		(FAILED(ProxyInterface->CreateTexture(MapDesc.Width, MapDesc.Height, 1,
			D3DUSAGE_RENDERTARGET, D3DFMT_R32F, D3DPOOL_DEFAULT, &Slot, nullptr)) || Slot == nullptr))
	{
		Disable("R32F snapshot render-target creation failed");
		return;
	}

	// State blocks do not capture RT/DS bindings, so save those by hand.
	IDirect3DStateBlock9 *SB = nullptr;
	IDirect3DSurface9 *SavedRT = nullptr, *SavedDS = nullptr, *RTSurf = nullptr;
	ProxyInterface->CreateStateBlock(D3DSBT_ALL, &SB);
	ProxyInterface->GetRenderTarget(0, &SavedRT);
	ProxyInterface->GetDepthStencilSurface(&SavedDS);

	if (SUCCEEDED(Slot->GetSurfaceLevel(0, &RTSurf)) && RTSurf != nullptr)
	{
		ProxyInterface->SetRenderTarget(0, RTSurf);
		ProxyInterface->SetDepthStencilSurface(nullptr);
		ProxyInterface->SetPixelShader(BeamSnapshotCopyPS);
		ProxyInterface->SetVertexShader(nullptr);
		ProxyInterface->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);
		ProxyInterface->SetTexture(0, CasterMapTexture);
		ProxyInterface->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
		ProxyInterface->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
		ProxyInterface->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
		ProxyInterface->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
		ProxyInterface->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
		ProxyInterface->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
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
		RTSurf->Release();
		std::memcpy(BeamSnapshotLightView[PassIndex], CasterPassLightView, sizeof(CasterPassLightView));
		// Light world position from the rigid light view: eye_j = -(row j of R) . T
		{
			const float *V = CasterPassLightView;
			for (int j = 0; j < 3; ++j)
				BeamSnapshotLightPos[PassIndex][j] =
					-(V[j * 4 + 0] * V[12] + V[j * 4 + 1] * V[13] + V[j * 4 + 2] * V[14]);
		}
		BeamSnapshotSlotValid[PassIndex] = true;

		if (FrameDumpArmed)
		{
			std::ofstream Log(Settings::Path("sc_frame_dump.log"), std::ios::app);
			if (Log)
				Log << "-- beam snapshot: pass " << PassIndex << " depth captured ("
				    << MapDesc.Width << "x" << MapDesc.Height << " R32F) lightview-t=("
				    << CasterPassLightView[12] << ", " << CasterPassLightView[13] << ", "
				    << CasterPassLightView[14] << ")\n";
		}
	}

	// Restore: targets first, then the pipeline block (includes the viewport).
	ProxyInterface->SetRenderTarget(0, SavedRT);
	ProxyInterface->SetDepthStencilSurface(SavedDS);
	if (SavedRT != nullptr) SavedRT->Release();
	if (SavedDS != nullptr) SavedDS->Release();
	if (SB != nullptr)
	{
		SB->Apply();
		SB->Release();
	}
}

namespace Beam
{
	void Configure()
	{
		if (const char *Val = Settings::Get("SC_BEAM_FIX"))
		{
			switch (Val[0])
			{
			case 'o': case 'O': case '0': BeamFixMode = 0; break;
			case '1':                     BeamFixMode = 1; break;
			case 'f': case 'F': case '2': BeamFixMode = 2; break;
			default: break;
			}
		}
		if (const char *Val = Settings::Get("SC_BEAM_OCCL"))
			BeamOcclMode = (Val[0] == '2' || Val[0] == 'v' || Val[0] == 'V') ? 2 :
			               (Val[0] == '1' || Val[0] == 'f' || Val[0] == 'F') ? 1 : 0;
	}

	void ConfigureEnginePatches()
	{
		if (const char *Val = Settings::Get("SC_BEAM_CULLFIX"))
		{
			const int Mode = std::atoi(Val);
			if (Mode >= 1 && Mode <= 3)
				ApplyBeamCullFixPatch(Mode);
		}
		if (const char *Val = Settings::Get("SC_BEAM_MULTI"))
			if (Val[0] == '1')
				ApplyBeamMultiPatch();
		{
			// strtol, not atoi: a malformed value must not silently disable the whole patch.
			if (const char *GateVal = Settings::Get("SC_OMNI_CULLFIX_GATES"))
			{
				char *End = nullptr;
				const long Parsed = std::strtol(GateVal, &End, 0); // base 0: accepts 7 and 0x7
				const bool Valid = (End != GateVal && End != nullptr && *End == '\0' &&
				                    Parsed >= 0 && Parsed <= 7);
				OmniCullGates = Valid ? static_cast<int>(Parsed) : 7;
				if (!Valid)
				{
					std::ofstream GLog(Settings::LogPath(), std::ios::app);
					if (GLog)
						GLog << "SC_OMNI_CULLFIX_GATES: value \"" << GateVal
						     << "\" is not an integer in 0..7 -- falling back to 7 (all gates)\n";
				}
			}
			const char *Val = Settings::Get("SC_OMNI_CULLFIX");
			const bool WantCullFix = (Val == nullptr || Val[0] != '0');
			if (WantCullFix && OmniCullGates != 0)
				ApplyOmniCullFixPatch(OmniCullGates); // BEAM
			else if (WantCullFix)
			{
				std::ofstream GLog(Settings::LogPath(), std::ios::app);
				if (GLog)
					GLog << "SC_OMNI_CULLFIX: enabled but SC_OMNI_CULLFIX_GATES=0 "
					        "-- every gate deselected, no patches applied\n";
			}
		}
		if (const char *Val = Settings::Get("SC_BEAM_GLOWFIX"))
			if (Val[0] == '1')
				ApplyBeamGlowFixPatch();
	}

	void Shutdown()
	{
		if (BeamPS != nullptr)
		{
			BeamPS->Release();
			BeamPS = nullptr;
		}
		if (BeamSnapshotCopyPS != nullptr)
		{
			BeamSnapshotCopyPS->Release();
			BeamSnapshotCopyPS = nullptr;
		}
		for (IDirect3DTexture9 *&Snap : BeamSnapshotTex)
		{
			if (Snap != nullptr)
			{
				Snap->Release();
				Snap = nullptr;
			}
		}
		if (BeamSnapshotSavedTex != nullptr)
		{
			BeamSnapshotSavedTex->Release();
			BeamSnapshotSavedTex = nullptr;
		}
	}

	DWORD InternalRefs()
	{
		DWORD Refs = 0;
		if (BeamPS != nullptr)
			++Refs;
		if (BeamSnapshotCopyPS != nullptr)
			++Refs;
		for (IDirect3DTexture9 *const Snap : BeamSnapshotTex)
		{
			if (Snap != nullptr)
				++Refs;
		}
		if (BeamSnapshotSavedTex != nullptr)
			++Refs; // owning ref held between Begin/EndBeamDraw
		return Refs;
	}

	void ReleaseDeviceObjects()
	{
		if (BeamPS != nullptr)
		{
			BeamPS->Release();
			BeamPS = nullptr;
		}
		if (BeamSnapshotCopyPS != nullptr)
		{
			BeamSnapshotCopyPS->Release();
			BeamSnapshotCopyPS = nullptr;
		}
		for (IDirect3DTexture9 *&Snap : BeamSnapshotTex)
		{
			if (Snap != nullptr)
			{
				Snap->Release(); // default pool: must not survive Reset
				Snap = nullptr;
			}
		}
		if (BeamSnapshotSavedTex != nullptr)
		{
			BeamSnapshotSavedTex->Release(); // safety: only non-null mid beam draw
			BeamSnapshotSavedTex = nullptr;
		}
		for (bool &Valid : BeamSnapshotSlotValid)
			Valid = false;
		BeamSnapshotBound = false;
	}

	void OnPresent()
	{
		for (bool &Valid : BeamSnapshotSlotValid)
			Valid = false;
		BeamAnchorValid = false;
	}

	void SetVSIsBeam(bool Is)     { CurrentVSIsBeam = Is; }
	bool VSIsBeam()               { return CurrentVSIsBeam; }
	void SetMapOnStage2(bool On)  { ShadowMapOnStage2 = On; }

	void OnCasterPassEnter(const float ViewMatrix[16])
	{
		std::memcpy(CasterPassLightView, ViewMatrix, sizeof(CasterPassLightView));
		CasterPassViewCaptured = false;
	}

	void SetCasterMap(IDirect3DTexture9 *Tex)
	{
		if (CasterMapTexture != nullptr)
			CasterMapTexture->Release();
		CasterMapTexture = Tex;
	}
	IDirect3DTexture9 *CasterMap() { return CasterMapTexture; }
}
