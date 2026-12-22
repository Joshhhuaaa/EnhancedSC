/**
 * Copyright (C) 2015 Patrick Mours. All rights reserved.
 * License: https://github.com/crosire/d3d8to9#license
 */

#include "d3dx9.hpp"
#include "d3d8to9.hpp"
#include "shaderinfo.hpp"
#include "settings.hpp"
#include "debug.hpp"
#include "fog.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <regex>

// The Echelon path skips the per-actor SetLight block; ApplySpecFixLightPatch re-enables it and the
// strategy-slot trampolines record those lights for the lit specular VS.
struct EngineLightSlot
{
	DWORD Gen = 0;
	bool  Valid = false;
	BYTE  Info[0x4C] = {};  // FRenderLightInfo
};
static EngineLightSlot g_EngineLights[6];
static DWORD g_EngineLightGen = 0;       // bumped by the per-actor ambient call
static DWORD g_EngineAmbientColor = 0;
static float g_EngineViewMatrix[16] = {};// RI+0x94 world->camera
static DWORD g_VSSetLightImpl = 0, g_VSAmbientImpl = 0;
static bool  g_SpecFixLightPatchLive = false;
static bool  g_EnvMapMaterial = false;   // the material last set is a camera-space TexEnvMap
// Shader creation failures latch per device, not per process.
static struct { bool SpecFixVS[2]; bool SpecFixVSLit[2]; bool SpecFixSpotPS; bool SpecFixDebugTex; bool BSPSpecVS[2]; bool BSPSpecPS[2]; bool BSPSpecVS2[2]; bool BSPSpecPSLM; } g_Failed;
void Direct3DDevice8::ResetSpecFixFailures()
{
	g_Failed = {};
}
static DWORD g_SetMaterialImpl = 0;
static const BYTE *g_TexEnvMapClass = nullptr, *g_ModifierClass = nullptr, *g_ShaderClass = nullptr;
static const BYTE *g_CustomLightClass = nullptr;

static void __cdecl RecordEngineLight(void *RI, int Index, const void *Info)
{
	UNREFERENCED_PARAMETER(RI);
	if (static_cast<unsigned>(Index) >= 6)
		return;
	EngineLightSlot &S = g_EngineLights[Index];
	S.Gen = g_EngineLightGen;
	S.Valid = (Info != nullptr);
	if (Info != nullptr)
		std::memcpy(S.Info, Info, sizeof(S.Info));
}
static void __cdecl RecordEngineAmbient(void *RI, DWORD Color)
{
	++g_EngineLightGen;
	g_EngineAmbientColor = Color;
	// RI+0x94 is the engine's own world->camera; D3DTS_VIEW isn't fresh on this programmable-VS path.
	std::memcpy(g_EngineViewMatrix, static_cast<const BYTE *>(RI) + 0x94, sizeof(g_EngineViewMatrix));
}

static bool IsAClass(const BYTE *Obj, const BYTE *Class)
{
	for (const BYTE *C = *reinterpret_cast<const BYTE *const *>(Obj + 0x24); C != nullptr;
	     C = *reinterpret_cast<const BYTE *const *>(C + 0x2C))
		if (C == Class)
			return true;
	return false;
}
static DWORD g_MaterialSerial = 0;
static void __cdecl RecordMaterial(const BYTE *Mat)
{
	++g_MaterialSerial;
	g_EnvMapMaterial = false;
	// Lit one-pass draws wrap the mesh's own material, which is null on light-only passes.
	if (Mat != nullptr && IsAClass(Mat, g_CustomLightClass))
		Mat = *reinterpret_cast<const BYTE *const *>(Mat + 0x50);
	for (int Depth = 0; Mat != nullptr && Depth < 8; ++Depth)
	{
		if (IsAClass(Mat, g_TexEnvMapClass))
		{
			g_EnvMapMaterial = (Mat[0x58] == 1);  // EM_CameraSpace
			return;
		}
		if (!IsAClass(Mat, g_ModifierClass) && !IsAClass(Mat, g_ShaderClass))
			return;
		Mat = *reinterpret_cast<const BYTE *const *>(Mat + 0x4C);  // Modifier.Material / Shader.Diffuse
	}
}

// Chain to the vanilla impl unconditionally: dropping its VS-constant writes blacks out skeletal meshes.
// JMP lets the target's own RET n clean the stack, so these work for any slot arity.
#ifndef _M_IX86
// Naked/inline-asm trampolines are x86-only.
void ApplySpecFixLightPatch()
{
	std::ofstream Log(Settings::LogPath(), std::ios::app);
	if (Log) Log << "SC_SPECFIX_LIGHTS: unsupported on this architecture -- flat D stays\n";
}
void ApplyBSPSpecShadowPatch()
{
	std::ofstream Log(Settings::LogPath(), std::ios::app);
	if (Log) Log << "SC_BSPSPEC_SHADOWSPEC: unsupported on this architecture -- skipped\n";
}
void ApplyEnvMapMaterialPatch() {}
#else
static void __declspec(naked) SpecFixSetLightSlotTramp()
{
	__asm {
		push ecx
		push edx
		mov  eax, [esp + 0x14]   // Info  (orig esp+0xC)
		push eax
		mov  eax, [esp + 0x14]   // Index (orig esp+8)
		push eax
		mov  eax, [esp + 0x14]   // RI    (orig esp+4)
		push eax
		call RecordEngineLight
		add  esp, 12
		pop  edx
		pop  ecx
		jmp  dword ptr [g_VSSetLightImpl]
	}
}
static void __declspec(naked) SpecFixAmbientSlotTramp()
{
	__asm {
		push ecx
		push edx
		mov  eax, [esp + 0x10]   // Color (orig esp+8)
		push eax
		mov  eax, [esp + 0x10]   // RI    (orig esp+4)
		push eax
		call RecordEngineAmbient
		add  esp, 8
		pop  edx
		pop  ecx
		jmp  dword ptr [g_VSAmbientImpl]
	}
}

static void __declspec(naked) SetMaterialTramp()
{
	__asm {
		push ecx
		push edx
		push dword ptr [esp + 0x0C]   // Material (orig esp+4)
		call RecordMaterial
		add  esp, 4
		pop  edx
		pop  ecx
		jmp  dword ptr [g_SetMaterialImpl]
	}
}

static bool SpecFixPatchWrite(BYTE *P, const void *Repl, size_t Len)
{
	DWORD Old = 0;
	if (!VirtualProtect(P, Len, PAGE_EXECUTE_READWRITE, &Old))
		return false;
	std::memcpy(P, Repl, Len);
	VirtualProtect(P, Len, Old, &Old);
	FlushInstructionCache(GetCurrentProcess(), P, Len);
	return true;
}
void ApplySpecFixLightPatch()
{
	static bool Attempted = false;
	if (Attempted)
		return;
	Attempted = true;

	std::ofstream Log(Settings::LogPath(), std::ios::app);
	const HMODULE Eng = GetModuleHandleA("Engine.dll");
	const HMODULE Drv = GetModuleHandleA("D3DDrv.dll");
	if (Eng == nullptr || Drv == nullptr)
	{
		if (Log) Log << "SC_SPECFIX_LIGHTS: Engine.dll/D3DDrv.dll not loaded -- patch skipped\n";
		return;
	}
	BYTE *const E = reinterpret_cast<BYTE *>(Eng);
	BYTE *const D = reinterpret_cast<BYTE *>(Drv);
	g_VSSetLightImpl = reinterpret_cast<DWORD>(D + 0x1F6A0);
	g_VSAmbientImpl  = reinterpret_cast<DWORD>(D + 0x1FFE0);

	// All-or-nothing: verify every site before writing any.
	static const BYTE JnzOrig[6] = { 0x0F, 0x85, 0x26, 0x05, 0x00, 0x00 }; // JNZ +0x526
	// Same flag skips the SetLight(i,NULL) cleanup; skipped, the lights linger in the 6-slot VS for the next mesh.
	static const BYTE CleanupJnzOrig[2] = { 0x75, 0x1A }; // JNZ +0x1A
	static const DWORD SetSlotRva[4] = { 0x31684, 0x31654, 0x315F4, 0x314BC }; // modes 5,6,7,13
	static const DWORD AmbSlotRva[4] = { 0x3168C, 0x3165C, 0x315FC, 0x314C4 };
	bool Ok = (std::memcmp(E + 0x1B2D95, JnzOrig, sizeof(JnzOrig)) == 0) &&
	          (std::memcmp(E + 0x1B50ED, CleanupJnzOrig, sizeof(CleanupJnzOrig)) == 0);
	for (int i = 0; i < 4 && Ok; ++i)
		Ok = (*reinterpret_cast<DWORD *>(D + SetSlotRva[i]) == g_VSSetLightImpl) &&
		     (*reinterpret_cast<DWORD *>(D + AmbSlotRva[i]) == g_VSAmbientImpl);
	if (!Ok)
	{
		if (Log)
			Log << "SC_SPECFIX_LIGHTS: byte verification FAILED (unexpected game build?) -- no patches applied, flat D stays\n";
		return;
	}

	// Slots before the JNZ: the un-skipped block must never run against half-installed slots.
	static const BYTE Nops[6] = { 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
	const DWORD SetTramp = reinterpret_cast<DWORD>(&SpecFixSetLightSlotTramp);
	const DWORD AmbTramp = reinterpret_cast<DWORD>(&SpecFixAmbientSlotTramp);
	Ok = true;
	for (int i = 0; i < 4 && Ok; ++i)
		Ok = SpecFixPatchWrite(D + SetSlotRva[i], &SetTramp, 4) &&
		     SpecFixPatchWrite(D + AmbSlotRva[i], &AmbTramp, 4);
	if (Ok)
		Ok = SpecFixPatchWrite(E + 0x1B50ED, Nops, sizeof(CleanupJnzOrig)) &&
		     SpecFixPatchWrite(E + 0x1B2D95, Nops, sizeof(Nops));
	g_SpecFixLightPatchLive = Ok;
	if (Log)
		Log << (Ok ? "SC_SPECFIX_LIGHTS: engine light-surfacing patches applied (P1-P4)\n"
		           : "SC_SPECFIX_LIGHTS: VirtualProtect/write FAILED mid-patch -- state inconsistent, report this\n");
}

// Records whether each material set through the render interface is a reflection map.
void ApplyEnvMapMaterialPatch()
{
	static bool Attempted = false;
	if (Attempted)
		return;
	Attempted = true;

	std::ofstream Log(Settings::LogPath(), std::ios::app);
	const HMODULE Eng = GetModuleHandleA("Engine.dll");
	const HMODULE Drv = GetModuleHandleA("D3DDrv.dll");
	if (Eng == nullptr || Drv == nullptr)
	{
		if (Log) Log << "SC_SPECFIX: Engine.dll/D3DDrv.dll not loaded -- one-pass reflection patch skipped\n";
		return;
	}
	g_TexEnvMapClass = reinterpret_cast<const BYTE *>(GetProcAddress(Eng, "?PrivateStaticClass@UTexEnvMap@@0VUClass@@A"));
	g_ModifierClass  = reinterpret_cast<const BYTE *>(GetProcAddress(Eng, "?PrivateStaticClass@UModifier@@0VUClass@@A"));
	g_ShaderClass    = reinterpret_cast<const BYTE *>(GetProcAddress(Eng, "?PrivateStaticClass@UShader@@0VUClass@@A"));
	g_CustomLightClass = reinterpret_cast<const BYTE *>(GetProcAddress(Eng, "?PrivateStaticClass@UCustomLightMaterial@@0VUClass@@A"));

	BYTE *const D = reinterpret_cast<BYTE *>(Drv);
	BYTE *const Slot = D + 0x3177C; // FD3DRenderInterface vtable, SetMaterial
	g_SetMaterialImpl = reinterpret_cast<DWORD>(D + 0x13110);
	if (g_TexEnvMapClass == nullptr || g_ModifierClass == nullptr || g_ShaderClass == nullptr ||
	    g_CustomLightClass == nullptr ||
	    *reinterpret_cast<DWORD *>(Slot) != g_SetMaterialImpl)
	{
		if (Log) Log << "SC_SPECFIX: one-pass reflection patch verification FAILED (unexpected game build?) -- not applied\n";
		return;
	}
	const DWORD Tramp = reinterpret_cast<DWORD>(&SetMaterialTramp);
	const bool Ok = SpecFixPatchWrite(Slot, &Tramp, sizeof(Tramp));
	if (Log)
		Log << (Ok ? "SC_SPECFIX: one-pass reflection patch applied\n" : "SC_SPECFIX: one-pass reflection patch write FAILED\n");
}

// Revives the dead shadow-light-list branch of the BSP specular pass gate, so surfaces lit only by
// Echelon shadow lights still get their specular pass, as on Xbox.
void ApplyBSPSpecShadowPatch()
{
	static bool Attempted = false;
	if (Attempted)
		return;
	Attempted = true;

	std::ofstream Log(Settings::LogPath(), std::ios::app);
	const HMODULE Eng = GetModuleHandleA("Engine.dll");
	if (Eng == nullptr)
	{
		if (Log) Log << "SC_BSPSPEC_SHADOWSPEC: Engine.dll not loaded -- patch skipped\n";
		return;
	}
	BYTE *const E = reinterpret_cast<BYTE *>(Eng);

	static const BYTE Jz1Orig[2]  = { 0x74, 0x0F }; // JZ  0x1045EB4D
	static const BYTE Jmp2Orig[2] = { 0xEB, 0x46 }; // JMP 0x1045EB93
	const bool Ok = (std::memcmp(E + 0x15EB3C, Jz1Orig, 2) == 0) &&
	                (std::memcmp(E + 0x15EB4B, Jmp2Orig, 2) == 0);
	if (!Ok)
	{
		if (Log)
			Log << "SC_BSPSPEC_SHADOWSPEC: byte verification FAILED (unexpected game build?) -- no patches applied\n";
		return;
	}
	static const BYTE Nops[2] = { 0x90, 0x90 };
	const bool Wrote = SpecFixPatchWrite(E + 0x15EB3C, Nops, 2) &&
	                   SpecFixPatchWrite(E + 0x15EB4B, Nops, 2);
	if (Log)
		Log << (Wrote ? "SC_BSPSPEC_SHADOWSPEC: shadow-lit BSP specular-pass patch applied (P1+P2)\n"
		              : "SC_BSPSPEC_SHADOWSPEC: VirtualProtect/write FAILED mid-patch -- state inconsistent, report this\n");
}
#endif // _M_IX86

// Emulates the FF CAMERASPACEREFLECTIONVECTOR texgen the multi-pass specular VS was designed for.
// D3D8 decl translation puts the normal in usage BLENDWEIGHT (v1) and the base UV in usage NORMAL (v3).
static const char SpecFixVSSourceFmt[] =
	"vs_1_1\n"
	"dcl_position v0\n"
	"%s"
	"%s"
	"dcl_normal v3\n"
	"def c63, %f, %f, %f, 1.0\n"
	"dp4 oPos.x, v0, c2\n"
	"dp4 oPos.y, v0, c3\n"
	"dp4 oPos.z, v0, c4\n"
	"dp4 oPos.w, v0, c5\n"
	// SC_SPECFIX_NSRC: the FF reference reflects off the UV-as-normal (v3); that jank is the shipped look.
	"dp3 r4.x, %s, c88\n"
	"dp3 r4.y, %s, c89\n"
	"dp3 r4.z, %s, c90\n"
	"%s"
	"dp4 r2.x, v0, c92\n"
	"dp4 r2.y, v0, c93\n"
	"dp4 r2.z, v0, c94\n"
	"dp3 r2.w, r2, r2\n"
	"rsq r2.w, r2.w\n"
	"mul r2.xyz, r2, r2.w\n"
	"dp3 r3.w, r4, r2\n"
	"add r3.w, r3.w, r3.w\n"
	"mad r3.xyz, r4, -r3.w, r2\n"
	// SC_SPECFIX_FLIP bit0/bit1 negate x/y; matching the FF reference needs U negated, V not.
	"mov oT0.x, %sr3.x\n"
	"mov oT0.y, %sr3.y\n"
	"mov oT1, v3\n"
	"mov oT2, v3\n"
	"mov oT3, v3\n"
	// D = baked vertex light + ambient, as the FF path lights it; c41 is only the Echelon light's color.
	// vs_1_1 allows one constant read per instruction.
	"%s"
	"mul oD0, r0, c63\n"
	"mov oFog, c0.x\n";

IDirect3DVertexShader9 *Direct3DDevice8::GetSpecFixVS(bool HasColor)
{
	IDirect3DVertexShader9 *&Slot = HasColor ? SpecFixVS : SpecFixVSNoColor;
	if (Slot != nullptr)
		return Slot;

	bool *const Failed = g_Failed.SpecFixVS;
	if (Failed[HasColor ? 1 : 0] || D3DXAssembleShader == nullptr)
		return nullptr;

	const char *const NReg = (SpecFixNormalSrc == 0) ? "v1" : "v3";
	const char *const NNorm = (SpecFixNormalSrc == 2) ? "" :
		"dp3 r4.w, r4, r4\n"
		"rsq r4.w, r4.w\n"
		"mul r4.xyz, r4, r4.w\n";
	char Source[sizeof(SpecFixVSSourceFmt) + 192];
	std::snprintf(Source, sizeof(Source), SpecFixVSSourceFmt,
		(SpecFixNormalSrc == 0) ? "dcl_blendweight v1\n" : "",
		HasColor ? "dcl_blendindices v2\n" : "",
		SpecFixScale, SpecFixScale, SpecFixScale,
		NReg, NReg, NReg, NNorm,
		(SpecFixFlip & 1) ? "-" : "", (SpecFixFlip & 2) ? "-" : "",
		HasColor ? "add r0.xyz, v2, c66\nmov r0.w, c63.w\n" : "mov r0, c41\n");

	ID3DXBuffer *Assembly = nullptr, *ErrorBuffer = nullptr;
	HRESULT hr = D3DXAssembleShader(Source, static_cast<UINT>(std::strlen(Source)), nullptr, nullptr, D3DXASM_FLAGS, &Assembly, &ErrorBuffer);
	if (SUCCEEDED(hr))
	{
		hr = ProxyInterface->CreateVertexShader(static_cast<const DWORD *>(Assembly->GetBufferPointer()), &Slot);
		Assembly->Release();
	}
	if (FAILED(hr))
	{
		Failed[HasColor ? 1 : 0] = true;
		Slot = nullptr;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
		{
			Log << "ERROR: failed to create SC_SPECFIX VS (hr=0x" << std::hex << hr << std::dec << ")";
			if (ErrorBuffer != nullptr)
				Log << ": " << static_cast<const char *>(ErrorBuffer->GetBufferPointer());
			Log << "\n";
		}
	}
	if (ErrorBuffer != nullptr)
		ErrorBuffer->Release();

	return Slot;
}
// Per-vertex FF point-light diffuse from the captured engine lights, in camera space. c96+ is safe:
// ConvertCaps reports 96 VS constants, so the game never writes above c95.
IDirect3DVertexShader9 *Direct3DDevice8::GetSpecFixVSLit(bool HasColor)
{
	IDirect3DVertexShader9 *&Slot = HasColor ? SpecFixVSLit : SpecFixVSLitNoColor;
	if (Slot != nullptr)
		return Slot;

	bool *const Failed = g_Failed.SpecFixVSLit;
	if (Failed[HasColor ? 1 : 0] || D3DXAssembleShader == nullptr)
		return nullptr;

	const char *const NReg = (SpecFixNormalSrc == 0) ? "v1" : "v3";
	std::string Src;
	Src.reserve(4096);
	// Buf must exceed the ~475-char per-light block or truncation fuses adjacent instructions.
	Src += "vs_2_0\n"
	       "dcl_position v0\n";
	if (SpecFixNormalSrc == 0)
		Src += "dcl_blendweight v1\n";
	if (HasColor)
		Src += "dcl_blendindices v2\n";
	Src += "dcl_normal v3\n"
	       "def c62, 1.0, 0.0, 0.0, 0.0\n"
	       "dp4 oPos.x, v0, c2\n"
	       "dp4 oPos.y, v0, c3\n"
	       "dp4 oPos.z, v0, c4\n"
	       "dp4 oPos.w, v0, c5\n";
	char Buf[768];
	std::snprintf(Buf, sizeof(Buf), "dp3 r4.x, %s, c88\ndp3 r4.y, %s, c89\ndp3 r4.z, %s, c90\n", NReg, NReg, NReg);
	Src += Buf;
	if (SpecFixNormalSrc != 2)
		Src += "dp3 r4.w, r4, r4\n"
		       "rsq r4.w, r4.w\n"
		       "mul r4.xyz, r4, r4.w\n";
	Src += "dp4 r2.x, v0, c92\n"
	       "dp4 r2.y, v0, c93\n"
	       "dp4 r2.z, v0, c94\n"
	       "mov r7.xyz, r2\n"
	       "dp3 r2.w, r2, r2\n"
	       "rsq r2.w, r2.w\n"
	       "mul r2.xyz, r2, r2.w\n"
	       "dp3 r3.w, r4, r2\n"
	       "add r3.w, r3.w, r3.w\n"
	       "mad r3.xyz, r4, -r3.w, r2\n";
	std::snprintf(Buf, sizeof(Buf), "mov oT0.x, %sr3.x\nmov oT0.y, %sr3.y\n",
		(SpecFixFlip & 1) ? "-" : "", (SpecFixFlip & 2) ? "-" : "");
	Src += Buf;
	Src += "mov oT1, v3\n"
	       "mov oT2, v3\n"
	       "mov oT3, v3\n";
	Src += HasColor ? "add r6.xyz, v2, c114\n" : "mov r6.xyz, c114\n";
	Src += "mov r5.xyz, c62.y\n";
	for (int i = 0; i < 6; ++i)
	{
		const int P = 96 + 3 * i, Dc = 97 + 3 * i, A = 98 + 3 * i, Sc = 115 + i;
		std::snprintf(Buf, sizeof(Buf),
			"add r0.xyz, c%d, -r7\n"
			"dp3 r0.w, r0, r0\n"
			"rsq r1.w, r0.w\n"
			"mul r0.xyz, r0, r1.w\n"
			"dp3 r1.x, r4, r0\n"
			"max r1.x, r1.x, c62.y\n"
			"rcp r1.y, r1.w\n"
			"mad r1.z, c%d.y, r1.y, c%d.x\n"
			"mad r1.z, c%d.z, r0.w, r1.z\n"
			"rcp r1.z, r1.z\n"
			"min r1.z, r1.z, c62.x\n"
			"sge r1.w, c%d.w, r1.y\n"
			"mul r1.x, r1.x, r1.z\n"
			"mul r1.x, r1.x, r1.w\n"
			"dp3 r1.w, r0, c%d\n"
			"add r1.w, r1.w, c%d.w\n"
			"max r1.w, r1.w, c62.y\n"
			"min r1.w, r1.w, c62.x\n"
			"mul r1.x, r1.x, r1.w\n"
			"mad r6.xyz, c%d, r1.x, r6\n"
			"mul r1.x, r1.x, c%d.w\n"
			"mad r5.xyz, c%d, r1.x, r5\n",
			P, A, A, A, P, Sc, Sc, Dc, A, Dc);
		Src += Buf;
	}
	Src += "mov r6.w, c62.x\n"
	       "mov oD0, r6\n"
	       "mov r5.w, c62.y\n"
	       "mov oD1, r5\n"
	       "mov oFog, c0.x\n";

	ID3DXBuffer *Assembly = nullptr, *ErrorBuffer = nullptr;
	HRESULT hr = D3DXAssembleShader(Src.c_str(), static_cast<UINT>(Src.size()), nullptr, nullptr, D3DXASM_FLAGS, &Assembly, &ErrorBuffer);
	if (SUCCEEDED(hr))
	{
		hr = ProxyInterface->CreateVertexShader(static_cast<const DWORD *>(Assembly->GetBufferPointer()), &Slot);
		Assembly->Release();
	}
	if (FAILED(hr))
	{
		Failed[HasColor ? 1 : 0] = true;
		Slot = nullptr;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
		{
			Log << "ERROR: failed to create SC_SPECFIX_LIGHTS VS (hr=0x" << std::hex << hr << std::dec << ") -- falling back to flat D";
			if (ErrorBuffer != nullptr)
				Log << ": " << static_cast<const char *>(ErrorBuffer->GetBufferPointer());
			Log << "\n";
		}
	}
	if (ErrorBuffer != nullptr)
		ErrorBuffer->Release();

	return Slot;
}
// The engine's shader-path SetLight drops spotlights, so the opaque pass never got their 2*B*D either;
// this adds it alongside the reflection. v1 holds the spotlight-only part of D.
IDirect3DPixelShader9 *Direct3DDevice8::GetSpecFixSpotPS()
{
	bool &Failed = g_Failed.SpecFixSpotPS;
	if (SpecFixSpotPS != nullptr || Failed || D3DXAssembleShader == nullptr)
		return SpecFixSpotPS;

	static const char Src[] =
		"ps_2_0\n"
		"def c0, 4.0, 2.0, 0.0, 0.0\n"
		"dcl t0.xy\n"
		"dcl t1.xy\n"
		"dcl v0\n"
		"dcl v1\n"
		"dcl_2d s0\n"
		"dcl_2d s1\n"
		"texld r0, t0, s0\n"
		"texld r1, t1, s1\n"
		"mul r0.xyz, r0, v0\n"
		"mul_sat r0.xyz, r0, c0.x\n"
		"mul r0.xyz, r0, r1.w\n"
		"mul r2.xyz, r1, v1\n"
		"mad r1.xyz, r2, c0.y, r0\n"
		"mov oC0, r1\n";
	ID3DXBuffer *Assembly = nullptr, *ErrorBuffer = nullptr;
	HRESULT hr = D3DXAssembleShader(Src, sizeof(Src) - 1, nullptr, nullptr, D3DXASM_FLAGS, &Assembly, &ErrorBuffer);
	if (SUCCEEDED(hr))
	{
		hr = ProxyInterface->CreatePixelShader(static_cast<const DWORD *>(Assembly->GetBufferPointer()), &SpecFixSpotPS);
		Assembly->Release();
	}
	if (FAILED(hr))
	{
		Failed = true;
		SpecFixSpotPS = nullptr;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
		{
			Log << "ERROR: failed to create SC_SPECFIX_LIGHTS spotlight PS (hr=0x" << std::hex << hr << std::dec << ")";
			if (ErrorBuffer != nullptr)
				Log << ": " << static_cast<const char *>(ErrorBuffer->GetBufferPointer());
			Log << "\n";
		}
	}
	if (ErrorBuffer != nullptr)
		ErrorBuffer->Release();
	return SpecFixSpotPS;
}
// FRenderLightInfo positions are world-space; transform by the view captured with the batch (row vectors).
// Returns whether the batch holds a spotlight.
bool Direct3DDevice8::UploadSpecFixLightConstants()
{
	bool HasSpot = false;
	float C[25 * 4] = {};
	const float *const M = g_EngineViewMatrix;
	for (int i = 0; i < 6; ++i)
	{
		const EngineLightSlot &S = g_EngineLights[i];
		if (S.Gen != g_EngineLightGen || !S.Valid)
			continue;
		const int Type = *reinterpret_cast<const int *>(S.Info);
		if (Type != 0 && Type != 2)
		{
			if (Debug::DumpEnabled())
			{
				static bool Logged = false;
				if (!Logged)
				{
					Logged = true;
					std::ofstream Log(Settings::LogPath(), std::ios::app);
					if (Log) Log << "SC_SPECFIX_LIGHTS: light type " << Type << " skipped (unimplemented)\n";
				}
			}
			continue;
		}
		const float *const In = reinterpret_cast<const float *>(S.Info);
		float *const Cp = &C[(i * 3 + 0) * 4];
		float *const Cd = &C[(i * 3 + 1) * 4];
		float *const Ca = &C[(i * 3 + 2) * 4];
		const float X = In[1], Y = In[2], Z = In[3];          // +0x04 world pos
		Cp[0] = X * M[0] + Y * M[4] + Z * M[8]  + M[12];
		Cp[1] = X * M[1] + Y * M[5] + Z * M[9]  + M[13];
		Cp[2] = X * M[2] + Y * M[6] + Z * M[10] + M[14];
		Cp[3] = In[10];                                        // +0x28 range
		Cd[0] = In[7]; Cd[1] = In[8]; Cd[2] = In[9];           // +0x1C diffuse
		Ca[0] = In[11]; Ca[1] = In[12]; Ca[2] = In[13];        // +0x2C..0x34 atten
		float *const Cs = &C[(19 + i) * 4];                    // cone factor = dot(toLight, xyz) + w
		Cs[3] = 1.0f;
		if (Type == 2)
		{
			// The engine always builds spotlights with a falloff of 1, so the D3D cone ramp is linear.
			const float DX = In[4], DY = In[5], DZ = In[6];    // +0x10 direction
			const float CosT = std::cos(In[14] * 0.5f), CosP = std::cos(In[15] * 0.5f); // +0x38 theta, +0x3C phi
			const float Scale = 1.0f / std::max(CosT - CosP, 1e-4f);
			Cs[0] = -Scale * (DX * M[0] + DY * M[4] + DZ * M[8]);
			Cs[1] = -Scale * (DX * M[1] + DY * M[5] + DZ * M[9]);
			Cs[2] = -Scale * (DX * M[2] + DY * M[6] + DZ * M[10]);
			Cs[3] = -Scale * CosP;
			Ca[3] = 1.0f;                                      // also accumulates into v1
			HasSpot = true;
		}
	}
	float *const Amb = &C[18 * 4];
	Amb[0] = ((g_EngineAmbientColor >> 16) & 0xFF) / 255.0f;
	Amb[1] = ((g_EngineAmbientColor >> 8) & 0xFF) / 255.0f;
	Amb[2] = (g_EngineAmbientColor & 0xFF) / 255.0f;
	Amb[3] = 1.0f;
	ProxyInterface->SetVertexShaderConstantF(96, C, 25);

	if (Debug::DumpEnabled())
	{
		static int Logged = 0;
		if (Logged < 4)
		{
			++Logged;
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
			{
				Log << "SC_SPECFIX_LIGHTS: lit draw gen=" << g_EngineLightGen
				    << " ambient=(" << Amb[0] << "," << Amb[1] << "," << Amb[2] << ")\n";
				for (int i = 0; i < 6; ++i)
				{
					const EngineLightSlot &S = g_EngineLights[i];
					if (S.Gen != g_EngineLightGen || !S.Valid)
						continue;
					const float *const In = reinterpret_cast<const float *>(S.Info);
					Log << "  light" << i << " world=(" << In[1] << "," << In[2] << "," << In[3]
					    << ") cam=(" << C[i*12+0] << "," << C[i*12+1] << "," << C[i*12+2]
					    << ") diffuse=(" << In[7] << "," << In[8] << "," << In[9]
					    << ") range=" << In[10] << " atten=(" << In[11] << "," << In[12] << "," << In[13]
					    << ") type=" << *reinterpret_cast<const int *>(S.Info) << " phi=" << In[15] << "\n";
				}
			}
		}
	}
	return HasSpot;
}
// One-pass Echelon shaders send the mesh UVs to stage 3, but a TexEnvMap needs reflection coordinates there.
IDirect3DVertexShader9 *Direct3DDevice8::CreateEnvMapVS(std::string Source)
{
	const std::string Uv = "    mov oT3, v3\n";
	const size_t Pos = Source.find(Uv);
	if (Pos == std::string::npos || Source.find("oD1") == std::string::npos || D3DXAssembleShader == nullptr)
		return nullptr;

	// r6 = camera-space normal, r7 = camera-space position; r0 and r1 are free at this point.
	std::string Code;
	if (Source.find("dp4 r7.x, r0, c92") >= Pos)
	{
		// A wobbling mesh has its animated position in r0, the register oPos was built from.
		const size_t Wobble = Source.find("dp4 oPos.w, r0, c5\n");
		const std::string P = Wobble < Pos && Source.find("r0", Source.find('\n', Wobble)) > Pos ? "r0" : "v0";
		Code = "    dp4 r7.x, " + P + ", c92\n    dp4 r7.y, " + P + ", c93\n    dp4 r7.z, " + P + ", c94\n"
		       "    dp3 r6.x, v1, c88\n    dp3 r6.y, v1, c89\n    dp3 r6.z, v1, c90\n"
		       "    dp3 r6.w, r6, r6\n    rsq r6.w, r6.w\n    mul r6.xyz, r6, r6.w\n";
	}
	Code += "    dp3 r0.w, r7, r7\n    rsq r0.w, r0.w\n"
	        "    dp3 r1.w, r6, r7\n    add r1.w, r1.w, r1.w\n"
	        "    mad r0.xyz, r6, -r1.w, r7\n    mul oT3, r0, r0.w\n";
	Source.replace(Pos, Uv.size(), Code);
	// The longest variants exceed the 128 instructions of vs_1_1; vs_2_0 wants an explicit rsq/rcp component.
	Source = std::regex_replace(Source, std::regex("vs_1_[01]"), "vs_2_0");
	Source = std::regex_replace(Source, std::regex("(rsq|rcp) ([^,\\n]+), (-?[rcv][0-9]+)(?![0-9.])"), "$1 $2, $3.w");
	// vs_1_1 expp puts frac(src.w) in .y; vs_2_0 expp is 2^x on every component, so only that use converts.
	Source = std::regex_replace(Source, std::regex("(expp r[0-9]+\\.y, -?[rcv][0-9]+)(?![0-9.])"), "$1.w");
	Source = std::regex_replace(Source, std::regex("expp (r[0-9]+\\.y, -?[rcv][0-9]+\\.[xyzw])(?![xyzw])"), "frc $1");
	if (Source.find("expp") != std::string::npos || Source.find("logp") != std::string::npos)
	{
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << "SC_SPECFIX: one-pass reflection VS skipped, expp/logp form has no vs_2_0 equivalent\n";
		return nullptr;
	}

	IDirect3DVertexShader9 *Shader = nullptr;
	ID3DXBuffer *Assembly = nullptr, *ErrorBuffer = nullptr;
	HRESULT hr = D3DXAssembleShader(Source.c_str(), static_cast<UINT>(Source.size()), nullptr, nullptr, D3DXASM_FLAGS, &Assembly, &ErrorBuffer);
	if (SUCCEEDED(hr))
	{
		hr = ProxyInterface->CreateVertexShader(static_cast<const DWORD *>(Assembly->GetBufferPointer()), &Shader);
		Assembly->Release();
	}
	if (FAILED(hr))
	{
		Shader = nullptr;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
		{
			Log << "ERROR: failed to create SC_SPECFIX one-pass reflection VS (hr=0x" << std::hex << hr << std::dec << ")";
			if (ErrorBuffer != nullptr)
				Log << ": " << static_cast<const char *>(ErrorBuffer->GetBufferPointer());
			Log << "\n";
		}
	}
	if (ErrorBuffer != nullptr)
		ErrorBuffer->Release();
	return Shader;
}
// SC_SPECFIX=2 viz: UV-gradient texture, so texgen coordinates read back as flat colors.
IDirect3DTexture9 *Direct3DDevice8::GetSpecFixDebugTex()
{
	if (SpecFixDebugTex != nullptr)
		return SpecFixDebugTex;

	bool &Failed = g_Failed.SpecFixDebugTex;
	if (Failed)
		return nullptr;

	if (FAILED(ProxyInterface->CreateTexture(256, 256, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &SpecFixDebugTex, nullptr)))
	{
		Failed = true;
		SpecFixDebugTex = nullptr;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << "SC_SPECFIX: ERROR failed to create viz texture\n";
		return nullptr;
	}
	D3DLOCKED_RECT LR = {};
	if (SUCCEEDED(SpecFixDebugTex->LockRect(0, &LR, nullptr, 0)))
	{
		for (UINT y = 0; y < 256; ++y)
		{
			DWORD *Row = reinterpret_cast<DWORD *>(static_cast<BYTE *>(LR.pBits) + y * LR.Pitch);
			for (UINT x = 0; x < 256; ++x)
				Row[x] = 0xFF000000 | (x << 16) | (y << 8) | 0x80;
		}
		SpecFixDebugTex->UnlockRect(0);
	}
	return SpecFixDebugTex;
}

// SC_BSPSPEC_FIX: SM3 replacement for the FF BSP specular composite, with D evaluated per pixel.
// Both shaders must be 3.0 since SM3 can't be mixed with earlier models.
static std::string BuildBSPSpecVSSource(bool HasColor, int Texgen)
{
	std::string Src;
	Src.reserve(2048);
	Src += "vs_3_0\n"
	"dcl_position v0\n"
	"dcl_normal v1\n";
	if (HasColor)
		Src += "dcl_color0 v2\n";
	Src +=
	"dcl_texcoord0 v3\n"
	"dcl_position o0\n"
	"dcl_texcoord0 o1\n"
	"dcl_texcoord1 o2\n"     // envmap UV (camera-space R.xy)
	"dcl_texcoord2 o3\n"
	"dcl_texcoord3 o4\n"
	"dcl_color0 o5\n";       // vertex color (FF diffuse material source)
	if (!HasColor)
		Src += "def c119, 0.0, 0.0, 0.0, 1.0\n"; // FF emissive fallback = black
	if (Texgen >= 2)
		Src += "def c118, 0.5, 0.5, 0.5, 0.5\n";
	Src +=
	"dp4 o0.x, v0, c120\n"   // c120-123 = transpose(World*View*Proj)
	"dp4 o0.y, v0, c121\n"
	"dp4 o0.z, v0, c122\n"
	"dp4 o0.w, v0, c123\n"
	"dp4 r0.x, v0, c124\n"   // c124-126 = transpose(World*View) rows 0-2
	"dp4 r0.y, v0, c125\n"
	"dp4 r0.z, v0, c126\n"
	"mov o3.xyz, r0\n"
	"dp3 r1.x, v1, c124\n"
	"dp3 r1.y, v1, c125\n"
	"dp3 r1.z, v1, c126\n"
	"dp3 r1.w, r1, r1\n"
	"rsq r1.w, r1.w\n"
	"mul r1.xyz, r1, r1.w\n"
	"mov o4.xyz, r1\n"
	"dp3 r0.w, r0, r0\n"
	"rsq r0.w, r0.w\n"
	"mul r2.xyz, r0, r0.w\n"
	"dp3 r3.w, r1, r2\n"
	"add r3.w, r3.w, r3.w\n"
	"mad r3.xyz, r1, -r3.w, r2\n";
	switch (Texgen)
	{
	case 1:  Src += "mov o2.xy, -r3\n";             break; // D3D's FF sign
	case 2:  Src += "mad o2.xy, r3, c118, c118\n";  break;
	case 3:  Src += "mad o2.xy, -r3, c118, c118\n"; break;
	default: Src += "mov o2.xy, r3\n";              break; // shipped behavior
	}
	Src += "mov o1.xy, v3\n"
	       "dp4 o1.z, v0, c123\n"; // clip w, for fog
	Src += HasColor ? "mov o5, v2\n" : "mov o5, c119\n";
	return Src;
}

// PS constants start at c16 so the game's ps_1_1 constants (c0-c7) survive; c40+ belongs to the shadow PS.
// Variant 0 = opaque staticmesh composite, 1 = additive BSP overlay (SRCALPHA:ONE, gloss alpha).
static std::string BuildBSPSpecPSSource(bool Additive, int RangeWin, int Dbg)
{
	std::string Src;
	Src.reserve(4096);
	Src += "ps_3_0\n"
	       "dcl_texcoord0 v0\n"
	       "dcl_texcoord1 v1\n"
	       "dcl_texcoord2 v2\n"
	       "dcl_texcoord3 v3\n"
	       "dcl_color0 v4\n"
	       "dcl_2d s0\n"
	       "dcl_2d s1\n"
	       "def c30, 0.0, 1.0, 2.0, 4.0\n";
	if (Additive)
		Src += "texld r10, v1, s0\n"  // additive: envmap on s0, gloss texture on s1
		       "texld r11, v0, s1\n";
	else
		Src += "texld r10, v0, s0\n"
		       "texld r11, v1, s1\n";
	Src += "dp3 r9.w, v3, v3\n"
	       "rsq r9.w, r9.w\n"
	       "mul r9.xyz, v3, r9.w\n"
	       "mov r8.xyz, c28\n"
	       // Asm PS allows one distinct constant per instruction (def c30 counts), so c30 lives in r3.
	       "mov r3, c30\n";
	char Buf[1024];
	// Buf must stay well above the ~640-char block or truncation fuses adjacent instructions.
	for (int i = 0; i < 4; ++i)
	{
		const int P = 16 + 3 * i, D = 17 + 3 * i, A = 18 + 3 * i;
		const int S0 = 32 + 2 * i, S1 = 33 + 2 * i;
		// SC_BSPSPEC_RANGEWIN: 0 none, 1 linear, 2 squared, 3 FF-exact hard cutoff (default).
		char Win[192];
		switch (RangeWin)
		{
		case 0:
			std::snprintf(Win, sizeof(Win), "mov r1.w, r3.y\n");
			break;
		case 1:
			std::snprintf(Win, sizeof(Win), "mad_sat r1.w, -r0.w, c%d.w, r3.y\n", D);
			break;
		case 2:
			std::snprintf(Win, sizeof(Win),
				"mad_sat r1.w, -r0.w, c%d.w, r3.y\n"
				"mul r1.w, r1.w, r1.w\n", D);
			break;
		default:
			// Unsaturated mad goes negative past Range; cmp keeps 1 only while >= 0.
			std::snprintf(Win, sizeof(Win),
				"mad r1.w, -r0.w, c%d.w, r3.y\n"
				"cmp r1.w, r1.w, r3.y, c30.x\n", D);
			break;
		}
		std::snprintf(Buf, sizeof(Buf),
			"add r0.xyz, c%d, -v2\n"
			"dp3 r0.w, r0, r0\n"
			"rsq r1.w, r0.w\n"
			"mul r0.xyz, r0, r1.w\n"
			"dp3 r1.x, r9, r0\n"
			"max r1.x, r1.x, c30.x\n"
			"rcp r1.y, r1.w\n"
			"mad r1.z, c%d.y, r1.y, c%d.x\n"
			"mad r1.z, c%d.z, r0.w, r1.z\n"
			"rcp r1.z, r1.z\n"
			"min r1.z, r1.z, c30.y\n"
			"%s"
			"dp3 r2.x, r0, c%d\n"
			"add r2.x, -r2.x, -c%d.y\n"
			"mul_sat r2.x, r2.x, c%d.x\n"
			"pow r2.y, r2.x, c%d.w\n"
			"lrp r2.z, c%d.z, r2.y, r3.y\n" // spot factor; 1 for non-spots
			"mul r1.x, r1.x, r1.z\n"
			"mul r1.x, r1.x, r1.w\n"
			"mul r1.x, r1.x, r2.z\n"
			"mul r1.x, r1.x, c%d.w\n"
			"mad r8.xyz, c%d, r1.x, r8\n",
			P, A, A, A, Win, S0, S1, S1, S0, S1, A, D);
		Src += Buf;
	}
	if (Dbg != 0)
		Src += "mov r6.xyz, r8\n";
	Src += "add_sat r8.xyz, r8, v4\n";     // + pre-baked vertex lighting (EMISSIVE = COLOR1)
	if (Dbg != 0)
	{
		switch (Dbg)
		{
		case 1:  Src += "mov oC0.xyz, r8\n";  break;
		case 2:  Src += "mov oC0.xyz, v4\n";  break;
		case 3:  Src += "mov oC0.xyz, c28\n"; break;
		default: Src += "mov oC0.xyz, r6\n";  break;
		}
		Src += "mov oC0.w, r3.y\n";
		return Src;
	}
	// c29 viz replaces the output with green; an additive tint would be hidden by the gloss alpha.
	if (Additive)
		Src += "lrp r6.xyz, c31.y, c31.z, r8\n" // Xbox adds base.a * E unlit: D = 0.25 cancels the 4X
		       "mul r7.xyz, r6, r10\n"
		       "mul_sat r7.xyz, r7, c30.w\n"
		       "lrp r13.xyz, c29.w, c29, r7\n"
		       "mad_sat r12.x, v0.z, c9.y, c9.x\n"
		       "lrp r4.xyz, r12.x, r13, c8\n"
		       "mov r4.w, r11.w\n"         // gloss alpha; the SRCALPHA:ONE blend applies it
		       "max r4.w, r4.w, c29.w\n"   // viz: force alpha so blend can't hide it
		       "mov oC0, r4\n";
	else
		Src += "mul r7.xyz, r8, r10\n"
		       "mul_sat r7.xyz, r7, c30.z\n"
		       "mov_sat r7.w, r10.w\n"
		       "mul r6.xyz, r8, r11\n"
		       "mul_sat r6.xyz, r6, c30.w\n"
		       "mad_sat r5.xyz, r6, r7.w, r7\n"
		       "lrp r13.xyz, c29.w, c29, r5\n"
		       "mad_sat r12.x, v0.z, c9.y, c9.x\n"
		       "lrp r4.xyz, r12.x, r13, c8\n"
		       "mov r4.w, r10.w\n"
		       "mov oC0, r4\n";
	return Src;
}

IDirect3DVertexShader9 *Direct3DDevice8::GetBSPSpecVS(bool HasColor)
{
	IDirect3DVertexShader9 *&Slot = HasColor ? BSPSpecVS : BSPSpecVSNoColor;
	if (Slot != nullptr)
		return Slot;
	bool *const Failed = g_Failed.BSPSpecVS;
	if (Failed[HasColor ? 1 : 0] || D3DXAssembleShader == nullptr)
		return nullptr;
	const std::string Src = BuildBSPSpecVSSource(HasColor, BSPSpecTexgen);
	ID3DXBuffer *Assembly = nullptr, *ErrorBuffer = nullptr;
	HRESULT hr = D3DXAssembleShader(Src.c_str(), static_cast<UINT>(Src.size()), nullptr, nullptr, D3DXASM_FLAGS, &Assembly, &ErrorBuffer);
	if (SUCCEEDED(hr))
	{
		hr = ProxyInterface->CreateVertexShader(static_cast<const DWORD *>(Assembly->GetBufferPointer()), &Slot);
		Assembly->Release();
	}
	if (FAILED(hr))
	{
		Failed[HasColor ? 1 : 0] = true;
		Slot = nullptr;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
		{
			Log << "ERROR: failed to create SC_BSPSPEC_FIX VS (" << (HasColor ? "color" : "no-color") << ") (hr=0x" << std::hex << hr << std::dec << ")";
			if (ErrorBuffer != nullptr)
				Log << ": " << static_cast<const char *>(ErrorBuffer->GetBufferPointer());
			Log << "\n";
		}
	}
	if (ErrorBuffer != nullptr)
		ErrorBuffer->Release();
	return Slot;
}

IDirect3DPixelShader9 *Direct3DDevice8::GetBSPSpecPS(bool Additive)
{
	IDirect3DPixelShader9 *&Slot = Additive ? BSPSpecPSAdd : BSPSpecPS;
	if (Slot != nullptr)
		return Slot;
	bool *const Failed = g_Failed.BSPSpecPS;
	if (Failed[Additive ? 1 : 0] || D3DXAssembleShader == nullptr)
		return nullptr;
	const std::string Src = BuildBSPSpecPSSource(Additive, BSPSpecRangeWin, BSPSpecDbg);
	ID3DXBuffer *Assembly = nullptr, *ErrorBuffer = nullptr;
	HRESULT hr = D3DXAssembleShader(Src.c_str(), static_cast<UINT>(Src.size()), nullptr, nullptr, D3DXASM_FLAGS, &Assembly, &ErrorBuffer);
	if (SUCCEEDED(hr))
	{
		hr = ProxyInterface->CreatePixelShader(static_cast<const DWORD *>(Assembly->GetBufferPointer()), &Slot);
		Assembly->Release();
	}
	if (FAILED(hr))
	{
		Failed[Additive ? 1 : 0] = true;
		Slot = nullptr;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
		{
			Log << "ERROR: failed to create SC_BSPSPEC_FIX PS (" << (Additive ? "additive" : "opaque") << ") (hr=0x" << std::hex << hr << std::dec << ")";
			if (ErrorBuffer != nullptr)
				Log << ": " << static_cast<const char *>(ErrorBuffer->GetBufferPointer());
			Log << "\n";
		}
	}
	if (ErrorBuffer != nullptr)
		ErrorBuffer->Release();
	return Slot;
}

// Variant 2, packed lightmapped BSP: FF DIFFUSE is vertex COLOR0, black on many walls (dead specular),
// so D = max(FF diffuse, lightmap): exactly FF wherever FF is lit, never dead.
static std::string BuildBSPSpecVS2Source(bool HasColor)
{
	std::string Src;
	Src.reserve(1536);
	Src +=
	"vs_3_0\n"
	"dcl_position v0\n"
	"dcl_normal v1\n";
	if (HasColor)
		Src += "dcl_color0 v2\n";
	Src +=
	"dcl_texcoord0 v3\n"
	"dcl_texcoord1 v4\n"
	"dcl_position o0\n"
	"dcl_texcoord0 o1\n"
	"dcl_texcoord1 o2\n"     // envmap UV (camera-space R.xy)
	"dcl_texcoord2 o3\n"
	"dcl_color0 o4\n";       // FF DIFFUSE (vertex COLOR0, or FF's default white)
	if (!HasColor)
		Src += "def c119, 1.0, 1.0, 1.0, 1.0\n"; // FF default diffuse = white
	Src +=
	"dp4 o0.x, v0, c120\n"   // c120-123 = transpose(World*View*Proj)
	"dp4 o0.y, v0, c121\n"
	"dp4 o0.z, v0, c122\n"
	"dp4 o0.w, v0, c123\n"
	"dp4 r0.x, v0, c124\n"   // c124-126 = transpose(World*View) rows 0-2
	"dp4 r0.y, v0, c125\n"
	"dp4 r0.z, v0, c126\n"
	"dp3 r1.x, v1, c124\n"
	"dp3 r1.y, v1, c125\n"
	"dp3 r1.z, v1, c126\n"
	"dp3 r1.w, r1, r1\n"
	"rsq r1.w, r1.w\n"
	"mul r1.xyz, r1, r1.w\n"
	"dp3 r0.w, r0, r0\n"
	"rsq r0.w, r0.w\n"
	"mul r2.xyz, r0, r0.w\n"
	"dp3 r3.w, r1, r2\n"
	"add r3.w, r3.w, r3.w\n"
	"mad r3.xyz, r1, -r3.w, r2\n"
	"mov o2.xy, r3\n"
	"mov o1.xy, v3\n"
	"dp4 o1.z, v0, c123\n"  // clip w, for fog
	"mov o3.xy, v4\n";
	Src += HasColor ? "mov o4, v2\n" : "mov o4, c119\n";
	return Src;
}

static std::string BuildBSPSpecPSLMSource()
{
	// c31.x = SC_BSPSPEC_LMSCALE; at 1.0 a lit floor is bit-for-bit the FF term.
	return
	"ps_3_0\n"
	"dcl_texcoord0 v0\n"
	"dcl_texcoord1 v1\n"
	"dcl_texcoord2 v2\n"
	"dcl_color0 v3\n"
	"dcl_2d s0\n"
	"dcl_2d s1\n"
	"dcl_2d s2\n"
	"def c30, 0.0, 1.0, 2.0, 4.0\n"
	"texld r0, v0, s0\n"
	"texld r1, v2, s1\n"
	"texld r2, v1, s2\n"
	"mul r3.xyz, r0, r1\n"
	"mul_sat r3.xyz, r3, c30.z\n"
	"mul r7.xyz, r1, c31.x\n"
	"max r7.xyz, r7, v3\n"         // D = max(FF diffuse, lm) -- FF where FF is lit
	"lrp r6.xyz, c31.y, c31.z, r7\n" // Xbox adds base.a * E unlit: D = 0.25 cancels the 4X
	"mul r4.xyz, r6, r2\n"
	"mul_sat r4.xyz, r4, c30.w\n"
	"mul r4.xyz, r4, r0.w\n"
	"mov r8, c31\n"
	"mov r9, c30\n"
	"mul_sat r7.xyz, r1, r8.w\n"
	"cmp r7.xyz, r8.w, r7, r9.y\n" // c31.w < 0 = SC_SPECLIGHT bit 0 off: weight 1
	"mul r4.xyz, r4, r7\n"
	"add_sat r5.xyz, r3, r4\n"
	"lrp r10.xyz, c29.w, c29, r5\n"
	"mad_sat r11.x, v0.z, c9.y, c9.x\n"
	"lrp r6.xyz, r11.x, r10, c8\n"
	"mov r6.w, r0.w\n"
	"mov oC0, r6\n";
}

IDirect3DVertexShader9 *Direct3DDevice8::GetBSPSpecVS2(bool HasColor)
{
	IDirect3DVertexShader9 *&Slot = HasColor ? BSPSpecVS2 : BSPSpecVS2NoColor;
	if (Slot != nullptr)
		return Slot;
	bool *const Failed = g_Failed.BSPSpecVS2;
	if (Failed[HasColor ? 1 : 0] || D3DXAssembleShader == nullptr)
		return nullptr;
	const std::string Src = BuildBSPSpecVS2Source(HasColor);
	ID3DXBuffer *Assembly = nullptr, *ErrorBuffer = nullptr;
	HRESULT hr = D3DXAssembleShader(Src.c_str(), static_cast<UINT>(Src.size()), nullptr, nullptr, D3DXASM_FLAGS, &Assembly, &ErrorBuffer);
	if (SUCCEEDED(hr))
	{
		hr = ProxyInterface->CreateVertexShader(static_cast<const DWORD *>(Assembly->GetBufferPointer()), &Slot);
		Assembly->Release();
	}
	if (FAILED(hr))
	{
		Failed[HasColor ? 1 : 0] = true;
		Slot = nullptr;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
		{
			Log << "ERROR: failed to create SC_BSPSPEC_FIX VS2 (lightmapped, " << (HasColor ? "color" : "no-color") << ") (hr=0x" << std::hex << hr << std::dec << ")";
			if (ErrorBuffer != nullptr)
				Log << ": " << static_cast<const char *>(ErrorBuffer->GetBufferPointer());
			Log << "\n";
		}
	}
	if (ErrorBuffer != nullptr)
		ErrorBuffer->Release();
	return Slot;
}

IDirect3DPixelShader9 *Direct3DDevice8::GetBSPSpecPSLM()
{
	if (BSPSpecPSLM != nullptr)
		return BSPSpecPSLM;
	bool &Failed = g_Failed.BSPSpecPSLM;
	if (Failed || D3DXAssembleShader == nullptr)
		return nullptr;
	const std::string Src = BuildBSPSpecPSLMSource();
	ID3DXBuffer *Assembly = nullptr, *ErrorBuffer = nullptr;
	HRESULT hr = D3DXAssembleShader(Src.c_str(), static_cast<UINT>(Src.size()), nullptr, nullptr, D3DXASM_FLAGS, &Assembly, &ErrorBuffer);
	if (SUCCEEDED(hr))
	{
		hr = ProxyInterface->CreatePixelShader(static_cast<const DWORD *>(Assembly->GetBufferPointer()), &BSPSpecPSLM);
		Assembly->Release();
	}
	if (FAILED(hr))
	{
		Failed = true;
		BSPSpecPSLM = nullptr;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
		{
			Log << "ERROR: failed to create SC_BSPSPEC_FIX PS (lightmapped) (hr=0x" << std::hex << hr << std::dec << ")";
			if (ErrorBuffer != nullptr)
				Log << ": " << static_cast<const char *>(ErrorBuffer->GetBufferPointer());
			Log << "\n";
		}
	}
	if (ErrorBuffer != nullptr)
		ErrorBuffer->Release();
	return BSPSpecPSLM;
}

bool Direct3DDevice8::UploadBSPSpecConstants()
{
	D3DMATRIX W = {}, V = {}, P = {};
	if (FAILED(ProxyInterface->GetTransform(D3DTS_WORLD, &W)) ||
		FAILED(ProxyInterface->GetTransform(D3DTS_VIEW, &V)) ||
		FAILED(ProxyInterface->GetTransform(D3DTS_PROJECTION, &P)))
		return false;

	// Row-vector convention (p' = p * W * V * Proj), matching FF.
	auto Mul = [](const D3DMATRIX &A, const D3DMATRIX &B) {
		D3DMATRIX R = {};
		for (int r = 0; r < 4; ++r)
			for (int c = 0; c < 4; ++c)
				R.m[r][c] = A.m[r][0] * B.m[0][c] + A.m[r][1] * B.m[1][c] +
				            A.m[r][2] * B.m[2][c] + A.m[r][3] * B.m[3][c];
		return R;
	};
	const D3DMATRIX WV = Mul(W, V);
	const D3DMATRIX WVP = Mul(WV, P);

	float VC[7 * 4]; // c120-123 = WVP^T, c124-126 = WV^T rows 0-2
	for (int c = 0; c < 4; ++c)
	{
		VC[c * 4 + 0] = WVP.m[0][c]; VC[c * 4 + 1] = WVP.m[1][c];
		VC[c * 4 + 2] = WVP.m[2][c]; VC[c * 4 + 3] = WVP.m[3][c];
	}
	for (int c = 0; c < 3; ++c)
	{
		VC[(4 + c) * 4 + 0] = WV.m[0][c]; VC[(4 + c) * 4 + 1] = WV.m[1][c];
		VC[(4 + c) * 4 + 2] = WV.m[2][c]; VC[(4 + c) * 4 + 3] = WV.m[3][c];
	}
	ProxyInterface->SetVertexShaderConstantF(120, VC, 7);

	// Spots get true cone attenuation; directionals become a far point along -direction.
	float PC[13 * 4] = {};
	float SC[8 * 4] = {}; // c32..c39 spot cone block
	for (DWORD i = 0; i < 4; ++i)
		SC[(i * 2 + 0) * 4 + 3] = 1.0f; // falloff 1 everywhere: pow identity, never pow(x,0)=NaN
	for (DWORD i = 0; i < 4; ++i)
	{
		BOOL En = FALSE;
		D3DLIGHT9 L = {};
		if (FAILED(ProxyInterface->GetLightEnable(i, &En)) || !En ||
			FAILED(ProxyInterface->GetLight(i, &L)))
			continue;
		float *const Cp = &PC[(i * 3 + 0) * 4];
		float *const Cd = &PC[(i * 3 + 1) * 4];
		float *const Ca = &PC[(i * 3 + 2) * 4];
		float *const Sd = &SC[(i * 2 + 0) * 4];
		float *const Ss = &SC[(i * 2 + 1) * 4];
		float DirC[3] = { 0.0f, 0.0f, 0.0f };
		if (L.Type == D3DLIGHT_SPOT || L.Type == D3DLIGHT_DIRECTIONAL)
		{
			const float dx = L.Direction.x, dy = L.Direction.y, dz = L.Direction.z;
			DirC[0] = dx * V.m[0][0] + dy * V.m[1][0] + dz * V.m[2][0];
			DirC[1] = dx * V.m[0][1] + dy * V.m[1][1] + dz * V.m[2][1];
			DirC[2] = dx * V.m[0][2] + dy * V.m[1][2] + dz * V.m[2][2];
			const float Len2 = DirC[0] * DirC[0] + DirC[1] * DirC[1] + DirC[2] * DirC[2];
			const float Inv = (Len2 > 1e-12f) ? 1.0f / std::sqrt(Len2) : 0.0f;
			DirC[0] *= Inv; DirC[1] *= Inv; DirC[2] *= Inv;
		}
		if (L.Type == D3DLIGHT_DIRECTIONAL)
		{
			// 50k units along -dir gives L = -dir to within noise; invR2 = 0 disables the range window.
			Cp[0] = -DirC[0] * 50000.0f;
			Cp[1] = -DirC[1] * 50000.0f;
			Cp[2] = -DirC[2] * 50000.0f;
			Cp[3] = 0.0f;
			Cd[3] = 0.0f;
			Ca[0] = 1.0f; Ca[1] = 0.0f; Ca[2] = 0.0f;
		}
		else
		{
			const float X = L.Position.x, Y = L.Position.y, Z = L.Position.z;
			Cp[0] = X * V.m[0][0] + Y * V.m[1][0] + Z * V.m[2][0] + V.m[3][0];
			Cp[1] = X * V.m[0][1] + Y * V.m[1][1] + Z * V.m[2][1] + V.m[3][1];
			Cp[2] = X * V.m[0][2] + Y * V.m[1][2] + Z * V.m[2][2] + V.m[3][2];
			Cp[3] = L.Range;
			Cd[3] = 1.0f / std::max(L.Range * L.Range, 1e-8f);
			Ca[0] = L.Attenuation0; Ca[1] = L.Attenuation1; Ca[2] = L.Attenuation2;
		}
		Cd[0] = L.Diffuse.r; Cd[1] = L.Diffuse.g; Cd[2] = L.Diffuse.b;
		Ca[3] = 1.0f;
		if (L.Type == D3DLIGHT_SPOT)
		{
			Sd[0] = DirC[0]; Sd[1] = DirC[1]; Sd[2] = DirC[2];
			Sd[3] = (L.Falloff > 1e-3f) ? L.Falloff : 1.0f;
			const float CosT = std::cos(L.Theta * 0.5f);
			const float CosP = std::cos(L.Phi * 0.5f);
			Ss[0] = 1.0f / std::max(CosT - CosP, 1e-4f);
			Ss[1] = CosP;
			Ss[2] = 1.0f;
			if (Debug::DumpEnabled())
			{
				static bool Logged = false;
				if (!Logged)
				{
					Logged = true;
					std::ofstream Log(Settings::LogPath(), std::ios::app);
					if (Log) Log << "SC_BSPSPEC_FIX: spot cone active (theta=" << L.Theta
						<< " phi=" << L.Phi << " falloff=" << L.Falloff << ")\n";
				}
			}
		}
		else if (L.Type == D3DLIGHT_DIRECTIONAL && Debug::DumpEnabled())
		{
			static bool Logged = false;
			if (!Logged)
			{
				Logged = true;
				std::ofstream Log(Settings::LogPath(), std::ios::app);
				if (Log) Log << "SC_BSPSPEC_FIX: directional light -> far-point model\n";
			}
		}
	}
	// The shader models only lights 0-3; log when the game enables more.
	if (Debug::DumpEnabled())
	{
		static int MaxSeen = -2;
		int HighestOn = -1, CountOn = 0;
		for (DWORD li = 0; li < 16; ++li)
		{
			BOOL LEn = FALSE;
			if (SUCCEEDED(ProxyInterface->GetLightEnable(li, &LEn)) && LEn)
			{
				HighestOn = static_cast<int>(li);
				++CountOn;
			}
		}
		if (HighestOn > MaxSeen)
		{
			MaxSeen = HighestOn;
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "SC_BSPSPEC_FIX: device lights enabled = " << CountOn
				    << ", highest index = " << HighestOn
				    << (HighestOn > 3 ? "   <-- BEYOND the 4 this shader models; those lights are DROPPED" : "")
				    << "\n";
		}
	}
	DWORD Amb = 0;
	ProxyInterface->GetRenderState(D3DRS_AMBIENT, &Amb);
	float *const CAmb = &PC[12 * 4];
	CAmb[0] = ((Amb >> 16) & 0xFF) / 255.0f;
	CAmb[1] = ((Amb >> 8) & 0xFF) / 255.0f;
	CAmb[2] = (Amb & 0xFF) / 255.0f;
	CAmb[3] = 0.0f;
	ProxyInterface->SetPixelShaderConstantF(16, PC, 13);
	ProxyInterface->SetPixelShaderConstantF(32, SC, 8);
	const float Viz = (BSPSpecTest != 0) ? 1.0f : 0.0f;
	const float Tint[4] = { 0.0f, Viz, 0.0f, Viz };
	ProxyInterface->SetPixelShaderConstantF(29, Tint, 1);
	// c30 is def'd in the shaders, so only c31 (SC_BSPSPEC_LMSCALE) needs setting.
	const float LMScale[4] = { BSPSpecLMScale, BSPSpecXbox ? 1.0f : 0.0f, 0.25f, (SpecLight & 1) ? SpecLightK : -1.0f };
	ProxyInterface->SetPixelShaderConstantF(31, LMScale, 1);

	// SM3 ignores fixed-function fog, so the shaders apply linear fog themselves: f = c9.x + w * c9.y.
	float FogC[2 * 4] = { 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f };
	if (MirrorFogEnable)
	{
		DWORD Mode = D3DFOG_NONE, Start = 0, End = 0;
		ProxyInterface->GetRenderState(D3DRS_FOGTABLEMODE, &Mode);
		if (Mode == D3DFOG_NONE)
			ProxyInterface->GetRenderState(D3DRS_FOGVERTEXMODE, &Mode);
		ProxyInterface->GetRenderState(D3DRS_FOGSTART, &Start);
		ProxyInterface->GetRenderState(D3DRS_FOGEND, &End);
		float StartF = 0.0f, EndF = 0.0f;
		std::memcpy(&StartF, &Start, sizeof(StartF));
		std::memcpy(&EndF, &End, sizeof(EndF));
		if (Mode == D3DFOG_LINEAR && EndF > StartF)
		{
			// A blended pass needs the neutral color, as on the fixed-function path.
			const int Neutral = Fog::NeutralColorForBlend(MirrorAlphaBlendEnable, MirrorSrcBlend, MirrorDestBlend);
			const DWORD Color = (Neutral >= 0) ? static_cast<DWORD>(Neutral) : MirrorFogColor;
			FogC[0] = ((Color >> 16) & 0xFF) / 255.0f;
			FogC[1] = ((Color >> 8) & 0xFF) / 255.0f;
			FogC[2] = (Color & 0xFF) / 255.0f;
			FogC[4] = EndF / (EndF - StartF);
			FogC[5] = -1.0f / (EndF - StartF);
		}
	}
	ProxyInterface->SetPixelShaderConstantF(8, FogC, 2);
	return true;
}

void Direct3DDevice8::BeginSpecFixDraw(SpecFixState &S)
{
	LogDrawSignatureCensus(); // DEBUG

	// Diagnostics only: FF texgen draws never bind the fingerprinted spec VS, so log their state.
	if (SpecFixMode != 0 && !IsRecordingState && Debug::DumpEnabled() && !CurrentVSIsSpecPass)
	{
		DWORD TciAny = 0;
		for (DWORD s = 0; s < 4 && (TciAny & 0xFFFF0000) == 0; ++s)
		{
			DWORD T = 0;
			ProxyInterface->GetTextureStageState(s, D3DTSS_TEXCOORDINDEX, &T);
			TciAny |= (T & 0xFFFF0000);
		}
		if ((TciAny & 0xFFFF0000) != 0)
		{
			DWORD Blend = 0, Src = 0, Dst = 0, ZW = 0, Lit = 0, Fog = 0, Amb = 0, CV = 0;
			DWORD DMS = 0, AMS = 0, EMS = 0, NN = 0;
			ProxyInterface->GetRenderState(D3DRS_ALPHABLENDENABLE, &Blend);
			ProxyInterface->GetRenderState(D3DRS_SRCBLEND, &Src);
			ProxyInterface->GetRenderState(D3DRS_DESTBLEND, &Dst);
			ProxyInterface->GetRenderState(D3DRS_ZWRITEENABLE, &ZW);
			ProxyInterface->GetRenderState(D3DRS_LIGHTING, &Lit);
			ProxyInterface->GetRenderState(D3DRS_FOGENABLE, &Fog);
			ProxyInterface->GetRenderState(D3DRS_AMBIENT, &Amb);
			ProxyInterface->GetRenderState(D3DRS_COLORVERTEX, &CV);
			ProxyInterface->GetRenderState(D3DRS_DIFFUSEMATERIALSOURCE, &DMS);
			ProxyInterface->GetRenderState(D3DRS_AMBIENTMATERIALSOURCE, &AMS);
			ProxyInterface->GetRenderState(D3DRS_EMISSIVEMATERIALSOURCE, &EMS);
			ProxyInterface->GetRenderState(D3DRS_NORMALIZENORMALS, &NN);
			const bool DeclOnly = (CurrentVertexShaderHandle & 0x80000000) != 0;

			char LightSig[512];
			int SigPos = std::snprintf(LightSig, sizeof(LightSig),
				"vs=%s blend=%lu:%lu:%lu lit=%lu amb=%08lX cv=%lu",
				CurrentVertexShaderHandle == 0 ? "ff" : (DeclOnly ? "decl" : "prog"),
				Blend, Src, Dst, Lit, Amb, CV);
			D3DLIGHT9 Lights[4] = {};
			int LightState[4]; // -1 never-set, 0 off, 1 on
			for (DWORD li = 0; li < 4; ++li)
			{
				BOOL En = FALSE;
				if (FAILED(ProxyInterface->GetLightEnable(li, &En)))
					LightState[li] = -1;
				else if (!En || FAILED(ProxyInterface->GetLight(li, &Lights[li])))
					LightState[li] = 0;
				else
					LightState[li] = 1;
				if (SigPos > 0 && SigPos < static_cast<int>(sizeof(LightSig)))
					SigPos += std::snprintf(LightSig + SigPos, sizeof(LightSig) - SigPos, " L%lu=%d/%.3f,%.3f,%.3f",
						li, LightState[li], Lights[li].Diffuse.r, Lights[li].Diffuse.g, Lights[li].Diffuse.b);
			}

			static std::string LastSig;
			static int Logged = 0;
			if (LastSig != LightSig && Logged < 60)
			{
				LastSig = LightSig;
				++Logged;
				std::ofstream Log(Settings::LogPath(), std::ios::app);
				if (Log)
				{
					Log << "SC_BSPSPEC: texgen draw state #" << Logged
					    << " vs=" << (CurrentVertexShaderHandle == 0 ? "ff" : (DeclOnly ? "decl-only" : "prog"))
					    << " ps=0x" << std::hex << CurrentPixelShaderHandle << std::dec
					    << " blend=" << Blend << ":" << Src << ":" << Dst
					    << " zwrite=" << ZW << " lighting=" << Lit << " fog=" << Fog
					    << " ambientRS=0x" << std::hex << Amb << std::dec << " colorvertex=" << CV
					    << " matsrc(d/a/e)=" << DMS << "/" << AMS << "/" << EMS << " normnorm=" << NN << "\n";
					for (DWORD li = 0; li < 4; ++li)
					{
						if (LightState[li] < 0)
							Log << "  devlight" << li << " never-set\n";
						else if (LightState[li] == 0)
							Log << "  devlight" << li << " off\n";
						else
							Log << "  devlight" << li << " ON type=" << Lights[li].Type
							    << " diffuse=(" << Lights[li].Diffuse.r << "," << Lights[li].Diffuse.g << "," << Lights[li].Diffuse.b
							    << ") pos=(" << Lights[li].Position.x << "," << Lights[li].Position.y << "," << Lights[li].Position.z
							    << ") range=" << Lights[li].Range
							    << " atten=(" << Lights[li].Attenuation0 << "," << Lights[li].Attenuation1 << "," << Lights[li].Attenuation2 << ")"
							    << " lightambient=(" << Lights[li].Ambient.r << "," << Lights[li].Ambient.g << "," << Lights[li].Ambient.b << ")\n";
					}
					for (DWORD i = 0; i < 4; ++i)
					{
						DWORD Op = 0, A0 = 0, A1 = 0, A2 = 0, AOp = 0, AA1 = 0, AA2 = 0, Tci = 0, Ttff = 0, Res = 0, AdU = 0, AdV = 0;
						ProxyInterface->GetTextureStageState(i, D3DTSS_COLOROP, &Op);
						if (Op == D3DTOP_DISABLE)
							break;
						ProxyInterface->GetTextureStageState(i, D3DTSS_COLORARG0, &A0);
						ProxyInterface->GetTextureStageState(i, D3DTSS_COLORARG1, &A1);
						ProxyInterface->GetTextureStageState(i, D3DTSS_COLORARG2, &A2);
						ProxyInterface->GetTextureStageState(i, D3DTSS_ALPHAOP, &AOp);
						ProxyInterface->GetTextureStageState(i, D3DTSS_ALPHAARG1, &AA1);
						ProxyInterface->GetTextureStageState(i, D3DTSS_ALPHAARG2, &AA2);
						ProxyInterface->GetTextureStageState(i, D3DTSS_TEXCOORDINDEX, &Tci);
						ProxyInterface->GetTextureStageState(i, D3DTSS_TEXTURETRANSFORMFLAGS, &Ttff);
						ProxyInterface->GetTextureStageState(i, D3DTSS_RESULTARG, &Res);
						ProxyInterface->GetSamplerState(i, D3DSAMP_ADDRESSU, &AdU);
						ProxyInterface->GetSamplerState(i, D3DSAMP_ADDRESSV, &AdV);
						IDirect3DBaseTexture9 *T = nullptr;
						ProxyInterface->GetTexture(i, &T);
						if (T != nullptr)
							T->Release();
						Log << "  stage " << i << " op=" << Op << " a0=0x" << std::hex << A0 << " a1=0x" << A1
						    << " a2=0x" << A2 << std::dec << " aop=" << AOp
						    << " aa1=0x" << std::hex << AA1 << " aa2=0x" << AA2
						    << " tci=0x" << Tci << " res=0x" << Res << std::dec << " ttff=" << Ttff
						    << " addr=" << AdU << "/" << AdV
						    << " tex=" << (T != nullptr ? "yes" : "NO") << "\n";
						if (Ttff != 0)
						{
							D3DMATRIX M = {};
							ProxyInterface->GetTransform(static_cast<D3DTRANSFORMSTATETYPE>(D3DTS_TEXTURE0 + i), &M);
							Log << "    texmat [" << M._11 << "," << M._12 << "," << M._13 << "," << M._14
							    << "][" << M._21 << "," << M._22 << "," << M._23 << "," << M._24
							    << "][" << M._31 << "," << M._32 << "," << M._33 << "," << M._34
							    << "][" << M._41 << "," << M._42 << "," << M._43 << "," << M._44 << "]\n";
						}
					}
					if (Lit != 0)
					{
						D3DMATERIAL9 Mat = {};
						if (SUCCEEDED(ProxyInterface->GetMaterial(&Mat)))
							Log << "  material diffuse=(" << Mat.Diffuse.r << "," << Mat.Diffuse.g << "," << Mat.Diffuse.b
							    << ") emissive=(" << Mat.Emissive.r << "," << Mat.Emissive.g << "," << Mat.Emissive.b << ")"
							    << " ambient=(" << Mat.Ambient.r << "," << Mat.Ambient.g << "," << Mat.Ambient.b << ")\n";
					}
					if (DeclOnly)
					{
						IDirect3DVertexDeclaration9 *Decl = nullptr;
						if (SUCCEEDED(ProxyInterface->GetVertexDeclaration(&Decl)) && Decl != nullptr)
						{
							D3DVERTEXELEMENT9 Elems[MAXD3DDECLLENGTH + 1] = {};
							UINT Num = 0;
							if (SUCCEEDED(Decl->GetDeclaration(Elems, &Num)))
							{
								Log << "  decl usages:";
								for (UINT e = 0; e < Num && Elems[e].Stream != 0xFF; ++e)
									Log << " u" << static_cast<int>(Elems[e].Usage) << "." << static_cast<int>(Elems[e].UsageIndex)
									    << "(t" << static_cast<int>(Elems[e].Type) << ")";
								Log << "  [u0=pos u3=normal u5=uv u10=color]\n";
							}
							Decl->Release();
						}
					}
				}
			}
		}
	}

	// One-pass Echelon draws always have a pixel shader bound.
	if (g_EnvMapMaterial && !IsRecordingState && (CurrentVertexShaderHandle & 0x80000000) != 0)
	{
		const VertexShaderInfo *const Info = reinterpret_cast<const VertexShaderInfo *>(CurrentVertexShaderHandle << 1);
		if (Info->EnvMapShader != nullptr)
		{
			ProxyInterface->SetVertexShader(Info->EnvMapShader);
			S.VSOverridden = true;
			// A second draw on one material record with another shader never went through the SetMaterial hook.
			static DWORD LastSerial = 0, FirstVS = 0, Reused = 0;
			if (LastSerial != g_MaterialSerial)
			{
				LastSerial = g_MaterialSerial;
				FirstVS = CurrentVertexShaderHandle;
			}
			else if (FirstVS != CurrentVertexShaderHandle && (++Reused <= 8 || Reused % 4096 == 0))
			{
				std::ofstream Log(Settings::LogPath(), std::ios::app);
				if (Log)
					Log << "SC_SPECFIX: reflection VS on a reused material record (#" << Reused << ", vs=0x" << std::hex
					    << CurrentVertexShaderHandle << " first=0x" << FirstVS << std::dec << ")\n";
			}
			static bool LoggedOnce = false;
			if (!LoggedOnce)
			{
				LoggedOnce = true;
				std::ofstream Log(Settings::LogPath(), std::ios::app);
				if (Log)
					Log << "SC_SPECFIX: one-pass reflection VS engaged\n";
			}
			return;
		}
	}

	if (SpecFixMode == 0 || CurrentPixelShaderHandle != 0 || IsRecordingState)
		return;

	if (SpecFixMode == 2 && (CurrentVertexShaderHandle & 0x80000000) != 0 && !CurrentVSIsSpecPass)
	{
		VertexShaderInfo *const Info = reinterpret_cast<VertexShaderInfo *>(CurrentVertexShaderHandle << 1);
		DWORD Tci = 0;
		ProxyInterface->GetTextureStageState(1, D3DTSS_TEXCOORDINDEX, &Tci);
		if (Info != nullptr && Info->Shader == nullptr && (Tci & 0xFFFF0000) != 0)
		{
			IDirect3DTexture9 *const Dbg = GetSpecFixDebugTex();
			IDirect3DBaseTexture9 *Cur = nullptr;
			if (Dbg != nullptr && SUCCEEDED(ProxyInterface->GetTexture(1, &Cur)) && Cur != nullptr)
			{
				S.SavedTex = Cur; // keep the ref until restore
				ProxyInterface->SetTexture(1, Dbg);
				S.VizTexForced = true;
				S.VizStage = 1;
				ProxyInterface->GetTextureStageState(1, D3DTSS_COLOROP, &S.St1Op);
				ProxyInterface->GetTextureStageState(1, D3DTSS_COLORARG1, &S.St1A1);
				ProxyInterface->GetTextureStageState(1, D3DTSS_COLORARG2, &S.St1A2);
				ProxyInterface->GetTextureStageState(1, D3DTSS_RESULTARG, &S.St1Res);
				ProxyInterface->GetTextureStageState(1, D3DTSS_ALPHAOP, &S.St1AOp);
				ProxyInterface->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
				ProxyInterface->SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
				ProxyInterface->SetTextureStageState(1, D3DTSS_RESULTARG, D3DTA_CURRENT);
				S.Stage1Forced = true;
				ProxyInterface->GetTextureStageState(2, D3DTSS_COLOROP, &S.St2Op);
				ProxyInterface->GetTextureStageState(2, D3DTSS_COLORARG1, &S.St2A1);
				ProxyInterface->GetTextureStageState(2, D3DTSS_COLORARG2, &S.St2A2);
				ProxyInterface->GetTextureStageState(2, D3DTSS_ALPHAOP, &S.St2AOp);
				ProxyInterface->GetTextureStageState(2, D3DTSS_ALPHAARG1, &S.St2AA1);
				ProxyInterface->SetTextureStageState(2, D3DTSS_COLOROP, D3DTOP_DISABLE);
				ProxyInterface->SetTextureStageState(2, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
				S.Stage2Forced = true;
				if (Debug::DumpEnabled())
				{
					static int Logged = 0;
					if (Logged < 8)
					{
						++Logged;
						std::ofstream Log(Settings::LogPath(), std::ios::app);
						if (Log)
							Log << "SC_SPECFIX: viz applied to FF reference draw (#" << Logged << ")\n";
					}
				}
			}
		}
		return;
	}

	// SC_BSPSPEC_TEST only downgrades stage 1's 4X factor (brightness A/B).
	if (SpecFixMode == 1 && (BSPSpecFix != 0 || BSPSpecTest != 0) &&
		(CurrentVertexShaderHandle & 0x80000000) != 0 && !CurrentVSIsSpecPass)
	{
		VertexShaderInfo *const Info = reinterpret_cast<VertexShaderInfo *>(CurrentVertexShaderHandle << 1);
		if (Info == nullptr || Info->Shader != nullptr)
			return;
		DWORD Tci0 = 0, Op0 = 0, Tci = 0, Op = 0, Tci2 = 0, Op2 = 0, A2_1 = 0, A2_2 = 0, Op3 = 0;
		ProxyInterface->GetTextureStageState(0, D3DTSS_COLOROP, &Op0);
		ProxyInterface->GetTextureStageState(1, D3DTSS_COLOROP, &Op);
		ProxyInterface->GetTextureStageState(2, D3DTSS_COLOROP, &Op2);
		// Every variant needs MODULATE4X on stage 0, 1 or 2.
		if (Op0 != D3DTOP_MODULATE4X && Op != D3DTOP_MODULATE4X && Op2 != D3DTOP_MODULATE4X)
			return;
		ProxyInterface->GetTextureStageState(0, D3DTSS_TEXCOORDINDEX, &Tci0);
		ProxyInterface->GetTextureStageState(1, D3DTSS_TEXCOORDINDEX, &Tci);
		ProxyInterface->GetTextureStageState(2, D3DTSS_TEXCOORDINDEX, &Tci2);
		ProxyInterface->GetTextureStageState(2, D3DTSS_COLORARG1, &A2_1);
		ProxyInterface->GetTextureStageState(2, D3DTSS_COLORARG2, &A2_2);
		DWORD A3_1 = 0;
		ProxyInterface->GetTextureStageState(3, D3DTSS_COLOROP, &Op3);
		ProxyInterface->GetTextureStageState(3, D3DTSS_COLORARG1, &A3_1);
		// Variant 0: opaque mesh, st1 MODULATE4X. 1: additive BSP, st0 MODULATE4X. 2: packed lightmap, st2 MODULATE4X.
		int Variant = -1, TexgenStage = -1;
		if ((Tci & 0xFFFF0000) != 0 && Op == D3DTOP_MODULATE4X)
		{
			Variant = 0; TexgenStage = 1;
		}
		else if ((Tci0 & 0xFFFF0000) != 0 && Op0 == D3DTOP_MODULATE4X && Op == D3DTOP_SELECTARG1)
		{
			Variant = 1; TexgenStage = 0;
		}
		else if ((Tci2 & 0xFFFF0000) != 0 && Op2 == D3DTOP_MODULATE4X &&
		         (A2_1 & D3DTA_SELECTMASK) == D3DTA_DIFFUSE && (A2_2 & D3DTA_SELECTMASK) == D3DTA_TEXTURE &&
		         Op0 == D3DTOP_SELECTARG1 && Op == D3DTOP_MODULATE2X &&
		         (Tci & 0xFFFF0000) == 0 && (Tci & 0xFFFF) == 1 &&
		         Op3 == D3DTOP_MULTIPLYADD && A3_1 == (D3DTA_TEMP | D3DTA_ALPHAREPLICATE))
		{
			bool TexOk = true;
			for (DWORD s = 0; s < 3 && TexOk; ++s)
			{
				IDirect3DBaseTexture9 *T = nullptr;
				ProxyInterface->GetTexture(s, &T);
				if (T != nullptr) T->Release(); else TexOk = false;
			}
			if (TexOk)
			{
				Variant = 2; TexgenStage = 2;
			}
		}
		if (Info != nullptr && Info->Shader == nullptr && Variant >= 0)
		{
			// A texture matrix on the texgen stage (WorldEnvMapCoords) needs transformed R; ours is raw, so leave it.
			DWORD Ttff = 0;
			ProxyInterface->GetTextureStageState(static_cast<DWORD>(TexgenStage), D3DTSS_TEXTURETRANSFORMFLAGS, &Ttff);
			if (Ttff != 0)
			{
				if (Debug::DumpEnabled())
				{
					static bool LoggedTtff = false;
					if (!LoggedTtff)
					{
						LoggedTtff = true;
						std::ofstream Log(Settings::LogPath(), std::ios::app);
						if (Log)
							Log << "SC_BSPSPEC_FIX: texgen stage " << TexgenStage << " has TTFF=" << Ttff
							    << " (texture-matrix envmap, variant " << Variant << ") -- draw left vanilla\n";
					}
				}
				return;
			}
			if (BSPSpecFix != 0 && (BSPSpecVariantMask & (1 << Variant)) == 0)
			{
				if (Debug::DumpEnabled())
				{
					static bool LoggedMask[3] = { false, false, false };
					if (!LoggedMask[Variant])
					{
						LoggedMask[Variant] = true;
						std::ofstream Log(Settings::LogPath(), std::ios::app);
						if (Log)
							Log << "SC_BSPSPEC_FIX: variant " << Variant
							    << " masked out (mask=" << BSPSpecVariantMask << ") -- draw left vanilla FF\n";
					}
				}
				return;
			}
			if (BSPSpecFix != 0)
			{
				// The VS binds by usage to the game's still-bound declaration, so NORMAL and TEXCOORD0 are required.
				bool DeclOk = false, HasColor = false;
				bool HasNormal = false, HasUV0 = false, HasUV1 = false;
				IDirect3DVertexDeclaration9 *Decl = nullptr;
				if (SUCCEEDED(ProxyInterface->GetVertexDeclaration(&Decl)) && Decl != nullptr)
				{
					D3DVERTEXELEMENT9 Elems[MAXD3DDECLLENGTH + 1] = {};
					UINT Num = 0;
					if (SUCCEEDED(Decl->GetDeclaration(Elems, &Num)))
					{
						for (UINT e = 0; e < Num && Elems[e].Stream != 0xFF; ++e)
						{
							if (Elems[e].Usage == D3DDECLUSAGE_NORMAL && Elems[e].UsageIndex == 0) HasNormal = true;
							if (Elems[e].Usage == D3DDECLUSAGE_COLOR && Elems[e].UsageIndex == 0) HasColor = true;
							if (Elems[e].Usage == D3DDECLUSAGE_TEXCOORD && Elems[e].UsageIndex == 0) HasUV0 = true;
							if (Elems[e].Usage == D3DDECLUSAGE_TEXCOORD && Elems[e].UsageIndex == 1) HasUV1 = true;
						}
					}
					DeclOk = HasNormal && HasUV0 && (Variant != 2 || HasUV1);
					Decl->Release();
				}
				IDirect3DVertexShader9 *const VS = !DeclOk ? nullptr
					: (Variant == 2 ? GetBSPSpecVS2(HasColor) : GetBSPSpecVS(HasColor));
				IDirect3DPixelShader9 *const PS = !DeclOk ? nullptr
					: (Variant == 2 ? GetBSPSpecPSLM() : GetBSPSpecPS(Variant == 1));
				if (VS != nullptr && PS != nullptr && UploadBSPSpecConstants())
				{
					ProxyInterface->SetVertexShader(VS);
					ProxyInterface->SetPixelShader(PS);
					S.BSPSpecOverridden = true;
					if (Debug::DumpEnabled())
					{
						static int Logged[3] = { 0, 0, 0 };
						if (Logged[Variant] < 4)
						{
							++Logged[Variant];
							std::ofstream Log(Settings::LogPath(), std::ios::app);
							if (Log)
								Log << "SC_BSPSPEC_FIX: " << (Variant == 2 ? "lightmap-modulated spec applied to PACKED LIGHTMAP (BSP)"
								    : Variant == 1 ? "per-pixel D applied to ADDITIVE (BSP)" : "per-pixel D applied to OPAQUE (mesh)")
								    << " specular draw (#" << Logged[Variant] << ", st3op=" << Op3 << ")\n";
						}
					}
					return;
				}
				if (!DeclOk && Debug::DumpEnabled())
				{
					static bool LoggedDecl = false;
					if (!LoggedDecl)
					{
						LoggedDecl = true;
						std::ofstream Log(Settings::LogPath(), std::ios::app);
						if (Log)
							Log << "SC_BSPSPEC_FIX: declaration missing"
							    << (HasNormal ? "" : " NORMAL")
							    << (HasUV0 ? "" : " TEXCOORD0")
							    << ((Variant == 2 && !HasUV1) ? " TEXCOORD1" : "")
							    << " (variant " << Variant << ") -- draw left vanilla\n";
					}
				}
				// fall through to TEST (if set) or vanilla
			}
			if (BSPSpecTest == 0 || Variant != 0) // stage-1 downgrade only fits variant 0
				return;
			ProxyInterface->GetTextureStageState(1, D3DTSS_COLORARG1, &S.St1A1);
			ProxyInterface->GetTextureStageState(1, D3DTSS_COLORARG2, &S.St1A2);
			ProxyInterface->GetTextureStageState(1, D3DTSS_RESULTARG, &S.St1Res);
			ProxyInterface->GetTextureStageState(1, D3DTSS_ALPHAOP, &S.St1AOp);
			S.St1Op = Op;
			ProxyInterface->SetTextureStageState(1, D3DTSS_COLOROP,
				BSPSpecTest == 1 ? D3DTOP_MODULATE2X : D3DTOP_MODULATE);
			S.Stage1Forced = true;
			if (Debug::DumpEnabled())
			{
				static bool LoggedOnce = false;
				if (!LoggedOnce)
				{
					LoggedOnce = true;
					std::ofstream Log(Settings::LogPath(), std::ios::app);
					if (Log)
						Log << "SC_BSPSPEC_TEST: stage1 MODULATE4X -> " << (BSPSpecTest == 1 ? "MODULATE2X (half)" : "MODULATE (quarter)") << " on FF BSP specular draws\n";
				}
			}
		}
		return;
	}

	if (!CurrentVSIsSpecPass)
		return;

	const DWORD BlendEnable = MirrorAlphaBlendEnable, Src = MirrorSrcBlend,
	            Dst = MirrorDestBlend, ZWrite = MirrorZWriteEnable;
	DWORD ColorOp = 0, ColorA1 = 0;
	ProxyInterface->GetTextureStageState(0, D3DTSS_COLOROP, &ColorOp);
	ProxyInterface->GetTextureStageState(0, D3DTSS_COLORARG1, &ColorA1);
	IDirect3DBaseTexture9 *Tex = nullptr;
	ProxyInterface->GetTexture(0, &Tex);
	if (Tex != nullptr)
		Tex->Release();
	if (!BlendEnable || Src != D3DBLEND_ONE || Dst != D3DBLEND_ONE || ZWrite != 0 ||
		ColorOp != D3DTOP_SELECTARG1 || (ColorA1 & D3DTA_SELECTMASK) != D3DTA_TEXTURE ||
		Tex == nullptr)
	{
		if (BlendEnable && Debug::DumpEnabled())
		{
			static int Rejects = 0;
			if (Rejects < 8)
			{
				++Rejects;
				std::ofstream Log(Settings::LogPath(), std::ios::app);
				if (Log)
					Log << "SC_SPECFIX: passthrough-VS draw NOT matched: blend=" << BlendEnable
					    << ":" << Src << ":" << Dst << " zwrite=" << ZWrite
					    << " st0op=" << ColorOp << " st0a1=0x" << std::hex << ColorA1 << std::dec
					    << " tex0=" << (Tex != nullptr ? "yes" : "NO") << "\n";
			}
		}
		return;
	}

	// Xbox draws the BSP Specular pass as plain E * mask; the 4*D*E form is the staticmesh one,
	// and the captured light batch belongs to whichever mesh drew last, not to this surface.
	const bool PlainBSPSpec = S.BSPSurface && BSPSpecXbox != 0;

	// Static meshes carry their baked lighting in v2 (usage BLENDINDICES after the D3D8 decl translation).
	bool HasColor = false;
	IDirect3DVertexDeclaration9 *Decl = nullptr;
	if (!S.BSPSurface && SUCCEEDED(ProxyInterface->GetVertexDeclaration(&Decl)) && Decl != nullptr)
	{
		D3DVERTEXELEMENT9 Elems[MAXD3DDECLLENGTH + 1] = {};
		UINT Num = 0;
		if (SUCCEEDED(Decl->GetDeclaration(Elems, &Num)))
			for (UINT e = 0; e < Num && Elems[e].Stream != 0xFF; ++e)
				if (Elems[e].Usage == D3DDECLUSAGE_BLENDINDICES && Elems[e].UsageIndex == 0 &&
				    Elems[e].Type == D3DDECLTYPE_D3DCOLOR)
					HasColor = true;
		Decl->Release();
	}

	// Gen 0 = no actor batch captured yet. Viz mode keeps the flat VS for comparability.
	IDirect3DVertexShader9 *Shader = nullptr;
	bool LitPath = false;
	if (!PlainBSPSpec && SpecFixLights && g_SpecFixLightPatchLive && g_EngineLightGen != 0 && SpecFixMode == 1)
	{
		Shader = GetSpecFixVSLit(HasColor);
		LitPath = (Shader != nullptr);
	}
	if (Shader == nullptr)
		Shader = GetSpecFixVS(HasColor);
	if (Shader == nullptr)
		return;

	const bool HasSpot = LitPath && UploadSpecFixLightConstants();
	ProxyInterface->SetVertexShader(Shader); // game declaration stays bound
	S.VSOverridden = true;

	// SC_SPECFIX=2: show only the viz texture (stage 0 is already SELECTARG1(TEXTURE) per the trigger).
	if (SpecFixMode == 2)
	{
		IDirect3DTexture9 *const Dbg = GetSpecFixDebugTex();
		IDirect3DBaseTexture9 *Cur = nullptr;
		if (Dbg != nullptr && SUCCEEDED(ProxyInterface->GetTexture(0, &Cur)) && Cur != nullptr)
		{
			S.SavedTex = Cur;
			ProxyInterface->SetTexture(0, Dbg);
			S.VizTexForced = true;
			S.VizStage = 0;
			DWORD St1Op = 0;
			ProxyInterface->GetTextureStageState(1, D3DTSS_COLOROP, &St1Op);
			if (St1Op != D3DTOP_DISABLE)
			{
				S.St1Op = St1Op;
				ProxyInterface->GetTextureStageState(1, D3DTSS_COLORARG1, &S.St1A1);
				ProxyInterface->GetTextureStageState(1, D3DTSS_COLORARG2, &S.St1A2);
				ProxyInterface->GetTextureStageState(1, D3DTSS_RESULTARG, &S.St1Res);
				ProxyInterface->GetTextureStageState(1, D3DTSS_ALPHAOP, &S.St1AOp);
				ProxyInterface->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
				ProxyInterface->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
				S.Stage1Forced = true;
			}
			S.SavedBlendEnable = MirrorAlphaBlendEnable;
			SetRenderStateMirrored(D3DRS_ALPHABLENDENABLE, FALSE);
			S.VizBlendForced = true;
			if (Debug::DumpEnabled())
			{
				static int Logged = 0;
				if (Logged < 8)
				{
					++Logged;
					std::ofstream Log(Settings::LogPath(), std::ios::app);
					if (Log)
						Log << "SC_SPECFIX: viz applied to FIXED pass draw (#" << Logged << ")\n";
				}
			}
		}
		return;
	}

	// The base passes already drew 2*B*D, so add only the reference's reflection term Ba * 4*D*E,
	// where Ba is the base texture's painted gloss alpha.
	if (!PlainBSPSpec)
	{
		S.St0Op = ColorOp;
		S.St0A1 = ColorA1;
		ProxyInterface->GetTextureStageState(0, D3DTSS_COLORARG2, &S.St0A2);
		ProxyInterface->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE4X);
		ProxyInterface->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
		ProxyInterface->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
		S.Stage0Forced = true;
	}

	// The frame buffer under this pass already holds the surface lit by every Echelon light, shadows
	// included, so a DESTCOLOR source factor makes the shine follow them.
	if (PlainBSPSpec && (SpecLight & 2) != 0)
	{
		S.SavedSrcBlend = Src;
		SetRenderStateMirrored(D3DRS_SRCBLEND, D3DBLEND_DESTCOLOR);
		// Alpha keeps the game's ONE:ONE.
		ProxyInterface->SetRenderState(D3DRS_SRCBLENDALPHA, D3DBLEND_ONE);
		ProxyInterface->SetRenderState(D3DRS_DESTBLENDALPHA, D3DBLEND_ONE);
		ProxyInterface->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, TRUE);
		S.SrcBlendForced = true;
		if (SpecLightGain != 1.0f)
		{
			ProxyInterface->GetRenderState(D3DRS_TEXTUREFACTOR, &S.SavedTFactor);
			const DWORD Level = static_cast<DWORD>(SpecLightGain * 0.25f * 255.0f + 0.5f);
			ProxyInterface->SetRenderState(D3DRS_TEXTUREFACTOR, 0xFF000000 | (Level << 16) | (Level << 8) | Level);
			S.TFactorForced = true;
			S.St0Op = ColorOp;
			S.St0A1 = ColorA1;
			ProxyInterface->GetTextureStageState(0, D3DTSS_COLORARG2, &S.St0A2);
			ProxyInterface->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE4X);
			ProxyInterface->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
			S.Stage0Forced = true;
		}
	}

	// Stage 0's sampler carries base-texture mips, which blur the envmap; the reference samples top-mip.
	ProxyInterface->GetSamplerState(0, D3DSAMP_MIPFILTER, &S.SavedMip0);
	ProxyInterface->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
	S.Mip0Forced = true;

	// Mask by the base gloss alpha when the base texture is on stage 1 (cars yes, BSP no).
	DWORD St1Op = 0;
	ProxyInterface->GetTextureStageState(1, D3DTSS_COLOROP, &St1Op);
	IDirect3DBaseTexture9 *MaskTex = nullptr;
	ProxyInterface->GetTexture(1, &MaskTex);
	if (St1Op != D3DTOP_DISABLE && MaskTex != nullptr)
	{
		ProxyInterface->GetTextureStageState(1, D3DTSS_COLOROP, &S.St1Op);
		ProxyInterface->GetTextureStageState(1, D3DTSS_COLORARG1, &S.St1A1);
		ProxyInterface->GetTextureStageState(1, D3DTSS_COLORARG2, &S.St1A2);
		ProxyInterface->GetTextureStageState(1, D3DTSS_RESULTARG, &S.St1Res);
		ProxyInterface->GetTextureStageState(1, D3DTSS_ALPHAOP, &S.St1AOp);
		ProxyInterface->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_MODULATE);
		ProxyInterface->SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_CURRENT);
		ProxyInterface->SetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_TEXTURE | D3DTA_ALPHAREPLICATE);
		ProxyInterface->SetTextureStageState(1, D3DTSS_RESULTARG, D3DTA_CURRENT);
		S.Stage1Forced = true;

		// The game leaves the shadow depth texture on stage 2; stop the combiner before it.
		ProxyInterface->GetTextureStageState(2, D3DTSS_COLOROP, &S.St2Op);
		ProxyInterface->GetTextureStageState(2, D3DTSS_COLORARG1, &S.St2A1);
		ProxyInterface->GetTextureStageState(2, D3DTSS_COLORARG2, &S.St2A2);
		ProxyInterface->GetTextureStageState(2, D3DTSS_ALPHAOP, &S.St2AOp);
		ProxyInterface->GetTextureStageState(2, D3DTSS_ALPHAARG1, &S.St2AA1);
		ProxyInterface->SetTextureStageState(2, D3DTSS_COLOROP, D3DTOP_DISABLE);
		ProxyInterface->SetTextureStageState(2, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
		S.Stage2Forced = true;

		if (HasSpot && CurrentPixelShaderHandle == 0 && GetSpecFixSpotPS() != nullptr)
		{
			ProxyInterface->SetPixelShader(SpecFixSpotPS);
			S.PSOverridden = true;
		}
	}
	if (MaskTex != nullptr)
		MaskTex->Release();

	if (Debug::DumpEnabled())
	{
		static int Logged[2] = { 0, 0 };
		int &N = Logged[S.BSPSurface ? 1 : 0];
		if (N < 8)
		{
			++N;
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "SC_SPECFIX: reflection VS applied to " << (S.BSPSurface ? "BSP" : "mesh") << " specular pass draw (#" << N
				    << (S.Stage1Forced ? ", mask re-applied" : ", no mask")
				    << (S.PSOverridden ? ", spotlights" : "")
				    << (PlainBSPSpec ? ", plain E" : "")
				    << (S.SrcBlendForced ? ", lit-weighted" : "") << ")\n";
		}
	}
}
void Direct3DDevice8::EndSpecFixDraw(const SpecFixState &S)
{
	if (S.BSPSpecOverridden)
	{
		// The game believes a decl-only (FF) handle is bound.
		ProxyInterface->SetVertexShader(nullptr);
		ProxyInterface->SetPixelShader(nullptr);
	}
	if (S.PSOverridden)
		ProxyInterface->SetPixelShader(nullptr);
	if (S.VizBlendForced)
		SetRenderStateMirrored(D3DRS_ALPHABLENDENABLE, S.SavedBlendEnable);
	if (S.VizTexForced)
	{
		ProxyInterface->SetTexture(S.VizStage, S.SavedTex);
		if (S.SavedTex != nullptr)
			S.SavedTex->Release();
	}
	if (S.Stage2Forced)
	{
		ProxyInterface->SetTextureStageState(2, D3DTSS_COLOROP, S.St2Op);
		ProxyInterface->SetTextureStageState(2, D3DTSS_COLORARG1, S.St2A1);
		ProxyInterface->SetTextureStageState(2, D3DTSS_COLORARG2, S.St2A2);
		ProxyInterface->SetTextureStageState(2, D3DTSS_ALPHAOP, S.St2AOp);
		ProxyInterface->SetTextureStageState(2, D3DTSS_ALPHAARG1, S.St2AA1);
	}
	if (S.Stage1Forced)
	{
		ProxyInterface->SetTextureStageState(1, D3DTSS_COLOROP, S.St1Op);
		ProxyInterface->SetTextureStageState(1, D3DTSS_COLORARG1, S.St1A1);
		ProxyInterface->SetTextureStageState(1, D3DTSS_COLORARG2, S.St1A2);
		ProxyInterface->SetTextureStageState(1, D3DTSS_RESULTARG, S.St1Res);
		ProxyInterface->SetTextureStageState(1, D3DTSS_ALPHAOP, S.St1AOp);
	}
	if (S.Stage0Forced)
	{
		ProxyInterface->SetTextureStageState(0, D3DTSS_COLOROP, S.St0Op);
		ProxyInterface->SetTextureStageState(0, D3DTSS_COLORARG1, S.St0A1);
		ProxyInterface->SetTextureStageState(0, D3DTSS_COLORARG2, S.St0A2);
	}
	if (S.TFactorForced)
		ProxyInterface->SetRenderState(D3DRS_TEXTUREFACTOR, S.SavedTFactor);
	if (S.SrcBlendForced)
	{
		ProxyInterface->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, FALSE);
		SetRenderStateMirrored(D3DRS_SRCBLEND, S.SavedSrcBlend);
	}
	if (S.Mip0Forced)
		ProxyInterface->SetSamplerState(0, D3DSAMP_MIPFILTER, S.SavedMip0);
	if (S.VSOverridden)
	{
		VertexShaderInfo *const Info = reinterpret_cast<VertexShaderInfo *>(CurrentVertexShaderHandle << 1);
		ProxyInterface->SetVertexShader(Info != nullptr ? Info->Shader : nullptr);
	}
}
