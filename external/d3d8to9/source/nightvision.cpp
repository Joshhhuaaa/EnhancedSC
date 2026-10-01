#include "nightvision.hpp"
#include "d3dx9.hpp"
#include "d3d8to9.hpp"
#include "settings.hpp"

#include <cstring>
#include <fstream>

namespace
{
	DWORD StockHandle = 0;
	IDirect3DPixelShader9 *GreenPS = nullptr;

	// The stock composite verbatim with def c5 replaced by the Essentials tint.
	const char GreenCompositeSource[] =
		"    ps_1_1\n"
		"    def c4, 0.3, 0.59, 0.11, 0\n"    // stock luminance weights
		"    def c5, 0.851, 1.0, 0.694, 0\n"  // SCE-exact green (stock: 0.9, 1.0, 0.9)
		"    tex t0\n"                        // scene copy
		"    tex t1\n"                        // animated grain
		"    tex t2\n"                        // glow buffer
		"    add r0, t0, t2\n"
		"    add r0, r0, r0\n"
		"    dp3 r0, r0, c4\n"
		"    mul r0, r0, c5\n"
		"    mul_x2 r0.rgb, r0, t1\n";

	void ReleaseTwin()
	{
		if (GreenPS != nullptr)
		{
			GreenPS->Release();
			GreenPS = nullptr;
		}
	}
}

// Matched on its two def constants; the tint is baked in, never set at runtime.
bool NightVision::IsCompositeShader(const DWORD *pFunction)
{
	if (pFunction == nullptr || *pFunction != 0xFFFF0101) // ps_1_1 only
		return false;

	size_t Len = 0;
	while (Len < 4096 && pFunction[Len] != 0x0000FFFF)
		++Len;
	if (Len == 4096)
		return false;
	++Len;

	// "def cN, x, y, z, w" == 0x00000051, dest 0xA00F000N, 4 float DWORDs.
	static const DWORD BltLum[6]  = { 0x51, 0xA00F0004, 0x3E99999A, 0x3F170A3D, 0x3DE147AE, 0 }; // 0.30/0.59/0.11
	static const DWORD BltTint[6] = { 0x51, 0xA00F0005, 0x3F666666, 0x3F800000, 0x3F666666, 0 }; // 0.90/1.00/0.90

	const auto Find = [&](const DWORD *Seq) -> bool {
		for (size_t i = 0; i + 6 <= Len; ++i)
			if (std::memcmp(pFunction + i, Seq, 6 * sizeof(DWORD)) == 0)
				return true;
		return false;
	};
	return Find(BltLum) && Find(BltTint);
}

// SetRes re-creation comes through here again, so release any previous twin.
void NightVision::OnCompositeCreated(IDirect3DDevice9 *Device, DWORD Handle)
{
	ReleaseTwin();
	StockHandle = Handle;

	ID3DXBuffer *Asm = nullptr;
	if (D3DXAssembleShader != nullptr &&
		SUCCEEDED(D3DXAssembleShader(GreenCompositeSource,
			static_cast<UINT>(std::strlen(GreenCompositeSource)),
			nullptr, nullptr, D3DXASM_FLAGS, &Asm, nullptr)))
	{
		Device->CreatePixelShader(static_cast<const DWORD *>(Asm->GetBufferPointer()), &GreenPS);
		Asm->Release();
	}

	static bool Logged = false;
	if (!Logged)
	{
		Logged = true;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << (GreenPS != nullptr
				? "SC_NVGREEN: NV composite detected, green twin ready (Essentials tint 0.851/1.0/0.694; gated on EchelonGameInfo.bEssentialsNightVision)\n"
				: "SC_NVGREEN ERROR: green twin assembly failed -- night vision stays stock\n");
	}
}

IDirect3DPixelShader9 *NightVision::OnBind(DWORD Handle, IDirect3DPixelShader9 *Stock)
{
	if (Handle != 0 && Handle == StockHandle && GreenPS != nullptr && SCNVGreenActive != 0)
		return GreenPS;
	return Stock;
}

void NightVision::OnShaderDeleted(DWORD Handle)
{
	if (Handle == StockHandle)
	{
		StockHandle = 0;
		ReleaseTwin();
	}
}

DWORD NightVision::InternalRefs()
{
	return GreenPS != nullptr ? 1 : 0;
}

void NightVision::Shutdown()
{
	ReleaseTwin();
}
