#include "stdafx.h"
#include "common.hpp"
#include "logging.hpp"
#include "version.h"

#include <cstdlib>
#include <cstring>
#include <format>
#include <intrin.h>

#include <spdlog/details/os.h>
#include <spdlog/sinks/base_sink.h>
#ifdef SC_DEBUG
#include <spdlog/sinks/stdout_sinks.h>
#endif

namespace
{
    constexpr size_t MaxLogSize = 10 * 1024 * 1024;

    template<typename Mutex>
    class size_limited_sink : public spdlog::sinks::base_sink<Mutex>
    {
    public:
        size_limited_sink(const std::filesystem::path& filename, size_t maxSize)
            : _maxSize(maxSize)
        {
            // Binary: spdlog already emits \r\n, text mode would expand it to \r\r\n
            _file.open(filename, std::ios::out | std::ios::trunc | std::ios::binary);
            if (!_file.is_open())
                throw spdlog::spdlog_ex(fmt::format("Failed to open log file {}", filename));
        }

    protected:
        void sink_it_(const spdlog::details::log_msg& msg) override
        {
            if (_written >= _maxSize)
                return;

            spdlog::memory_buf_t formatted;
            this->formatter_->format(msg, formatted);
            _file.write(formatted.data(), formatted.size());
            _written += formatted.size();

            if (_written >= _maxSize)
                _file << "Log size limit reached, further output dropped." SPDLOG_EOL;
        }

        void flush_() override
        {
            _file.flush();
        }

    private:
        std::ofstream _file;
        size_t _maxSize;
        size_t _written = 0;
    };

    HMODULE AsiModule()
    {
        HMODULE module = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&AsiModule), &module);
        return module;
    }

    std::string Trim(std::string text)
    {
        auto first = text.find_first_not_of(' ');
        auto last = text.find_last_not_of(' ');
        return first == std::string::npos ? std::string() : text.substr(first, last - first + 1);
    }

    std::string RegString(HKEY key, const char* name)
    {
        char buffer[256]{};
        DWORD size = sizeof(buffer) - 1;

        if (RegQueryValueExA(key, name, nullptr, nullptr, reinterpret_cast<LPBYTE>(buffer), &size) != ERROR_SUCCESS)
            return {};

        return buffer;
    }

    std::string FileVersion(const std::filesystem::path& file)
    {
        DWORD ignored = 0;
        auto size = GetFileVersionInfoSizeW(file.c_str(), &ignored);
        if (!size)
            return {};

        std::vector<uint8_t> data(size);
        VS_FIXEDFILEINFO* fixed = nullptr;
        UINT length = 0;

        if (!GetFileVersionInfoW(file.c_str(), 0, size, data.data()) ||
            !VerQueryValueW(data.data(), L"\\", reinterpret_cast<void**>(&fixed), &length) || !fixed)
            return {};

        return std::format("{}.{}.{}.{}",
            HIWORD(fixed->dwFileVersionMS), LOWORD(fixed->dwFileVersionMS),
            HIWORD(fixed->dwFileVersionLS), LOWORD(fixed->dwFileVersionLS));
    }

    std::string OSVersion()
    {
        std::string name, display, build;
        DWORD ubr = 0;

        HKEY key = nullptr;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
                          0, KEY_READ | KEY_WOW64_64KEY, &key) == ERROR_SUCCESS)
        {
            name = RegString(key, "ProductName");
            display = RegString(key, "DisplayVersion");
            build = RegString(key, "CurrentBuildNumber");

            DWORD size = sizeof(ubr);
            RegQueryValueExA(key, "UBR", nullptr, nullptr, reinterpret_cast<LPBYTE>(&ubr), &size);
            RegCloseKey(key);
        }

        if (name.empty())
            return "unknown";

        // ProductName still reads "Windows 10" on 11, the build number is the only tell.
        if (std::atoi(build.c_str()) >= 22000)
        {
            auto ten = name.find("Windows 10");
            if (ten != std::string::npos)
                name.replace(ten, 10, "Windows 11");
        }

        if (!display.empty())
            name += " " + display;
        if (!build.empty())
            name += std::format(" (build {}.{})", build, ubr);

        return name;
    }

    // A compatibility mode lies to RtlGetVersion, which is why the build above comes from the registry
    void LogShimmedVersion()
    {
        RTL_OSVERSIONINFOW info{ sizeof(info) };
        auto rtlGetVersion = reinterpret_cast<LONG(WINAPI*)(PRTL_OSVERSIONINFOW)>(
            GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion"));

        if (!rtlGetVersion || rtlGetVersion(&info) != 0)
            return;

        HKEY key = nullptr;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
                          0, KEY_READ | KEY_WOW64_64KEY, &key) != ERROR_SUCCESS)
            return;

        auto real = std::atoi(RegString(key, "CurrentBuildNumber").c_str());
        RegCloseKey(key);

        if (real && info.dwBuildNumber != static_cast<DWORD>(real))
            spdlog::warn("OS: Compatibility mode is on, the game sees {}.{} build {}",
                info.dwMajorVersion, info.dwMinorVersion, info.dwBuildNumber);
    }

    std::string HostVersion()
    {
        auto ntdll = GetModuleHandleW(L"ntdll.dll");

        auto wineVersion = reinterpret_cast<const char*(__cdecl*)()>(GetProcAddress(ntdll, "wine_get_version"));
        if (!wineVersion)
            return {};

        auto host = std::format("Wine {}", wineVersion());

        auto wineHost = reinterpret_cast<void(__cdecl*)(const char**, const char**)>(
            GetProcAddress(ntdll, "wine_get_host_version"));

        const char* sysname = nullptr;
        const char* release = nullptr;

        if (wineHost)
        {
            wineHost(&sysname, &release);
            if (sysname && release)
                host += std::format(" on {} {}", sysname, release);
        }

        return host;
    }

    std::string CPUName()
    {
        int regs[4]{};
        __cpuid(regs, 0x80000000);

        if (static_cast<uint32_t>(regs[0]) < 0x80000004)
            return "unknown";

        char brand[49]{};
        for (int i = 0; i < 3; ++i)
        {
            __cpuid(regs, 0x80000002 + i);
            memcpy(brand + i * sizeof(regs), regs, sizeof(regs));
        }

        return Trim(brand);
    }

    void LogAdapters()
    {
        std::vector<std::string> seen;

        for (DWORD i = 0;; ++i)
        {
            DISPLAY_DEVICEA device{ sizeof(device) };
            if (!EnumDisplayDevicesA(nullptr, i, &device, 0))
                break;

            // Each monitor reports its adapter, so track every adapter seen to remove duplicates
            if (std::find(seen.begin(), seen.end(), device.DeviceString) != seen.end())
                continue;

            seen.emplace_back(device.DeviceString);
            spdlog::info("GPU {}: {}{}", seen.size(), device.DeviceString,
                (device.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE) ? " (primary)" : "");
        }

        if (seen.empty())
            spdlog::warn("GPU: EnumDisplayDevices returned nothing");
    }

    void LogOtherASIs(const std::filesystem::path& asiPath)
    {
        for (const wchar_t* folder : { L"", L"plugins", L"scripts", L"update" })
        {
            std::error_code ec;
            for (std::filesystem::recursive_directory_iterator it(sExePath / folder, ec), end; it != end; it.increment(ec))
            {
                if (!*folder || it.depth() > 0)
                    it.disable_recursion_pending();

                const auto& path = it->path();
                std::error_code entryError;
                if (_wcsicmp(path.extension().c_str(), L".asi") != 0 || !it->is_regular_file(entryError) ||
                    std::filesystem::equivalent(path, asiPath, entryError))
                    continue;

                const auto name = path.filename().wstring();
                const bool incompatible = name.find(L"WidescreenFix") != std::wstring::npos || name.find(L"FusionFix") != std::wstring::npos;
                spdlog::warn("Detected another .asi file: {}{}", path.lexically_proximate(sExePath),
                    incompatible ? ". This is not compatible with " APP_NAME " and may cause issues until it is removed." : "");
            }
        }
    }
}

void Logging::ShowConsole()
{
    if (g_Logging.bConsoleShown)
        return;

    g_Logging.bConsoleShown = true;
    AllocConsole();
    SetConsoleTitleW(L"" APP_NAME " Log");
    FILE* dummy;
    freopen_s(&dummy, "CONOUT$", "w", stdout);
}

void Logging::Initialize()
{
    wchar_t exePath[MAX_PATH]{};
    GetModuleFileNameW(baseModule, exePath, MAX_PATH);
    sExePath = exePath;
    sExeName = sExePath.filename().string();
    sExePath = sExePath.remove_filename();
    bEditor = _stricmp(sExeName.c_str(), "UnrealEd.exe") == 0;
    bUCC = _stricmp(sExeName.c_str(), "UCC.exe") == 0;

    auto asiModule = AsiModule();
    wchar_t asiFile[MAX_PATH]{};
    GetModuleFileNameW(asiModule, asiFile, MAX_PATH);
    std::filesystem::path asiPath = asiFile;
    // The editor and UCC share the plugins folder with the game, so each logs to its own file
    auto logPath = asiPath.parent_path() / (bEditor ? APP_NAME ".UnrealEd.log" : bUCC ? APP_NAME ".UCC.log" : APP_NAME ".log");

    try
    {
#ifdef SC_DEBUG
        // Replay the previous log before it is truncated, so the console has history
        ShowConsole();
        std::ifstream old(logPath, std::ios::binary);
        if (old)
            std::cout << old.rdbuf() << std::flush;
#endif

        std::vector<spdlog::sink_ptr> sinks{
            std::make_shared<size_limited_sink<std::mutex>>(logPath, MaxLogSize)
        };
#ifdef SC_DEBUG
        sinks.push_back(std::make_shared<spdlog::sinks::stdout_sink_mt>());
#endif

        auto logger = std::make_shared<spdlog::logger>(APP_NAME, sinks.begin(), sinks.end());
        spdlog::set_default_logger(logger);
        spdlog::set_pattern("[%H:%M:%S.%e] [%l] %v");
        spdlog::flush_on(spdlog::level::info);
    }
    catch (const spdlog::spdlog_ex& ex)
    {
        ShowConsole();
        std::cout << "Log initialisation failed: " << ex.what() << std::endl;
        return FreeLibraryAndExitThread(baseModule, 1);
    }

    SYSTEMTIME now{};
    GetLocalTime(&now);
    spdlog::info("Starting {} v{} at {:04}-{:02}-{:02} {:02}:{:02}:{:02}", APP_NAME, APP_STRING,
        now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond);

    Util::CheckForASIFiles(APP_NAME, true, true, nullptr); // Sets sFixPath, exits on duplicate installs

    spdlog::info("ASI: {} (base 0x{:08X})", asiPath.lexically_proximate(sExePath),
        reinterpret_cast<uintptr_t>(asiModule));
    LogOtherASIs(asiPath);

    auto game = FileVersion(sExePath / sExeName);
    spdlog::info("Game: {}{} built {} (base 0x{:08X})", sExeName, game.empty() ? std::string() : " " + game,
        Memory::GetModuleVersion(baseModule), reinterpret_cast<uintptr_t>(baseModule));

    spdlog::info("Path: {}", sExePath);
}

void Logging::LogSysInfo()
{
    BOOL wow64 = FALSE;
    IsWow64Process(GetCurrentProcess(), &wow64);

    auto host = HostVersion();
    spdlog::info("OS: {} {}{}", OSVersion(), wow64 ? "64-bit" : "32-bit",
        host.empty() ? std::string() : " - " + host);
    LogShimmedVersion();

    if (Util::IsSteamOS())
        spdlog::info("OS: Steam compatibility environment detected (Proton / Steam Deck)");

    SYSTEM_INFO system{};
    GetNativeSystemInfo(&system);
    spdlog::info("CPU: {} ({} threads)", CPUName(), system.dwNumberOfProcessors);

    MEMORYSTATUSEX memory{ sizeof(memory) };
    GlobalMemoryStatusEx(&memory);
    spdlog::info("RAM: {:.1f} GB", memory.ullTotalPhys / 1073741824.0);

    LogAdapters();
}
