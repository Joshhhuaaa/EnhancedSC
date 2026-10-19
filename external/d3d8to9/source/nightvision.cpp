#include "nightvision.hpp"
#include "d3dx9.hpp"
#include "d3d8to9.hpp"
#include "settings.hpp"

#include <cstring>
#include <fstream>
#include <string>

namespace
{
	DWORD StockHandle = 0;
	IDirect3DPixelShader9 *StockPS = nullptr;
	IDirect3DPixelShader9 *GreenPS = nullptr;

	// The stock composite with the doubling saturated: the Xbox and GeForce-era combiners clamp it to 1 before
	// the grain multiply, modern ps_1_x does not, so lit spots blow out flat white and lose their grain.
	const char CompositeHead[] =
		"    ps_1_1\n"
		"    def c4, 0.3, 0.59, 0.11, 0\n";   // stock luminance weights
	const char CompositeBody[] =
		"    tex t0\n"                        // scene copy
		"    tex t1\n"                        // animated grain
		"    tex t2\n"                        // glow buffer
		"    add r0, t0, t2\n"
		"    add_sat r0, r0, r0\n"
		"    dp3 r0, r0, c4\n"
		"    mul r0, r0, c5\n"
		"    mul_x2 r0.rgb, r0, t1\n";

	IDirect3DPixelShader9 *Assemble(IDirect3DDevice9 *Device, const char *Tint)
	{
		const std::string Source = std::string(CompositeHead) + "    def c5, " + Tint + ", 0\n" + CompositeBody;
		IDirect3DPixelShader9 *Shader = nullptr;
		ID3DXBuffer *Asm = nullptr;
		if (D3DXAssembleShader != nullptr &&
			SUCCEEDED(D3DXAssembleShader(Source.c_str(), static_cast<UINT>(Source.size()),
				nullptr, nullptr, D3DXASM_FLAGS, &Asm, nullptr)))
		{
			Device->CreatePixelShader(static_cast<const DWORD *>(Asm->GetBufferPointer()), &Shader);
			Asm->Release();
		}
		return Shader;
	}

	void ReleaseTwin()
	{
		for (IDirect3DPixelShader9 **Twin : { &StockPS, &GreenPS })
		{
			if (*Twin != nullptr)
			{
				(*Twin)->Release();
				*Twin = nullptr;
			}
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
	StockPS = Assemble(Device, "0.9, 1.0, 0.9");
	GreenPS = Assemble(Device, "0.851, 1.0, 0.694"); // SCE-exact green

	static bool Logged = false;
	if (!Logged)
	{
		Logged = true;
		std::ofstream Log(Settings::LogPath(), std::ios::app);
		if (Log)
			Log << (StockPS != nullptr && GreenPS != nullptr
				? "SC_NVGREEN: NV composite detected, clamped twins ready (stock tint, and Essentials tint 0.851/1.0/0.694 gated on EchelonGameInfo.bEssentialsNightVision)\n"
				: "SC_NVGREEN ERROR: twin assembly failed -- night vision stays stock\n");
	}
}

IDirect3DPixelShader9 *NightVision::OnBind(DWORD Handle, IDirect3DPixelShader9 *Stock)
{
	if (Handle == 0 || Handle != StockHandle)
		return Stock;
	IDirect3DPixelShader9 *Twin = SCNVGreenActive != 0 ? GreenPS : StockPS;
	return Twin != nullptr ? Twin : Stock;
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
	return (StockPS != nullptr) + (GreenPS != nullptr);
}

void NightVision::Shutdown()
{
	ReleaseTwin();
}
