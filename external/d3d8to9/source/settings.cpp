// std::getenv trips MSVC C4996; only short SC_* vars are read.
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

#include "settings.hpp"

#include <windows.h>
#include <cstdlib>
#include <fstream>
#include <unordered_map>

// Some launchers set the working directory outside system\, so anchor to the exe.
std::string Settings::Path(const char *Filename)
{
	char Buffer[MAX_PATH] = {};
	const DWORD Len = GetModuleFileNameA(nullptr, Buffer, MAX_PATH);
	std::string Path(Buffer, Len);
	const size_t Slash = Path.find_last_of("\\/");
	Path.resize(Slash == std::string::npos ? 0 : Slash + 1);
	Path += Filename;
	return Path;
}

// An empty path makes every log stream fail to open, so nothing is written.
std::string Settings::LogPath()
{
	static const bool Enabled = []
	{
		const char *Val = Get("SC_LOG");
		const bool On = Val != nullptr && Val[0] != '0';
		if (On)
			std::ofstream(Path("sc_wrapper.log"), std::ios::trunc); // one session per file
		return On;
	}();
	return Enabled ? Path("sc_wrapper.log") : std::string();
}

// Environment first so a one-off test needs no ini edit.
const char *Settings::Get(const char *Name)
{
	if (const char *Env = std::getenv(Name))
		return Env;

	static std::unordered_map<std::string, std::string> IniValues;
	static bool IniLoaded = false;
	if (!IniLoaded)
	{
		IniLoaded = true;
		std::ifstream Ini(Settings::Path("sc_wrapper.ini"));
		std::string Line;
		while (std::getline(Ini, Line))
		{
			const size_t Comment = Line.find_first_of(";#");
			if (Comment != std::string::npos)
				Line.resize(Comment);
			const size_t Equals = Line.find('=');
			if (Equals == std::string::npos)
				continue;
			auto Trim = [](std::string S) {
				const size_t B = S.find_first_not_of(" \t\r\n");
				const size_t E = S.find_last_not_of(" \t\r\n");
				return B == std::string::npos ? std::string() : S.substr(B, E - B + 1);
			};
			const std::string Key = Trim(Line.substr(0, Equals));
			const std::string Value = Trim(Line.substr(Equals + 1));
			if (!Key.empty())
				IniValues[Key] = Value;
		}
	}

	const auto It = IniValues.find(Name);
	return It != IniValues.end() ? It->second.c_str() : nullptr;
}

// Keyed on the host: neither DXVK nor wined3d does the native drivers' implicit D24S8 compare.
const char *Settings::WineHost()
{
	static const char *Version = []() -> const char * {
		const HMODULE NtDll = GetModuleHandleA("ntdll.dll");
		if (NtDll == nullptr)
			return nullptr;
		const auto WineGetVersion = reinterpret_cast<const char *(CDECL *)()>(
			GetProcAddress(NtDll, "wine_get_version"));
		return WineGetVersion != nullptr ? WineGetVersion() : nullptr;
	}();
	return Version;
}
