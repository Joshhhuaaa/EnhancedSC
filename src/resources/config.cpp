#include "stdafx.h"
#include "common.hpp"
#include "config.hpp"
#include "logging.hpp"

#include <format>
#include <inipp/inipp.h>

namespace
{
    std::vector<Config::Setting*>& List()
    {
        static std::vector<Config::Setting*> list;
        return list;
    }

    bool Parse(std::string text, Config::Kind kind, float& out)
    {
        std::transform(text.begin(), text.end(), text.begin(), ::tolower);

        // UnrealScript writes bools as True/False
        if (kind == Config::Kind::Bool)
        {
            if (text == "true"  || text == "1") { out = 1.0f; return true; }
            if (text == "false" || text == "0") { out = 0.0f; return true; }
            return false;
        }

        return static_cast<bool>(std::istringstream(text) >> out);
    }

    std::string Format(float value, Config::Kind kind)
    {
        switch (kind)
        {
        case Config::Kind::Bool:  return value != 0.0f ? "True" : "False";
        case Config::Kind::Float: return std::format("{:.6f}", value);
        default:                  return std::to_string(static_cast<int32_t>(value));
        }
    }
}

Config::Setting::Setting(const char* section, const char* key, Kind kind, float value)
    : section(section), key(key), kind(kind), value(value)
{
    List().push_back(this);
}

void Config::Read()
{
    auto path = sExePath / "Enhanced.ini";
    spdlog::info("Config: {}", path.string());

    inipp::Ini<char> ini;
    {
        std::ifstream file(path);
        if (file)
            ini.parse(file);
        else
            spdlog::warn("Config: not found, writing defaults");
    }

    bool dirty = false;

    for (auto* setting : List())
    {
        auto& section = ini.sections[setting->section];
        auto  it = section.find(setting->key);

        if (it == section.end() || !Parse(it->second, setting->kind, setting->value))
        {
            section[setting->key] = Format(setting->value, setting->kind);
            dirty = true;
        }

        spdlog::info("[{}] {} = {}", setting->section, setting->key, Format(setting->value, setting->kind));
    }

    if (dirty)
    {
        std::ofstream file(path);
        if (file)
            ini.generate(file);
    }
}
