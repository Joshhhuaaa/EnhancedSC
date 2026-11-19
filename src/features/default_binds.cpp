#include "stdafx.h"

#include "default_binds.hpp"

#include <cstring>
#include <string_view>

#include "common.hpp"
#include "logging.hpp"
#include "version.h"

namespace
{
    constexpr int Version(int major, int minor, int patch)
    {
        return major * 10000 + minor * 100 + patch;
    }

    struct DefaultBind
    {
        int         version; // release that introduced it; 0 = shipped before the boot marker stored a version
        const char* key;
        const char* action;
    };

    // Applied only when introduced after the last booted release, so a default the player clears stays cleared
    constexpr DefaultBind kDefaultBinds[] =
    {
        { 0,                 "MiddleMouse", "ZoomToggle" },
        { 0,                 "V",           "Whistle" },
        { 0,                 "F1",          "ToggleHUD" },
        { 0,                 "4",           "PreviousGadget" },
        { 0,                 "5",           "NextGadget" },
        { 0,                 "Tab",         "PlayerStats" },
        { Version(1, 4, 2),  "Home",        "Achievements" },
    };

    // Resolution creates the marker on first boot; its contents are the last booted APP_STRING.
    // -1 = never booted, 0 = booted by a release that left the marker empty
    int ReadBootedVersion(const std::filesystem::path& marker)
    {
        std::ifstream file(marker);
        if (!file)
            return -1;
        int major = 0, minor = 0, patch = 0;
        char dot1 = 0, dot2 = 0;
        if (file >> major >> dot1 >> minor >> dot2 >> patch && dot1 == '.' && dot2 == '.')
            return Version(major, minor, patch);
        return 0;
    }

    bool IEquals(std::string_view a, std::string_view b)
    {
        return a.size() == b.size() && _strnicmp(a.data(), b.data(), a.size()) == 0;
    }

    // Script rebinds the joystick keys for each controller scheme, so those don't count as the player's bind
    bool IsJoyKey(std::string_view key)
    {
        return (key.size() >= 3 && _strnicmp(key.data(), "Joy", 3) == 0) ||
               (key.size() >= 6 && _strnicmp(key.data(), "Analog", 6) == 0);
    }

    bool ApplyDefaultBinds(std::vector<std::string>& lines, int bootedVersion)
    {
        constexpr size_t npos = std::string::npos;
        size_t inputBegin = npos;
        size_t inputEnd = lines.size();
        bool inInput = false;
        for (size_t i = 0; i < lines.size(); i++)
        {
            if (lines[i].empty() || lines[i][0] != '[')
                continue;
            if (inInput)
            {
                inputEnd = i;
                break;
            }
            if (lines[i] == "[Engine.Input]")
            {
                inputBegin = i + 1;
                inInput = true;
            }
        }
        if (inputBegin == npos)
            return false;

        while (inputEnd > inputBegin && lines[inputEnd - 1].empty())
            inputEnd--;

        bool modified = false;
        for (const DefaultBind& b : kDefaultBinds)
        {
            if (b.version <= bootedVersion)
                continue;

            bool bound = false;
            size_t keyLine = npos;
            for (size_t i = inputBegin; i < inputEnd; i++)
            {
                const size_t eq = lines[i].find('=');
                if (eq == npos)
                    continue;
                const std::string_view key(lines[i].data(), eq);
                const std::string_view value(lines[i].data() + eq + 1, lines[i].size() - eq - 1);
                if (IEquals(value, b.action) && !IsJoyKey(key))
                    bound = true;
                if (IEquals(key, b.key))
                    keyLine = i; // the engine keeps the last duplicate, e.g. DefUser's "home=" after "Home="
            }
            if (bound)
                continue;

            if (keyLine == npos)
            {
                lines.insert(lines.begin() + inputEnd, std::string(b.key) + "=" + b.action);
                inputEnd++;
            }
            else
            {
                const std::string_view value(lines[keyLine].data() + lines[keyLine].find('=') + 1);
                if (!value.empty() && !IEquals(value, "None"))
                    continue;
                lines[keyLine] = lines[keyLine].substr(0, lines[keyLine].find('=') + 1) + b.action;
            }
            modified = true;
            spdlog::info("Default bind added: {}={}", b.key, b.action);
        }
        return modified;
    }
}

void DefaultBinds::Initialize()
{
    spdlog::info("Checking SplinterCellUser.ini binds...");
    std::filesystem::path SplinterCellUserIni = sExePath / "SplinterCellUser.ini";
    if (!std::filesystem::exists(SplinterCellUserIni))
    {
        spdlog::warn("SplinterCellUser.ini not found!");
        return;
    }
    std::ifstream iniFile(SplinterCellUserIni.string());
    if (!iniFile)
    {
        spdlog::error("Error opening ini file {}.", SplinterCellUserIni.string());
        return;
    }

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(iniFile, line))
    {
        lines.push_back(line);
    }
    iniFile.close();

    constexpr const char* Desired9 = R"(Aliases[9]=(Command="Button bDPadUp | PreviousGadget",Alias="DPadUp"))";
    constexpr const char* Desired10 = R"(Aliases[10]=(Command="Button bDPadDown | NextGadget",Alias="DPadDown"))";
    constexpr const char* Desired14 = R"(Aliases[14]=(Command="Button bScope | Scope",Alias="Scope"))";

    bool found9 = false;
    bool found10 = false;
    bool found14 = false;
    bool insideEngineInput = false;
    bool modified = false;
    size_t insertPos = lines.size(); // default to EOF if no section found

    for (size_t i = 0; i < lines.size(); i++)
    {
        std::string& current = lines[i];
        if (current == "[Engine.Input]")
        {
            insideEngineInput = true;
            insertPos = i + 1;
            continue;
        }

        if (insideEngineInput && !current.empty() && current[0] == '[')
        {
            insideEngineInput = false;
        }

        if (insideEngineInput)
        {
            if (current.find("Aliases[9]") == 0)
            {
                if (current != Desired9)
                {
                    current = Desired9;
                    modified = true;
                }
                found9 = true;
            }
            else if (current.find("Aliases[10]") == 0)
            {
                if (current != Desired10)
                {
                    current = Desired10;
                    modified = true;
                }
                found10 = true;
            }
            else if (current.find("Aliases[14]") == 0)
            {
                if (current != Desired14)
                {
                    current = Desired14;
                    modified = true;
                }
                found14 = true;
            }
        }
    }

    if (!found9 && insertPos < lines.size())
    {
        lines.insert(lines.begin() + insertPos, Desired9);
        insertPos++;
        modified = true;
    }
    if (!found10 && insertPos < lines.size())
    {
        lines.insert(lines.begin() + insertPos, Desired10);
        insertPos++;
        modified = true;
    }
    if (!found14 && insertPos < lines.size())
    {
        lines.insert(lines.begin() + insertPos, Desired14);
        insertPos++;
        modified = true;
    }

    const std::filesystem::path marker = sExePath / sFixPath / (APP_NAME "_first_boot.bin");
    const int bootedVersion = ReadBootedVersion(marker);
    if (ApplyDefaultBinds(lines, bootedVersion))
        modified = true;

    if (modified)
    {
        std::filesystem::path tmpPath = SplinterCellUserIni;
        tmpPath += ".tmp";

        if (std::filesystem::exists(tmpPath))
        {
            std::filesystem::remove(tmpPath);
        }

        std::ofstream outFile(tmpPath, std::ios::trunc);
        if (!outFile)
        {
            spdlog::error("Error writing tmp ini file {}.", tmpPath.string());
            return;
        }
        for (const auto& l : lines)
        {
            outFile << l << "\n";
        }

        outFile.close();

        try
        {
            std::filesystem::rename(tmpPath, SplinterCellUserIni);
        }
        catch (const std::filesystem::filesystem_error&)
        {
            std::filesystem::remove(tmpPath);
            return;
        }
        spdlog::info("Patched {}", SplinterCellUserIni.string());
    }
    else
    {
        spdlog::info("No changes needed - DPad keybinds and default binds already set.");
    }

    // Left to Resolution to create, so its first-boot check still fires
    if (bootedVersion != -1 && bootedVersion != Version(VERSION_MAJOR, VERSION_MINOR, VERSION_PATCH))
        std::ofstream(marker, std::ios::trunc) << APP_STRING;
}
