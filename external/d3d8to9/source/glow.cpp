#include "settings.hpp"

#include <windows.h>
#include <cstring>
#include <fstream>

// SC_EGLOW_SELFLIT: the skeletal render lights the glow pass (GetMode()==10) like any other, so
// glow sections go black in unlit rooms; make that pass unlit as UStaticMesh::Render_Impl does.
#ifndef _M_IX86
// The hook writes x86 machine code into a code cave; 32-bit game only.
void ApplyEGlowSelfLitPatch()
{
	std::ofstream Log(Settings::LogPath(), std::ios::app);
	if (Log) Log << "SC_EGLOW_SELFLIT: unsupported on this architecture -- skipped\n";
}
#else
static bool EGlowPatchWrite(BYTE *P, const void *Repl, size_t Len)
{
	DWORD Old = 0;
	if (!VirtualProtect(P, Len, PAGE_EXECUTE_READWRITE, &Old))
		return false;
	std::memcpy(P, Repl, Len);
	VirtualProtect(P, Len, Old, &Old);
	FlushInstructionCache(GetCurrentProcess(), P, Len);
	return true;
}
void ApplyEGlowSelfLitPatch()
{
	static bool Attempted = false;
	if (Attempted)
		return;
	Attempted = true;

	std::ofstream Log(Settings::LogPath(), std::ios::app);
	const HMODULE Eng = GetModuleHandleA("Engine.dll");
	if (Eng == nullptr)
	{
		if (Log) Log << "SC_EGLOW_SELFLIT: Engine.dll not loaded -- patch skipped\n";
		return;
	}
	BYTE *const E = reinterpret_cast<BYTE *>(Eng);

	// Hook site: MOV ECX,[EBP+0xC]; MOV EDX,[ECX+4]; MOV EAX,[EDX+0x34]
	static const BYTE HookOrig[9] = { 0x8B, 0x4D, 0x0C, 0x8B, 0x51, 0x04, 0x8B, 0x42, 0x34 };
	bool Ok = (std::memcmp(E + 0x199CC9, HookOrig, sizeof(HookOrig)) == 0);
	for (int i = 0; i < 0x2E && Ok; ++i)      // cave must be untouched CC padding
		Ok = (E[0x19AD30 + i] == 0xCC);
	if (!Ok)
	{
		if (Log)
			Log << "SC_EGLOW_SELFLIT: byte verification FAILED (unexpected game build?) -- not applied\n";
		return;
	}

	static const BYTE Cave[0x2E] = {
		0x8B, 0x16,                                     // MOV  EDX,[ESI]      ; ESI = RenderInterface
		0x8B, 0xCE,                                     // MOV  ECX,ESI
		0xFF, 0x52, 0x7C,                               // CALL [EDX+0x7C]     ; RI->GetMode()
		0x83, 0xF8, 0x0A,                               // CMP  EAX,0x0A       ; glow-extraction pass?
		0x74, 0x0E,                                     // JZ   glow
		0x8B, 0x4D, 0x0C,                               // displaced originals
		0x8B, 0x51, 0x04,
		0x8B, 0x42, 0x34,
		0xE9, 0x88, 0xEF, 0xFF, 0xFF,                   // JMP  0x199CD2       ; resume normal path
		0x6A, 0x00, 0x6A, 0x00, 0x6A, 0x00, 0x6A, 0x00, // glow: PUSH 0 x4
		0x8B, 0x16,                                     // MOV  EDX,[ESI]
		0x8B, 0xCE,                                     // MOV  ECX,ESI
		0xFF, 0x52, 0x3C,                               // CALL [EDX+0x3C]     ; SetLightingState(0,0,0,0)
		0xE9, 0x9B, 0xF0, 0xFF, 0xFF,                   // JMP  0x199DF9       ; skip SetLight/SetAmbient
	};
	static const BYTE Hook[9] = { 0xE9, 0x62, 0x10, 0x00, 0x00, 0x90, 0x90, 0x90, 0x90 };

	// Cave first, hook last: never expose a jump into an unwritten cave.
	Ok = EGlowPatchWrite(E + 0x19AD30, Cave, sizeof(Cave)) &&
	     EGlowPatchWrite(E + 0x199CC9, Hook, sizeof(Hook));
	if (Log)
		Log << (Ok ? "SC_EGLOW_SELFLIT: skeletal glow-pass unlit patch applied (hook+cave)\n"
		           : "SC_EGLOW_SELFLIT: VirtualProtect/write FAILED mid-patch -- state inconsistent, report this\n");
}
#endif // _M_IX86
