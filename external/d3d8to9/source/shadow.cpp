/**
 * Copyright (C) 2015 Patrick Mours. All rights reserved.
 * License: https://github.com/crosire/d3d8to9#license
 */

#include "d3dx9.hpp"
#include "d3d8to9.hpp"
#include "shaderinfo.hpp"
#include "shadow.hpp"
#include "settings.hpp"
#include "debug.hpp"

#include "d3d8types.hpp"

#include <cstdlib>
#include <fstream>

namespace
{
	bool  InShadowCasterPass = false;
	int   ShadowLightPassIndex = 0;

	bool ShadowPSOverrideActive = false;
	constexpr unsigned char SHADOW_PS_KIND_COUNT = 5;        // None + 4 fingerprints
	std::unordered_map<DWORD, unsigned char> ShadowPSKinds;
	IDirect3DPixelShader9 *ShadowFixPS[SHADOW_PS_KIND_COUNT] = {};
	IDirect3DPixelShader9 *ShadowVizPS = nullptr;

	// Game sampler state recorded while ours is forced, restored when the map is unbound.
	bool  ShadowMapBound = false;
	DWORD GameTextureTransformFlags[SHADOW_FORCED_STAGES] = {};
	DWORD GameAddressU[SHADOW_ADDR_STAGES] = {};
	DWORD GameAddressV[SHADOW_ADDR_STAGES] = {};
	DWORD GameAddressW[SHADOW_ADDR_STAGES] = {};
	DWORD GameBorderColor[SHADOW_ADDR_STAGES] = {};

	int   ShadowAddressMode = 0;                             // 0 = off/passthrough, 1 = clamp, 2 = border
	DWORD ShadowBorderColor = 0x00000000;
	int  ShadowPSMode = 0;
	// Native drivers hardware-compare a sampled D24S8 depth texture; DXVK/wined3d return raw
	// depth, so this path uses INTZ and compares in-shader. Defaults on under Wine.
	bool ShadowUseINTZ = false;
	// The game bakes the depth reference in legacy integer units (0..2^bits-1); c15 rescales it.
	DWORD ShadowMapBitCount = 0;
	DWORD ShadowMapWidth = 0, ShadowMapHeight = 0;
	float ShadowZScaleOverride = 0.0f;
	bool ShadowUVGuard = true;
	// 0 hard, 1 soft (texel-space taps), 2 world (light-space taps: penumbra independent of resolution),
	// 3 tent (5x5 texel tent with receiver-plane depth bias, INTZ only).
	int   ShadowFilterMode = 0;
	float ShadowFilterRadius = 0.5f;
	float ShadowFilterWorld = 1.0f;
	// World-mode tap spread ceiling, in texels.
	float ShadowFilterMaxSpread = 1.0f;
	// Tent mode keeps this map size's softness on larger maps by spreading its taps (clean up to ~2x).
	constexpr float ShadowTentRef = 2048.0f;
	// Added to the depth reference to undo the Zbias the game bakes into its projection.
	float ShadowUnbias = 0.0f;
	// Unbias scaled by texel size (reference 4096): PCF self-shadow error grows with texel size.
	float ShadowUnbiasTexel = 0.0f;
	float MapWidthOrDefault()  { return (ShadowMapWidth  != 0) ? static_cast<float>(ShadowMapWidth)  : 1024.0f; }
	float MapHeightOrDefault() { return (ShadowMapHeight != 0) ? static_cast<float>(ShadowMapHeight) : 512.0f; }
	float EffectiveShadowUnbias()
	{
		return ShadowUnbias + ShadowUnbiasTexel * (4096.0f / MapWidthOrDefault());
	}
	float ShadowSlopeBias = 0.0f; // nonzero replaces the game's D3DRS_ZBIAS
	float ShadowBiasConst = 0.0f;
	// Separate slope bias for BSP fans: the mesh value pushes grazing BSP faces past the far plane.
	float ShadowSlopeBiasBSP = 0.0f;
	int   ShadowLightIDSolo = -1; // -1 = all lights
	float ShadowEditorLight = 1.0f; // c41 rescue level under UnrealEd
}

const char *ShadowPSKindName(unsigned char Kind)
{
	switch (Kind)
	{
	case ShadowPS_Spot:         return "SpotShadow";
	case ShadowPS_SpotAtten:    return "SpotShadowAtten";
	case ShadowPS_OnePass:      return "OnePassShadow";
	case ShadowPS_OnePassAtten: return "OnePassShadowAtten";
	default:                    return "none";
	}
}

// Blanks are stripped so matching ignores disassembler spacing.
unsigned char ClassifyShadowPS(const std::string &Source)
{
	std::string S;
	S.reserve(Source.size());
	for (const char C : Source)
		if (C != ' ' && C != '\t')
			S.push_back(C);

	const bool Core    = S.find("mulr0,t0,t1") != std::string::npos;
	const bool Diffuse = S.find("mulr0,r0,v0") != std::string::npos;
	const bool Atten   = S.find("mulr0,r0,t2") != std::string::npos;
	const bool OnePass = S.find("madr0,r0,v1,v0") != std::string::npos;
	const bool HasT2   = S.find("text2") != std::string::npos;
	const bool HasT3   = S.find("text3") != std::string::npos;

	if (!Core)
		return ShadowPS_None;
	if (Diffuse && !HasT2 && !HasT3)
		return ShadowPS_Spot;
	if (Diffuse && Atten && !HasT3)
		return ShadowPS_SpotAtten;
	if (OnePass && HasT3 && !HasT2)
		return ShadowPS_OnePass;
	if (OnePass && Atten && HasT3)
		return ShadowPS_OnePassAtten;
	return ShadowPS_None;
}

// TTFF is DISABLE while these are bound, so they get raw (s,t,r,q) and divide themselves. No tex
// instruction writes an already-written register: D3DX X5775 would chain past ps_2_0's 3rd-order limit.
#define SHADOW_FIX_PROLOGUE \
	"mov r10, t0\n" \
	"mul r10.z, r10.z, c15.x\n" \
	"add r10.z, r10.z, c15.w\n" \
	"texldp r4, r10, s0\n" \
	"rcp r11.w, t0.w\n" \
	"mul r11.z, r10.z, r11.w\n" \
	"add r11.x, r11.z, -c15.z\n" \
	"cmp r9, -r11.x, r4, c0\n" \
	"cmp r4, r11.z, r9, c0\n"

// INTZ hard filter: texldp returns raw depth, so the compare is explicit.
#define SHADOW_FIX_PROLOGUE_INTZ \
	"mov r10, t0\n" \
	"mul r10.z, r10.z, c15.x\n" \
	"add r10.z, r10.z, c15.w\n" \
	"texldp r4, r10, s0\n" \
	"rcp r11.w, t0.w\n" \
	"mul r11.z, r10.z, r11.w\n" \
	"mov r10, c15.z\n" \
	"add r9.x, r4.x, -r11.z\n" \
	"cmp r4, r9.x, r10, c0\n" \
	"add r11.x, r11.z, -c15.z\n" \
	"cmp r9, -r11.x, r4, c0\n" \
	"cmp r4, r11.z, r9, c0\n"

// INTZ soft: each tap is a manual 2x2 bilinear PCF, since DXVK/RADV point-sample depth formats.
// c10 = 0.5, c11 = (mapW, mapH, 1/mapW, 1/mapH), r5 = (baseU, baseV, refS, 1/q), r6.xy = offset.
#define SHADOW_FIX_INTZ_BL_TAP(OX, OY) \
	"add r7.x, r5.x, " OX "\n" \
	"add r7.y, r5.y, " OY "\n" \
	"mul r0.xy, r7, c11\n" \
	"add r0.xy, r0, -c10\n" \
	"frc r1.xy, r0\n" \
	"add r0.xy, r0, -r1\n" \
	"add r0.xy, r0, c10\n" \
	"mul r0.xy, r0, c11.zwzw\n" \
	"texld r2, r0, s0\n" \
	"mov r7, r0\n" \
	"add r7.x, r7.x, c11.z\n" \
	"texld r3, r7, s0\n" \
	"add r7.y, r7.y, c11.w\n" \
	"texld r8, r7, s0\n" \
	"mov r7, r0\n" \
	"add r7.y, r7.y, c11.w\n" \
	"texld r9, r7, s0\n" \
	"add r2.x, r2.x, -r5.z\n" \
	"cmp r2, r2.x, r6.z, c0\n" \
	"add r3.x, r3.x, -r5.z\n" \
	"cmp r3, r3.x, r6.z, c0\n" \
	"add r8.x, r8.x, -r5.z\n" \
	"cmp r8, r8.x, r6.z, c0\n" \
	"add r9.x, r9.x, -r5.z\n" \
	"cmp r9, r9.x, r6.z, c0\n" \
	"lrp r0, r1.x, r3, r2\n" \
	"lrp r7, r1.x, r8, r9\n" \
	"lrp r2, r1.y, r7, r0\n" \
	"add r4, r4, r2\n"

#define SHADOW_FIX_INTZ_HEAD \
	"rcp r5.w, t0.w\n" \
	"mul r5.x, t0.x, r5.w\n" \
	"mul r5.y, t0.y, r5.w\n" \
	"mul r5.z, t0.z, c15.x\n" \
	"add r5.z, r5.z, c15.w\n" \
	"mul r5.z, r5.z, r5.w\n" \
	"mov r4, c0\n" \
	"mov r6.z, c15.z\n"

// c14 = (dx, dy, -dx, -dy) in UV units.
#define SHADOW_FIX_INTZ_OFF_TEXEL \
	"mov r6.x, c14.x\n" \
	"mov r6.y, c14.y\n"

// min(k/q, texel): world-constant penumbra with a texel ceiling; c14 = (k, k, texelX, texelY).
#define SHADOW_FIX_INTZ_OFF_WORLD \
	"mul r6.x, c14.x, r5.w\n" \
	"min r6.x, r6.x, c14.z\n" \
	"mul r6.y, c14.y, r5.w\n" \
	"min r6.y, r6.y, c14.w\n"

#define SHADOW_FIX_INTZ_BODY \
	SHADOW_FIX_INTZ_BL_TAP("r6.x",  "r6.y") \
	SHADOW_FIX_INTZ_BL_TAP("-r6.x", "-r6.y") \
	SHADOW_FIX_INTZ_BL_TAP("r6.x",  "-r6.y") \
	SHADOW_FIX_INTZ_BL_TAP("-r6.x", "r6.y") \
	"mul r4, r4, c12\n" \
	"add r10.x, r5.z, -c15.z\n" \
	"cmp r11, -r10.x, r4, c0\n" \
	"cmp r4, r5.z, r11, c0\n"

// 5x5 texel tent from 9 bilinear taps (Castano's optimized PCF). Each texel is compared against the receiver's
// own plane at that texel (receiver-plane depth bias from screen derivatives), so wide kernels don't self-shadow.
// r14 = (dz/du, dz/dv, plane depth at uv 0 - epsilon); a degenerate or extreme plane falls back to flat.
#define SHADOW_FIX_INTZ_RPDB \
	"dsx r12.xyz, r5\n" \
	"dsy r13.xyz, r5\n" \
	"mul r14.w, r12.x, r13.y\n" \
	"mad r14.w, -r12.y, r13.x, r14.w\n" \
	"mul r14.x, r13.y, r12.z\n" \
	"mad r14.x, -r12.y, r13.z, r14.x\n" \
	"mul r14.y, r12.x, r13.z\n" \
	"mad r14.y, -r13.x, r12.z, r14.y\n" \
	"rcp r15.x, r14.w\n" \
	"mul r14.xy, r14, r15.x\n" \
	"min r14.xy, r14, c17.w\n" \
	"max r14.xy, r14, c18.y\n" \
	"abs r15.y, r14.w\n" \
	"add r15.y, r15.y, -c18.x\n" \
	"cmp r14.xy, r15.y, r14, c0\n" \
	"dp2add r15.z, r5, r14, c0.x\n" \
	"add r14.z, r5.z, -r15.z\n" \
	"add r14.z, r14.z, -c17.z\n"

// Tent grid c19 = (mapW / kx, mapH / ky, kx, ky): r0 = base, r1 = (s, t), offsets r7 / r8 / r9 in grid cells;
// weights r2 = 4-3s, 7, r3 = 1+3s.
#define SHADOW_FIX_INTZ_TENT_SETUP \
	"mov r10, c0\n" \
	"mul r0.xy, r5, c19\n" \
	"add r0.xy, r0, c10\n" \
	"frc r1.xy, r0\n" \
	"add r0.xy, r0, -r1\n" \
	"add r0.xy, r0, -c10\n" \
	"mad r2.xy, r1, c16.y, c16.x\n" \
	"mad r3.xy, r1, c16.z, r6.z\n" \
	"mad r7.xy, r1, c16.w, c16.z\n" \
	"rcp r8.x, r2.x\n" \
	"rcp r8.y, r2.y\n" \
	"mul r7.xy, r7, r8\n" \
	"add r7.xy, r7, c16.w\n" \
	"add r8.xy, r1, c16.z\n" \
	"mul r8.xy, r8, c18.z\n" \
	"rcp r9.x, r3.x\n" \
	"rcp r9.y, r3.y\n" \
	"mul r9.xy, r1, r9\n" \
	"add r9.xy, r9, -c16.w\n"

#define SHADOW_FIX_INTZ_TENT_CMP(R) \
	"add " R ".x, " R ".x, -" R ".y\n" \
	"cmp " R ", " R ".x, r6.z, c0\n"

// Bilinear PCF at base + (OX, OY) grid cells, weighted WU * WV.
#define SHADOW_FIX_INTZ_TENT_TAP(OX, OY, WU, WV) \
	"add r10.x, r0.x, " OX "\n" \
	"add r10.y, r0.y, " OY "\n" \
	"mul r10.xy, r10, c19.zwzw\n" \
	"add r10.xy, r10, -c10\n" \
	"frc r11.xy, r10\n" \
	"add r10.xy, r10, -r11\n" \
	"add r10.xy, r10, c10\n" \
	"mul r10.xy, r10, c11.zwzw\n" \
	"texld r12, r10, s0\n" \
	"dp2add r12.y, r10, r14, r14.z\n" \
	"mov r13, r10\n" \
	"add r13.x, r13.x, c11.z\n" \
	"texld r15, r13, s0\n" \
	"dp2add r15.y, r13, r14, r14.z\n" \
	"add r13.y, r13.y, c11.w\n" \
	"texld r16, r13, s0\n" \
	"dp2add r16.y, r13, r14, r14.z\n" \
	"mov r13, r10\n" \
	"add r13.y, r13.y, c11.w\n" \
	"texld r17, r13, s0\n" \
	"dp2add r17.y, r13, r14, r14.z\n" \
	SHADOW_FIX_INTZ_TENT_CMP("r12") \
	SHADOW_FIX_INTZ_TENT_CMP("r15") \
	SHADOW_FIX_INTZ_TENT_CMP("r16") \
	SHADOW_FIX_INTZ_TENT_CMP("r17") \
	"lrp r18, r11.x, r15, r12\n" \
	"lrp r19, r11.x, r16, r17\n" \
	"lrp r12, r11.y, r19, r18\n" \
	"mul r16.x, " WU ", " WV "\n" \
	"mad r4, r12, r16.x, r4\n"

#define SHADOW_FIX_INTZ_TENT \
	SHADOW_FIX_INTZ_RPDB \
	SHADOW_FIX_INTZ_TENT_SETUP \
	SHADOW_FIX_INTZ_TENT_TAP("r7.x", "r7.y", "r2.x",  "r2.y") \
	SHADOW_FIX_INTZ_TENT_TAP("r8.x", "r7.y", "c17.x", "r2.y") \
	SHADOW_FIX_INTZ_TENT_TAP("r9.x", "r7.y", "r3.x",  "r2.y") \
	SHADOW_FIX_INTZ_TENT_TAP("r7.x", "r8.y", "r2.x",  "c17.x") \
	SHADOW_FIX_INTZ_TENT_TAP("r8.x", "r8.y", "c17.x", "c17.x") \
	SHADOW_FIX_INTZ_TENT_TAP("r9.x", "r8.y", "r3.x",  "c17.x") \
	SHADOW_FIX_INTZ_TENT_TAP("r7.x", "r9.y", "r2.x",  "r3.y") \
	SHADOW_FIX_INTZ_TENT_TAP("r8.x", "r9.y", "c17.x", "r3.y") \
	SHADOW_FIX_INTZ_TENT_TAP("r9.x", "r9.y", "r3.x",  "r3.y") \
	"mul r4, r4, c17.y\n" \
	"add r10.x, r5.z, -c15.z\n" \
	"cmp r11, -r10.x, r4, c0\n" \
	"cmp r4, r5.z, r11, c0\n"

// Legacy drivers sampled with a black border (off-map = shadowed); modern compare samplers ignore
// border color and clamp to the edge texel instead. RQ = register holding 1/q.
#define SHADOW_FIX_UVGUARD(RQ) \
	"mul r9.xy, t0, " RQ "\n" \
	"cmp r4, r9.x, r4, c0\n" \
	"cmp r4, r9.y, r4, c0\n" \
	"add r9.xy, -r9, c15.z\n" \
	"cmp r4, r9.x, r4, c0\n" \
	"cmp r4, r9.y, r4, c0\n"

// Cookie q = t1.z * t1.w: fixed-function carries it in z, the vertex-shader path in w (z = 1).
#define SHADOW_FIX_COOKIE \
	"mov r5, t1\n" \
	"mul r11.y, t1.z, t1.w\n" \
	"rcp r11.y, r11.y\n" \
	"mul r5.xy, r5, r11.y\n" \
	"texld r6, r5, s1\n"

// Taps offset before the divide (offset * q); c14 = (dx, dy, -dx, -dy).
#define SHADOW_FIX_PROLOGUE_SOFT \
	"mov r10, t0\n" \
	"mul r10.z, r10.z, c15.x\n" \
	"add r10.z, r10.z, c15.w\n" \
	"mov r9, r10\n" \
	"mad r9.x, c14.x, r10.w, r9.x\n" \
	"mad r9.y, c14.y, r10.w, r9.y\n" \
	"texldp r0, r9, s0\n" \
	"mov r9, r10\n" \
	"mad r9.x, c14.z, r10.w, r9.x\n" \
	"mad r9.y, c14.w, r10.w, r9.y\n" \
	"texldp r1, r9, s0\n" \
	"mov r9, r10\n" \
	"mad r9.x, c14.x, r10.w, r9.x\n" \
	"mad r9.y, c14.w, r10.w, r9.y\n" \
	"texldp r2, r9, s0\n" \
	"mov r9, r10\n" \
	"mad r9.x, c14.z, r10.w, r9.x\n" \
	"mad r9.y, c14.y, r10.w, r9.y\n" \
	"texldp r3, r9, s0\n" \
	"add r4, r0, r1\n" \
	"add r4, r4, r2\n" \
	"add r4, r4, r3\n" \
	"mul r4, r4, c12\n" \
	"rcp r11.w, t0.w\n" \
	"mul r11.z, r10.z, r11.w\n" \
	"add r11.x, r11.z, -c15.z\n" \
	"cmp r9, -r11.x, r4, c0\n" \
	"cmp r4, r11.z, r9, c0\n"

// Offsets added without *q, so the UV shift is k/q. Spread clamped to min(k, texel*q) and eight
// taps (r0-r3 reused, 2nd-order) to avoid sparse-tap ghosting; c14 = (k, k, texelX, texelY).
#define SHADOW_FIX_PROLOGUE_SOFT_WORLD \
	"mov r10, t0\n" \
	"mul r10.z, r10.z, c15.x\n" \
	"add r10.z, r10.z, c15.w\n" \
	"mul r11.x, c14.z, r10.w\n" \
	"min r11.x, r11.x, c14.x\n" \
	"mul r11.y, c14.w, r10.w\n" \
	"min r11.y, r11.y, c14.y\n" \
	"mov r9, r10\n" \
	"add r9.x, r9.x, r11.x\n" \
	"add r9.y, r9.y, r11.y\n" \
	"texldp r0, r9, s0\n" \
	"mov r9, r10\n" \
	"add r9.x, r9.x, -r11.x\n" \
	"add r9.y, r9.y, -r11.y\n" \
	"texldp r1, r9, s0\n" \
	"mov r9, r10\n" \
	"add r9.x, r9.x, r11.x\n" \
	"add r9.y, r9.y, -r11.y\n" \
	"texldp r2, r9, s0\n" \
	"mov r9, r10\n" \
	"add r9.x, r9.x, -r11.x\n" \
	"add r9.y, r9.y, r11.y\n" \
	"texldp r3, r9, s0\n" \
	"add r4, r0, r1\n" \
	"add r4, r4, r2\n" \
	"add r4, r4, r3\n" \
	"mov r9, r10\n" \
	"add r9.x, r9.x, r11.x\n" \
	"texldp r0, r9, s0\n" \
	"mov r9, r10\n" \
	"add r9.x, r9.x, -r11.x\n" \
	"texldp r1, r9, s0\n" \
	"mov r9, r10\n" \
	"add r9.y, r9.y, r11.y\n" \
	"texldp r2, r9, s0\n" \
	"mov r9, r10\n" \
	"add r9.y, r9.y, -r11.y\n" \
	"texldp r3, r9, s0\n" \
	"add r4, r4, r0\n" \
	"add r4, r4, r1\n" \
	"add r4, r4, r2\n" \
	"add r4, r4, r3\n" \
	"mul r4, r4, c12\n" \
	"rcp r11.w, t0.w\n" \
	"mul r11.z, r10.z, r11.w\n" \
	"add r11.x, r11.z, -c15.z\n" \
	"cmp r9, -r11.x, r4, c0\n" \
	"cmp r4, r11.z, r9, c0\n"

static std::string BuildShadowFixSource(unsigned char Kind, int FilterMode, bool Intz, bool UVGuard, bool LightID = false)
{
	const bool Atten   = (Kind == ShadowPS_SpotAtten || Kind == ShadowPS_OnePassAtten);
	const bool OnePass = (Kind == ShadowPS_OnePass || Kind == ShadowPS_OnePassAtten);
	// The bilinear INTZ kernel needs ps_2_x for its instruction count.
	const bool IntzSoft = Intz && FilterMode != 0;

	std::string S = (IntzSoft ? "ps_2_x\n" : "ps_2_0\n");
	S += "dcl t0\n"
	     "dcl t1\n";
	if (Atten)   S += "dcl t2\n";
	if (OnePass) S += "dcl t3\n";
	S += "dcl v0\n";
	if (OnePass) S += "dcl v1\n";
	S += "dcl_2d s0\n"
	     "dcl_2d s1\n";
	if (Atten)   S += "dcl_2d s2\n";
	if (OnePass) S += "dcl_2d s3\n";
	S += "def c0, 0, 0, 0, 0\n";
	if (IntzSoft)                      S += "def c10, 0.5, 0.5, 0.5, 0.5\ndef c12, 0.25, 0.25, 0.25, 0.25\n";
	if (IntzSoft && FilterMode == 3)
		S += "def c16, 4, -3, 3, -2\n"
		     "def c17, 7, 0.006944444, 0.00002, 16\n"
		     "def c18, 1e-20, -16, 0.142857143, 0\n";
	else if (!Intz && FilterMode == 1) S += "def c12, 0.25, 0.25, 0.25, 0.25\n";
	else if (!Intz && FilterMode == 2) S += "def c12, 0.125, 0.125, 0.125, 0.125\n";

	if (IntzSoft)
	{
		S += SHADOW_FIX_INTZ_HEAD;
		if (FilterMode == 3)
			S += SHADOW_FIX_INTZ_TENT;
		else
		{
			S += (FilterMode == 2) ? SHADOW_FIX_INTZ_OFF_WORLD : SHADOW_FIX_INTZ_OFF_TEXEL;
			S += SHADOW_FIX_INTZ_BODY;
		}
	}
	else
	{
		S += Intz              ? SHADOW_FIX_PROLOGUE_INTZ :
		     (FilterMode == 2) ? SHADOW_FIX_PROLOGUE_SOFT_WORLD :
		     (FilterMode == 1) ? SHADOW_FIX_PROLOGUE_SOFT : SHADOW_FIX_PROLOGUE;
	}
	if (UVGuard)
		S += IntzSoft ? SHADOW_FIX_UVGUARD("r5.w") : SHADOW_FIX_UVGUARD("r11.w");
	S += SHADOW_FIX_COOKIE;

	if (Atten)
		S += "texld r7, t2, s2\n";
	S += "mul r4, r4, r6\n";
	if (Atten)
		S += "mul r4, r4, r7\n";
	S += "cmp r5, -t0.w, c0, r4\n";             // q <= 0 -> no light (back-projection guard)
	if (LightID)
	{
		// Blend is forced additive for these draws, so each light shows in its own color.
		S += "mul r0, r5, c13\n"
		     "mov oC0, r0\n";
	}
	else if (OnePass)
	{
		S += "mov r9, v0\n"                     // ps_2_0 read-port limit: one v# per instruction
		     "mad r9, r5, v1, r9\n"
		     "texld r8, t3, s3\n"
		     "mul r9.xyz, r9, r8\n"
		     "add r9.xyz, r9, r9\n"
		     "mov r9.w, r8.w\n"
		     "mov oC0, r9\n";
	}
	else
	{
		S += "mul r0, r5, v0\n"
		     "mov oC0, r0\n";
	}
	return S;
}

// Diagnostic: green = compare result, yellow/magenta = refS > 1/2, blue = refS < 0,
// cyan = off-map UV, red = q <= 0.
static const char ShadowVizSource[] =
	"ps_2_0\n"
	"dcl t0\n"
	"dcl_2d s0\n"
	"def c0, 1, 0, 0, 1\n"
	"def c1, 0, 0, 1, 1\n"
	"def c2, 0.15, 0.15, 0.15, 1\n"
	"def c3, 0, 0.85, 0, 0\n"
	"def c4, 0, 1, 1, 1\n"
	"def c5, 1, 1, 0, 1\n"
	"def c6, 1, 0, 1, 1\n"
	"mov r10, t0\n"
	"mul r10.z, r10.z, c15.x\n"
	"texldp r0, r10, s0\n"
	"rcp r2.w, t0.w\n"
	"mul r2.z, r10.z, r2.w\n"
	"mov r1, c2\n"
	"mad r1, r0, c3, r1\n"
	"add r4.x, r2.z, -c15.z\n"
	"cmp r3, -r4.x, r1, c5\n"
	"add r4.y, r4.x, -c15.z\n"
	"cmp r5, -r4.y, r3, c6\n"
	"cmp r6, r2.z, r5, c1\n"
	"mul r9.xy, t0, r2.w\n"
	"cmp r6, r9.x, r6, c4\n"
	"cmp r6, r9.y, r6, c4\n"
	"add r9.xy, -r9, c15.z\n"
	"cmp r6, r9.x, r6, c4\n"
	"cmp r6, r9.y, r6, c4\n"
	"cmp r7, -t0.w, c0, r6\n"
	"mov oC0, r7\n";

static const char ShadowVizSourceINTZ[] =
	"ps_2_0\n"
	"dcl t0\n"
	"dcl_2d s0\n"
	"def c0, 1, 0, 0, 1\n"
	"def c1, 0, 0, 1, 1\n"
	"def c2, 0.15, 0.15, 0.15, 1\n"
	"def c3, 0, 0.85, 0, 0\n"
	"def c4, 0, 1, 1, 1\n"
	"def c5, 1, 1, 0, 1\n"
	"def c6, 1, 0, 1, 1\n"
	"def c7, 1, 1, 1, 1\n"
	"def c8, 0, 0, 0, 0\n"
	"mov r10, t0\n"
	"mul r10.z, r10.z, c15.x\n"
	"texldp r0, r10, s0\n"
	"rcp r2.w, t0.w\n"
	"mul r2.z, r10.z, r2.w\n"
	"mov r8, c7\n"
	"add r0.x, r0.x, -r2.z\n"
	"cmp r0, r0.x, r8, c8\n"
	"mov r1, c2\n"
	"mad r1, r0, c3, r1\n"
	"add r4.x, r2.z, -c15.z\n"
	"cmp r3, -r4.x, r1, c5\n"
	"add r4.y, r4.x, -c15.z\n"
	"cmp r5, -r4.y, r3, c6\n"
	"cmp r6, r2.z, r5, c1\n"
	"mul r9.xy, t0, r2.w\n"
	"cmp r6, r9.x, r6, c4\n"
	"cmp r6, r9.y, r6, c4\n"
	"add r9.xy, -r9, c15.z\n"
	"cmp r6, r9.x, r6, c4\n"
	"cmp r6, r9.y, r6, c4\n"
	"cmp r7, -t0.w, c0, r6\n"
	"mov oC0, r7\n";

static std::string GetShadowOverridePSSource(int Mode, unsigned char Kind, int FilterMode, bool Intz, bool UVGuard)
{
	if (Mode == 1)
		return Intz ? ShadowVizSourceINTZ : ShadowVizSource;
	if (Kind == ShadowPS_None || Kind >= SHADOW_PS_KIND_COUNT)
		return std::string();
	return BuildShadowFixSource(Kind, FilterMode, Intz, UVGuard, Mode == 3);
}

// The depth map needs r/q too (COUNT4); the cookie is 2D (COUNT3). A game-chosen count is kept.
DWORD MakeForcedShadowTTFF(DWORD Stage, DWORD GameValue)
{
	DWORD Count = GameValue & 0xFF;
	if (Count == D3DTTFF_DISABLE || Count > D3DTTFF_COUNT4)
		Count = (Stage == 0) ? D3DTTFF_COUNT4 : D3DTTFF_COUNT3;
	return Count | D3DTTFF_PROJECTED;
}
void Direct3DDevice8::ApplyForcedShadowProjection()
{
	for (DWORD Stage = 0; Stage < SHADOW_FORCED_STAGES; ++Stage)
		ProxyInterface->SetTextureStageState(Stage, D3DTSS_TEXTURETRANSFORMFLAGS, MakeForcedShadowTTFF(Stage, GameTextureTransformFlags[Stage]));
}
void Direct3DDevice8::RestoreGameTextureTransform()
{
	for (DWORD Stage = 0; Stage < SHADOW_FORCED_STAGES; ++Stage)
		ProxyInterface->SetTextureStageState(Stage, D3DTSS_TEXTURETRANSFORMFLAGS, GameTextureTransformFlags[Stage]);
}
void Direct3DDevice8::ApplyForcedShadowSampler()
{
	if (ShadowAddressMode == 0)
		return;

	const DWORD Address = (ShadowAddressMode == 1) ? D3DTADDRESS_CLAMP : D3DTADDRESS_BORDER;
	for (DWORD Stage = 0; Stage < SHADOW_ADDR_STAGES; ++Stage)
	{
		ProxyInterface->GetSamplerState(Stage, D3DSAMP_ADDRESSU, &GameAddressU[Stage]);
		ProxyInterface->GetSamplerState(Stage, D3DSAMP_ADDRESSV, &GameAddressV[Stage]);
		ProxyInterface->GetSamplerState(Stage, D3DSAMP_ADDRESSW, &GameAddressW[Stage]);
		ProxyInterface->GetSamplerState(Stage, D3DSAMP_BORDERCOLOR, &GameBorderColor[Stage]);

		ProxyInterface->SetSamplerState(Stage, D3DSAMP_ADDRESSU, Address);
		ProxyInterface->SetSamplerState(Stage, D3DSAMP_ADDRESSV, Address);
		ProxyInterface->SetSamplerState(Stage, D3DSAMP_ADDRESSW, Address);
		if (ShadowAddressMode == 2)
			ProxyInterface->SetSamplerState(Stage, D3DSAMP_BORDERCOLOR, ShadowBorderColor);
	}
}
void Direct3DDevice8::RestoreGameShadowSampler()
{
	if (ShadowAddressMode == 0)
		return;

	for (DWORD Stage = 0; Stage < SHADOW_ADDR_STAGES; ++Stage)
	{
		ProxyInterface->SetSamplerState(Stage, D3DSAMP_ADDRESSU, GameAddressU[Stage]);
		ProxyInterface->SetSamplerState(Stage, D3DSAMP_ADDRESSV, GameAddressV[Stage]);
		ProxyInterface->SetSamplerState(Stage, D3DSAMP_ADDRESSW, GameAddressW[Stage]);
		ProxyInterface->SetSamplerState(Stage, D3DSAMP_BORDERCOLOR, GameBorderColor[Stage]);
	}
}
// Assembly failure is permanent (logged once); the passthrough path keeps working.
IDirect3DPixelShader9 *Direct3DDevice8::GetShadowOverridePS(unsigned char Kind)
{
	IDirect3DPixelShader9 **Slot =
		(ShadowPSMode == 1) ? &ShadowVizPS :
		(Kind < SHADOW_PS_KIND_COUNT) ? &ShadowFixPS[Kind] : nullptr;
	if (Slot == nullptr)
		return nullptr;
	if (*Slot != nullptr)
		return *Slot;

	static bool Failed[SHADOW_PS_KIND_COUNT + 1] = {};
	const size_t FailIndex = (ShadowPSMode == 1) ? SHADOW_PS_KIND_COUNT : Kind;
	if (Failed[FailIndex])
		return nullptr;

	const std::string Source = GetShadowOverridePSSource(ShadowPSMode, Kind, ShadowFilterMode, ShadowUseINTZ, ShadowUVGuard);
	if (Source.empty() || D3DXAssembleShader == nullptr)
	{
		Failed[FailIndex] = true;
		return nullptr;
	}

	ID3DXBuffer *Assembly = nullptr, *ErrorBuffer = nullptr;
	HRESULT hr = D3DXAssembleShader(Source.data(), static_cast<UINT>(Source.size()), nullptr, nullptr, D3DXASM_FLAGS, &Assembly, &ErrorBuffer);
	if (SUCCEEDED(hr))
	{
		hr = ProxyInterface->CreatePixelShader(static_cast<const DWORD *>(Assembly->GetBufferPointer()), Slot);
		Assembly->Release();
	}

	if (FAILED(hr))
	{
		Failed[FailIndex] = true;
		*Slot = nullptr;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
		{
			Log << "ERROR: failed to create shadow override PS (mode=" << ShadowPSMode
			    << " kind=" << ShadowPSKindName(Kind) << " hr=0x" << std::hex << hr << std::dec << ")";
			if (ErrorBuffer != nullptr)
				Log << ": " << static_cast<const char *>(ErrorBuffer->GetBufferPointer());
			Log << "\n";
		}
	}
	if (ErrorBuffer != nullptr)
		ErrorBuffer->Release();

	return *Slot;
}
// Override bound -> DISABLE (the shader divides); map bound -> forced PROJECTED; else the game's value.
void Direct3DDevice8::SyncShadowProjection()
{
	if (ShadowPSOverrideActive)
	{
		for (DWORD Stage = 0; Stage < SHADOW_FORCED_STAGES; ++Stage)
			ProxyInterface->SetTextureStageState(Stage, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
	}
	else if (ShadowMapBound)
	{
		ApplyForcedShadowProjection();
	}
	else
	{
		RestoreGameTextureTransform();
	}
}
// Assumes the proxy currently holds the game's PS.
void Direct3DDevice8::ReevaluateShadowPS()
{
	// Proxy calls made while the game records a state block would be captured into it.
	if (IsRecordingState)
		return;

	unsigned char Kind = ShadowPS_None;
	if (ShadowPSMode != 0 && ShadowMapBound && CurrentPixelShaderHandle != 0)
	{
		const auto It = ShadowPSKinds.find(CurrentPixelShaderHandle);
		if (It != ShadowPSKinds.end())
			Kind = It->second;
	}

	IDirect3DPixelShader9 *Override = (Kind != ShadowPS_None) ? GetShadowOverridePS(Kind) : nullptr;

	if (Override != nullptr)
	{
		// c15 sits above the ps_1_x range (c0..c7), so the game's own constants can't clobber it.
		const float Scale = (ShadowZScaleOverride > 0.0f) ? ShadowZScaleOverride :
			(ShadowMapBitCount == 16) ? 65535.0f :
			(ShadowMapBitCount == 15) ? 32767.0f : 16777215.0f;
		const float C15[4] = { 1.0f / Scale, Scale, 1.0f, (ShadowFilterMode == 3) ? ShadowUnbias : EffectiveShadowUnbias() };
		ProxyInterface->SetPixelShaderConstantF(15, C15, 1);

		if (ShadowPSMode == 3)
		{
			static const float Palette[8][4] = {
				{ 1, 0, 0, 1 },
				{ 0, 1, 0, 1 },
				{ 0, 0, 1, 1 },
				{ 1, 1, 0, 1 },
				{ 1, 0, 1, 1 },
				{ 0, 1, 1, 1 },
				{ 1, 0.4f, 0, 1 },
				{ 1, 1, 1, 1 },
			};
			const int Pass = (ShadowLightPassIndex > 0) ? ShadowLightPassIndex - 1 : 0;
			float C13[4];
			if (ShadowLightIDSolo >= 0)
			{
				const float On = (Pass == ShadowLightIDSolo) ? 1.0f : 0.0f;
				C13[0] = C13[1] = C13[2] = On; C13[3] = 1.0f;
			}
			else
			{
				const float *P = Palette[Pass % 8];
				C13[0] = P[0]; C13[1] = P[1]; C13[2] = P[2]; C13[3] = P[3];
			}
			ProxyInterface->SetPixelShaderConstantF(13, C13, 1);
		}

		if (ShadowUseINTZ)
		{
			const float MW = MapWidthOrDefault();
			const float MH = MapHeightOrDefault();
			const float C11[4] = { MW, MH, 1.0f / MW, 1.0f / MH };
			ProxyInterface->SetPixelShaderConstantF(11, C11, 1);
			if (ShadowFilterMode == 3)
			{
				const float KX = (MW > ShadowTentRef) ? MW / ShadowTentRef : 1.0f;
				const float KY = (MH > ShadowTentRef) ? MH / ShadowTentRef : 1.0f;
				const float C19[4] = { MW / KX, MH / KY, KX, KY };
				ProxyInterface->SetPixelShaderConstantF(19, C19, 1);
			}
		}

		if (ShadowFilterMode == 1)
		{
			const float DX = ShadowFilterRadius / MapWidthOrDefault();
			const float DY = ShadowFilterRadius / MapHeightOrDefault();
			const float C14[4] = { DX, DY, -DX, -DY };
			ProxyInterface->SetPixelShaderConstantF(14, C14, 1);
		}
		else if (ShadowFilterMode == 2)
		{
			const float TX = ShadowFilterMaxSpread / MapWidthOrDefault();
			const float TY = ShadowFilterMaxSpread / MapHeightOrDefault();
			const float C14[4] = { ShadowFilterWorld, ShadowFilterWorld, TX, TY };
			ProxyInterface->SetPixelShaderConstantF(14, C14, 1);
		}

		if (Debug::DumpEnabled())
		{
			static bool Logged = false;
			if (!Logged)
			{
				Logged = true;
				std::ofstream Log(Settings::LogPath(), std::ios::app);
				if (Log)
					Log << "shadow override active: mapbits=" << ShadowMapBitCount
					    << " zscale=" << Scale
					    << (ShadowZScaleOverride > 0.0f ? " (override)" : " (auto)") << "\n";
			}
		}

		ProxyInterface->SetPixelShader(Override);
		ShadowPSOverrideActive = true;
	}
	else if (ShadowPSOverrideActive)
	{
		ProxyInterface->SetPixelShader(reinterpret_cast<IDirect3DPixelShader9 *>(CurrentPixelShaderHandle));
		ShadowPSOverrideActive = false;
	}

	SyncShadowProjection();
}
// Non-indexed fans in the caster pass are BSP occluder faces.
bool Direct3DDevice8::BeginCasterBSPDraw()
{
	if (!InShadowCasterPass || ShadowSlopeBias == 0.0f || ShadowSlopeBiasBSP == ShadowSlopeBias)
		return false;
	ProxyInterface->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS, *reinterpret_cast<const DWORD *>(&ShadowSlopeBiasBSP));
	return true;
}
void Direct3DDevice8::EndCasterBSPDraw(bool Overridden)
{
	if (Overridden)
		ProxyInterface->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS, *reinterpret_cast<const DWORD *>(&ShadowSlopeBias));
}
bool Direct3DDevice8::BeginShadowDraw(DWORD &SavedBlend)
{
	if (!ShadowMapBound || IsRecordingState)
		return false;

	MaybeCaptureBeamAnchor();

	LogShadowDrawState();

	// UnrealEd leaves the receive VS light color c41 black, so shadows compute but stay invisible.
	EditorLightApplied = false;
	if (IsEditorHost && ShadowPSMode == 2 && ShadowPSOverrideActive)
	{
		ProxyInterface->GetVertexShaderConstantF(41, SavedC41, 1);
		// Only a truly black c41 is rescued; a real light color would be washed out.
		const bool IsBlack = SavedC41[0] < 0.004f && SavedC41[1] < 0.004f && SavedC41[2] < 0.004f;
		if (IsBlack)
		{
			const float L = ShadowEditorLight;
			const float C41[4] = { L, L, L, 1.0f };
			ProxyInterface->SetVertexShaderConstantF(41, C41, 1);
			EditorLightApplied = true;
		}
	}

	if (ShadowPSMode == 1 && ShadowPSOverrideActive)
	{
		SavedBlend = MirrorAlphaBlendEnable;
		if (SavedBlend != FALSE)
		{
			SetRenderStateMirrored(D3DRS_ALPHABLENDENABLE, FALSE);
			return true;
		}
	}

	// OnePass base draws render with blending off and would otherwise replace the framebuffer.
	LightsBlendApplied = false;
	if (ShadowPSMode == 3 && ShadowPSOverrideActive)
	{
		SavedLightsEnable = MirrorAlphaBlendEnable;
		SavedLightsSrc = MirrorSrcBlend;
		SavedLightsDst = MirrorDestBlend;
		SetRenderStateMirrored(D3DRS_ALPHABLENDENABLE, TRUE);
		SetRenderStateMirrored(D3DRS_SRCBLEND, D3DBLEND_ONE);
		SetRenderStateMirrored(D3DRS_DESTBLEND, D3DBLEND_ONE);
		LightsBlendApplied = true;
	}
	return false;
}
void Direct3DDevice8::EndShadowDraw(bool BlendOverridden, DWORD SavedBlend)
{
	if (BlendOverridden)
		SetRenderStateMirrored(D3DRS_ALPHABLENDENABLE, SavedBlend);
	if (LightsBlendApplied)
	{
		SetRenderStateMirrored(D3DRS_ALPHABLENDENABLE, SavedLightsEnable);
		SetRenderStateMirrored(D3DRS_SRCBLEND, SavedLightsSrc);
		SetRenderStateMirrored(D3DRS_DESTBLEND, SavedLightsDst);
		LightsBlendApplied = false;
	}
	if (EditorLightApplied)
	{
		ProxyInterface->SetVertexShaderConstantF(41, SavedC41, 1);
		EditorLightApplied = false;
	}
}

namespace Shadow
{
	void Configure()
	{
		if (const char *Val = Settings::Get("SC_SHADOW_ADDRESS"))
		{
			switch (Val[0])
			{
			case 'o': case 'O': case '0': ShadowAddressMode = 0; break;
			case 'c': case 'C': case '1': ShadowAddressMode = 1; break;
			case 'b': case 'B': case '2': ShadowAddressMode = 2; break;
			default: break;
			}
		}
		if (const char *Val = Settings::Get("SC_SHADOW_BORDERCOLOR"))
			ShadowBorderColor = static_cast<DWORD>(std::strtoul(Val, nullptr, 16));
		// Multiplier: lower closes leaks under occluder edges, higher fixes acne.
		if (const char *Val = Settings::Get("SC_SHADOW_DEPTHBIAS"))
			SetShadowDepthBiasScale(static_cast<float>(std::atof(Val)));
		if (const char *Val = Settings::Get("SC_SHADOW_PS"))
		{
			switch (Val[0])
			{
			case 'o': case 'O': case '0': ShadowPSMode = 0; break;
			case 'v': case 'V': case '1': ShadowPSMode = 1; break;
			case 'f': case 'F': case '2': ShadowPSMode = 2; break;
			case 'l': case 'L': case '3': ShadowPSMode = 3; break;
			default: break;
			}
		}
		// N = only that caster pass, in white.
		if (const char *Val = Settings::Get("SC_SHADOW_LIGHTID"))
			ShadowLightIDSolo = std::atoi(Val);
		if (const char *Val = Settings::Get("SC_SHADOW_ZSCALE"))
			ShadowZScaleOverride = static_cast<float>(std::atof(Val));
		if (const char *Val = Settings::Get("SC_SHADOW_UVGUARD"))
			ShadowUVGuard = (Val[0] != '0' && Val[0] != 'o' && Val[0] != 'O');
		ShadowUseINTZ = (Settings::WineHost() != nullptr);
		if (const char *Val = Settings::Get("SC_SHADOW_INTZ"))
		{
			if (Val[0] != 'a' && Val[0] != 'A')
				ShadowUseINTZ = (Val[0] != '0' && Val[0] != 'o' && Val[0] != 'O');
		}
		if (const char *Val = Settings::Get("SC_SHADOW_FILTER"))
		{
			switch (Val[0])
			{
			case 'h': case 'H': case '0': ShadowFilterMode = 0; break;
			case 's': case 'S': case '1': ShadowFilterMode = 1; break;
			case 'w': case 'W': case '2': ShadowFilterMode = 2; break;
			case 't': case 'T': case '3': ShadowFilterMode = 3; break;
			default: break;
			}
		}
		if (ShadowFilterMode == 3 && !ShadowUseINTZ)
			ShadowFilterMode = 2;
		if (const char *Val = Settings::Get("SC_SHADOW_FILTER_RADIUS"))
		{
			const float Radius = static_cast<float>(std::atof(Val));
			if (Radius > 0.0f)
				ShadowFilterRadius = Radius;
		}
		if (const char *Val = Settings::Get("SC_SHADOW_FILTER_WORLD"))
		{
			const float World = static_cast<float>(std::atof(Val));
			if (World > 0.0f)
				ShadowFilterWorld = World;
		}
		if (const char *Val = Settings::Get("SC_SHADOW_FILTER_MAXSPREAD"))
		{
			const float Spread = static_cast<float>(std::atof(Val));
			if (Spread > 0.0f)
				ShadowFilterMaxSpread = Spread;
		}
		if (const char *Val = Settings::Get("SC_SHADOW_UNBIAS"))
			ShadowUnbias = static_cast<float>(std::atof(Val));
		if (const char *Val = Settings::Get("SC_SHADOW_UNBIAS_TEXEL"))
			ShadowUnbiasTexel = static_cast<float>(std::atof(Val));
		if (const char *Val = Settings::Get("SC_SHADOW_SLOPEBIAS"))
			ShadowSlopeBias = static_cast<float>(std::atof(Val));
		if (const char *Val = Settings::Get("SC_SHADOW_SLOPEBIAS_BSP"))
			ShadowSlopeBiasBSP = static_cast<float>(std::atof(Val));
		if (const char *Val = Settings::Get("SC_SHADOW_BIASCONST"))
			ShadowBiasConst = static_cast<float>(std::atof(Val));
		if (const char *Val = Settings::Get("SC_SHADOW_EDITORLIGHT"))
			ShadowEditorLight = static_cast<float>(std::atof(Val));
	}

	void LogConfig(std::ostream &Log, bool IsEditorHost)
	{
		Log << "  ShadowAddressMode=" << ShadowAddressMode
		    << " ShadowBorderColor=" << std::hex << ShadowBorderColor << std::dec
		    << " ShadowPSMode=" << ShadowPSMode
		    << " (0=off 1=viz 2=fix 3=lights)"
		    << " ShadowUseINTZ=" << (ShadowUseINTZ ? 1 : 0)
		    << " (0=hw-compare 1=INTZ bilinear-PCF)"
		    << " ShadowUVGuard=" << (ShadowUVGuard ? 1 : 0)
		    << " (1 = out-of-map UV forced shadowed)\n";
		const char *WineVer = Settings::WineHost();
		Log << "  WineHost=" << (WineVer != nullptr ? WineVer : "no (native Windows)")
		    << " -> SC_SHADOW_INTZ auto default = " << (WineVer != nullptr ? 1 : 0) << "\n";
		Log << "  IsEditorHost=" << (IsEditorHost ? 1 : 0)
		    << " ShadowEditorLight=" << ShadowEditorLight
		    << (IsEditorHost ? " (editor receive light-color rescue ACTIVE)" : "")
		    << "\n";
	}

	void SetMapDesc(DWORD BitCount, DWORD Width, DWORD Height)
	{
		ShadowMapBitCount = BitCount;
		ShadowMapWidth    = Width;
		ShadowMapHeight   = Height;
	}

	int   AddressMode()     { return ShadowAddressMode; }
	float SlopeBias()       { return ShadowSlopeBias; }
	float BiasConst()       { return ShadowBiasConst; }
	float SlopeBiasBSP()    { return ShadowSlopeBiasBSP; }
	bool  UseINTZ()         { return ShadowUseINTZ; }
	float ZScaleOverride()  { return ShadowZScaleOverride; }
	DWORD MapBits()         { return ShadowMapBitCount; }
	float EffectiveUnbias() { return EffectiveShadowUnbias(); }

	bool MapBound()               { return ShadowMapBound; }
	void SetMapBound(bool Bound)  { ShadowMapBound = Bound; }
	DWORD GameTTFF(DWORD Stage)   { return GameTextureTransformFlags[Stage]; }

	bool OnSetSamplerAddress(DWORD Stage, DWORD Type, DWORD Value)
	{
		if (Stage >= SHADOW_ADDR_STAGES || !ShadowMapBound || ShadowAddressMode == 0)
			return false;
		switch (Type)
		{
		case D3DTSS_ADDRESSU: GameAddressU[Stage] = Value; return true;
		case D3DTSS_ADDRESSV: GameAddressV[Stage] = Value; return true;
		case D3DTSS_ADDRESSW: GameAddressW[Stage] = Value; return true;
		// Border color is only ours in border mode; in clamp mode the game keeps it.
		case D3DTSS_BORDERCOLOR:
			if (ShadowAddressMode != 2)
				return false;
			GameBorderColor[Stage] = Value;
			return true;
		default: return false;
		}
	}

	bool OnSetTextureTransformFlags(DWORD Stage, DWORD &Value)
	{
		if (Stage >= SHADOW_FORCED_STAGES)
			return false;
		GameTextureTransformFlags[Stage] = Value;
		if (ShadowPSOverrideActive)
			return true;
		if (ShadowMapBound)
			Value = MakeForcedShadowTTFF(Stage, Value);
		return false;
	}

	bool OnGetTextureTransformFlags(DWORD Stage, DWORD *pValue)
	{
		if (Stage >= SHADOW_FORCED_STAGES || !ShadowMapBound)
			return false;
		if (pValue != nullptr)
			*pValue = GameTextureTransformFlags[Stage];
		return true;
	}

	void Shutdown()
	{
		for (IDirect3DPixelShader9 *&Shader : ShadowFixPS)
		{
			if (Shader != nullptr)
			{
				Shader->Release();
				Shader = nullptr;
			}
		}
		if (ShadowVizPS != nullptr)
		{
			ShadowVizPS->Release();
			ShadowVizPS = nullptr;
		}
	}

	DWORD InternalRefs()
	{
		DWORD Refs = 0;
		for (IDirect3DPixelShader9 *const Shader : ShadowFixPS)
		{
			if (Shader != nullptr)
				++Refs;
		}
		if (ShadowVizPS != nullptr)
			++Refs;
		return Refs;
	}

	void ReleaseDeviceObjects(IDirect3DDevice9 *Device)
	{
		if (ShadowPSOverrideActive)
		{
			Device->SetPixelShader(nullptr); // a bound shader is device-referenced
			ShadowPSOverrideActive = false;
		}
		Shutdown();
	}

	bool PSOverrideActive()                { return ShadowPSOverrideActive; }
	void SetPSOverrideActive(bool Active)  { ShadowPSOverrideActive = Active; }

	void OnPSCreated(DWORD Handle, unsigned char Kind)
	{
		if (Kind != ShadowPS_None)
			ShadowPSKinds[Handle] = Kind;
	}
	void OnPSDeleted(DWORD Handle)         { ShadowPSKinds.erase(Handle); }

	unsigned char PSKind(DWORD Handle)
	{
		const auto It = ShadowPSKinds.find(Handle);
		return (It != ShadowPSKinds.end()) ? It->second : ShadowPS_None;
	}

	bool InCasterPass()          { return InShadowCasterPass; }
	void SetInCasterPass(bool In){ InShadowCasterPass = In; }

	int  LightPassIndex()        { return ShadowLightPassIndex; }
	void BeginCasterPass()       { ++ShadowLightPassIndex; }
	void ResetLightPassIndex()   { ShadowLightPassIndex = 0; }
}
