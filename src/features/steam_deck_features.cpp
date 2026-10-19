#include "stdafx.h"
#include "steam_deck_features.hpp"

#include "common.hpp"
#include "logging.hpp"
#include "script_bool_reader.hpp"

namespace
{
    constexpr const wchar_t* kPropSteamDeck = L"bSteamDeckMode";
}

void SteamDeckFeatures::Initialize()
{
    ScriptBoolReader::RegisterBool(kPropSteamDeck, false);
    spdlog::info("[SteamDeck] SteamOS / Proton {}", Util::IsSteamOS() ? "detected" : "not detected");
}

void SteamDeckFeatures::Tick()
{
    uint32_t mask = 0;
    if (auto* flags = static_cast<uint32_t*>(ScriptBoolReader::GetAddress(kPropSteamDeck, &mask)))
        *flags = Util::IsSteamOS() ? (*flags | mask) : (*flags & ~mask);
}
