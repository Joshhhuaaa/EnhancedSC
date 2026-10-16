#include "stdafx.h"
#include "check_gamesave_folder.hpp"

#include "common.hpp"
#include "logging.hpp"
void CheckGamesaveFolderWritable::CheckStatus()
{
    const std::filesystem::path baseSave = sExePath.parent_path().parent_path() / "Save";
    spdlog::info("Verifying gamesave directory is writeable: {}", baseSave.string());

    const std::vector<std::filesystem::path> baseFolders = {
        baseSave,
        baseSave / "Profiles",
        baseSave / "Sam"
    };

    bool success = true;

    // Make sure all save folders exist
    for (const auto& dir : baseFolders)
    {
        try
        {
            if (!std::filesystem::exists(dir))
            {
                spdlog::info("Directory '{}' does not exist. Creating...", dir.string());
                std::filesystem::create_directories(dir);
            }
        }
        catch (const std::exception& ex)
        {
            spdlog::error("Failed to create folder '{}': {}", dir.string(), ex.what());
            success = false;
        }
    }

    if (!success)
    {
        return;
    }

    // Make sure all save folders are writable.
    try
    {
        for (const auto& entry : std::filesystem::recursive_directory_iterator(baseSave))
        {
            if (!entry.is_directory())
            {
                continue;
            }

            const auto& dir = entry.path();
            const auto testFile = dir / "write_test.tmp";

            std::error_code ec;
            std::filesystem::remove(testFile, ec);
            if (ec)
            {
                spdlog::error("Failed to remove leftover test file from previous launch in '{}': {}. The folder is likely read-only, which breaks saving.", dir.string(), ec.message());
                success = false;
                continue;
            }

            std::ofstream ofs(testFile, std::ios::out | std::ios::trunc);
            if (!ofs.is_open())
            {
                spdlog::error("Cannot write to directory '{}'. The folder is likely read-only, which breaks saving.", dir.string());

                success = false;
                continue;
            }

            ofs << "test";
            ofs.close();

            std::filesystem::remove(testFile, ec);
            if (ec)
            {
                spdlog::error("Failed to remove temporary save test file in '{}': {}", dir.string(), ec.message());
                success = false;
                continue;
            }
        }
    }
    catch (const std::exception& ex)
    {
        spdlog::error("Exception while checking save folder writability: {}", ex.what());
        success = false;
    }

    if (!success)
    {
        return;
    }

    spdlog::info("All gamesave folders are writable. Checking individual save files for read-only attribute.");

    size_t readOnlyCount = 0;

    for (const auto& entry : std::filesystem::recursive_directory_iterator(baseSave))
    {
        if (!entry.is_regular_file())
        {
            continue;
        }

        const auto& filePath = entry.path();

        if (Util::IsFileReadOnly(filePath))
        {
            spdlog::warn("Detected read-only save file: {}", filePath.string());
            ++readOnlyCount;
        }
    }

    if (readOnlyCount > 0)
    {
        spdlog::warn("{} save file{} detected as read-only.", readOnlyCount, (readOnlyCount > 1 ? "s" : ""));
        spdlog::warn("Game saving may fail until these files are made writable.");
    }
    else
    {
        spdlog::info("All gamesave folders and files verified as writable.");
    }

}
