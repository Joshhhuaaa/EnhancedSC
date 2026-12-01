#include "d3d8to9.hpp"
#include "display.hpp"
#include "settings.hpp"

#include <cstdlib>
#include <cstring>
#include <fstream>

namespace Display
{
	HWND         RecheckHwnd = nullptr;
	unsigned int RecheckW = 0;
	unsigned int RecheckH = 0;
	int          RecheckFrames = 0;

	static long ReadSeededVSyncMode()
	{
		if (const char *Val = Settings::Get("SC_VSYNC"))
		{
			switch (Val[0])
			{
			case '0': case 'o': case 'O': return 0; // off
			case '2':                     return 2; // half-rate
			default:                      return 1; // on
			}
		}

		char Path[MAX_PATH] = {};
		const DWORD N = GetModuleFileNameA(nullptr, Path, MAX_PATH);
		if (N == 0 || N >= MAX_PATH)
			return -1;
		char *Slash = strrchr(Path, '\\');
		if (Slash == nullptr)
			return -1;
		lstrcpynA(Slash + 1, "Enhanced.ini", static_cast<int>(MAX_PATH - (Slash + 1 - Path)));

		if (GetFileAttributesA(Path) == INVALID_FILE_ATTRIBUTES)
			return -1;

		// bEnableVSync defaults on, so a never-saved key still means vsync.
		char Buf[16] = {};
		GetPrivateProfileStringA("Echelon.EchelonGameInfo", "bEnableVSync", "True",
			Buf, sizeof(Buf), Path);
		return (Buf[0] == 'F' || Buf[0] == 'f' || Buf[0] == '0') ? 0 : 1;
	}

	// GameInfo can be torn down by level travel between push and read. No C++ objects
	// here: SEH requires it.
	static int ReadLiveVSyncFromSource()
	{
		const uintptr_t Addr = SCVSyncSrcAddr;
		const unsigned long Mask = SCVSyncSrcMask;
		if (Addr == 0 || Mask == 0)
			return -1;
		__try
		{
			const unsigned long V = *reinterpret_cast<const volatile unsigned long *>(Addr);
			return (V & Mask) != 0 ? 1 : 0;
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			return -1;
		}
	}

	// Live memory first: Enhanced.ini is only flushed to disk at exit.
	// UnrealEd shares the game's Enhanced.ini but caps its own frame rate.
	long VSyncMode()
	{
		if (IsEditorHost())
			return 0;
		const int Live = ReadLiveVSyncFromSource();
		if (Live >= 0)
			return Live;
		if (SCVideoVSyncMode >= 0)
			return SCVideoVSyncMode;
		return ReadSeededVSyncMode();
	}

	static int ReadLiveDisplayModeFromSource()
	{
		const uintptr_t Addr = SCDisplayModeSrcAddr;
		if (Addr == 0)
			return -1;
		__try
		{
			const unsigned char V = *reinterpret_cast<const volatile unsigned char *>(Addr);
			return (V <= 2) ? static_cast<int>(V) : -1;
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			return -1;
		}
	}

	// Unreal stores the enum either as a tag or as a number.
	static long ReadSeededDisplayMode()
	{
		char Path[MAX_PATH] = {};
		const DWORD N = GetModuleFileNameA(nullptr, Path, MAX_PATH);
		if (N == 0 || N >= MAX_PATH)
			return -1;
		char *Slash = strrchr(Path, '\\');
		if (Slash == nullptr)
			return -1;
		lstrcpynA(Slash + 1, "Enhanced.ini", static_cast<int>(MAX_PATH - (Slash + 1 - Path)));
		if (GetFileAttributesA(Path) == INVALID_FILE_ATTRIBUTES)
			return -1;

		char Buf[32] = {};
		GetPrivateProfileStringA("Echelon.EchelonGameInfo", "DisplayMode", "",
			Buf, sizeof(Buf), Path);
		if (Buf[0] == '\0')
			return -1;
		if (Buf[0] >= '0' && Buf[0] <= '9')
		{
			const int V = std::atoi(Buf);
			return (V >= 0 && V <= 2) ? V : -1;
		}
		if (std::strstr(Buf, "Borderless") != nullptr) return 2;
		if (std::strstr(Buf, "Windowed")   != nullptr) return 1;
		if (std::strstr(Buf, "Fullscreen") != nullptr) return 0;
		return -1;
	}

	bool IsEditorHost()
	{
		static int Cached = -1;
		if (Cached < 0)
		{
			char ExePath[MAX_PATH] = {};
			GetModuleFileNameA(nullptr, ExePath, MAX_PATH);
			const char *Name = std::strrchr(ExePath, '\\');
			Name = Name ? Name + 1 : ExePath;
			char Lower[MAX_PATH] = {};
			size_t i = 0;
			for (; Name[i] != '\0' && i < MAX_PATH - 1; ++i)
				Lower[i] = (Name[i] >= 'A' && Name[i] <= 'Z') ? static_cast<char>(Name[i] - 'A' + 'a') : Name[i];
			Cached = (std::strstr(Lower, "unrealed") != nullptr) ? 1 : 0;
		}
		return Cached == 1;
	}

	// SC-UnrealEd's Play Map overrides Enhanced.ini for one launch, the ASI uses the same switches
	static long CommandLineDisplayMode()
	{
		static long Cached = -2;
		if (Cached == -2)
		{
			char Line[2048] = " ";
			lstrcpynA(Line + 1, GetCommandLineA(), sizeof(Line) - 2);
			lstrcatA(Line, " ");
			CharLowerA(Line);
			Cached = std::strstr(Line, " -fullscreen ") ? 0 :
			         std::strstr(Line, " -windowed ")   ? 1 :
			         std::strstr(Line, " -borderless ") ? 2 : -1;
		}
		return Cached;
	}

	// UnrealEd shares the game's Enhanced.ini; borderless would hijack its first viewport.
	long Mode()
	{
		if (IsEditorHost())
			return -1;
		const long Forced = CommandLineDisplayMode();
		if (Forced >= 0)
			return Forced;
		const int Live = ReadLiveDisplayModeFromSource();
		if (Live >= 0)
			return Live;
		return ReadSeededDisplayMode();
	}

	// Unlike D3D8, D3D9 honours PresentationInterval when windowed, so the wrapper owns vsync.
	void ApplyVSyncOverride(D3DPRESENT_PARAMETERS &PresentParams)
	{
		const long Mode = VSyncMode();
		if (Mode < 0)
			return;

		switch (Mode)
		{
		case 0:  PresentParams.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE; break; // vsync off
		case 1:  PresentParams.PresentationInterval = D3DPRESENT_INTERVAL_ONE;       break; // vsync on
		default:                                                                            // half-rate (>=2)
			// INTERVAL_TWO is fullscreen-only; a windowed device would fail Reset/CreateDevice.
			PresentParams.PresentationInterval =
				PresentParams.Windowed ? D3DPRESENT_INTERVAL_ONE : D3DPRESENT_INTERVAL_TWO;
			break;
		}
	}

	static bool GetBorderlessNativeSize(HWND hwnd, unsigned int &OutW, unsigned int &OutH)
	{
		HMONITOR Mon = (hwnd != nullptr)
			? MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY)
			: MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY);

		MONITORINFO MI = {};
		MI.cbSize = sizeof(MI);
		if (Mon == nullptr || !GetMonitorInfo(Mon, &MI))
			return false;

		OutW = static_cast<unsigned int>(MI.rcMonitor.right  - MI.rcMonitor.left);
		OutH = static_cast<unsigned int>(MI.rcMonitor.bottom - MI.rcMonitor.top);
		return (OutW != 0 && OutH != 0);
	}

	void ApplyBorderlessWindowFix(HWND hwnd, unsigned int BackBufferWidth, unsigned int BackBufferHeight)
	{
		if (hwnd == nullptr || Mode() != 2)
			return;
		if (BackBufferWidth == 0 || BackBufferHeight == 0)
			return;

		// Sub-native borderless (SetRes de-dupe swallowed a mode-only change): resizing would
		// desync D3DDrv's render state and null-deref.
		{
			unsigned int NativeW = 0, NativeH = 0;
			if (!GetBorderlessNativeSize(hwnd, NativeW, NativeH))
				return;
			if (BackBufferWidth != NativeW || BackBufferHeight != NativeH)
				return;
		}

		const LONG_PTR Current = GetWindowLongPtr(hwnd, GWL_STYLE);
		const LONG_PTR Desired =
			(Current & ~static_cast<LONG_PTR>(WS_CAPTION | WS_THICKFRAME | WS_BORDER | WS_DLGFRAME))
			| static_cast<LONG_PTR>(WS_POPUP);

		const bool StyleWasWrong = (Current != Desired);

		// Skip when already right so steady-state Resets never fight the mod's window.
		RECT ClientRect = {};
		const bool HaveClient = (GetClientRect(hwnd, &ClientRect) != 0);
		const bool SizeWasWrong =
			!HaveClient ||
			(ClientRect.right  - ClientRect.left) != static_cast<LONG>(BackBufferWidth) ||
			(ClientRect.bottom - ClientRect.top)  != static_cast<LONG>(BackBufferHeight);

		if (!StyleWasWrong && !SizeWasWrong)
			return;

		if (StyleWasWrong)
			SetWindowLongPtr(hwnd, GWL_STYLE, Desired);

		SetWindowPos(hwnd, HWND_TOP, 0, 0,
			static_cast<int>(BackBufferWidth),
			static_cast<int>(BackBufferHeight),
			SWP_FRAMECHANGED | SWP_NOACTIVATE | SWP_SHOWWINDOW);

		{
			std::ofstream Log(Settings::LogPath(), std::ios::app);
			if (Log)
				Log << "SC_Borderless: restyled window to borderless popup and sized to "
				    << BackBufferWidth << "x" << BackBufferHeight
				    << " (old style=0x" << std::hex << static_cast<unsigned long>(Current)
				    << " -> 0x" << static_cast<unsigned long>(Desired) << std::dec << ")\n";
		}
	}

	void ArmBorderlessRecheck(HWND Hwnd, unsigned int W, unsigned int H)
	{
		RecheckHwnd = Hwnd;
		RecheckW = W;
		RecheckH = H;
		RecheckFrames = 90;
	}

	void DisarmBorderlessRecheck()
	{
		RecheckFrames = 0;
	}

	void OnPresentRecheck()
	{
		if (RecheckFrames <= 0)
			return;

		--RecheckFrames;
		ApplyBorderlessWindowFix(RecheckHwnd, RecheckW, RecheckH);
	}
}
