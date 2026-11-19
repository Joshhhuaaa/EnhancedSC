#pragma once
#include "helper.hpp"


inline HWND MainHwnd = nullptr;

inline HMODULE baseModule = GetModuleHandle(NULL);

inline std::filesystem::path sExePath;
inline std::string sExeName;
inline bool bEditor = false;
inline bool bUCC = false;
inline std::string sGameVersion;
