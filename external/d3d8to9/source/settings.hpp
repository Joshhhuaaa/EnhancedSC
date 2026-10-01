#pragma once

#include <string>

// Dev knobs from system\sc_wrapper.ini (env vars win); user config is EnhancedSC's Enhanced.ini.
namespace Settings
{
	const char *Get(const char *Name);
	std::string Path(const char *Filename);
	std::string LogPath();
	const char *WineHost();
}
