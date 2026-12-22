/**
 * Copyright (C) 2015 Patrick Mours. All rights reserved.
 * License: https://github.com/crosire/d3d8to9#license
 */

#pragma once

#include <vector>
#include <string>
#include <iosfwd>
#include <cstdint>
#include <unordered_set>
#include <unordered_map>
#include <array>
#include "d3d8.hpp"
#include "shadow.hpp"
#include "interface_query.hpp"
#include "display.hpp"

// Written by SC_SetDOFParams each game tick, read at Present; one writer, one reader.
extern volatile long  SCDOFPhase2Active;      // bit0 active, bit2 world focus live
extern volatile float SCDOFFocusDepthByte;    // -1 = none
extern volatile float SCDOFFocusWorld[3];
extern volatile unsigned long long SCDOFLastParamMs;

// -1 = EnhancedSC absent or silent: keep the create-time ini/env defaults.
extern volatile long SCVideoAnisoLevel;              // 0/1 = off, 2..16 = level
extern volatile long SCVideoSMAAMode;

// Non-zero: SetPixelShader binds the Essentials-green night vision composite.
extern volatile long SCNVGreenActive;

// -1 = EnhancedSC silent (engine interval untouched); 0 off, 1 on, 2 half. D3D9's
// interval also governs windowed mode, which SC1 cannot vsync itself.
extern volatile long SCVideoVSyncMode;

// Read from game memory at device build: the game only flushes Enhanced.ini at exit.
extern volatile uintptr_t     SCVSyncSrcAddr;
extern volatile unsigned long SCVSyncSrcMask;

// 0 fullscreen, 1 windowed, 2 borderless; address 0 = unset.
extern volatile uintptr_t SCDisplayModeSrcAddr;

// Cross-module contract: EnhancedSC keeps a byte-identical copy in wrapper_link.hpp.
// Append fields only; bump SC_WRAPPER_ABI_VERSION on breaking export changes.
#define SC_WRAPPER_MAGIC        0x53434439u   // 'SCD9'
#define SC_WRAPPER_ABI_VERSION  1u

#define SC_FEAT_DOF           (1u << 0)
#define SC_FEAT_VIDEO_PARAMS  (1u << 1)
#define SC_FEAT_VSYNC         (1u << 2)
#define SC_FEAT_NVGREEN       (1u << 4)
#define SC_FEAT_OVERLAY       (1u << 5)
#define SC_FEAT_GLOW          (1u << 6)

struct SCWrapperInfo
{
    unsigned int StructSize;    // caller's sizeof; wrapper writes min(that, its own)
    unsigned int Magic;
    unsigned int AbiVersion;
    unsigned int FeatureFlags;
    unsigned int BuildDateHash;
    char         Name[32];
    // Append-only below this line.
};

extern "C" int WINAPI SC_GetWrapperInfo(SCWrapperInfo *Out);

extern "C" void WINAPI SC_SetVSyncSource(const void *Addr, unsigned int Mask);

extern "C" void WINAPI SC_SetDisplayModeSource(const void *Addr);

class Direct3D8 : public IDirect3D8
{
	Direct3D8(const Direct3D8 &) = delete;
	Direct3D8 &operator=(const Direct3D8 &) = delete;

public:
	Direct3D8(IDirect3D9 *ProxyInterface);
	~Direct3D8();

	IDirect3D9 *GetProxyInterface() const { return ProxyInterface; }

	virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppvObj) override;
	virtual ULONG STDMETHODCALLTYPE AddRef() override;
	virtual ULONG STDMETHODCALLTYPE Release() override;

	virtual HRESULT STDMETHODCALLTYPE RegisterSoftwareDevice(void *pInitializeFunction) override;
	virtual UINT STDMETHODCALLTYPE GetAdapterCount() override;
	virtual HRESULT STDMETHODCALLTYPE GetAdapterIdentifier(UINT Adapter, DWORD Flags, D3DADAPTER_IDENTIFIER8 *pIdentifier) override;
	virtual UINT STDMETHODCALLTYPE GetAdapterModeCount(UINT Adapter) override;
	virtual HRESULT STDMETHODCALLTYPE EnumAdapterModes(UINT Adapter, UINT Mode, D3DDISPLAYMODE *pMode) override;
	virtual HRESULT STDMETHODCALLTYPE GetAdapterDisplayMode(UINT Adapter, D3DDISPLAYMODE *pMode) override;
	virtual HRESULT STDMETHODCALLTYPE CheckDeviceType(UINT Adapter, D3DDEVTYPE CheckType, D3DFORMAT DisplayFormat, D3DFORMAT BackBufferFormat, BOOL bWindowed) override;
	virtual HRESULT STDMETHODCALLTYPE CheckDeviceFormat(UINT Adapter, D3DDEVTYPE DeviceType, D3DFORMAT AdapterFormat, DWORD Usage, D3DRESOURCETYPE RType, D3DFORMAT CheckFormat) override;
	virtual HRESULT STDMETHODCALLTYPE CheckDeviceMultiSampleType(UINT Adapter, D3DDEVTYPE DeviceType, D3DFORMAT SurfaceFormat, BOOL Windowed, D3DMULTISAMPLE_TYPE MultiSampleType) override;
	virtual HRESULT STDMETHODCALLTYPE CheckDepthStencilMatch(UINT Adapter, D3DDEVTYPE DeviceType, D3DFORMAT AdapterFormat, D3DFORMAT RenderTargetFormat, D3DFORMAT DepthStencilFormat) override;
	virtual HRESULT STDMETHODCALLTYPE GetDeviceCaps(UINT Adapter, D3DDEVTYPE DeviceType, D3DCAPS8 *pCaps) override;
	virtual HMONITOR STDMETHODCALLTYPE GetAdapterMonitor(UINT Adapter) override;
	virtual HRESULT STDMETHODCALLTYPE CreateDevice(UINT Adapter, D3DDEVTYPE DeviceType, HWND hFocusWindow, DWORD BehaviorFlags, D3DPRESENT_PARAMETERS8 *pPresentationParameters, IDirect3DDevice8 **ppReturnedDeviceInterface) override;

private:
	IDirect3D9 *const ProxyInterface;

	static constexpr UINT MAX_ADAPTERS = 8;
	UINT CurrentAdapterCount = 0;
	UINT CurrentAdapterModeCount[MAX_ADAPTERS] = {};
	std::vector<D3DDISPLAYMODE> CurrentAdapterModes[MAX_ADAPTERS];
};

class Direct3DDevice8 : public IDirect3DDevice8
{
	Direct3DDevice8(const Direct3DDevice8 &) = delete;
	Direct3DDevice8 &operator=(const Direct3DDevice8 &) = delete;

public:
	Direct3DDevice8(Direct3D8 *d3d, IDirect3DDevice9 *ProxyInterface, DWORD BehaviorFlags, D3DFORMAT ZBufferFormat, BOOL EnableZBufferDiscarding);
	~Direct3DDevice8();

	IDirect3DDevice9 *GetProxyInterface() const { return ProxyInterface; }

	virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppvObj) override;
	virtual ULONG STDMETHODCALLTYPE AddRef() override;
	virtual ULONG STDMETHODCALLTYPE Release() override;

	virtual HRESULT STDMETHODCALLTYPE TestCooperativeLevel() override;
	virtual UINT STDMETHODCALLTYPE GetAvailableTextureMem() override;
	virtual HRESULT STDMETHODCALLTYPE ResourceManagerDiscardBytes(DWORD Bytes) override;
	virtual HRESULT STDMETHODCALLTYPE GetDirect3D(IDirect3D8 **ppD3D8) override;
	virtual HRESULT STDMETHODCALLTYPE GetDeviceCaps(D3DCAPS8 *pCaps) override;
	virtual HRESULT STDMETHODCALLTYPE GetDisplayMode(D3DDISPLAYMODE *pMode) override;
	virtual HRESULT STDMETHODCALLTYPE GetCreationParameters(D3DDEVICE_CREATION_PARAMETERS *pParameters) override;
	virtual HRESULT STDMETHODCALLTYPE SetCursorProperties(UINT XHotSpot, UINT YHotSpot, IDirect3DSurface8 *pCursorBitmap) override;
	virtual void STDMETHODCALLTYPE SetCursorPosition(UINT XScreenSpace, UINT YScreenSpace, DWORD Flags) override;
	virtual BOOL STDMETHODCALLTYPE ShowCursor(BOOL bShow) override;
	virtual HRESULT STDMETHODCALLTYPE CreateAdditionalSwapChain(D3DPRESENT_PARAMETERS8 *pPresentationParameters, IDirect3DSwapChain8 **ppSwapChain) override;
	virtual HRESULT STDMETHODCALLTYPE Reset(D3DPRESENT_PARAMETERS8 *pPresentationParameters) override;
	virtual HRESULT STDMETHODCALLTYPE Present(const RECT *pSourceRect, const RECT *pDestRect, HWND hDestWindowOverride, const RGNDATA *pDirtyRegion) override;
	virtual HRESULT STDMETHODCALLTYPE GetBackBuffer(UINT iBackBuffer, D3DBACKBUFFER_TYPE Type, IDirect3DSurface8 **ppBackBuffer) override;
	virtual HRESULT STDMETHODCALLTYPE GetRasterStatus(D3DRASTER_STATUS *pRasterStatus) override;
	virtual void STDMETHODCALLTYPE SetGammaRamp(DWORD Flags, const D3DGAMMARAMP *pRamp) override;
	virtual void STDMETHODCALLTYPE GetGammaRamp(D3DGAMMARAMP *pRamp) override;
	virtual HRESULT STDMETHODCALLTYPE CreateTexture(UINT Width, UINT Height, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DTexture8 **ppTexture) override;
	virtual HRESULT STDMETHODCALLTYPE CreateVolumeTexture(UINT Width, UINT Height, UINT Depth, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DVolumeTexture8 **ppVolumeTexture) override;
	virtual HRESULT STDMETHODCALLTYPE CreateCubeTexture(UINT EdgeLength, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DCubeTexture8 **ppCubeTexture) override;
	virtual HRESULT STDMETHODCALLTYPE CreateVertexBuffer(UINT Length, DWORD Usage, DWORD FVF, D3DPOOL Pool, IDirect3DVertexBuffer8 **ppVertexBuffer) override;
	virtual HRESULT STDMETHODCALLTYPE CreateIndexBuffer(UINT Length, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DIndexBuffer8 **ppIndexBuffer) override;
	virtual HRESULT STDMETHODCALLTYPE CreateRenderTarget(UINT Width, UINT Height, D3DFORMAT Format, D3DMULTISAMPLE_TYPE MultiSample, BOOL Lockable, IDirect3DSurface8 **ppSurface) override;
	virtual HRESULT STDMETHODCALLTYPE CreateDepthStencilSurface(UINT Width, UINT Height, D3DFORMAT Format, D3DMULTISAMPLE_TYPE MultiSample, IDirect3DSurface8 **ppSurface) override;
	virtual HRESULT STDMETHODCALLTYPE CreateImageSurface(UINT Width, UINT Height, D3DFORMAT Format, IDirect3DSurface8 **ppSurface) override;
	virtual HRESULT STDMETHODCALLTYPE CopyRects(IDirect3DSurface8 *pSourceSurface, const RECT *pSourceRectsArray, UINT cRects, IDirect3DSurface8 *pDestinationSurface, const POINT *pDestPointsArray) override;
	virtual HRESULT STDMETHODCALLTYPE UpdateTexture(IDirect3DBaseTexture8 *pSourceTexture, IDirect3DBaseTexture8 *pDestinationTexture) override;
	virtual HRESULT STDMETHODCALLTYPE GetFrontBuffer(IDirect3DSurface8 *pDestSurface) override;
	virtual HRESULT STDMETHODCALLTYPE SetRenderTarget(IDirect3DSurface8 *pRenderTarget, IDirect3DSurface8 *pNewZStencil) override;
	virtual HRESULT STDMETHODCALLTYPE GetRenderTarget(IDirect3DSurface8 **ppRenderTarget) override;
	virtual HRESULT STDMETHODCALLTYPE GetDepthStencilSurface(IDirect3DSurface8 **ppZStencilSurface) override;
	virtual HRESULT STDMETHODCALLTYPE BeginScene() override;
	virtual HRESULT STDMETHODCALLTYPE EndScene() override;
	virtual HRESULT STDMETHODCALLTYPE Clear(DWORD Count, const D3DRECT *pRects, DWORD Flags, D3DCOLOR Color, float Z, DWORD Stencil) override;
	virtual HRESULT STDMETHODCALLTYPE SetTransform(D3DTRANSFORMSTATETYPE State, const D3DMATRIX *pMatrix) override;
	virtual HRESULT STDMETHODCALLTYPE GetTransform(D3DTRANSFORMSTATETYPE State, D3DMATRIX *pMatrix) override;
	virtual HRESULT STDMETHODCALLTYPE MultiplyTransform(D3DTRANSFORMSTATETYPE State, const D3DMATRIX *pMatrix) override;
	virtual HRESULT STDMETHODCALLTYPE SetViewport(const D3DVIEWPORT8 *pViewport) override;
	virtual HRESULT STDMETHODCALLTYPE GetViewport(D3DVIEWPORT8 *pViewport) override;
	virtual HRESULT STDMETHODCALLTYPE SetMaterial(const D3DMATERIAL8 *pMaterial) override;
	virtual HRESULT STDMETHODCALLTYPE GetMaterial(D3DMATERIAL8 *pMaterial) override;
	virtual HRESULT STDMETHODCALLTYPE SetLight(DWORD Index, const D3DLIGHT8 *pLight) override;
	virtual HRESULT STDMETHODCALLTYPE GetLight(DWORD Index, D3DLIGHT8 *pLight) override;
	virtual HRESULT STDMETHODCALLTYPE LightEnable(DWORD Index, BOOL Enable) override;
	virtual HRESULT STDMETHODCALLTYPE GetLightEnable(DWORD Index, BOOL *pEnable) override;
	virtual HRESULT STDMETHODCALLTYPE SetClipPlane(DWORD Index, const float *pPlane) override;
	virtual HRESULT STDMETHODCALLTYPE GetClipPlane(DWORD Index, float *pPlane) override;
	virtual HRESULT STDMETHODCALLTYPE SetRenderState(D3DRENDERSTATETYPE State, DWORD Value) override;
	virtual HRESULT STDMETHODCALLTYPE GetRenderState(D3DRENDERSTATETYPE State, DWORD *pValue) override;
	virtual HRESULT STDMETHODCALLTYPE BeginStateBlock() override;
	virtual HRESULT STDMETHODCALLTYPE EndStateBlock(DWORD *pToken) override;
	virtual HRESULT STDMETHODCALLTYPE ApplyStateBlock(DWORD Token) override;
	virtual HRESULT STDMETHODCALLTYPE CaptureStateBlock(DWORD Token) override;
	virtual HRESULT STDMETHODCALLTYPE DeleteStateBlock(DWORD Token) override;
	virtual HRESULT STDMETHODCALLTYPE CreateStateBlock(D3DSTATEBLOCKTYPE Type, DWORD *pToken) override;
	virtual HRESULT STDMETHODCALLTYPE SetClipStatus(const D3DCLIPSTATUS8 *pClipStatus) override;
	virtual HRESULT STDMETHODCALLTYPE GetClipStatus(D3DCLIPSTATUS8 *pClipStatus) override;
	virtual HRESULT STDMETHODCALLTYPE GetTexture(DWORD Stage, IDirect3DBaseTexture8 **ppTexture) override;
	virtual HRESULT STDMETHODCALLTYPE SetTexture(DWORD Stage, IDirect3DBaseTexture8 *pTexture) override;
	virtual HRESULT STDMETHODCALLTYPE GetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD *pValue) override;
	virtual HRESULT STDMETHODCALLTYPE SetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD Value) override;
	virtual HRESULT STDMETHODCALLTYPE ValidateDevice(DWORD *pNumPasses) override;
	virtual HRESULT STDMETHODCALLTYPE GetInfo(DWORD DevInfoID, void *pDevInfoStruct, DWORD DevInfoStructSize) override;
	virtual HRESULT STDMETHODCALLTYPE SetPaletteEntries(UINT PaletteNumber, const PALETTEENTRY *pEntries) override;
	virtual HRESULT STDMETHODCALLTYPE GetPaletteEntries(UINT PaletteNumber, PALETTEENTRY *pEntries) override;
	virtual HRESULT STDMETHODCALLTYPE SetCurrentTexturePalette(UINT PaletteNumber) override;
	virtual HRESULT STDMETHODCALLTYPE GetCurrentTexturePalette(UINT *PaletteNumber) override;
	virtual HRESULT STDMETHODCALLTYPE DrawPrimitive(D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex, UINT PrimitiveCount) override;
	virtual HRESULT STDMETHODCALLTYPE DrawIndexedPrimitive(D3DPRIMITIVETYPE PrimitiveType, UINT MinIndex, UINT NumVertices, UINT StartIndex, UINT PrimitiveCount) override;
	virtual HRESULT STDMETHODCALLTYPE DrawPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType, UINT PrimitiveCount, const void *pVertexStreamZeroData, UINT VertexStreamZeroStride) override;
	virtual HRESULT STDMETHODCALLTYPE DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType, UINT MinVertexIndex, UINT NumVertexIndices, UINT PrimitiveCount, const void *pIndexData, D3DFORMAT IndexDataFormat, const void *pVertexStreamZeroData, UINT VertexStreamZeroStride) override;
	virtual HRESULT STDMETHODCALLTYPE ProcessVertices(UINT SrcStartIndex, UINT DestIndex, UINT VertexCount, IDirect3DVertexBuffer8 *pDestBuffer, DWORD Flags) override;
	virtual HRESULT STDMETHODCALLTYPE CreateVertexShader(const DWORD *pDeclaration, const DWORD *pFunction, DWORD *pHandle, DWORD Usage) override;
	virtual HRESULT STDMETHODCALLTYPE SetVertexShader(DWORD Handle) override;
	virtual HRESULT STDMETHODCALLTYPE GetVertexShader(DWORD *pHandle) override;
	virtual HRESULT STDMETHODCALLTYPE DeleteVertexShader(DWORD Handle) override;
	virtual HRESULT STDMETHODCALLTYPE SetVertexShaderConstant(DWORD Register, const void *pConstantData, DWORD ConstantCount) override;
	virtual HRESULT STDMETHODCALLTYPE GetVertexShaderConstant(DWORD Register, void *pConstantData, DWORD ConstantCount) override;
	virtual HRESULT STDMETHODCALLTYPE GetVertexShaderDeclaration(DWORD Handle, void *pData, DWORD *pSizeOfData) override;
	virtual HRESULT STDMETHODCALLTYPE GetVertexShaderFunction(DWORD Handle, void *pData, DWORD *pSizeOfData) override;
	virtual HRESULT STDMETHODCALLTYPE SetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer8 *pStreamData, UINT Stride) override;
	virtual HRESULT STDMETHODCALLTYPE GetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer8 **ppStreamData, UINT *pStride) override;
	virtual HRESULT STDMETHODCALLTYPE SetIndices(IDirect3DIndexBuffer8 *pIndexData, UINT BaseVertexIndex) override;
	virtual HRESULT STDMETHODCALLTYPE GetIndices(IDirect3DIndexBuffer8 **ppIndexData, UINT *pBaseVertexIndex) override;
	virtual HRESULT STDMETHODCALLTYPE CreatePixelShader(const DWORD *pFunction, DWORD *pHandle) override;
	virtual HRESULT STDMETHODCALLTYPE SetPixelShader(DWORD Handle) override;
	virtual HRESULT STDMETHODCALLTYPE GetPixelShader(DWORD *pHandle) override;
	virtual HRESULT STDMETHODCALLTYPE DeletePixelShader(DWORD Handle) override;
	virtual HRESULT STDMETHODCALLTYPE SetPixelShaderConstant(DWORD Register, const void *pConstantData, DWORD ConstantCount) override;
	virtual HRESULT STDMETHODCALLTYPE GetPixelShaderConstant(DWORD Register, void *pConstantData, DWORD ConstantCount) override;
	virtual HRESULT STDMETHODCALLTYPE GetPixelShaderFunction(DWORD Handle, void *pData, DWORD *pSizeOfData) override;
	virtual HRESULT STDMETHODCALLTYPE DrawRectPatch(UINT Handle, const float *pNumSegs, const D3DRECTPATCH_INFO *pRectPatchInfo) override;
	virtual HRESULT STDMETHODCALLTYPE DrawTriPatch(UINT Handle, const float *pNumSegs, const D3DTRIPATCH_INFO *pTriPatchInfo) override;
	virtual HRESULT STDMETHODCALLTYPE DeletePatch(UINT Handle) override;

	AddressLookupTable *ProxyAddressLookupTable;
	static unsigned LiveCount; // WRAPPER

private:
	void ApplyClipPlanes();
	void ReleaseShadersAndStateBlocks();

	Direct3D8 *const D3D;
	IDirect3DDevice9 *const ProxyInterface;

	const BOOL ZBufferDiscarding = FALSE;
	bool IsPaletteSupported = false;
	bool IsMixedVertexProcessingDevice = false;
	bool IsRecordingState = false;

	DWORD CurrentZBufferBitCount = 0;
	DWORD CurrentZBiasRenderState = 0;
	INT   CurrentBaseVertexIndex = 0;
	DWORD LightsOnDeviceMask = 0; // light slots SetLight has filled on this device since create/Reset
	DWORD CurrentVertexShaderHandle = 0, CurrentPixelShaderHandle = 0;

	static constexpr size_t MAX_CLIP_PLANES = 6;
	float StoredClipPlanes[MAX_CLIP_PLANES][4] = {};
	DWORD ClipPlaneRenderState = 0;

	// Store shader handles and state block tokens so they can be destroyed later to mirror D3D8 behavior
	std::unordered_set<DWORD> PixelShaderHandles, VertexShaderHandles, StateBlockTokens;
	unsigned int VertexShaderAndDeclarationCount = 0;

	// Legacy GeForce drivers sampled a bound shadow map with an implicit perspective
	// divide; D3D9 needs D3DTTFF_PROJECTED forced on stages 0/1 while one is bound.
	void ApplyForcedShadowProjection();
	void RestoreGameTextureTransform();

	// Shadow stages 0-2 get a black border: clamping leaks light through walls, and
	// stage 2 (1-D attenuation, not projected) is the light's only other bound.
	void ApplyForcedShadowSampler();
	void RestoreGameShadowSampler();
	void DumpCurrentShadowShader();
	D3DMATRIX GameTexMatrix[SHADOW_ADDR_STAGES] = {};
	bool      GameTexMatrixSet[SHADOW_ADDR_STAGES] = {};

	// SC_SHADOW_PS: ps_2_0 receive shaders add the q <= 0 back-projection guard ps_1_1 lacks.
	bool  BeginCasterBSPDraw();
	void  EndCasterBSPDraw(bool Overridden);
	IDirect3DPixelShader9 *ShadowMapDumpPS = nullptr;
	void  DumpShadowCasterMapINTZ(int PassIndex);
	bool  LightsBlendApplied = false;
	DWORD SavedLightsEnable = 0, SavedLightsSrc = 0, SavedLightsDst = 0;
	bool  IsEditorHost = false;
	std::unordered_map<DWORD, std::string> PixelShaderSources;
	IDirect3DPixelShader9 *GetShadowOverridePS(unsigned char Kind);
	void ReevaluateShadowPS();
	void SyncShadowProjection(); // sole writer of the proxy's stage-0/1 TTFF
	bool BeginShadowDraw(DWORD &SavedBlend);
	void EndShadowDraw(bool BlendOverridden, DWORD SavedBlend);
	void LogShadowDrawState();
	void LogDrawSignatureCensus();

	// An empty sc_dump_frame.txt next to the exe dumps the next frame to sc_frame_dump.log.
	bool FrameDumpArmed = false;
	int  FrameDumpDrawCount = 0;
	std::unordered_set<DWORD> FrameDumpSeenVS;
	std::unordered_set<DWORD> FrameDumpSeenPS;
	void UpdateFrameDumpTrigger();
	void LogFrameDumpDraw(const char *Func, UINT PrimitiveType, UINT PrimCount);

	// sc_dump_specular.txt arms a one-frame JSON specular capture; read-only, no proxy objects.
	struct SpecCaptureDraw
	{
		const char *Func = "";
		D3DPRIMITIVETYPE PrimType = D3DPT_TRIANGLELIST;
		UINT PrimCount = 0;
		bool Indexed = false;
		UINT StartVertex = 0;
		UINT MinIndex = 0, NumVertices = 0, StartIndex = 0;
		INT  BaseVertexIndex = 0;
		const void *UPIndexData = nullptr;
		D3DFORMAT UPIndexFormat = D3DFMT_UNKNOWN;
		const void *UPVertexData = nullptr;
		UINT UPVertexStride = 0;
	};
	bool SpecCaptureArmed = false;
	int  SpecCaptureDrawIndex = 0;
	int  SpecCaptureRecordCount = 0;
	bool SpecCaptureFirst = true;
	std::unordered_set<uintptr_t> SpecCaptureDumpedTex;
	void UpdateSpecCaptureTrigger();
	void MaybeCaptureSpecularDraw(const SpecCaptureDraw &D);
	void WriteSpecCaptureTexture(std::ostream &J, DWORD Stage);
	void WriteSpecCaptureVertexSample(std::ostream &J, const SpecCaptureDraw &D, void *InfoPtr);

	// The beam VS emits projective texcoords and relied on the legacy implicit divide;
	// stage 2 samples the light's depth map (SC_BEAM_FIX, SC_BEAM_OCCL).
	IDirect3DPixelShader9 *GetBeamPS();

	void BeginBeamDraw(DWORD SavedTTFF[SHADOW_ADDR_STAGES], bool &TTFFOverridden, bool &PSOverridden);
	void EndBeamDraw(bool TTFFOverridden, const DWORD SavedTTFF[SHADOW_ADDR_STAGES], bool PSOverridden);

	// One shadow depth buffer is reused per light pass, so later passes stomp the beam's
	// occlusion data: every caster pass is snapshotted (INTZ) and matched to the beam.
	float LastSetViewMatrix[16] = {};
	// Matched by lamp world position: beam c2-c5 times the inverse receiver c2-c5.
	void CaptureBeamSnapshotINTZ(int PassIndex);
	void CaptureCasterPassViewMaybe();
	void MaybeCaptureBeamAnchor();

	// The Echelon-lit envmap pass binds a passthrough VS but was written for FF reflection
	// texgen, so the envmap smears; a replacement VS emulates the texgen (SC_SPECFIX).
	int   SpecFixMode = 1;                         // SC_SPECFIX: 0 off, 1 on, 2 coordinate viz
	float SpecFixScale = 0.456f;                   // flat D = c41 x this; fit of FF per-vertex D / c41, used only when the lit path can't run
	int   SpecFixFlip = 0;                         // SC_SPECFIX_FLIP: bit0 -x, bit1 -y
	int   SpecFixNormalSrc = 0;
	// Per-vertex D via an Engine.dll/D3DDrv.dll patch; a flat c41 was off by 0.75x..1.85x.
	bool  SpecFixLights = true;
	// SC_BSPSPEC_TEST: diagnostic brightness A/B on the FF BSP specular composite.
	int   BSPSpecTest = 0;
	// SC_BSPSPEC_FIX: per-vertex D on huge BSP polys interpolates to black, so D is
	// evaluated per pixel instead, as on Xbox.
	int   BSPSpecFix = 1;
	int   BSPSpecDbg = 0;
	int   BSPSpecRangeWin = 3;
	int   BSPSpecTexgen = 0;
	int   BSPSpecVariantMask = 6;                   // bit N = variant N; meshes (0) stay FF, which fades at a light's range where per-pixel cuts off
	IDirect3DVertexShader9 *BSPSpecVS = nullptr;
	IDirect3DVertexShader9 *BSPSpecVSNoColor = nullptr;
	IDirect3DPixelShader9  *BSPSpecPS = nullptr;    // variant 0: opaque (static meshes)
	IDirect3DPixelShader9  *BSPSpecPSAdd = nullptr; // variant 1: additive (BSP walls)
	// Variant 2, packed lightmapped BSP: D3DDrv never modulates its specular by the
	// lightmap, so it is replaced with sat(sat(2*base*lm) + sat(4*lm*E)).
	float BSPSpecLMScale = 1.0f;
	// SC_BSPSPEC_XBOX: Xbox BSP specular is an unlit base.a * E, lit surface or not.
	int   BSPSpecXbox = 1;
	// SC_SPECLIGHT: BSP specular follows light. Bit 0 weights the unlit composite by the lightmap,
	// bit 1 weights the Echelon-lit pass by the lit frame buffer.
	int   SpecLight = 3;
	float SpecLightK = 2.0f;
	float SpecLightGain = 2.0f;
	IDirect3DVertexShader9 *BSPSpecVS2 = nullptr;
	IDirect3DVertexShader9 *BSPSpecVS2NoColor = nullptr;
	IDirect3DPixelShader9  *BSPSpecPSLM = nullptr;
	IDirect3DVertexShader9 *GetBSPSpecVS(bool HasColor);
	IDirect3DPixelShader9  *GetBSPSpecPS(bool Additive);
	IDirect3DVertexShader9 *GetBSPSpecVS2(bool HasColor);
	IDirect3DPixelShader9  *GetBSPSpecPSLM();
	bool  UploadBSPSpecConstants();
	void  ResetSpecFixFailures();
	bool  CurrentVSIsSpecPass = false;
	IDirect3DVertexShader9 *SpecFixVS = nullptr;
	IDirect3DVertexShader9 *SpecFixVSNoColor = nullptr;
	IDirect3DVertexShader9 *GetSpecFixVS(bool HasColor);
	IDirect3DVertexShader9 *SpecFixVSLit = nullptr;
	IDirect3DVertexShader9 *SpecFixVSLitNoColor = nullptr;
	IDirect3DVertexShader9 *GetSpecFixVSLit(bool HasColor);
	IDirect3DPixelShader9 *SpecFixSpotPS = nullptr;
	IDirect3DPixelShader9 *GetSpecFixSpotPS();
	bool UploadSpecFixLightConstants();
	IDirect3DTexture9 *SpecFixDebugTex = nullptr;
	IDirect3DTexture9 *GetSpecFixDebugTex();
	struct SpecFixState
	{
		bool  VSOverridden = false, PSOverridden = false;
		bool  Stage0Forced = false, Stage1Forced = false, Stage2Forced = false;
		DWORD St0Op = 0, St0A1 = 0, St0A2 = 0;
		DWORD St1Op = 0, St1A1 = 0, St1A2 = 0, St1Res = 0;
		DWORD St1AOp = 0;
		DWORD St2Op = 0, St2A1 = 0, St2A2 = 0;
		DWORD St2AOp = 0, St2AA1 = 0;
		bool  Mip0Forced = false;
		DWORD SavedMip0 = 0;
		bool  VizTexForced = false;
		DWORD VizStage = 0;
		IDirect3DBaseTexture9 *SavedTex = nullptr;
		bool  VizBlendForced = false;
		DWORD SavedBlendEnable = 0;
		bool  BSPSpecOverridden = false;
		bool  SrcBlendForced = false, TFactorForced = false;
		DWORD SavedSrcBlend = 0, SavedTFactor = 0;
		bool  BSPSurface = false; // in: BSP facets are the only non-indexed TRIANGLEFAN draws
	};
	void BeginSpecFixDraw(SpecFixState &S);
	void EndSpecFixDraw(const SpecFixState &S);
	IDirect3DVertexShader9 *CreateEnvMapVS(std::string Source);

	// Mirror of render states the per-draw hooks read. Wrapper overrides must go through
	// SetRenderStateMirrored; resynced at create, Reset and game ApplyStateBlock.
	DWORD MirrorFogEnable = FALSE;
	DWORD MirrorFogColor = 0;
	DWORD MirrorAlphaBlendEnable = FALSE;
	DWORD MirrorSrcBlend = D3DBLEND_ONE;
	DWORD MirrorDestBlend = D3DBLEND_ZERO;
	DWORD MirrorZWriteEnable = TRUE;
	void SyncRenderStateMirror();
	void SetRenderStateMirrored(D3DRENDERSTATETYPE State, DWORD Value);

	// Wrapper-owned D3D9 objects pin the proxy device: count them in AddRef/Release and
	// purge them on the game's final Release, or every later CreateDevice is DEVICELOST.
	DWORD InternalDeviceRefs() const;
	void ReleaseInternalDeviceObjects();

	// No-op for the editor host and while EnhancedSC is silent (-1).
	void RefreshLiveVideoSettings();

	// Last FVF from SetVertexShader (0 = shader bound); only read in debug.cpp.
	DWORD CurrentFVF = 0;

};

class Direct3DSwapChain8 : public IDirect3DSwapChain8, public AddressLookupTableObject
{
	Direct3DSwapChain8(const Direct3DSwapChain8 &) = delete;
	Direct3DSwapChain8 &operator=(const Direct3DSwapChain8 &) = delete;

public:
	Direct3DSwapChain8(Direct3DDevice8 *device, IDirect3DSwapChain9 *ProxyInterface);
	~Direct3DSwapChain8();

	IDirect3DSwapChain9 *GetProxyInterface() const { return ProxyInterface; }

	virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppvObj) override;
	virtual ULONG STDMETHODCALLTYPE AddRef() override;
	virtual ULONG STDMETHODCALLTYPE Release() override;

	virtual HRESULT STDMETHODCALLTYPE Present(const RECT *pSourceRect, const RECT *pDestRect, HWND hDestWindowOverride, const RGNDATA *pDirtyRegion) override;
	virtual HRESULT STDMETHODCALLTYPE GetBackBuffer(UINT iBackBuffer, D3DBACKBUFFER_TYPE Type, IDirect3DSurface8 **ppBackBuffer) override;

private:
	Direct3DDevice8 *const Device;
	IDirect3DSwapChain9 *const ProxyInterface;
};

class Direct3DTexture8 : public IDirect3DTexture8, public AddressLookupTableObject
{
	Direct3DTexture8(const Direct3DTexture8 &) = delete;
	Direct3DTexture8 &operator=(const Direct3DTexture8 &) = delete;

public:
	Direct3DTexture8(Direct3DDevice8 *device, IDirect3DTexture9 *ProxyInterface);
	~Direct3DTexture8();

	IDirect3DTexture9 *GetProxyInterface() const { return ProxyInterface; }

	virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppvObj) override;
	virtual ULONG STDMETHODCALLTYPE AddRef() override;
	virtual ULONG STDMETHODCALLTYPE Release() override;

	virtual HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice8 **ppDevice) override;
	virtual HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID refguid, const void *pData, DWORD SizeOfData, DWORD Flags) override;
	virtual HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID refguid, void *pData, DWORD *pSizeOfData) override;
	virtual HRESULT STDMETHODCALLTYPE FreePrivateData(REFGUID refguid) override;
	virtual DWORD STDMETHODCALLTYPE SetPriority(DWORD PriorityNew) override;
	virtual DWORD STDMETHODCALLTYPE GetPriority() override;
	virtual void STDMETHODCALLTYPE PreLoad() override;
	virtual D3DRESOURCETYPE STDMETHODCALLTYPE GetType() override;

	virtual DWORD STDMETHODCALLTYPE SetLOD(DWORD LODNew) override;
	virtual DWORD STDMETHODCALLTYPE GetLOD() override;
	virtual DWORD STDMETHODCALLTYPE GetLevelCount() override;

	virtual HRESULT STDMETHODCALLTYPE GetLevelDesc(UINT Level, D3DSURFACE_DESC8 *pDesc) override;
	virtual HRESULT STDMETHODCALLTYPE GetSurfaceLevel(UINT Level, IDirect3DSurface8 **ppSurfaceLevel) override;
	virtual HRESULT STDMETHODCALLTYPE LockRect(UINT Level, D3DLOCKED_RECT *pLockedRect, const RECT *pRect, DWORD Flags) override;
	virtual HRESULT STDMETHODCALLTYPE UnlockRect(UINT Level) override;
	virtual HRESULT STDMETHODCALLTYPE AddDirtyRect(const RECT *pDirtyRect) override;

private:
	Direct3DDevice8 *const Device;
	IDirect3DTexture9 *const ProxyInterface;
};
class Direct3DCubeTexture8 : public IDirect3DCubeTexture8, public AddressLookupTableObject
{
	Direct3DCubeTexture8(const Direct3DCubeTexture8 &) = delete;
	Direct3DCubeTexture8 &operator=(const Direct3DCubeTexture8 &) = delete;

public:
	Direct3DCubeTexture8(Direct3DDevice8 *device, IDirect3DCubeTexture9 *ProxyInterface);
	~Direct3DCubeTexture8();

	IDirect3DCubeTexture9 *GetProxyInterface() const { return ProxyInterface; }

	virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppvObj) override;
	virtual ULONG STDMETHODCALLTYPE AddRef() override;
	virtual ULONG STDMETHODCALLTYPE Release() override;

	virtual HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice8 **ppDevice) override;
	virtual HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID refguid, const void *pData, DWORD SizeOfData, DWORD Flags) override;
	virtual HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID refguid, void *pData, DWORD *pSizeOfData) override;
	virtual HRESULT STDMETHODCALLTYPE FreePrivateData(REFGUID refguid) override;
	virtual DWORD STDMETHODCALLTYPE SetPriority(DWORD PriorityNew) override;
	virtual DWORD STDMETHODCALLTYPE GetPriority() override;
	virtual void STDMETHODCALLTYPE PreLoad() override;
	virtual D3DRESOURCETYPE STDMETHODCALLTYPE GetType() override;

	virtual DWORD STDMETHODCALLTYPE SetLOD(DWORD LODNew) override;
	virtual DWORD STDMETHODCALLTYPE GetLOD() override;
	virtual DWORD STDMETHODCALLTYPE GetLevelCount() override;

	virtual HRESULT STDMETHODCALLTYPE GetLevelDesc(UINT Level, D3DSURFACE_DESC8 *pDesc) override;
	virtual HRESULT STDMETHODCALLTYPE GetCubeMapSurface(D3DCUBEMAP_FACES FaceType, UINT Level, IDirect3DSurface8 **ppCubeMapSurface) override;
	virtual HRESULT STDMETHODCALLTYPE LockRect(D3DCUBEMAP_FACES FaceType, UINT Level, D3DLOCKED_RECT *pLockedRect, const RECT *pRect, DWORD Flags) override;
	virtual HRESULT STDMETHODCALLTYPE UnlockRect(D3DCUBEMAP_FACES FaceType, UINT Level) override;
	virtual HRESULT STDMETHODCALLTYPE AddDirtyRect(D3DCUBEMAP_FACES FaceType, const RECT *pDirtyRect) override;

private:
	Direct3DDevice8 *const Device;
	IDirect3DCubeTexture9 *const ProxyInterface;
};
class Direct3DVolumeTexture8 : public IDirect3DVolumeTexture8, public AddressLookupTableObject
{
	Direct3DVolumeTexture8(const Direct3DVolumeTexture8 &) = delete;
	Direct3DVolumeTexture8 &operator=(const Direct3DVolumeTexture8 &) = delete;

public:
	Direct3DVolumeTexture8(Direct3DDevice8 *device, IDirect3DVolumeTexture9 *ProxyInterface);
	~Direct3DVolumeTexture8();

	IDirect3DVolumeTexture9 *GetProxyInterface() const { return ProxyInterface; }

	virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppvObj) override;
	virtual ULONG STDMETHODCALLTYPE AddRef() override;
	virtual ULONG STDMETHODCALLTYPE Release() override;

	virtual HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice8 **ppDevice) override;
	virtual HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID refguid, const void *pData, DWORD SizeOfData, DWORD Flags) override;
	virtual HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID refguid, void *pData, DWORD *pSizeOfData) override;
	virtual HRESULT STDMETHODCALLTYPE FreePrivateData(REFGUID refguid) override;
	virtual DWORD STDMETHODCALLTYPE SetPriority(DWORD PriorityNew) override;
	virtual DWORD STDMETHODCALLTYPE GetPriority() override;
	virtual void STDMETHODCALLTYPE PreLoad() override;
	virtual D3DRESOURCETYPE STDMETHODCALLTYPE GetType() override;

	virtual DWORD STDMETHODCALLTYPE SetLOD(DWORD LODNew) override;
	virtual DWORD STDMETHODCALLTYPE GetLOD() override;
	virtual DWORD STDMETHODCALLTYPE GetLevelCount() override;

	virtual HRESULT STDMETHODCALLTYPE GetLevelDesc(UINT Level, D3DVOLUME_DESC8 *pDesc) override;
	virtual HRESULT STDMETHODCALLTYPE GetVolumeLevel(UINT Level, IDirect3DVolume8 **ppVolumeLevel) override;
	virtual HRESULT STDMETHODCALLTYPE LockBox(UINT Level, D3DLOCKED_BOX *pLockedVolume, const D3DBOX *pBox, DWORD Flags) override;
	virtual HRESULT STDMETHODCALLTYPE UnlockBox(UINT Level) override;
	virtual HRESULT STDMETHODCALLTYPE AddDirtyBox(const D3DBOX *pDirtyBox) override;

private:
	Direct3DDevice8 *const Device;
	IDirect3DVolumeTexture9 *const ProxyInterface;
};

class Direct3DSurface8 : public IDirect3DSurface8, public AddressLookupTableObject
{
	Direct3DSurface8(const Direct3DSurface8 &) = delete;
	Direct3DSurface8 &operator=(const Direct3DSurface8 &) = delete;

public:
	Direct3DSurface8(Direct3DDevice8 *device, IDirect3DSurface9 *ProxyInterface);
	~Direct3DSurface8();

	IDirect3DSurface9 *GetProxyInterface() const { return ProxyInterface; }

	virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppvObj) override;
	virtual ULONG STDMETHODCALLTYPE AddRef() override;
	virtual ULONG STDMETHODCALLTYPE Release() override;

	virtual HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice8 **ppDevice) override;
	virtual HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID refguid, const void *pData, DWORD SizeOfData, DWORD Flags) override;
	virtual HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID refguid, void *pData, DWORD *pSizeOfData) override;
	virtual HRESULT STDMETHODCALLTYPE FreePrivateData(REFGUID refguid) override;
	virtual HRESULT STDMETHODCALLTYPE GetContainer(REFIID riid, void **ppContainer) override;
	virtual HRESULT STDMETHODCALLTYPE GetDesc(D3DSURFACE_DESC8 *pDesc) override;
	virtual HRESULT STDMETHODCALLTYPE LockRect(D3DLOCKED_RECT *pLockedRect, const RECT *pRect, DWORD Flags) override;
	virtual HRESULT STDMETHODCALLTYPE UnlockRect() override;

private:
	Direct3DDevice8 *const Device;
	IDirect3DSurface9 *const ProxyInterface;
};

class Direct3DVolume8 : public IDirect3DVolume8, public AddressLookupTableObject
{
	Direct3DVolume8(const Direct3DVolume8 &) = delete;
	Direct3DVolume8 &operator=(const Direct3DVolume8 &) = delete;

public:
	Direct3DVolume8(Direct3DDevice8 *Device, IDirect3DVolume9 *ProxyInterface);
	~Direct3DVolume8();

	IDirect3DVolume9 *GetProxyInterface() const { return ProxyInterface; }

	virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppvObj) override;
	virtual ULONG STDMETHODCALLTYPE AddRef() override;
	virtual ULONG STDMETHODCALLTYPE Release() override;

	virtual HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice8 **ppDevice) override;
	virtual HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID refguid, const void *pData, DWORD SizeOfData, DWORD Flags) override;
	virtual HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID refguid, void *pData, DWORD *pSizeOfData) override;
	virtual HRESULT STDMETHODCALLTYPE FreePrivateData(REFGUID refguid) override;
	virtual HRESULT STDMETHODCALLTYPE GetContainer(REFIID riid, void **ppContainer) override;
	virtual HRESULT STDMETHODCALLTYPE GetDesc(D3DVOLUME_DESC8 *pDesc) override;
	virtual HRESULT STDMETHODCALLTYPE LockBox(D3DLOCKED_BOX *pLockedVolume, const D3DBOX *pBox, DWORD Flags) override;
	virtual HRESULT STDMETHODCALLTYPE UnlockBox() override;

private:
	Direct3DDevice8 *const Device;
	IDirect3DVolume9 *const ProxyInterface;
};

class Direct3DVertexBuffer8 : public IDirect3DVertexBuffer8, public AddressLookupTableObject
{
	Direct3DVertexBuffer8(const Direct3DVertexBuffer8 &) = delete;
	Direct3DVertexBuffer8 &operator=(const Direct3DVertexBuffer8 &) = delete;

public:
	Direct3DVertexBuffer8(Direct3DDevice8 *Device, IDirect3DVertexBuffer9 *ProxyInterface);
	~Direct3DVertexBuffer8();

	IDirect3DVertexBuffer9 *GetProxyInterface() const { return ProxyInterface; }

	virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppvObj) override;
	virtual ULONG STDMETHODCALLTYPE AddRef() override;
	virtual ULONG STDMETHODCALLTYPE Release() override;

	virtual HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice8 **ppDevice) override;
	virtual HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID refguid, const void *pData, DWORD SizeOfData, DWORD Flags) override;
	virtual HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID refguid, void *pData, DWORD *pSizeOfData) override;
	virtual HRESULT STDMETHODCALLTYPE FreePrivateData(REFGUID refguid) override;
	virtual DWORD STDMETHODCALLTYPE SetPriority(DWORD PriorityNew) override;
	virtual DWORD STDMETHODCALLTYPE GetPriority() override;
	virtual void STDMETHODCALLTYPE PreLoad() override;
	virtual D3DRESOURCETYPE STDMETHODCALLTYPE GetType() override;

	virtual HRESULT STDMETHODCALLTYPE Lock(UINT OffsetToLock, UINT SizeToLock, BYTE **ppbData, DWORD Flags) override;
	virtual HRESULT STDMETHODCALLTYPE Unlock() override;
	virtual HRESULT STDMETHODCALLTYPE GetDesc(D3DVERTEXBUFFER_DESC *pDesc) override;

private:
	Direct3DDevice8 *const Device;
	IDirect3DVertexBuffer9 *const ProxyInterface;
};

class Direct3DIndexBuffer8 : public IDirect3DIndexBuffer8, public AddressLookupTableObject
{
	Direct3DIndexBuffer8(const Direct3DIndexBuffer8 &) = delete;
	Direct3DIndexBuffer8 &operator=(const Direct3DIndexBuffer8 &) = delete;

public:
	Direct3DIndexBuffer8(Direct3DDevice8 *Device, IDirect3DIndexBuffer9 *ProxyInterface);
	~Direct3DIndexBuffer8();

	IDirect3DIndexBuffer9 *GetProxyInterface() const { return ProxyInterface; }

	virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppvObj) override;
	virtual ULONG STDMETHODCALLTYPE AddRef() override;
	virtual ULONG STDMETHODCALLTYPE Release() override;

	virtual HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice8 **ppDevice) override;
	virtual HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID refguid, const void *pData, DWORD SizeOfData, DWORD Flags) override;
	virtual HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID refguid, void *pData, DWORD *pSizeOfData) override;
	virtual HRESULT STDMETHODCALLTYPE FreePrivateData(REFGUID refguid) override;
	virtual DWORD STDMETHODCALLTYPE SetPriority(DWORD PriorityNew) override;
	virtual DWORD STDMETHODCALLTYPE GetPriority() override;
	virtual void STDMETHODCALLTYPE PreLoad() override;
	virtual D3DRESOURCETYPE STDMETHODCALLTYPE GetType() override;

	virtual HRESULT STDMETHODCALLTYPE Lock(UINT OffsetToLock, UINT SizeToLock, BYTE **ppbData, DWORD Flags) override;
	virtual HRESULT STDMETHODCALLTYPE Unlock() override;
	virtual HRESULT STDMETHODCALLTYPE GetDesc(D3DINDEXBUFFER_DESC *pDesc) override;

private:
	Direct3DDevice8 *const Device;
	IDirect3DIndexBuffer9 *const ProxyInterface;
};

#include <fstream>

#ifndef D3D8TO9NOLOG
extern std::ofstream LOG;
#endif
