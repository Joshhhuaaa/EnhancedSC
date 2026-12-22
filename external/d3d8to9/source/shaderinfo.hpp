/**
 * Copyright (C) 2015 Patrick Mours. All rights reserved.
 * License: https://github.com/crosire/d3d8to9#license
 */

#pragma once

#include <d3d9.h>
#include <windows.h>
#include <string>
#include <vector>

// Shader translation and fingerprint records shared by the shadow, beam, specfix and debug paths.

struct VertexShaderInfo
{
	IDirect3DVertexShader9 *Shader = nullptr;
	// Same shader with oT3 as a camera-space reflection, for one-pass Echelon draws of a TexEnvMap.
	IDirect3DVertexShader9 *EnvMapShader = nullptr;
	IDirect3DVertexDeclaration9 *Declaration = nullptr;
	// Original D3D8 disassembly, for SC_SHADOW_DUMP.
	std::string Source;
	// D3DVSD_CONST values: D3D8 loads them at SetVertexShader and the app may overwrite them after,
	// so they must not become immutable D3D9 defs (that collapsed the spotlight beams).
	struct DeclConstant { DWORD Register; float Value[4]; };
	std::vector<DeclConstant> DeclConstants;
	// Diagnostics: the raw D3D8 declaration tokens and the translated elements.
	std::vector<DWORD> DeclTokens;
	std::vector<D3DVERTEXELEMENT9> Elements;
	// Beam volume VS: relies on the legacy implicit perspective divide, so D3DTTFF_PROJECTED is
	// forced while it is bound without a pixel shader.
	bool IsBeamShader = false;
	// Layer passthrough VS used by the additive specular envmap pass, which expects fixed-function
	// reflection texgen that the programmable pipeline never runs.
	bool IsSpecPassthrough = false;
};

// The four ps_1_1 shadow-receive shaders in D3DDrv.dll.
enum ShadowPSKind : unsigned char
{
	ShadowPS_None = 0,
	ShadowPS_Spot,
	ShadowPS_SpotAtten,
	ShadowPS_OnePass,
	ShadowPS_OnePassAtten,
};

const char *ShadowPSKindName(unsigned char Kind);
