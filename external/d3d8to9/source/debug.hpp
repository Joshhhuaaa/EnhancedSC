#pragma once

#include <windows.h>

// SC_SHADOW_DUMP is the wrapper's general debug master switch, despite the name.
namespace Debug
{
	bool DumpEnabled();
}
