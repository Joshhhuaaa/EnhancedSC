#include "stdafx.h"
#include "ini_read_state.hpp"

#include "common.hpp"
#include "logging.hpp"

void CheckINIReadPermissions::CheckStatus()
{
    const std::filesystem::path& rootFolder = sExePath;
    spdlog::info("Checking .ini files for read-only status in directory: {}", rootFolder);

    size_t readOnlyCount = 0;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(rootFolder))
    {
        if (!entry.is_regular_file())
        {
            continue;
        }

        const auto& filePath = entry.path();

        if (_wcsicmp(filePath.extension().c_str(), L".ini") != 0)
        {
            continue;
        }

        if (Util::IsFileReadOnly(filePath))
        {
            // The GOG release ships these two read-only, any other file may have been locked on purpose
            const std::wstring fileName = filePath.filename().wstring();
            if ((_wcsicmp(fileName.c_str(), L"SplinterCellUser.ini") == 0 || _wcsicmp(fileName.c_str(), L"SplinterCellSettings.ini") == 0)
                && SetFileAttributesW(filePath.c_str(), GetFileAttributesW(filePath.c_str()) & ~FILE_ATTRIBUTE_READONLY))
            {
                spdlog::info("Made read-only .ini file writable: {}", filePath);
                continue;
            }

            spdlog::warn("Detected read-only .ini file: {}", filePath);
            ++readOnlyCount;
        }
    }

    if (readOnlyCount > 0)
    {
        spdlog::warn("{} .ini file{} detected as read-only.", readOnlyCount, (readOnlyCount > 1 ? "s" : ""));
        spdlog::warn("Settings menus may not function as intended until these files are made writable.");
    }
    else
    {
        spdlog::info("All .ini files checked succesfully.");
    }
}
