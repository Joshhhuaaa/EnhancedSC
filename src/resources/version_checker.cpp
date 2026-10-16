#include "stdafx.h"
#include "common.hpp"
#include "version_checker.hpp"

#include "config.hpp"
#include "logging.hpp"

namespace
{
    Config::Value bCheckForUpdates{ "Echelon.EchelonGameInfo", "bCheckForUpdates", true };
}

void CheckForUpdates()
{
    if (!bCheckForUpdates)
    {
        spdlog::info("Mod update checking disabled via config.");
        return;
    }
    std::filesystem::path cacheFilePath = sExePath / "scripts" / (APP_NAME "_version_check.bin");
    LatestVersionChecker checker(cacheFilePath);
    checker.checkForUpdates();
}

LatestVersionChecker::LatestVersionChecker(const std::filesystem::path& cacheFile)
    : m_cacheFile(cacheFile)
{
}

#if !defined(APP_REPO_URL) && !defined(FALLBACK_REPO_URL)


bool LatestVersionChecker::checkForUpdates()
{
    spdlog::error("Update Checker called but no repository URLs are defined (APP_REPO_URL and FALLBACK_REPO_URL missing).");
    throw std::invalid_argument("Update Checker called but no repository URLs are defined (APP_REPO_URL and FALLBACK_REPO_URL missing).");
}

#else // At least one repo URL is defined

#include <iostream>
#include <fstream>
#include <regex>
#include <iomanip>
#include <sstream>
#include <windows.h>
#include <winhttp.h>

#pragma comment(lib, "winhttp.lib")

namespace
{
    // Prevent multiple dialogs per process lifetime
    static bool g_ShownUpdateContactError = false;

    static void ShowUpdateContactFailure(const std::vector<std::string>& providers)
    {
        if (g_ShownUpdateContactError)
        {
            return;
        }
        if (providers.empty())
        {
            return;
        }

        std::string joined;
        for (size_t i = 0; i < providers.size(); ++i)
        {
            joined += providers[i];
            if (i + 1 < providers.size())
            {
                joined += ", ";
            }
        }

        std::string msg =
            "Failed to contact " + joined +
            " while update checks are enabled.\n\n"
            "Is your firewall or network blocking the game from reaching the update provider?";

        MessageBoxA(nullptr, msg.c_str(), "EnhancedSC update checker", MB_OK | MB_ICONWARNING);
        g_ShownUpdateContactError = true;
    }
}

bool LatestVersionChecker::checkForUpdates()
{
    std::string cachedLatest;
    std::string warnedVersion;
    bool cacheIsFresh = false;
    bool didCheck = false;

    // Track which providers we attempted. If they all fail, pop a MessageBoxA.
    std::vector<std::string> attemptedProviders;

    if (!loadCache(cachedLatest, warnedVersion, cacheIsFresh))
    {
#if defined(APP_REPO_URL)
        {
            RepoInfo repoInfo = parseRepoUrl(APP_REPO_URL);
            spdlog::info("Version check: No cache found. Contacting {} API for latest version.", repoInfo.displayName);
            attemptedProviders.push_back(repoInfo.displayName);

            if (queryLatestVersion(repoInfo, cachedLatest))
            {
                didCheck = true;
            }
        }
#endif
#if defined(FALLBACK_REPO_URL)
    if (!didCheck)
    {
        RepoInfo repoInfo = parseRepoUrl(FALLBACK_REPO_URL);
        spdlog::warn("Version check: Primary API failed or missing. Trying fallback {}.", repoInfo.displayName);
        attemptedProviders.push_back(repoInfo.displayName);

        if (queryLatestVersion(repoInfo, cachedLatest))
        {
            didCheck = true;
        }
    }
#endif
    if (!didCheck)
    {
        spdlog::warn("Version check: Unable to contact Repo API. Skipping version check.");
        ShowUpdateContactFailure(attemptedProviders);
        return false;
    }

    saveCache(cachedLatest, "");
    }
    else if (!cacheIsFresh)
    {
#if defined(APP_REPO_URL)
        {
            RepoInfo primaryRepoInfo = parseRepoUrl(APP_REPO_URL);
            spdlog::info("Version check: Cache stale. Refreshing from {} API.", primaryRepoInfo.displayName);
            attemptedProviders.push_back(primaryRepoInfo.displayName);

            std::string latestFromApi;
            if (queryLatestVersion(primaryRepoInfo, latestFromApi))
            {
                cachedLatest = latestFromApi;
                saveCache(cachedLatest, warnedVersion);
                didCheck = true;
            }
        }
#endif

#if defined(FALLBACK_REPO_URL)
        if (!didCheck)
        {
            RepoInfo fallbackRepoInfo = parseRepoUrl(FALLBACK_REPO_URL);
            spdlog::warn("Version check: Primary API failed or missing on stale cache. Trying fallback {}.", fallbackRepoInfo.displayName);
            attemptedProviders.push_back(fallbackRepoInfo.displayName);

            std::string latestFromFallback;
            if (queryLatestVersion(fallbackRepoInfo, latestFromFallback))
            {
                cachedLatest = latestFromFallback;
                saveCache(cachedLatest, warnedVersion);
                didCheck = true;
            }
        }
    #endif

        if (!didCheck)
        {
            spdlog::warn("Version check: Unable to contact Repo API on stale cache. Skipping version check.");
            ShowUpdateContactFailure(attemptedProviders);
            return false;
        }
    }
    else
    {
        spdlog::info("Version check: Under {} hours since last update check. Skipping update check.", iCacheTTLHours);
    }

    const int cmp = Util::compareSemVer(APP_STRING, cachedLatest);

    if (cmp < 0)
    {
        spdlog::warn("Version check: {} {} is available (installed: {}).", APP_NAME, cachedLatest, APP_STRING);

        if (warnedVersion != cachedLatest)
        {
            if (bCheckForUpdates)
            {
                Logging::ShowConsole();
                std::cout << APP_NAME << " " << cachedLatest << " is available (installed: " << APP_STRING << ")." << std::endl;
            }
            saveCache(cachedLatest, cachedLatest);
            return true;
        }
        return false;
    }
    else if (cmp > 0)
    {
        spdlog::info("Version check: development build {} (latest release: {}).", APP_STRING, cachedLatest);
        return false;
    }

    spdlog::info("Version check: {} is up to date.", APP_STRING);
    return false;
}

bool LatestVersionChecker::loadCache(std::string& cachedLatest, std::string& warnedVersion, bool& cacheIsFresh)
{
    std::ifstream file(m_cacheFile);
    if (!file)
    {
        return false;
    }

    std::string versionLine;
    std::string timeLine;

    if (!std::getline(file, versionLine) || !std::getline(file, timeLine))
    {
        return false;
    }

    cachedLatest = versionLine;

    std::getline(file, warnedVersion);

    auto cachedTime = parseISO8601(timeLine);
    auto now = std::chrono::system_clock::now();
    auto age = std::chrono::duration_cast<std::chrono::hours>(now - cachedTime);
    cacheIsFresh = (age.count() <= iCacheTTLHours);

    return true;
}

void LatestVersionChecker::saveCache(const std::string& latestVersion, const std::string& warnedVersion)
{
    std::ofstream file(m_cacheFile);
    if (!file)
    {
        return;
    }

    file << latestVersion << "\n";
    file << currentTimeISO8601() << "\n";
    file << warnedVersion << "\n";
}

std::wstring LatestVersionChecker::buildUserAgent() const
{
    std::string ua = std::string(APP_NAME) + "/" + APP_STRING;
    return std::wstring(ua.begin(), ua.end());
}

LatestVersionChecker::RepoInfo LatestVersionChecker::parseRepoUrl(const std::string& url) const
{
    std::regex re(R"(https://([^/]+)/([^/]+)/([^/]+))");
    std::smatch m;

    if (!std::regex_match(url, m, re))
    {
        spdlog::error("Version check: Invalid repository URL format: {}", url);
        throw std::invalid_argument("Invalid repository URL: " + url);
    }

    std::string host = m[1];
    std::string owner = m[2];
    std::string repo = m[3];

    RepoInfo info;

    if (host == "github.com")
    {
        info.displayName = "GitHub.com";
        info.apiHost = L"api.github.com";
        info.apiPath = L"/repos/" + std::wstring(owner.begin(), owner.end()) +
            L"/" + std::wstring(repo.begin(), repo.end()) + L"/releases/latest";
    }
    else if (host == "codeberg.org")
    {
        info.displayName = "Codeberg.org";
        info.apiHost = L"codeberg.org";
        info.apiPath = L"/api/v1/repos/" + std::wstring(owner.begin(), owner.end()) +
            L"/" + std::wstring(repo.begin(), repo.end()) + L"/releases/latest";
    }
    else if (host == "gitlab.com")
    {
        info.displayName = "GitLab.com";
        info.apiHost = L"gitlab.com";
        info.apiPath = L"/api/v4/projects/" +
            std::wstring(owner.begin(), owner.end()) + L"%2F" +
            std::wstring(repo.begin(), repo.end()) + L"/releases";
    }
    else
    {
        spdlog::error("Version check: Unsupported host: {}", host);
        throw std::invalid_argument("Unsupported host: " + host);
    }

    return info;
}

bool LatestVersionChecker::queryLatestVersion(const RepoInfo& repoInfo, std::string& latestVersion)
{
    spdlog::info("Version check: Contacting {} API...", repoInfo.displayName);

    HINTERNET hSession = WinHttpOpen(
        buildUserAgent().c_str(),
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        nullptr,
        nullptr,
        0);

    if (!hSession)
    {
        spdlog::error("Version check: WinHttpOpen failed with error: {}", GetLastError());
        return false;
    }

    // Reasonable timeouts to avoid hangs on blocked networks
    WinHttpSetTimeouts(hSession,
        5000,  // resolve
        5000,  // connect
        5000,  // send
        5000); // receive

    HINTERNET hConnect = WinHttpConnect(
        hSession,
        repoInfo.apiHost.c_str(),
        INTERNET_DEFAULT_HTTPS_PORT,
        0);

    if (!hConnect)
    {
        spdlog::error("Version check: WinHttpConnect failed with error: {}", GetLastError());
        WinHttpCloseHandle(hSession);
        return false;
    }

    HINTERNET hRequest = WinHttpOpenRequest(
        hConnect,
        L"GET",
        repoInfo.apiPath.c_str(),
        nullptr,
        WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES,
        WINHTTP_FLAG_SECURE);

    if (!hRequest)
    {
        spdlog::error("Version check: WinHttpOpenRequest failed with error: {}", GetLastError());
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return false;
    }

    // User-Agent header
    std::wstring userAgentHeader = L"User-Agent: " + buildUserAgent();
    if (!WinHttpAddRequestHeaders(hRequest, userAgentHeader.c_str(), (DWORD)-1, WINHTTP_ADDREQ_FLAG_ADD))
    {
        spdlog::error("Version check: WinHttpAddRequestHeaders failed with error: {}", GetLastError());
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return false;
    }

    std::string response;

    if (WinHttpSendRequest(hRequest, nullptr, 0, nullptr, 0, 0, 0) &&
        WinHttpReceiveResponse(hRequest, nullptr))
    {
        // HTTP status
        DWORD statusCode = 0;
        DWORD size = sizeof(statusCode);
        if (WinHttpQueryHeaders(hRequest,
            WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            WINHTTP_HEADER_NAME_BY_INDEX,
            &statusCode, &size, WINHTTP_NO_HEADER_INDEX))
        {
            if (statusCode < 200 || statusCode >= 300)
            {
                spdlog::error("Version check: {} responded with HTTP {}", repoInfo.displayName, statusCode);
                WinHttpCloseHandle(hRequest);
                WinHttpCloseHandle(hConnect);
                WinHttpCloseHandle(hSession);
                return false;
            }
        }

        DWORD avail = 0;
        do
        {
            DWORD downloaded = 0;
            if (!WinHttpQueryDataAvailable(hRequest, &avail))
            {
                spdlog::error("Version check: WinHttpQueryDataAvailable failed with error: {}", GetLastError());
                break;
            }
            if (!avail)
            {
                break;
            }

            std::string buffer(avail, 0);
            if (!WinHttpReadData(hRequest, &buffer[0], avail, &downloaded))
            {
                spdlog::error("Version check: WinHttpReadData failed with error: {}", GetLastError());
                break;
            }
            response.append(buffer, 0, downloaded);
        } while (avail > 0);
    }
    else
    {
        spdlog::error("Version check: WinHttpSendRequest or WinHttpReceiveResponse failed with error: {}", GetLastError());
    }

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);

    if (response.empty())
    {
        return false;
    }

    // Try common patterns
    {
        std::smatch m;
        std::regex re(R"delim("tag_name"\s*:\s*"\s*v?([^"]+)")delim");
        if (std::regex_search(response, m, re) && m.size() > 1)
        {
            latestVersion = m[1];
            return true;
        }
    }
    {
        std::smatch m;
        std::regex reTag(R"delim("tag_name"\s*:\s*"\s*v?([^"]+)")delim");
        std::regex reName(R"delim("name"\s*:\s*"\s*v?(\d+\.\d+\.\d+)")delim");
        if (std::regex_search(response, m, reTag) && m.size() > 1)
        {
            latestVersion = m[1];
            return true;
        }
        if (std::regex_search(response, m, reName) && m.size() > 1)
        {
            latestVersion = m[1];
            return true;
        }
    }

    return false;
}

std::string LatestVersionChecker::currentTimeISO8601()
{
    auto now = std::chrono::system_clock::now();
    std::time_t now_c = std::chrono::system_clock::to_time_t(now);

    std::tm tmLocal {};
#if defined(_WIN32)
    localtime_s(&tmLocal, &now_c);
#else
    tmLocal = *std::localtime(&now_c);
#endif

    std::ostringstream ss;
    ss << std::put_time(&tmLocal, "%Y-%m-%dT%H:%M:%S");
    return ss.str();
}

std::chrono::system_clock::time_point LatestVersionChecker::parseISO8601(const std::string& timeStr)
{
    std::tm tm {};
    std::istringstream ss(timeStr);
    ss >> std::get_time(&tm, "%Y-%m-%dT%H:%M:%S");
    if (ss.fail())
    {
        // If parse fails, force a very old time to force refresh next run
        return std::chrono::system_clock::time_point {};
    }
    return std::chrono::system_clock::from_time_t(std::mktime(&tm));
}

#endif // Repo URL defined check
