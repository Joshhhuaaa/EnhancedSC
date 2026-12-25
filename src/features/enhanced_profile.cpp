#include "stdafx.h"
#include "enhanced_profile.hpp"

#include "common.hpp"
#include "custom_saves.hpp"
#include "helper.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"

namespace
{
    constexpr uintptr_t kEngineGhidraBase = 0x10300000u;
    constexpr uintptr_t kCurrentMapIdxRva = 0x105b7e78u - kEngineGhidraBase;

    // GGameMaps indices
    constexpr int kIdxPresidentialPalace = 24;
    constexpr int kIdxKolaCell           = 25;
    constexpr int kIdxVselka             = 27;

    constexpr unsigned kAActorLevelOffset    = 0x6c;
    constexpr unsigned kALevelInfoGameOffset = 0x4a8;

    constexpr unsigned kPlayerInfoOffset             = 0x3c8; // on AEPlayerController
    constexpr unsigned kPlayerInfoDifficultyOffset   = 0x2b8;
    constexpr unsigned kPlayerInfoMapCompletedOffset = 0x304;

    constexpr unsigned kUObjectNameOffset         = 0x20;
    constexpr unsigned kUObjectClassOffset        = 0x24;
    constexpr unsigned kUStructChildrenOffset     = 0x38;
    constexpr unsigned kUFieldNextOffset          = 0x30;
    constexpr unsigned kUPropertyOffsetField      = 0x44; // uint16_t
    constexpr unsigned kUBoolPropertyBitMaskField = 0x54; // uint32_t

    constexpr unsigned kUClassDefaultsData = 0x4a0; // UClass.Defaults.Data

    constexpr int kMissionCount     = 14;
    constexpr int kAchievementCount = 60;

    // Achievement death counters, reset on death
    constexpr int kAchIdxUrbanLegend   = 7;
    constexpr int kAchIdxSamaritan     = 40;
    constexpr int kAchIdxGhostsDontDie = 43;

    // Training fail counter, reset by script at the start of each Training run
    constexpr int kAchIdxPassingThrough = 35;

    struct BoolProp
    {
        const wchar_t* name;
        uint16_t       offset   = 0;
        uint32_t       bitmask  = 0;
        bool           resolved = false;
    };

    struct FloatArrayProp
    {
        const wchar_t* name;
        uint16_t       offset   = 0;
        bool           resolved = false;
    };

    struct ByteArrayProp
    {
        const wchar_t* name;
        uint16_t       offset   = 0;
        bool           resolved = false;
    };

    struct IntProp
    {
        const wchar_t* name;
        uint16_t       offset   = 0;
        bool           resolved = false;
    };

    BoolProp g_eliteMode       { L"bEliteMode" };
    BoolProp g_permadeathMode  { L"bPermadeathMode" };
    BoolProp g_easyDifficulty  { L"bEasyDifficulty" };
    BoolProp g_ppCompleted     { L"bPresidentialPalaceCompleted" };
    BoolProp g_kolaCompleted   { L"bKolaCellCompleted" };
    BoolProp g_vselkaCompleted { L"bVselkaCompleted" };

    // Script -> ASI requests, consumed on read
    BoolProp g_achievementDirty { L"bAchievementDirty" };
    BoolProp g_progressionReset { L"bProgressionResetRequested" };
    BoolProp g_modeChange       { L"bProfileModeChangeRequested" };

    // Sidecar -> script
    BoolProp g_resetPending    { L"bProgressionResetPending" };
    BoolProp g_mapResetReflect { L"bMapResetPending" };

    FloatArrayProp g_ghostRatingsProp   { L"MissionGhostRatings" };
    FloatArrayProp g_stealthRatingsProp { L"MissionStealthRatings" };
    FloatArrayProp g_bestTimesProp      { L"MissionBestTimes" };

    ByteArrayProp  g_achievementStatusProp   { L"AchievementStatus" };
    ByteArrayProp  g_achievementProgressProp { L"AchievementProgress" };

    IntProp g_stealthOperativeMaskProp  { L"StealthOperativeMask" };
    IntProp g_passiveAggressionMaskProp { L"PassiveAggressionMask" };
    IntProp g_immuneMaskProp            { L"ImmuneMask" };
    IntProp g_fiveSeveNMaskProp         { L"FiveSeveNMask" };
    IntProp g_runMissionMaskProp        { L"RunMissionMask" };

    const int* g_pCurrentMapIdx   = nullptr;
    void*      g_cachedGameInfo   = nullptr;
    void*      g_egameClass       = nullptr;
    void*      g_lastFloatWriteGI       = nullptr;
    void*      g_lastByteWriteGI        = nullptr;

    std::wstring g_activeName;

    void(__fastcall* g_FName_ctor)(int* /*out*/, void* /*edx*/,
                                   const wchar_t* /*Name*/, int /*FindType*/) = nullptr;

    bool IsValidPtr(const void* p)
    {
        const uintptr_t v = reinterpret_cast<uintptr_t>(p);
        return v >= 0x00010000u && v < 0x80000000u;
    }

    void EnsureFNameCtor()
    {
        if (g_FName_ctor != nullptr || g_GameDLLs.Core == nullptr)
            return;
        g_FName_ctor = reinterpret_cast<decltype(g_FName_ctor)>(GetProcAddress(
            g_GameDLLs.Core, "??0FName@@QAE@PBGW4EFindName@@@Z"));
    }

    void ResolveBoolProp(void* ownerObject, BoolProp& bp)
    {
        if (bp.resolved || !IsValidPtr(ownerObject))
            return;

        EnsureFNameCtor();
        if (g_FName_ctor == nullptr)
            return;

        int fnameIdx = 0;
        g_FName_ctor(&fnameIdx, nullptr, bp.name, 1 /* FNAME_Add */);
        if (fnameIdx == 0)
            return;

        void* uclass = *reinterpret_cast<void* const*>(
            reinterpret_cast<char*>(ownerObject) + kUObjectClassOffset);
        if (!IsValidPtr(uclass))
            return;
        g_egameClass = uclass; // for class-default writes

        void* child = *reinterpret_cast<void**>(
            reinterpret_cast<char*>(uclass) + kUStructChildrenOffset);

        int walked = 0;
        while (IsValidPtr(child) && walked < 4096)
        {
            const int childNameIdx = *reinterpret_cast<int*>(
                reinterpret_cast<char*>(child) + kUObjectNameOffset);
            if (childNameIdx == fnameIdx)
            {
                bp.offset   = *reinterpret_cast<uint16_t*>(
                    reinterpret_cast<char*>(child) + kUPropertyOffsetField);
                bp.bitmask  = *reinterpret_cast<uint32_t*>(
                    reinterpret_cast<char*>(child) + kUBoolPropertyBitMaskField);
                bp.resolved = true;
                spdlog::info("EnhancedProfile: resolved '{}' offset=0x{:x} bitmask=0x{:08x}",
                             Util::WideToUTF8(bp.name), bp.offset, bp.bitmask);
                return;
            }
            child = *reinterpret_cast<void**>(
                reinterpret_cast<char*>(child) + kUFieldNextOffset);
            ++walked;
        }

        spdlog::warn("EnhancedProfile: property '{}' not found on EchelonGameInfo class "
                     "(recompile the UnrealScript with the new var?)",
                     Util::WideToUTF8(bp.name));
    }

    void ResolveFloatProp(void* ownerObject, FloatArrayProp& fp)
    {
        if (fp.resolved || !IsValidPtr(ownerObject))
            return;

        EnsureFNameCtor();
        if (g_FName_ctor == nullptr)
            return;

        int fnameIdx = 0;
        g_FName_ctor(&fnameIdx, nullptr, fp.name, 1 /* FNAME_Add */);
        if (fnameIdx == 0)
            return;

        void* uclass = *reinterpret_cast<void* const*>(
            reinterpret_cast<char*>(ownerObject) + kUObjectClassOffset);
        if (!IsValidPtr(uclass))
            return;
        if (g_egameClass == nullptr)
            g_egameClass = uclass;

        void* child = *reinterpret_cast<void**>(
            reinterpret_cast<char*>(uclass) + kUStructChildrenOffset);

        int walked = 0;
        while (IsValidPtr(child) && walked < 4096)
        {
            const int childNameIdx = *reinterpret_cast<int*>(
                reinterpret_cast<char*>(child) + kUObjectNameOffset);
            if (childNameIdx == fnameIdx)
            {
                fp.offset   = *reinterpret_cast<uint16_t*>(
                    reinterpret_cast<char*>(child) + kUPropertyOffsetField);
                fp.resolved = true;
                spdlog::info("EnhancedProfile: resolved float[] '{}' offset=0x{:x}",
                             Util::WideToUTF8(fp.name), fp.offset);
                return;
            }
            child = *reinterpret_cast<void**>(
                reinterpret_cast<char*>(child) + kUFieldNextOffset);
            ++walked;
        }

        spdlog::warn("EnhancedProfile: float[] property '{}' not found on EchelonGameInfo "
                     "(recompile the UnrealScript with the new var?)",
                     Util::WideToUTF8(fp.name));
    }

    void ResolveByteArrayProp(void* ownerObject, ByteArrayProp& bp)
    {
        if (bp.resolved || !IsValidPtr(ownerObject))
            return;

        EnsureFNameCtor();
        if (g_FName_ctor == nullptr)
            return;

        int fnameIdx = 0;
        g_FName_ctor(&fnameIdx, nullptr, bp.name, 1 /* FNAME_Add */);
        if (fnameIdx == 0)
            return;

        void* uclass = *reinterpret_cast<void* const*>(
            reinterpret_cast<char*>(ownerObject) + kUObjectClassOffset);
        if (!IsValidPtr(uclass))
            return;
        if (g_egameClass == nullptr)
            g_egameClass = uclass;

        void* child = *reinterpret_cast<void**>(
            reinterpret_cast<char*>(uclass) + kUStructChildrenOffset);

        int walked = 0;
        while (IsValidPtr(child) && walked < 4096)
        {
            const int childNameIdx = *reinterpret_cast<int*>(
                reinterpret_cast<char*>(child) + kUObjectNameOffset);
            if (childNameIdx == fnameIdx)
            {
                bp.offset   = *reinterpret_cast<uint16_t*>(
                    reinterpret_cast<char*>(child) + kUPropertyOffsetField);
                bp.resolved = true;
                spdlog::info("EnhancedProfile: resolved byte[] '{}' offset=0x{:x}",
                             Util::WideToUTF8(bp.name), bp.offset);
                return;
            }
            child = *reinterpret_cast<void**>(
                reinterpret_cast<char*>(child) + kUFieldNextOffset);
            ++walked;
        }

        spdlog::warn("EnhancedProfile: byte[] property '{}' not found on EchelonGameInfo "
                     "(recompile the UnrealScript with the new var?)",
                     Util::WideToUTF8(bp.name));
    }

    void ResolveIntProp(void* ownerObject, IntProp& ip)
    {
        if (ip.resolved || !IsValidPtr(ownerObject))
            return;

        EnsureFNameCtor();
        if (g_FName_ctor == nullptr)
            return;

        int fnameIdx = 0;
        g_FName_ctor(&fnameIdx, nullptr, ip.name, 1 /* FNAME_Add */);
        if (fnameIdx == 0)
            return;

        void* uclass = *reinterpret_cast<void* const*>(
            reinterpret_cast<char*>(ownerObject) + kUObjectClassOffset);
        if (!IsValidPtr(uclass))
            return;
        if (g_egameClass == nullptr)
            g_egameClass = uclass;

        void* child = *reinterpret_cast<void**>(
            reinterpret_cast<char*>(uclass) + kUStructChildrenOffset);

        int walked = 0;
        while (IsValidPtr(child) && walked < 4096)
        {
            const int childNameIdx = *reinterpret_cast<int*>(
                reinterpret_cast<char*>(child) + kUObjectNameOffset);
            if (childNameIdx == fnameIdx)
            {
                ip.offset   = *reinterpret_cast<uint16_t*>(
                    reinterpret_cast<char*>(child) + kUPropertyOffsetField);
                ip.resolved = true;
                spdlog::info("EnhancedProfile: resolved int '{}' offset=0x{:x}",
                             Util::WideToUTF8(ip.name), ip.offset);
                return;
            }
            child = *reinterpret_cast<void**>(
                reinterpret_cast<char*>(child) + kUFieldNextOffset);
            ++walked;
        }

        spdlog::warn("EnhancedProfile: int property '{}' not found on EchelonGameInfo "
                     "(recompile the UnrealScript with the new var?)",
                     Util::WideToUTF8(ip.name));
    }

    bool ReadBool(void* obj, BoolProp& bp)
    {
        if (!bp.resolved)
            ResolveBoolProp(obj, bp);
        if (!bp.resolved || !IsValidPtr(obj))
            return false;
        const uint32_t dword = *reinterpret_cast<uint32_t*>(
            reinterpret_cast<char*>(obj) + bp.offset);
        return (dword & bp.bitmask) != 0;
    }

    void WriteBool(void* obj, BoolProp& bp, bool value)
    {
        if (!bp.resolved)
            ResolveBoolProp(obj, bp);
        if (!bp.resolved || !IsValidPtr(obj))
            return;
        uint32_t* dword = reinterpret_cast<uint32_t*>(
            reinterpret_cast<char*>(obj) + bp.offset);
        if (value)
            *dword |= bp.bitmask;
        else
            *dword &= ~bp.bitmask;
    }

    void ReadFloatArray(void* obj, FloatArrayProp& fp, float out[kMissionCount])
    {
        if (!fp.resolved)
            ResolveFloatProp(obj, fp);
        if (!fp.resolved || !IsValidPtr(obj))
        {
            std::memset(out, 0, kMissionCount * sizeof(float));
            return;
        }
        std::memcpy(out,
                    reinterpret_cast<char*>(obj) + fp.offset,
                    kMissionCount * sizeof(float));
    }

    void WriteFloatArray(void* obj, FloatArrayProp& fp, const float in[kMissionCount])
    {
        if (!fp.resolved)
            ResolveFloatProp(obj, fp);
        if (!fp.resolved || !IsValidPtr(obj))
            return;
        std::memcpy(reinterpret_cast<char*>(obj) + fp.offset,
                    in,
                    kMissionCount * sizeof(float));
    }

    void ReadByteArray(void* obj, ByteArrayProp& bp, uint8_t out[kAchievementCount])
    {
        if (!bp.resolved)
            ResolveByteArrayProp(obj, bp);
        if (!bp.resolved || !IsValidPtr(obj))
        {
            std::memset(out, 0, kAchievementCount);
            return;
        }
        std::memcpy(out, reinterpret_cast<char*>(obj) + bp.offset, kAchievementCount);
    }

    void WriteByteArray(void* obj, ByteArrayProp& bp, const uint8_t in[kAchievementCount])
    {
        if (!bp.resolved)
            ResolveByteArrayProp(obj, bp);
        if (!bp.resolved || !IsValidPtr(obj))
            return;
        std::memcpy(reinterpret_cast<char*>(obj) + bp.offset, in, kAchievementCount);
    }

    int32_t ReadInt(void* obj, IntProp& ip)
    {
        if (!ip.resolved)
            ResolveIntProp(obj, ip);
        if (!ip.resolved || !IsValidPtr(obj))
            return 0;
        return *reinterpret_cast<int32_t*>(reinterpret_cast<char*>(obj) + ip.offset);
    }

    void WriteInt(void* obj, IntProp& ip, int32_t value)
    {
        if (!ip.resolved)
            ResolveIntProp(obj, ip);
        if (!ip.resolved || !IsValidPtr(obj))
            return;
        *reinterpret_cast<int32_t*>(reinterpret_cast<char*>(obj) + ip.offset) = value;
    }

    void* GameInfoFromPC(void* pc)
    {
        if (!IsValidPtr(pc))
            return nullptr;
        void* level = *reinterpret_cast<void* const*>(
            reinterpret_cast<char*>(pc) + kAActorLevelOffset);
        if (!IsValidPtr(level))
            return nullptr;
        void* gi = *reinterpret_cast<void* const*>(
            reinterpret_cast<char*>(level) + kALevelInfoGameOffset);
        return IsValidPtr(gi) ? gi : nullptr;
    }
}

namespace
{
    constexpr uint8_t  kBlobMagic[4] = { 'E', 'S', 'C', 'p' };
    constexpr uint16_t kBlobVersion  = 1;
    constexpr size_t   kBlobSize     = 324;
    constexpr size_t   kBlobPayload  = 320; // everything but the CRC

    constexpr uint16_t kFlagPP         = 0x0001;
    constexpr uint16_t kFlagKola       = 0x0002;
    constexpr uint16_t kFlagElite      = 0x0004;
    constexpr uint16_t kFlagPermadeath = 0x0008;
    constexpr uint16_t kFlagVselka     = 0x0010;
    constexpr uint16_t kFlagEasy       = 0x0020;
    constexpr uint16_t kFlagResetPending = 0x0040; // profile owes a progression reset on next load
    constexpr uint16_t kFlagMapResetPending = 0x0080; // force MapCompleted=0 on load until a mission is beaten

    constexpr uint8_t kXorKey[8]  = { 0x5A, 0xC3, 0x91, 0x2E, 0x77, 0xB4, 0x08, 0xE1 };
    constexpr uint8_t kCrcSalt[8] = { 0x13, 0x37, 0xBE, 0xEF, 0xCA, 0xFE, 0x4D, 0xA9 };

    std::filesystem::path ProfileIniPath(const std::wstring& name)
    {
        const std::filesystem::path root = (sExePath / L"..").lexically_normal();
        return root / L"Save" / name / L"EnhancedConfig.ini";
    }

    uint32_t Crc32(const uint8_t* data, size_t len)
    {
        uint32_t crc = 0xFFFFFFFFu;
        for (size_t i = 0; i < len; ++i)
        {
            crc ^= data[i];
            for (int b = 0; b < 8; ++b)
            {
                const uint32_t mask = static_cast<uint32_t>(-static_cast<int32_t>(crc & 1u));
                crc = (crc >> 1) ^ (0xEDB88320u & mask);
            }
        }
        return ~crc;
    }

    std::string ProfileKeyUtf8(const std::wstring& name)
    {
        std::string s = Util::WideToUTF8(name);
        std::transform(s.begin(), s.end(), s.begin(),
                       [](unsigned char c) { return static_cast<char>(::tolower(c)); });
        return s;
    }

    uint32_t ComputeCrc(const std::wstring& name, const uint8_t* payload, size_t payloadLen)
    {
        const std::string key = ProfileKeyUtf8(name);
        std::vector<uint8_t> buf;
        buf.reserve(sizeof(kCrcSalt) + key.size() + payloadLen);
        buf.insert(buf.end(), kCrcSalt, kCrcSalt + sizeof(kCrcSalt));
        buf.insert(buf.end(), key.begin(), key.end());
        buf.insert(buf.end(), payload, payload + payloadLen);
        return Crc32(buf.data(), buf.size());
    }

    void Obfuscate(uint8_t* data, size_t len)
    {
        for (size_t i = 0; i < len; ++i)
            data[i] ^= static_cast<uint8_t>(kXorKey[i % sizeof(kXorKey)] ^ static_cast<uint8_t>(i));
    }

    struct ProfileFlags
    {
        bool pp         = false;
        bool kola       = false;
        bool vselka     = false;
        bool elite      = false;
        bool permadeath = false;
        bool easy       = false;

        bool resetPending = false;    // reset deferred to next load (death can't save)
        bool mapResetPending = false; // lock level select to mission 1 until one is beaten

        float ghostRatings[kMissionCount]   = {};
        float stealthRatings[kMissionCount] = {};
        float bestTimes[kMissionCount]      = {};

        uint8_t achievementStatus[kAchievementCount]   = {};
        uint8_t achievementProgress[kAchievementCount] = {};

        // bit i = mission i met the condition
        int32_t stealthOperativeMask  = 0;
        int32_t passiveAggressionMask = 0;
        int32_t immuneMask            = 0;
        int32_t fiveSeveNMask         = 0;
        int32_t runMissionMask        = 0; // cleared by a progression reset

        uint16_t PackFlags() const
        {
            uint16_t f = 0;
            if (pp)         f |= kFlagPP;
            if (kola)       f |= kFlagKola;
            if (vselka)     f |= kFlagVselka;
            if (elite)      f |= kFlagElite;
            if (permadeath) f |= kFlagPermadeath;
            if (easy)       f |= kFlagEasy;
            if (resetPending) f |= kFlagResetPending;
            if (mapResetPending) f |= kFlagMapResetPending;
            return f;
        }

        static void UnpackFlags(uint16_t f, ProfileFlags& out)
        {
            out.pp         = (f & kFlagPP)         != 0;
            out.kola       = (f & kFlagKola)        != 0;
            out.vselka     = (f & kFlagVselka)      != 0;
            out.elite      = (f & kFlagElite)       != 0;
            out.permadeath = (f & kFlagPermadeath)  != 0;
            out.easy       = (f & kFlagEasy)        != 0;
            out.resetPending = (f & kFlagResetPending) != 0;
            out.mapResetPending = (f & kFlagMapResetPending) != 0;
        }
    };

    bool LoadProfileData(const std::wstring& name, ProfileFlags& out)
    {
        out = ProfileFlags{};

        std::ifstream in(ProfileIniPath(name), std::ios::binary);
        if (!in)
            return false;

        std::vector<uint8_t> blob((std::istreambuf_iterator<char>(in)),
                                   std::istreambuf_iterator<char>());

        if (blob.size() != kBlobSize)
        {
            spdlog::warn("EnhancedProfile: '{}' unexpected blob size {} (expected {}); "
                         "starting clean.",
                         Util::WideToUTF8(name), blob.size(), kBlobSize);
            return false;
        }

        Obfuscate(blob.data(), blob.size());
        if (std::memcmp(blob.data(), kBlobMagic, sizeof(kBlobMagic)) != 0)
            return false;

        uint16_t version = 0, flags = 0;
        uint32_t storedCrc = 0;
        std::memcpy(&version,   blob.data() + 4,   sizeof(version));
        std::memcpy(&flags,     blob.data() + 6,   sizeof(flags));
        std::memcpy(&storedCrc, blob.data() + 320, sizeof(storedCrc));

        if (version != kBlobVersion)
        {
            spdlog::warn("EnhancedProfile: '{}' unknown blob version {}; starting clean.",
                         Util::WideToUTF8(name), version);
            return false;
        }

        if (ComputeCrc(name, blob.data(), kBlobPayload) != storedCrc)
        {
            spdlog::warn("EnhancedProfile: '{}' invalid/tampered EnhancedConfig.ini; "
                         "starting clean.",
                         Util::WideToUTF8(name));
            return false;
        }

        ProfileFlags::UnpackFlags(flags, out);
        std::memcpy(out.ghostRatings,        blob.data() + 12,  kMissionCount * sizeof(float));
        std::memcpy(out.stealthRatings,      blob.data() + 68,  kMissionCount * sizeof(float));
        std::memcpy(out.bestTimes,           blob.data() + 124, kMissionCount * sizeof(float));
        std::memcpy(out.achievementStatus,   blob.data() + 180, kAchievementCount);
        std::memcpy(out.achievementProgress, blob.data() + 240, kAchievementCount);
        std::memcpy(&out.stealthOperativeMask,  blob.data() + 300, sizeof(int32_t));
        std::memcpy(&out.passiveAggressionMask, blob.data() + 304, sizeof(int32_t));
        std::memcpy(&out.immuneMask,            blob.data() + 308, sizeof(int32_t));
        std::memcpy(&out.fiveSeveNMask,         blob.data() + 312, sizeof(int32_t));
        std::memcpy(&out.runMissionMask,        blob.data() + 316, sizeof(int32_t));

        spdlog::info("EnhancedProfile: loaded '{}' -> PP={} Kola={} Vselka={} "
                     "Elite={} Permadeath={} Easy={}",
                     Util::WideToUTF8(name),
                     out.pp, out.kola, out.vselka, out.elite, out.permadeath, out.easy);
        return true;
    }

    void SaveProfileData(const std::wstring& name, const ProfileFlags& f)
    {
        uint8_t blob[kBlobSize] = {};
        std::memcpy(blob, kBlobMagic, sizeof(kBlobMagic));
        std::memcpy(blob + 4, &kBlobVersion, sizeof(kBlobVersion));
        const uint16_t flags = f.PackFlags();
        std::memcpy(blob + 6,   &flags,               sizeof(flags));
        // [8..11] reserved
        std::memcpy(blob + 12,  f.ghostRatings,        kMissionCount * sizeof(float));
        std::memcpy(blob + 68,  f.stealthRatings,      kMissionCount * sizeof(float));
        std::memcpy(blob + 124, f.bestTimes,            kMissionCount * sizeof(float));
        std::memcpy(blob + 180, f.achievementStatus,   kAchievementCount);
        std::memcpy(blob + 240, f.achievementProgress, kAchievementCount);
        std::memcpy(blob + 300, &f.stealthOperativeMask,  sizeof(int32_t));
        std::memcpy(blob + 304, &f.passiveAggressionMask, sizeof(int32_t));
        std::memcpy(blob + 308, &f.immuneMask,            sizeof(int32_t));
        std::memcpy(blob + 312, &f.fiveSeveNMask,         sizeof(int32_t));
        std::memcpy(blob + 316, &f.runMissionMask,        sizeof(int32_t));
        const uint32_t crc = ComputeCrc(name, blob, kBlobPayload);
        std::memcpy(blob + 320, &crc, sizeof(crc));
        Obfuscate(blob, kBlobSize);

        const std::filesystem::path path = ProfileIniPath(name);
        std::error_code ec;
        std::filesystem::create_directories(path.parent_path(), ec);

        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        if (!out)
        {
            spdlog::error("EnhancedProfile: could not write '{}'", path);
            return;
        }
        out.write(reinterpret_cast<const char*>(blob), kBlobSize);
    }

    bool ProfileFileExists(const std::wstring& name)
    {
        std::error_code ec;
        return std::filesystem::exists(ProfileIniPath(name), ec);
    }

    // Keeps EnhancedConfig.ini: without it SaveProfile takes the new-profile path and wipes achievements.
    void DeleteProfileSaveFiles(const std::wstring& name)
    {
        std::error_code ec;
        const std::filesystem::path folder = ProfileIniPath(name).parent_path();
        if (!std::filesystem::is_directory(folder, ec))
            return;

        std::wstring wantExt = CustomSaves::kSaveExtension;
        std::transform(wantExt.begin(), wantExt.end(), wantExt.begin(), ::towlower);

        for (const auto& entry : std::filesystem::directory_iterator(folder, ec))
        {
            if (ec)
                break;
            if (!entry.is_regular_file(ec))
                continue;
            std::wstring ext = entry.path().extension().wstring();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
            if (ext != wantExt)
                continue;

            std::error_code rec;
            std::filesystem::remove(entry.path(), rec);
            if (!rec)
                spdlog::info("EnhancedProfile: reset deleted save '{}'",
                             Util::WideToUTF8(entry.path().filename().wstring()));
        }
    }

    ProfileFlags g_cache;
    bool         g_haveCache = false;
    uint32_t     g_cacheGeneration = 0;

    // The SAVEPROFILE command is create-only, so existing profiles call the export directly.
    void*    g_engineThis     = nullptr;
    FARPROC  g_saveProfileFn  = nullptr; // export thunk, so our hook still runs

    struct FStringRaw { wchar_t* Data; int Num; int Max; };

    void*(__thiscall* g_FStringCtor)(void*, const wchar_t*) = nullptr;

    bool CallEngineSaveProfile(const std::wstring& name)
    {
        if (g_engineThis == nullptr || g_saveProfileFn == nullptr || g_FStringCtor == nullptr)
            return false;

        // Built with Core's own ctor so the allocation matches the free below.
        FStringRaw fs{};
        g_FStringCtor(&fs, name.c_str());

        using SaveFn = int(__fastcall*)(void*, void*, wchar_t*, int, int);
        const int ret = reinterpret_cast<SaveFn>(g_saveProfileFn)(g_engineThis, nullptr, fs.Data, fs.Num, fs.Max);

        // The callee destroys the by-value FString; freeing it here would double-free.
        return ret != 0;
    }

    ProfileFlags ReadBoolsFromGameInfo(void* gi)
    {
        ProfileFlags f;
        f.pp         = ReadBool(gi, g_ppCompleted);
        f.kola       = ReadBool(gi, g_kolaCompleted);
        f.vselka     = ReadBool(gi, g_vselkaCompleted);
        f.elite      = ReadBool(gi, g_eliteMode);
        f.permadeath = ReadBool(gi, g_permadeathMode);
        f.easy       = ReadBool(gi, g_easyDifficulty);
        return f;
    }

    void WriteBoolsToGameInfo(void* gi, const ProfileFlags& f)
    {
        WriteBool(gi, g_ppCompleted,     f.pp);
        WriteBool(gi, g_kolaCompleted,   f.kola);
        WriteBool(gi, g_vselkaCompleted, f.vselka);
        WriteBool(gi, g_eliteMode,       f.elite);
        WriteBool(gi, g_permadeathMode,  f.permadeath);
        WriteBool(gi, g_easyDifficulty,  f.easy);
        WriteBool(gi, g_resetPending,    f.resetPending);
        WriteBool(gi, g_mapResetReflect, f.mapResetPending);
    }

    void ResetProgressionInCache(ProfileFlags& f)
    {
        f.pp     = false;
        f.kola   = false;
        f.vselka = false;

        f.achievementProgress[kAchIdxUrbanLegend]   = 0;
        f.achievementProgress[kAchIdxSamaritan]     = 0;
        f.achievementProgress[kAchIdxGhostsDontDie] = 0;
        f.runMissionMask = 0;

        f.resetPending = false;
    }

    // Class defaults reach new instances before InitGame/Login, which OnTick can't beat.
    void WriteClassDefaultBool(BoolProp& bp, bool value)
    {
        if (!bp.resolved || !IsValidPtr(g_egameClass))
            return;
        uint8_t* defaults = *reinterpret_cast<uint8_t* const*>(
            reinterpret_cast<char*>(g_egameClass) + kUClassDefaultsData);
        if (!IsValidPtr(defaults))
            return;
        uint32_t* dword = reinterpret_cast<uint32_t*>(defaults + bp.offset);
        if (value)
            *dword |= bp.bitmask;
        else
            *dword &= ~bp.bitmask;
    }

    void WriteClassDefaultFloatArray(FloatArrayProp& fp, const float in[kMissionCount])
    {
        if (!fp.resolved || !IsValidPtr(g_egameClass))
            return;
        uint8_t* defaults = *reinterpret_cast<uint8_t* const*>(
            reinterpret_cast<char*>(g_egameClass) + kUClassDefaultsData);
        if (!IsValidPtr(defaults))
            return;
        std::memcpy(defaults + fp.offset, in, kMissionCount * sizeof(float));
    }

    void WriteClassDefaultByteArray(ByteArrayProp& bp, const uint8_t in[kAchievementCount])
    {
        if (!bp.resolved || !IsValidPtr(g_egameClass))
            return;
        uint8_t* defaults = *reinterpret_cast<uint8_t* const*>(
            reinterpret_cast<char*>(g_egameClass) + kUClassDefaultsData);
        if (!IsValidPtr(defaults))
            return;
        std::memcpy(defaults + bp.offset, in, kAchievementCount);
    }

    void WriteClassDefaultInt(IntProp& ip, int32_t value)
    {
        if (!ip.resolved || !IsValidPtr(g_egameClass))
            return;
        uint8_t* defaults = *reinterpret_cast<uint8_t* const*>(
            reinterpret_cast<char*>(g_egameClass) + kUClassDefaultsData);
        if (!IsValidPtr(defaults))
            return;
        *reinterpret_cast<int32_t*>(defaults + ip.offset) = value;
    }

    void ApplyCacheToClassDefaults()
    {
        if (!g_haveCache)
            return;
        WriteClassDefaultBool(g_ppCompleted,     g_cache.pp);
        WriteClassDefaultBool(g_kolaCompleted,   g_cache.kola);
        WriteClassDefaultBool(g_vselkaCompleted, g_cache.vselka);
        WriteClassDefaultBool(g_eliteMode,       g_cache.elite);
        WriteClassDefaultBool(g_permadeathMode,  g_cache.permadeath);
        WriteClassDefaultBool(g_easyDifficulty,  g_cache.easy);
        WriteClassDefaultBool(g_resetPending,    g_cache.resetPending);
        WriteClassDefaultBool(g_mapResetReflect, g_cache.mapResetPending);
        WriteClassDefaultFloatArray(g_ghostRatingsProp,   g_cache.ghostRatings);
        WriteClassDefaultFloatArray(g_stealthRatingsProp, g_cache.stealthRatings);
        WriteClassDefaultFloatArray(g_bestTimesProp,      g_cache.bestTimes);
        WriteClassDefaultByteArray(g_achievementStatusProp,   g_cache.achievementStatus);
        WriteClassDefaultByteArray(g_achievementProgressProp, g_cache.achievementProgress);
        WriteClassDefaultInt(g_stealthOperativeMaskProp,  g_cache.stealthOperativeMask);
        WriteClassDefaultInt(g_passiveAggressionMaskProp, g_cache.passiveAggressionMask);
        WriteClassDefaultInt(g_immuneMaskProp,            g_cache.immuneMask);
        WriteClassDefaultInt(g_fiveSeveNMaskProp,         g_cache.fiveSeveNMask);
        WriteClassDefaultInt(g_runMissionMaskProp,        g_cache.runMissionMask);
    }

    // Per-slot best: higher ratings, lower times (0 = not recorded).
    void MergeFloatArraysFromCachedGI(ProfileFlags& dst)
    {
        if (!IsValidPtr(g_cachedGameInfo))
            return;
        __try
        {
            float newGhost[kMissionCount]   = {};
            float newStealth[kMissionCount] = {};
            float newTimes[kMissionCount]   = {};
            ReadFloatArray(g_cachedGameInfo, g_ghostRatingsProp,   newGhost);
            ReadFloatArray(g_cachedGameInfo, g_stealthRatingsProp, newStealth);
            ReadFloatArray(g_cachedGameInfo, g_bestTimesProp,      newTimes);

            for (int i = 0; i < kMissionCount; ++i)
            {
                if (newGhost[i]   > dst.ghostRatings[i])
                    dst.ghostRatings[i]   = newGhost[i];
                if (newStealth[i] > dst.stealthRatings[i])
                    dst.stealthRatings[i] = newStealth[i];
                if (newTimes[i] > 0.0f &&
                    (dst.bestTimes[i] == 0.0f || newTimes[i] < dst.bestTimes[i]))
                    dst.bestTimes[i] = newTimes[i];
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
    }

    void MergeAchievementsFromCachedGI(ProfileFlags& dst)
    {
        if (!IsValidPtr(g_cachedGameInfo))
        {
            spdlog::warn("EnhancedProfile: MergeAchievements - g_cachedGameInfo is null, skipping.");
            return;
        }
        __try
        {
            if (!g_achievementStatusProp.resolved || !g_achievementProgressProp.resolved)
            {
                spdlog::warn("EnhancedProfile: MergeAchievements - props not yet resolved "
                             "(Status={} Progress={}); attempting resolve now.",
                             g_achievementStatusProp.resolved,
                             g_achievementProgressProp.resolved);
            }

            uint8_t newStatus[kAchievementCount]   = {};
            uint8_t newProgress[kAchievementCount] = {};
            ReadByteArray(g_cachedGameInfo, g_achievementStatusProp,   newStatus);
            ReadByteArray(g_cachedGameInfo, g_achievementProgressProp, newProgress);

            // No std::string under __try (C2712)
            bool anyNonZero = false;
            for (int i = 0; i < kAchievementCount; ++i)
            {
                if (newStatus[i] != 0)
                {
                    spdlog::info("EnhancedProfile: MergeAchievements - gi=0x{:08x} "
                                 "status[{}] = {}",
                                 reinterpret_cast<uintptr_t>(g_cachedGameInfo),
                                 i, static_cast<int>(newStatus[i]));
                    anyNonZero = true;
                }
            }
            if (!anyNonZero)
                spdlog::info("EnhancedProfile: MergeAchievements - gi=0x{:08x} "
                             "all status slots are zero (UnrealScript hasn't written yet?)",
                             reinterpret_cast<uintptr_t>(g_cachedGameInfo));

            for (int i = 0; i < kAchievementCount; ++i)
            {
                dst.achievementStatus[i]   |= newStatus[i];
                if (newProgress[i] > dst.achievementProgress[i])
                    dst.achievementProgress[i] = newProgress[i];
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            spdlog::error("EnhancedProfile: MergeAchievements - SEH exception reading gi arrays.");
        }
    }

    void MergeMasksFromCachedGI(ProfileFlags& dst)
    {
        if (!IsValidPtr(g_cachedGameInfo))
            return;
        __try
        {
            dst.stealthOperativeMask  |= ReadInt(g_cachedGameInfo, g_stealthOperativeMaskProp);
            dst.passiveAggressionMask |= ReadInt(g_cachedGameInfo, g_passiveAggressionMaskProp);
            dst.immuneMask            |= ReadInt(g_cachedGameInfo, g_immuneMaskProp);
            dst.fiveSeveNMask         |= ReadInt(g_cachedGameInfo, g_fiveSeveNMaskProp);
            dst.runMissionMask        |= ReadInt(g_cachedGameInfo, g_runMissionMaskProp);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
}

namespace
{
    // Bools every frame; arrays once per instance, after which script owns them in-session.
    void SafeApplyCache(void* gi)
    {
        if (!IsValidPtr(gi) || !g_haveCache)
            return;
        __try
        {
            void* cls = *reinterpret_cast<void* const*>(
                reinterpret_cast<char*>(gi) + kUObjectClassOffset);
            if (g_egameClass != nullptr && cls != g_egameClass)
                return; // foreign or torn-down GameInfo

            WriteBoolsToGameInfo(gi, g_cache);

            if (gi != g_lastFloatWriteGI)
            {
                WriteFloatArray(gi, g_ghostRatingsProp,   g_cache.ghostRatings);
                WriteFloatArray(gi, g_stealthRatingsProp, g_cache.stealthRatings);
                WriteFloatArray(gi, g_bestTimesProp,      g_cache.bestTimes);
                g_lastFloatWriteGI = gi;
                spdlog::info("EnhancedProfile: wrote float arrays to new EchelonGameInfo 0x{:08x}",
                             reinterpret_cast<uintptr_t>(gi));
            }

            if (gi != g_lastByteWriteGI)
            {
                WriteByteArray(gi, g_achievementStatusProp,   g_cache.achievementStatus);
                WriteByteArray(gi, g_achievementProgressProp, g_cache.achievementProgress);
                WriteInt(gi, g_stealthOperativeMaskProp,  g_cache.stealthOperativeMask);
                WriteInt(gi, g_passiveAggressionMaskProp, g_cache.passiveAggressionMask);
                WriteInt(gi, g_immuneMaskProp,            g_cache.immuneMask);
                WriteInt(gi, g_fiveSeveNMaskProp,         g_cache.fiveSeveNMask);
                WriteInt(gi, g_runMissionMaskProp,        g_cache.runMissionMask);
                g_lastByteWriteGI = gi;
                spdlog::info("EnhancedProfile: seeded achievement arrays onto new EchelonGameInfo "
                             "0x{:08x} (StatusResolved={} ProgressResolved={})",
                             reinterpret_cast<uintptr_t>(gi),
                             g_achievementStatusProp.resolved,
                             g_achievementProgressProp.resolved);
            }

            ApplyCacheToClassDefaults();
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            // freed mid-write (map hop / quit)
        }
    }

    void* ReadPtr(void* p, unsigned off)
    {
        if (!IsValidPtr(p)) return nullptr;
        return *reinterpret_cast<void**>(reinterpret_cast<char*>(p) + off);
    }

    // engine -> local player -> PC
    void* PCFromEngine(void* engineThis)
    {
        void* v1 = ReadPtr(engineThis, 0x48);
        void* v2 = ReadPtr(v1, 0x30);
        void* v3 = ReadPtr(v2, 0x00);
        return ReadPtr(v3, 0x34);
    }

    // PC -> Level -> Game
    void* GameInfoFromEngine(void* engineThis)
    {
        void* level = ReadPtr(PCFromEngine(engineThis), kAActorLevelOffset);
        return ReadPtr(level, kALevelInfoGameOffset);
    }

    // Up to v1.4b the modes were stored as difficulty 2 (Elite), 3 (Hard Permadeath) and 4 (Elite Permadeath).
    // The profile keeps that value until its next native save, so this isn't limited to the first load.
    bool ConvertOldProfile(void* engineThis, bool firstLoad, ProfileFlags& f)
    {
        bool changed = false;
        __try
        {
            char* info = static_cast<char*>(ReadPtr(PCFromEngine(engineThis), kPlayerInfoOffset));
            if (!IsValidPtr(info))
                return false;

            int& difficulty = *reinterpret_cast<int*>(info + kPlayerInfoDifficultyOffset);
            if (difficulty >= 2 && difficulty <= 4)
            {
                const bool elite      = difficulty != 3;
                const bool permadeath = difficulty != 2;
                changed      = f.elite != elite || f.permadeath != permadeath;
                f.elite      = elite;
                f.permadeath = permadeath;
                difficulty   = 1;
            }

            // Only set to 10 by finishing Presidential Palace
            if (firstLoad && *reinterpret_cast<int*>(info + kPlayerInfoMapCompletedOffset) == 10)
            {
                f.pp    = true;
                changed = true;
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
        return changed;
    }

    void SafeApplyCacheFromEngine(void* engineThis)
    {
        if (!g_haveCache)
            return;
        __try
        {
            void* gi = GameInfoFromEngine(engineThis);
            if (!IsValidPtr(gi))
                return;
            void* cls = *reinterpret_cast<void* const*>(
                reinterpret_cast<char*>(gi) + kUObjectClassOffset);
            if (g_egameClass != nullptr && cls != g_egameClass)
                return;
            g_cachedGameInfo = gi;

            WriteBoolsToGameInfo(gi, g_cache);

            if (gi != g_lastFloatWriteGI)
            {
                WriteFloatArray(gi, g_ghostRatingsProp,   g_cache.ghostRatings);
                WriteFloatArray(gi, g_stealthRatingsProp, g_cache.stealthRatings);
                WriteFloatArray(gi, g_bestTimesProp,      g_cache.bestTimes);
                g_lastFloatWriteGI = gi;
            }

            if (gi != g_lastByteWriteGI)
            {
                WriteByteArray(gi, g_achievementStatusProp,   g_cache.achievementStatus);
                WriteByteArray(gi, g_achievementProgressProp, g_cache.achievementProgress);
                WriteInt(gi, g_stealthOperativeMaskProp,  g_cache.stealthOperativeMask);
                WriteInt(gi, g_passiveAggressionMaskProp, g_cache.passiveAggressionMask);
                WriteInt(gi, g_immuneMaskProp,            g_cache.immuneMask);
                WriteInt(gi, g_fiveSeveNMaskProp,         g_cache.fiveSeveNMask);
                WriteInt(gi, g_runMissionMaskProp,        g_cache.runMissionMask);
                g_lastByteWriteGI = gi;
            }

            ApplyCacheToClassDefaults();
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
    }

    bool SafeReadBoolsFromEngine(void* engineThis, ProfileFlags& out)
    {
        __try
        {
            void* gi = GameInfoFromEngine(engineThis);
            if (!IsValidPtr(gi))
                return false;
            void* cls = *reinterpret_cast<void* const*>(
                reinterpret_cast<char*>(gi) + kUObjectClassOffset);
            if (g_egameClass != nullptr && cls != g_egameClass)
                return false;
            g_cachedGameInfo = gi;
            const ProfileFlags bools = ReadBoolsFromGameInfo(gi);
            out.pp         = bools.pp;
            out.kola       = bools.kola;
            out.vselka     = bools.vselka;
            out.elite      = bools.elite;
            out.permadeath = bools.permadeath;
            out.easy       = bools.easy;
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return false;
        }
    }

    bool SafeReadAndClearFlag(void* engineThis, BoolProp& flag)
    {
        bool requested = false;
        __try
        {
            void* gi = GameInfoFromEngine(engineThis);
            if (!IsValidPtr(gi))
                return false;
            void* cls = *reinterpret_cast<void* const*>(
                reinterpret_cast<char*>(gi) + kUObjectClassOffset);
            if (g_egameClass != nullptr && cls != g_egameClass)
                return false;
            requested = ReadBool(gi, flag);
            if (requested)
                WriteBool(gi, flag, false);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return false;
        }
        return requested;
    }

    bool SafeReadAndClearProgressionReset(void* engineThis)
    {
        return SafeReadAndClearFlag(engineThis, g_progressionReset);
    }

    bool SafeReadAndClearModeChange(void* engineThis)
    {
        return SafeReadAndClearFlag(engineThis, g_modeChange);
    }

    SafetyHookInline g_hookLoadProfile{};

    int __fastcall LoadProfile_Hook(void* engineThis, void* edx,
                                    uint32_t* fstrData, int fstrNum, int fstrMax)
    {
        std::wstring name;
        if (IsValidPtr(fstrData))
            name = reinterpret_cast<const wchar_t*>(fstrData);

        const int ret = g_hookLoadProfile.unsafe_fastcall<int>(
            engineThis, edx, fstrData, fstrNum, fstrMax);

        g_engineThis = engineThis;

        if (ret == 1 && !name.empty())
        {
            g_activeName = name;
            ++g_cacheGeneration;
            g_lastFloatWriteGI = nullptr; // re-seed arrays onto the next live gi
            g_lastByteWriteGI  = nullptr;

            const bool firstLoad = !ProfileFileExists(name);
            if (!firstLoad)
            {
                ProfileFlags loaded;
                if (LoadProfileData(name, loaded))
                {
                    g_cache     = loaded;
                    g_haveCache = true;
                }
                else
                {
                    g_cache     = ProfileFlags{};
                    g_haveCache = true;
                    spdlog::warn("EnhancedProfile: '{}' blob unreadable; cache reset.",
                                 Util::WideToUTF8(name));
                }
            }
            else
            {
                // Don't read the live eGame: it still holds the previous profile
                g_cache     = ProfileFlags{};
                g_haveCache = true;
                SaveProfileData(name, g_cache);
                spdlog::info("EnhancedProfile: created clean EnhancedConfig.ini for '{}'",
                             Util::WideToUTF8(name));
            }

            if (ConvertOldProfile(engineThis, firstLoad, g_cache))
            {
                SaveProfileData(name, g_cache);
                spdlog::info("EnhancedProfile: converted older profile '{}' (Elite={} Permadeath={} PP={})",
                             Util::WideToUTF8(name), g_cache.elite, g_cache.permadeath, g_cache.pp);
            }

            // Reset at load: the script SaveProfile path is unreliable at the menu
            if (g_cache.resetPending || SafeReadAndClearProgressionReset(engineThis))
            {
                DeleteProfileSaveFiles(name);
                ResetProgressionInCache(g_cache);
                g_cache.mapResetPending = true;
                SaveProfileData(name, g_cache);
                spdlog::info("EnhancedProfile: progression reset applied at LOAD for '{}' "
                             "(saves wiped, death counters zeroed, achievements kept)",
                             Util::WideToUTF8(name));
            }

            // Apply now so synchronous menu reads see it
            SafeApplyCacheFromEngine(engineThis);
        }
        return ret;
    }

    SafetyHookInline g_hookSaveProfile{};

    int __fastcall SaveProfile_Hook(void* engineThis, void* edx,
                                    uint32_t* fstrData, int fstrNum, int fstrMax)
    {
        std::wstring name;
        if (IsValidPtr(fstrData))
            name = reinterpret_cast<const wchar_t*>(fstrData);

        const int ret = g_hookSaveProfile.unsafe_fastcall<int>(
            engineThis, edx, fstrData, fstrNum, fstrMax);

        spdlog::info("EnhancedProfile: SaveProfile_Hook entered name='{}' ret={}",
                     Util::WideToUTF8(name), ret);

        g_engineThis = engineThis;

        if (ret != 0 && !name.empty())
        {
            g_activeName = name;

            ProfileFlags f = g_cache;
            SafeReadBoolsFromEngine(engineThis, f);

            MergeFloatArraysFromCachedGI(f);
            for (int i = 0; i < kMissionCount; ++i)
            {
                if (g_cache.ghostRatings[i]   > f.ghostRatings[i])
                    f.ghostRatings[i]   = g_cache.ghostRatings[i];
                if (g_cache.stealthRatings[i] > f.stealthRatings[i])
                    f.stealthRatings[i] = g_cache.stealthRatings[i];
                if (g_cache.bestTimes[i] > 0.0f &&
                    (f.bestTimes[i] == 0.0f || g_cache.bestTimes[i] < f.bestTimes[i]))
                    f.bestTimes[i] = g_cache.bestTimes[i];
            }

            MergeAchievementsFromCachedGI(f);
            for (int i = 0; i < kAchievementCount; ++i)
            {
                f.achievementStatus[i]   |= g_cache.achievementStatus[i];
                if (g_cache.achievementProgress[i] > f.achievementProgress[i])
                    f.achievementProgress[i] = g_cache.achievementProgress[i];
            }

            MergeMasksFromCachedGI(f);
            f.stealthOperativeMask  |= g_cache.stealthOperativeMask;
            f.passiveAggressionMask |= g_cache.passiveAggressionMask;
            f.immuneMask            |= g_cache.immuneMask;
            f.fiveSeveNMask         |= g_cache.fiveSeveNMask;
            f.runMissionMask        |= g_cache.runMissionMask;

            // Consumed even when there is no sidecar yet
            const bool modeChange = SafeReadAndClearModeChange(engineThis);
            if (modeChange)
                spdlog::info("EnhancedProfile: mode change accepted for '{}' "
                             "(Elite={} Permadeath={} Easy={})",
                             Util::WideToUTF8(name), f.elite, f.permadeath, f.easy);

            if (ProfileFileExists(name))
            {
                // Mode flags are write-once unless a mode change was requested; stored
                // unlocks are always kept (the live eGame may predate them).
                ProfileFlags stored;
                if (LoadProfileData(name, stored))
                {
                    if (!modeChange)
                    {
                        f.elite      = stored.elite;
                        f.permadeath = stored.permadeath;
                        f.easy       = stored.easy;
                    }
                    for (int i = 0; i < kAchievementCount; ++i)
                    {
                        f.achievementStatus[i]   |= stored.achievementStatus[i];
                        if (stored.achievementProgress[i] > f.achievementProgress[i])
                            f.achievementProgress[i] = stored.achievementProgress[i];
                    }
                    f.stealthOperativeMask  |= stored.stealthOperativeMask;
                    f.passiveAggressionMask |= stored.passiveAggressionMask;
                    f.immuneMask            |= stored.immuneMask;
                    f.fiveSeveNMask         |= stored.fiveSeveNMask;
                    f.runMissionMask        |= stored.runMissionMask;
                }
            }
            else
            {
                // New profile: the live eGame still holds the previous profile's data
                f.pp = f.kola = f.vselka = false;
                std::memset(f.ghostRatings,        0, sizeof(f.ghostRatings));
                std::memset(f.stealthRatings,      0, sizeof(f.stealthRatings));
                std::memset(f.bestTimes,           0, sizeof(f.bestTimes));
                std::memset(f.achievementStatus,   0, sizeof(f.achievementStatus));
                std::memset(f.achievementProgress, 0, sizeof(f.achievementProgress));
                f.stealthOperativeMask  = 0;
                f.passiveAggressionMask = 0;
                f.immuneMask            = 0;
                f.fiveSeveNMask         = 0;
                f.runMissionMask        = 0;
            }

            // Last, so it overrides the write-once and merge logic above
            if (SafeReadAndClearProgressionReset(engineThis))
            {
                ResetProgressionInCache(f);
                f.mapResetPending = true;
                DeleteProfileSaveFiles(name);
                // Re-seed the live eGame, not just the sidecar
                g_lastFloatWriteGI = nullptr;
                g_lastByteWriteGI  = nullptr;
                spdlog::info("EnhancedProfile: progression reset applied for '{}' "
                             "(DLC gates cleared, death counters zeroed, saves wiped, "
                             "level unlocks reset, achievements kept)",
                             Util::WideToUTF8(name));
            }

            SaveProfileData(name, f);
            g_cache     = f;
            g_haveCache = true;
            SafeApplyCacheFromEngine(engineThis);
            spdlog::info("EnhancedProfile: SaveProfile '{}' -> wrote EnhancedConfig.ini "
                         "(Elite={} Permadeath={} Easy={})",
                         Util::WideToUTF8(name), f.elite, f.permadeath, f.easy);
        }
        return ret;
    }

    SafetyHookMid g_hookMapEndDetect{};

    void MapEnd_DetectHook(SafetyHookContext& ctx)
    {
        if (g_pCurrentMapIdx == nullptr || !g_haveCache || g_activeName.empty())
            return;

        bool dirty = false;

        // Any completed mission lifts the post-reset level-select lock
        if (g_cache.mapResetPending)
        {
            g_cache.mapResetPending = false;
            dirty = true;
            spdlog::info("EnhancedProfile: mission completed - clearing map-reset lock for '{}'",
                         Util::WideToUTF8(g_activeName));
        }

        const int idx = *g_pCurrentMapIdx;
        if (idx == kIdxPresidentialPalace && !g_cache.pp)
        {
            g_cache.pp = true;
            dirty      = true;
            spdlog::info("EnhancedProfile: Presidential Palace completed -> persisted for '{}'",
                         Util::WideToUTF8(g_activeName));
        }
        if (idx == kIdxKolaCell && !g_cache.kola)
        {
            g_cache.kola = true;
            dirty        = true;
            spdlog::info("EnhancedProfile: Kola Cell completed -> persisted for '{}'",
                         Util::WideToUTF8(g_activeName));
        }
        if (idx == kIdxVselka && !g_cache.vselka)
        {
            g_cache.vselka = true;
            dirty          = true;
            spdlog::info("EnhancedProfile: Vselka completed -> persisted for '{}'",
                         Util::WideToUTF8(g_activeName));
        }

        float snapGhost[kMissionCount]   = {};
        float snapStealth[kMissionCount] = {};
        float snapTimes[kMissionCount]   = {};
        std::memcpy(snapGhost,   g_cache.ghostRatings,   sizeof(snapGhost));
        std::memcpy(snapStealth, g_cache.stealthRatings, sizeof(snapStealth));
        std::memcpy(snapTimes,   g_cache.bestTimes,      sizeof(snapTimes));

        MergeFloatArraysFromCachedGI(g_cache);

        if (std::memcmp(snapGhost,   g_cache.ghostRatings,   sizeof(snapGhost))   != 0 ||
            std::memcmp(snapStealth, g_cache.stealthRatings, sizeof(snapStealth)) != 0 ||
            std::memcmp(snapTimes,   g_cache.bestTimes,      sizeof(snapTimes))   != 0)
            dirty = true;

        uint8_t snapStatus[kAchievementCount]   = {};
        uint8_t snapProgress[kAchievementCount] = {};
        std::memcpy(snapStatus,   g_cache.achievementStatus,   kAchievementCount);
        std::memcpy(snapProgress, g_cache.achievementProgress, kAchievementCount);

        MergeAchievementsFromCachedGI(g_cache);

        bool achDirty = false;
        for (int i = 0; i < kAchievementCount; ++i)
        {
            if (g_cache.achievementStatus[i] != snapStatus[i])
            {
                spdlog::info("EnhancedProfile: achievement[{}] status {} -> {}",
                             i, snapStatus[i], g_cache.achievementStatus[i]);
                achDirty = true;
            }
            if (g_cache.achievementProgress[i] != snapProgress[i])
            {
                spdlog::info("EnhancedProfile: achievement[{}] progress {} -> {}",
                             i, snapProgress[i], g_cache.achievementProgress[i]);
                achDirty = true;
            }
        }
        if (achDirty)
            dirty = true;

        const int32_t snapSO = g_cache.stealthOperativeMask;
        const int32_t snapPA = g_cache.passiveAggressionMask;
        const int32_t snapIM = g_cache.immuneMask;
        const int32_t snapFS = g_cache.fiveSeveNMask;
        const int32_t snapRM = g_cache.runMissionMask;
        MergeMasksFromCachedGI(g_cache);
        if (g_cache.stealthOperativeMask  != snapSO ||
            g_cache.passiveAggressionMask != snapPA ||
            g_cache.immuneMask            != snapIM ||
            g_cache.fiveSeveNMask         != snapFS ||
            g_cache.runMissionMask        != snapRM)
        {
            spdlog::info("EnhancedProfile: masks SO=0x{:x} PA=0x{:x} IM=0x{:x} FS=0x{:x} RUN=0x{:x}",
                         g_cache.stealthOperativeMask,
                         g_cache.passiveAggressionMask,
                         g_cache.immuneMask,
                         g_cache.fiveSeveNMask,
                         g_cache.runMissionMask);
            dirty = true;
        }

        if (dirty)
        {
            SaveProfileData(g_activeName, g_cache);
            spdlog::info("EnhancedProfile: mission end save for '{}' (mapIndex={})",
                         Util::WideToUTF8(g_activeName), idx);
        }
    }

    // Drains bAchievementDirty so in-mission progress survives map-part loads.
    uint32_t g_lastAchDiskWriteMs = 0;
    constexpr uint32_t kAchDiskThrottleMs = 3000;

    // POD-only for __try (C2712); logging lives in the caller.
    bool FlushDirtyAchievements_Worker(void* gi, bool& lowered)
    {
        bool changed = false;
        __try
        {
            if (!ReadBool(gi, g_achievementDirty))
                return false;

            uint8_t snapStatus[kAchievementCount];
            uint8_t snapProgress[kAchievementCount];
            std::memcpy(snapStatus,   g_cache.achievementStatus,   kAchievementCount);
            std::memcpy(snapProgress, g_cache.achievementProgress, kAchievementCount);

            MergeAchievementsFromCachedGI(g_cache);

            // The merge only raises progress, so a script ResetCount would be lost
            if (g_achievementProgressProp.resolved)
            {
                const uint8_t live = *(reinterpret_cast<uint8_t*>(gi) + g_achievementProgressProp.offset + kAchIdxPassingThrough);
                if (live < g_cache.achievementProgress[kAchIdxPassingThrough])
                {
                    g_cache.achievementProgress[kAchIdxPassingThrough] = live;
                    lowered = true;
                }
            }

            WriteBool(gi, g_achievementDirty, false);

            changed =
                std::memcmp(snapStatus,   g_cache.achievementStatus,   kAchievementCount) != 0 ||
                std::memcmp(snapProgress, g_cache.achievementProgress, kAchievementCount) != 0;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            changed = false;
        }
        return changed;
    }

    void FlushDirtyAchievements(void* gi)
    {
        if (!IsValidPtr(gi) || !g_haveCache)
            return;

        bool lowered = false;
        if (!FlushDirtyAchievements_Worker(gi, lowered))
            return;
        if (g_activeName.empty())
            return;

        // MapEnd/SaveProfile always flush, so throttling is safe unless the value decreases,
        // since SaveProfile max-merges the sidecar and would restore the higher value.
        const uint32_t now = GetTickCount();
        if (lowered || now - g_lastAchDiskWriteMs >= kAchDiskThrottleMs)
        {
            SaveProfileData(g_activeName, g_cache);
            g_lastAchDiskWriteMs = now;
            spdlog::info("EnhancedProfile: flushed dirty achievements to sidecar for '{}'",
                         Util::WideToUTF8(g_activeName));
        }
    }

    // native(2342) final function SaveActiveProfile();  (EchelonGameInfo)
    struct FFrame
    {
        void*    VTable;
        void*    Node;
        void*    Object;
        uint8_t* Code;
        uint8_t* Locals;
    };
    using Native = void(__fastcall*)(void* Self, void* Edx, FFrame& Stack, void* Result);

    constexpr int     kNativeSaveIndex = 2342;
    constexpr uint8_t kEX_DebugInfo    = 0x42;

    void(__fastcall* g_FFrameStep)(FFrame*, void*, void*, void*) = nullptr;
    uint8_t(__cdecl* g_GRegisterNative)(int, Native*) = nullptr;
    Native* g_GNatives = nullptr;
    Native  g_execUndefined = nullptr;

    void __fastcall execSaveActiveProfile(void* /*Self*/, void* /*Edx*/, FFrame& Stack, void* /*Result*/)
    {
        ++Stack.Code;                                       // P_FINISH
        if (*Stack.Code == kEX_DebugInfo)
            g_FFrameStep(&Stack, nullptr, Stack.Object, nullptr);

        if (g_activeName.empty())
        {
            spdlog::warn("EnhancedProfile: SaveActiveProfile with no active profile");
            return;
        }

        const bool ok = CallEngineSaveProfile(g_activeName);
        spdlog::info("EnhancedProfile: SaveActiveProfile('{}') -> {}",
                     Util::WideToUTF8(g_activeName), ok);
    }

    void RegisterSaveNative()
    {
        if (g_GameDLLs.Core == nullptr)
            return;

        g_FFrameStep      = reinterpret_cast<decltype(g_FFrameStep)>(GetProcAddress(g_GameDLLs.Core, "?Step@FFrame@@QAEXPAVUObject@@QAX@Z"));
        g_GRegisterNative = reinterpret_cast<decltype(g_GRegisterNative)>(GetProcAddress(g_GameDLLs.Core, "?GRegisterNative@@YAEHABQ8UObject@@AEXAAUFFrame@@QAX@Z@Z"));
        g_GNatives        = reinterpret_cast<Native*>(GetProcAddress(g_GameDLLs.Core, "?GNatives@@3PAP8UObject@@AEXAAUFFrame@@QAX@ZA"));
        g_execUndefined   = reinterpret_cast<Native>(GetProcAddress(g_GameDLLs.Core, "?execUndefined@UObject@@QAEXAAUFFrame@@QAX@Z"));
        g_FStringCtor     = reinterpret_cast<decltype(g_FStringCtor)>(GetProcAddress(g_GameDLLs.Core, "??0FString@@QAE@PBG@Z"));

        if (!g_FFrameStep || !g_GRegisterNative || !g_GNatives || !g_execUndefined || !g_FStringCtor)
        {
            spdlog::error("EnhancedProfile: Core exports missing; SaveActiveProfile not registered");
            return;
        }
        if (g_GNatives[kNativeSaveIndex] != g_execUndefined)
        {
            spdlog::error("EnhancedProfile: native slot {} already taken; SaveActiveProfile not registered",
                          kNativeSaveIndex);
            return;
        }

        Native fn = &execSaveActiveProfile;
        g_GRegisterNative(kNativeSaveIndex, &fn);
        spdlog::info("EnhancedProfile: native {} -> SaveActiveProfile ({})",
                     kNativeSaveIndex, g_GNatives[kNativeSaveIndex] == fn ? "registered" : "FAILED");
    }

    // A permadeath death can't SaveProfile, so only mark the reset pending for next load.
    bool FlushProgressionResetRequest_Worker(void* gi)
    {
        bool marked = false;
        __try
        {
            if (!ReadBool(gi, g_progressionReset))
                return false;
            WriteBool(gi, g_progressionReset, false);
            if (!g_cache.resetPending)
            {
                g_cache.resetPending = true;
                marked = true;
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            marked = false;
        }
        return marked;
    }

    void FlushProgressionResetRequest(void* gi)
    {
        if (!IsValidPtr(gi) || !g_haveCache || g_activeName.empty())
            return;
        if (!FlushProgressionResetRequest_Worker(gi))
            return;

        SaveProfileData(g_activeName, g_cache);
        spdlog::info("EnhancedProfile: progression reset PENDING marked for '{}' "
                     "(deferred to next load - save unavailable now)",
                     Util::WideToUTF8(g_activeName));
    }
}

void EnhancedProfile::Initialize()
{
    spdlog::info("EnhancedProfile: Initializing (Engine.dll)...");

    if (g_GameDLLs.Engine == nullptr)
    {
        spdlog::warn("EnhancedProfile: Engine.dll handle is null; skipping.");
        return;
    }

    const uintptr_t engineBase = reinterpret_cast<uintptr_t>(g_GameDLLs.Engine);
    g_pCurrentMapIdx = reinterpret_cast<const int*>(engineBase + kCurrentMapIdxRva);

    if (FARPROC lp = GetProcAddress(g_GameDLLs.Engine,
            "?LoadProfile@UGameEngine@@QAEHVFString@@@Z"))
    {
        g_hookLoadProfile = safetyhook::create_inline(reinterpret_cast<void*>(lp), LoadProfile_Hook);
        if (g_hookLoadProfile)
            spdlog::info("EnhancedProfile: LoadProfile hook installed @ 0x{:08x}",
                         reinterpret_cast<uintptr_t>(lp));
        else
            spdlog::error("EnhancedProfile: LoadProfile hook installation FAILED.");
    }
    else
    {
        spdlog::warn("EnhancedProfile: LoadProfile export not found; restore-on-load inactive.");
    }

    if (FARPROC sp = GetProcAddress(g_GameDLLs.Engine,
            "?SaveProfile@UGameEngine@@QAEHVFString@@@Z"))
    {
        g_saveProfileFn = sp;
        g_hookSaveProfile = safetyhook::create_inline(reinterpret_cast<void*>(sp), SaveProfile_Hook);
        if (g_hookSaveProfile)
            spdlog::info("EnhancedProfile: SaveProfile hook installed @ 0x{:08x}",
                         reinterpret_cast<uintptr_t>(sp));
        else
            spdlog::error("EnhancedProfile: SaveProfile hook installation FAILED.");
    }
    else
    {
        spdlog::warn("EnhancedProfile: SaveProfile export not found; create-on-save inactive.");
    }

    RegisterSaveNative();

    uint8_t* mapEnd = reinterpret_cast<uint8_t*>(
        engineBase + (0x103df7a0u - kEngineGhidraBase));
    g_hookMapEndDetect = safetyhook::create_mid(mapEnd, MapEnd_DetectHook);
    if (g_hookMapEndDetect)
        spdlog::info("EnhancedProfile: m_vMapEndGameflowInit detect hook installed @ 0x{:08x}",
                     reinterpret_cast<uintptr_t>(mapEnd));
    else
        spdlog::error("EnhancedProfile: m_vMapEndGameflowInit detect hook installation FAILED.");
}

bool EnhancedProfile::IsElite()      { return g_cache.elite; }
bool EnhancedProfile::IsPermadeath() { return g_cache.permadeath; }

void EnhancedProfile::OnTick(void* playerController)
{
    void* gi = GameInfoFromPC(playerController);
    if (!IsValidPtr(gi))
        return;

    g_cachedGameInfo = gi;

    // Before SafeApplyCache, so the merged values are what get re-seeded
    FlushDirtyAchievements(gi);

    FlushProgressionResetRequest(gi);

    SafeApplyCache(gi);
}

uint32_t EnhancedProfile::AchievementSnapshot(uint8_t status[kAchievementCount], uint8_t progress[kAchievementCount])
{
    if (!g_haveCache)
    {
        std::memset(status, 0, kAchievementCount);
        std::memset(progress, 0, kAchievementCount);
        return 0;
    }
    std::memcpy(status,   g_cache.achievementStatus,   kAchievementCount);
    std::memcpy(progress, g_cache.achievementProgress, kAchievementCount);
    return g_cacheGeneration;
}

const std::wstring& EnhancedProfile::ActiveProfileName()
{
    return g_activeName;
}
