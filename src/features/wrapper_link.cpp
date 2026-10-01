#include "stdafx.h"
#include "wrapper_link.hpp"

#include "logging.hpp"

namespace
{
    enum class State { Unknown, Verified, Foreign };

    State         g_state  = State::Unknown;
    HMODULE       g_module = nullptr;
    SCWrapperInfo g_info   = {};

    bool g_loggedForeign = false;

    using SC_GetWrapperInfo_t = int(WINAPI*)(SCWrapperInfo*);
}

bool WrapperLink::Verify()
{
    if (g_state == State::Verified) return true;
    if (g_state == State::Foreign)  return false;

    const HMODULE d3d8 = GetModuleHandleA("d3d8.dll");
    if (d3d8 == nullptr)
        return false;

    const auto fn = reinterpret_cast<SC_GetWrapperInfo_t>(
        GetProcAddress(d3d8, "SC_GetWrapperInfo"));
    if (fn == nullptr)
    {
        // Foreign wrapper, or a pre-identity build of ours
        if (!g_loggedForeign)
        {
            g_loggedForeign = true;
            spdlog::warn("[WrapperLink] d3d8.dll loaded but no SC_GetWrapperInfo "
                         "- foreign or pre-identity wrapper; SC_* features disabled");
        }
        g_state = State::Foreign;
        return false;
    }

    SCWrapperInfo info = {};
    info.StructSize = sizeof(info);
    if (fn(&info) == 0 || info.Magic != SC_WRAPPER_MAGIC)
    {
        g_state = State::Foreign;
        spdlog::warn("[WrapperLink] SC_GetWrapperInfo bad/absent magic (0x{:08x}) "
                     "- not our wrapper", info.Magic);
        return false;
    }

    g_module = d3d8;
    g_info   = info;
    g_state  = State::Verified;

    spdlog::info("[WrapperLink] Verified '{}' abi={} (this ASI knows abi={}) "
                 "features=0x{:02x} build=0x{:08x}",
                 info.Name, info.AbiVersion, SC_WRAPPER_ABI_VERSION,
                 info.FeatureFlags, info.BuildDateHash);

    if (info.AbiVersion > SC_WRAPPER_ABI_VERSION)
        spdlog::info("[WrapperLink] wrapper ABI is newer than this ASI - using "
                     "the fields we know; newer capabilities ignored");

    return true;
}

bool WrapperLink::IsPresent()
{
    return Verify();
}

bool WrapperLink::HasFeature(unsigned int featureFlag)
{
    return Verify() && (g_info.FeatureFlags & featureFlag) != 0;
}

unsigned int WrapperLink::AbiVersion()   { return (g_state == State::Verified) ? g_info.AbiVersion  : 0u; }
unsigned int WrapperLink::FeatureFlags() { return (g_state == State::Verified) ? g_info.FeatureFlags : 0u; }
const char*  WrapperLink::Name()         { return (g_state == State::Verified) ? g_info.Name : ""; }

void* WrapperLink::GetProc(const char* exportName)
{
    if (!Verify() || exportName == nullptr)
        return nullptr;
    return reinterpret_cast<void*>(GetProcAddress(g_module, exportName));
}
