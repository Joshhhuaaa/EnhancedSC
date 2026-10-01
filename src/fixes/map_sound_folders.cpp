#include "stdafx.h"
#include "map_sound_folders.hpp"
#include "subtitles.hpp"

#include "helper.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"

#include <windows.h>
#include <cstdio>
#include <cstring>
#include <unordered_set>

namespace
{
    using AddRootDirectoryFn = void(__stdcall*)(const char* path);
    using LoadMapFn          = void* (__fastcall*)(void* thisptr, void* edx, void* furl, void* error);
    using LoadDataFn         = void  (__fastcall*)(void* thisptr, void* edx);
    using ReLoadDataFn       = void  (__fastcall*)(void* thisptr, void* edx);

    AddRootDirectoryFn g_AddRootDirectory = nullptr;
    ReLoadDataFn       g_ReLoadData       = nullptr;

    using LoadMapExportFn = int (__stdcall*)(const char* name);
    LoadMapExportFn    g_LoadMapExport    = nullptr;

    bool g_folderPrioritized = false;
    bool g_inForcedReload = false;
    bool g_perMapFolderActive = false;

    char g_currentMapName[128] = { 0 };

    // LevelInfo.SoundMapName; differs from the map file for play-in-editor ("Autoplay")
    char g_soundMapName[128] = { 0 };

    SafetyHookInline g_hookCaptureMapName{};
    SafetyHookInline g_hookLoadData{};
    SafetyHookInline g_hookLoadMapBank{};

    // Returns the channel record: [0] track handle array, [1] track count
    using FindMttChannelFn = int* (__cdecl*)(int channelId);
    FindMttChannelFn g_FindMttChannel = nullptr;
    SafetyHookInline g_hookMttTrackQuery{};
    SafetyHookInline g_hookMttRegister{};

    void MttTagOf(uint32_t v, char out[5])
    {
        memcpy(out, &v, 4);
        out[4] = '\0';
        for (int i = 0; i < 4; ++i)
        {
            const unsigned char c = static_cast<unsigned char>(out[i]);
            if (c < 0x20 || c > 0x7e)
                out[i] = '.';
        }
    }

    int __stdcall MttTrackQuery_Detour(int trackIdx, int channelId)
    {
        int  trackCount   = -1;
        bool channelFound = false;
        if (g_FindMttChannel)
        {
            if (int* ch = g_FindMttChannel(channelId))
            {
                channelFound = true;
                trackCount   = ch[1];
            }
        }

        // GetMttChannelTrack pops "Invalid track Id." for out-of-range indices on a found channel, then returns 0 anyway;
        // the music mixer probes layers 0..2, which custom maps often lack
        if (channelFound && (trackIdx < 0 || trackIdx >= trackCount))
        {
            static int s_logged = 0;
            if (s_logged < 8)
            {
                char tag[5];
                MttTagOf(static_cast<uint32_t>(channelId), tag);
                spdlog::info("MTT: suppressed out-of-range query track {} on channel 0x{:08X} ('{}') count={} map '{}' -> returning 0 (no popup)",
                             trackIdx, static_cast<uint32_t>(channelId), tag, trackCount,
                             g_currentMapName[0] ? g_currentMapName : "(none)");
                ++s_logged;
            }
            return 0;
        }
        return g_hookMttTrackQuery.stdcall<int>(trackIdx, channelId);
    }

    void __cdecl MttRegister_Detour(void* cfg)
    {
        if (cfg)
        {
            uint8_t* descs = reinterpret_cast<uint8_t**>(cfg)[0];
            const int count = reinterpret_cast<int*>(cfg)[1];
            spdlog::info("MTT channel registration: {} channel(s)", count);
            for (int i = 0; i < count && i < 64 && descs; ++i)
            {
                uint8_t* d = descs + static_cast<size_t>(i) * 0x104;
                char name[0x101];
                memcpy(name, d, 0x100);
                name[0x100] = '\0';
                const uint32_t id = *reinterpret_cast<uint32_t*>(d + 0x100);
                char tag[5];
                MttTagOf(id, tag);
                spdlog::info("  MTT channel[{}] id=0x{:08X} ('{}') name='{}'", i, id, tag, name);
            }
        }
        g_hookMttRegister.ccall<void>(cfg);
    }

    using LoadMapWorkerFn = int (__cdecl*)(const char*, uint32_t, uint32_t, uint32_t, uint32_t);
    SafetyHookInline g_hookLoadMapWorker{};

    void DescribeAddr(const void* addr, char* out, size_t outSz)
    {
        HMODULE mod = nullptr;
        if (addr && GetModuleHandleExA(
                GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCSTR>(addr), &mod) && mod)
        {
            char path[MAX_PATH] = { 0 };
            GetModuleFileNameA(mod, path, MAX_PATH);
            const char* base = path;
            for (const char* p = path; *p; ++p)
                if (*p == '\\' || *p == '/') base = p + 1;
            const uintptr_t off = reinterpret_cast<uintptr_t>(addr) - reinterpret_cast<uintptr_t>(mod);
            snprintf(out, outSz, "%s+0x%X", base, static_cast<unsigned>(off));
        }
        else
        {
            snprintf(out, outSz, "0x%08X (no module)",
                     static_cast<unsigned>(reinterpret_cast<uintptr_t>(addr)));
        }
        out[outSz - 1] = '\0';
    }

    unsigned long g_lmCode = 0;
    const void*   g_lmAt   = nullptr;
    const void*   g_lmData = nullptr;
    unsigned long g_lmRW   = 0;

    int LoadMapSehFilter(EXCEPTION_POINTERS* ep)
    {
        g_lmCode = ep->ExceptionRecord->ExceptionCode;
        g_lmAt   = ep->ExceptionRecord->ExceptionAddress;
        g_lmData = nullptr;
        g_lmRW   = 0;
        if (ep->ExceptionRecord->NumberParameters >= 2)
        {
            g_lmRW   = static_cast<unsigned long>(ep->ExceptionRecord->ExceptionInformation[0]);
            g_lmData = reinterpret_cast<const void*>(ep->ExceptionRecord->ExceptionInformation[1]);
        }
        return EXCEPTION_EXECUTE_HANDLER;
    }

    // Separate function: __try can't share a frame with objects that need unwinding (C2712)
    int CallLoadMapWorkerGuarded(const char* name, uint32_t a, uint32_t b,
                                 uint32_t c, uint32_t d, bool* faulted)
    {
        __try
        {
            return g_hookLoadMapWorker.ccall<int>(name, a, b, c, d);
        }
        __except (LoadMapSehFilter(GetExceptionInformation()))
        {
            *faulted = true;
            return 0;
        }
    }

    int __cdecl LoadMapWorker_Detour(const char* name, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
    {
        // Logged before the call so a fault still shows which bank was loading
        spdlog::info("DARE LoadMap REQUEST '{}'  (a=0x{:X} b=0x{:X} c=0x{:X} d=0x{:X})  map='{}'",
                     name ? name : "(null)", a, b, c, d,
                     g_currentMapName[0] ? g_currentMapName : "(none)");
        spdlog::default_logger()->flush();

        bool faulted = false;
        const int r = CallLoadMapWorkerGuarded(name, a, b, c, d, &faulted);

        if (faulted)
        {
            char atStr[200]   = { 0 };
            char dataStr[200] = { 0 };
            DescribeAddr(g_lmAt,   atStr,   sizeof(atStr));
            DescribeAddr(g_lmData, dataStr, sizeof(dataStr));
            spdlog::error("DARE LoadMap('{}') *** CRASH CAUGHT *** code=0x{:08X}  at {}  tried to {} {}  map='{}'",
                          name ? name : "(null)", g_lmCode, atStr,
                          g_lmRW == 1 ? "WRITE" : (g_lmRW == 8 ? "EXEC" : "READ"), dataStr,
                          g_currentMapName[0] ? g_currentMapName : "(none)");
            spdlog::default_logger()->flush();
            return 0;
        }

        spdlog::info("DARE LoadMap('{}') -> {}  (current map='{}')",
                     name ? name : "(null)", r ? "OK" : "FAILED",
                     g_currentMapName[0] ? g_currentMapName : "(none)");
        return r;
    }

    // The stream state struct (300 bytes) holds the file name at +0x2c
    using StartStreamAsyncFn = void(__stdcall*)(void* handle, uint32_t offset, uint32_t totalLen);
    SafetyHookInline g_hookStartStreamAsync{};

    void __stdcall StartStreamAsync_Detour(void* handle, uint32_t offset, uint32_t totalLen)
    {
        char fname[0x104] = { 0 };
        if (handle && handle != reinterpret_cast<void*>(static_cast<uintptr_t>(0xffffffff)))
        {
            memcpy(fname, reinterpret_cast<const char*>(reinterpret_cast<uintptr_t>(handle) + 0x2c), 0x100);
            fname[0x100] = '\0';
        }
        else
        {
            strcpy(fname, "(invalid handle)");
        }
        spdlog::info("DARE StartStreamAsync: file='{}' offset={} (0x{:X}) totalLen={} (0x{:X})  map='{}'",
                     fname, offset, offset, totalLen, totalLen,
                     g_currentMapName[0] ? g_currentMapName : "(none)");
        g_hookStartStreamAsync.stdcall<void>(handle, offset, totalLen);
    }

    // num counts the terminator, as FString::Num does
    void NormalizeWideName(const wchar_t* data, int num, char* out, size_t outSz)
    {
        out[0] = '\0';
        if (!data || num <= 1)
            return;

        char narrow[128] = { 0 };
        int written = WideCharToMultiByte(CP_ACP, 0, data, num - 1,
                                          narrow, sizeof(narrow) - 1, nullptr, nullptr);
        if (written <= 0)
            return;
        narrow[written] = '\0';

        const char* base = narrow;
        for (char* p = narrow; *p; ++p)
            if (*p == '\\' || *p == '/')
                base = p + 1;

        size_t len = strlen(base);
        if (const char* dot = strrchr(base, '.'))
            len = static_cast<size_t>(dot - base);
        if (len == 0 || len >= outSz)
            return;

        memcpy(out, base, len);
        out[len] = '\0';
    }

    void CaptureMapName(const wchar_t* data, int num)
    {
        NormalizeWideName(data, num, g_currentMapName, sizeof(g_currentMapName));
    }

    void CaptureSoundMapName(const wchar_t* data, int num)
    {
        NormalizeWideName(data, num, g_soundMapName, sizeof(g_soundMapName));
    }

    bool DirectoryExists(const char* path)
    {
        const DWORD attrs = GetFileAttributesA(path);
        return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0;
    }

    // DARE resolves "..\Sounds\" relative to the game's System directory. The ASI loader never redirects
    // directories, so a folder shipped only in its System\Enhanced override (global.ini) is checked explicitly;
    // the files inside it are redirected as usual once the root is mounted
    bool MapFolderExists(const char* mapName)
    {
        if (!mapName || mapName[0] == '\0')
            return false;
        char rel[192];
        _snprintf_s(rel, sizeof(rel), _TRUNCATE, "..\\Sounds\\%s", mapName);
        if (DirectoryExists(rel))
            return true;
        _snprintf_s(rel, sizeof(rel), _TRUNCATE, "Enhanced\\Sounds\\%s", mapName);
        return DirectoryExists(rel);
    }

    // _SND_fn_vAddRootDirectory skips directories already in the list
    bool AddMapFolderRoot(const char* mapName)
    {
        if (!g_AddRootDirectory || !MapFolderExists(mapName))
            return false;
        char perMap[192];
        _snprintf_s(perMap, sizeof(perMap), _TRUNCATE, "..\\Sounds\\%s\\", mapName);
        g_AddRootDirectory(perMap);
        return true;
    }

    // DARE searches roots in the order added, so the SoundMapName folder outranks the map-file folder
    void InjectPerMapRoots()
    {
        if (!g_AddRootDirectory)
            return;

        bool mounted = false;
        if (g_soundMapName[0] != '\0' && _stricmp(g_soundMapName, g_currentMapName) != 0)
            mounted |= AddMapFolderRoot(g_soundMapName);
        mounted |= AddMapFolderRoot(g_currentMapName);

        if (mounted)
        {
            g_folderPrioritized  = true;
            g_perMapFolderActive = true;
            spdlog::info("MapSoundFolders: mounted per-map sound roots (file='{}', soundmap='{}')",
                         g_currentMapName[0] ? g_currentMapName : "(none)",
                         g_soundMapName[0]   ? g_soundMapName   : "(default)");
        }
    }

    void* __fastcall LoadMap_Detour(void* thisptr, void* edx, void* furl, void* error)
    {
        g_folderPrioritized = false;
        g_soundMapName[0]    = '\0';

        if (furl)
        {
            // FURL.Map is an FString: Data at +0x1c, Num at +0x20
            const int      num  = *reinterpret_cast<const int*>(reinterpret_cast<uintptr_t>(furl) + 0x20);
            const wchar_t* data = *reinterpret_cast<const wchar_t* const*>(reinterpret_cast<uintptr_t>(furl) + 0x1c);
            CaptureMapName(data, num);
            if (g_currentMapName[0])
                spdlog::info("MapSoundFolders [1]: loading map '{}'", g_currentMapName);
        }
        else
        {
            g_currentMapName[0] = '\0';
        }

        return g_hookCaptureMapName.unsafe_fastcall<void*>(thisptr, edx, furl, error);
    }

    void __fastcall LoadData_Detour(void* thisptr, void* edx)
    {
        InjectPerMapRoots();
        g_hookLoadData.unsafe_fastcall<void>(thisptr, edx);

        // Common after base, so its re-encoded Music_*.SS0 copies don't shadow the stock ones ("ADPCM ... is too old")
        if (g_folderPrioritized && g_AddRootDirectory)
            g_AddRootDirectory("..\\Sounds\\Common\\");
    }

    // UGameEngine::LoadMap only reloads audio when the previous GGameMaps entry has bHasOwnSoundFolder set,
    // but DareAudio::LoadMap runs for every map, so drive ReLoadData from here when the engine skipped it
    void EnsurePerMapRootsMounted(void* audioThis)
    {
        const bool soundMapDiffers =
            g_soundMapName[0] != '\0' && _stricmp(g_soundMapName, g_currentMapName) != 0;

        const bool haveFolders =
            MapFolderExists(g_currentMapName) ||
            (soundMapDiffers && MapFolderExists(g_soundMapName));

        if (haveFolders)
        {
            if (!g_folderPrioritized)
            {
                // Full reload so the folder precedes base, which also has STREAM.SS0, MAPS.LM0 and the region music
                if (g_ReLoadData && audioThis)
                {
                    spdlog::info("MapSoundFolders [3]: forcing ReLoadData (file='{}', soundmap='{}')",
                                 g_currentMapName,
                                 g_soundMapName[0] ? g_soundMapName : "(default)");
                    g_inForcedReload = true;
                    g_ReLoadData(audioThis, nullptr);
                    g_inForcedReload = false;

                    // SNDDSound3DDLL_VBR +0x61490 fix map slot, +0x61418 normal map slot; +0x0C is the loaded block
                    if (g_GameDLLs.SNDDSound3DDLL_VBR)
                    {
                        const auto b = reinterpret_cast<uintptr_t>(g_GameDLLs.SNDDSound3DDLL_VBR);
                        const uint32_t fixBlk = *reinterpret_cast<uint32_t*>(b + 0x61490 + 0x0C);
                        const uint32_t mapBlk = *reinterpret_cast<uint32_t*>(b + 0x61418 + 0x0C);
                        spdlog::info("MapSoundFolders [3]: post-purge slots -- fix block=0x{:08X} ({}), map block=0x{:08X}",
                                     fixBlk, fixBlk ? "RESIDENT" : "PURGED", mapBlk);
                    }

                    // ReLoadData also purged the resident "Fix" global bank; it only reloads if this map's
                    // MAPS.SM0 and LM0 bundle a fix map
                    if (g_LoadMapExport)
                    {
                        const int fr = g_LoadMapExport("Fix");
                        spdlog::info("MapSoundFolders [3]: restoring resident 'Fix' global bank -> {}",
                                     fr ? "OK" : "FAILED (bundle a 'fix' map into this map's MAPS.SM0 + LM0)");
                    }
                }
                else
                {
                    InjectPerMapRoots();
                }
            }
            else if (soundMapDiffers)
            {
                // A natural ReLoadData ran before SoundMapName was known
                AddMapFolderRoot(g_soundMapName);
            }
        }
        else
        {
            // A mounted folder's MAPS.SM0 stays the active bigfile, and the engine skips the reload when
            // leaving a map that isn't a flagged GGameMaps entry (e.g. play-in-editor "Autoplay")
            if (g_perMapFolderActive && g_ReLoadData && audioThis)
            {
                spdlog::info("MapSoundFolders [3]: purging stale per-map folder, restoring base bigfile for '{}'",
                             g_currentMapName[0] ? g_currentMapName : "(none)");
                g_inForcedReload = true;
                g_ReLoadData(audioThis, nullptr);
                g_inForcedReload = false;

                // The engine doesn't reissue the "Fix" load after this purge; stock maps crash without it
                if (g_LoadMapExport)
                {
                    const int fr = g_LoadMapExport("Fix");
                    spdlog::info("MapSoundFolders [3]: restoring base 'Fix' global bank -> {}",
                                 fr ? "OK" : "FAILED");
                }
            }
            g_perMapFolderActive = false;
        }
    }

    void __fastcall LoadMapBank_Detour(void* thisptr, void* edx,
                                       void* data, int num, int allocMax)
    {
        if (!g_inForcedReload)
        {
            CaptureSoundMapName(reinterpret_cast<const wchar_t*>(data), num);
            EnsurePerMapRootsMounted(thisptr);
        }
        g_hookLoadMapBank.unsafe_fastcall<void>(thisptr, edx, data, num, allocMax);
    }

    SafetyHookInline g_hookPlaySoundW{};
    SafetyHookInline g_hookAddRequest{};
    SafetyHookInline g_hookGetEvtHandle{};

    void* g_lastBodyActor   = nullptr;
    int   g_bodyFollowArmed = 0;

    // GetActorSwitch case 1: actor +0x58 mesh instance, vtable +0xdc returns the current anim record
    using GetCurAnimFn = void* (__thiscall*)(void* self, void* outBuf, int flag);

    long CallAnimGetterGuarded(GetCurAnimFn fn, void* mesh)
    {
        __try
        {
            char buf[64] = {};
            void* p = fn(mesh, buf, 0);
            return p ? *reinterpret_cast<long*>(p) : 0;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
    }

    long ReadPlayingAnimFName(long actor)
    {
        if (actor == 0) return 0;
        void* mesh = *reinterpret_cast<void**>(actor + 0x58);
        if (!mesh) return 0;
        void* vt = *reinterpret_cast<void**>(mesh);
        if (!vt) return 0;
        GetCurAnimFn fn = *reinterpret_cast<GetCurAnimFn*>(reinterpret_cast<uintptr_t>(vt) + 0xdc);
        if (!fn) return 0;
        return CallAnimGetterGuarded(fn, mesh);
    }

    // USound +0x30 = DARE editor id (bank << 16 | event)
    uint32_t DareIdOfSound(void* sound)
    {
        return sound ? *reinterpret_cast<uint32_t*>(reinterpret_cast<uintptr_t>(sound) + 0x30) : 0u;
    }

    using UObjGetNameFn = const wchar_t* (__thiscall*)(void* self);
    UObjGetNameFn g_UObjGetName = nullptr;
    bool          g_UObjGetNameTried = false;

    const wchar_t* CallGetNameGuarded(UObjGetNameFn fn, void* self)
    {
        __try { return fn(self); }
        __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
    }

    void SoundNameOf(void* sound, char* out, size_t outSz)
    {
        out[0] = '\0';
        if (!sound)
        {
            strncpy(out, "(null)", outSz - 1);
            out[outSz - 1] = '\0';
            return;
        }
        if (!g_UObjGetNameTried)
        {
            g_UObjGetNameTried = true;
            if (g_GameDLLs.Core)
                g_UObjGetName = reinterpret_cast<UObjGetNameFn>(
                    GetProcAddress(g_GameDLLs.Core, "?GetName@UObject@@QBEPBGXZ"));
        }
        if (g_UObjGetName)
        {
            const wchar_t* w = CallGetNameGuarded(g_UObjGetName, sound);
            if (w)
            {
                int n = WideCharToMultiByte(CP_ACP, 0, w, -1, out,
                                            static_cast<int>(outSz), nullptr, nullptr);
                if (n > 0) { out[outSz - 1] = '\0'; return; }
            }
        }
        // UObject +0x20 = name FName index
        const uint32_t nameIdx = *reinterpret_cast<uint32_t*>(reinterpret_cast<uintptr_t>(sound) + 0x20);
        snprintf(out, outSz, "FName#%u", nameIdx);
        out[outSz - 1] = '\0';
    }

    // Event id low-word bands used by reDARE's project builder
    const char* DareBandTag(uint32_t id)
    {
        const uint32_t low = id & 0xFFFF;
        if ((id >> 16) == 0x0023)        return "MTT/bank-35";
        if (low == 0)                    return "null-id";
        if (low >= 0x8000)               return "SFX-res";
        if (low >= 0x7000)               return "STREAM-stop";
        if (low >= 0x6000)               return "STREAM-play";
        if (low >= 0x5800)               return "VOICE-res";
        if (low >= 0x5000)               return "VOICE/dialogue";
        if (low >= 0x4000)               return "SFX-stop";
        if (low >= 0x03B0 && low <= 0x03BF) return "footstep/Special";
        return "SFX-play";
    }

    void LogDarePlay(const char* via, uint32_t id, void* sound, void* actor)
    {
        char nm[160];
        SoundNameOf(sound, nm, sizeof(nm));
        const char* band = DareBandTag(id);

        if (actor != nullptr && actor == g_lastBodyActor && g_bodyFollowArmed > 0)
        {
            --g_bodyFollowArmed;
            spdlog::info("DARE BODY-FOLLOW [{}]: actor={:#x} id=0x{:08X} [{}] snd='{}'  <-- sample emitted for body actor",
                         via, reinterpret_cast<unsigned>(actor), id, band, nm);
        }

        if ((id >> 16) == 0x0023)
        {
            // Channel 0 is "Stream Channel  MultiTrack"
            int      trackCount = -1;
            uint32_t h0 = 0, h1 = 0, h2 = 0;
            if (g_FindMttChannel)
            {
                if (int* ch = g_FindMttChannel(0))
                {
                    trackCount = ch[1];
                    if (int* arr = reinterpret_cast<int*>(ch[0]))
                    {
                        if (trackCount > 0) h0 = static_cast<uint32_t>(arr[0]);
                        if (trackCount > 1) h1 = static_cast<uint32_t>(arr[1]);
                        if (trackCount > 2) h2 = static_cast<uint32_t>(arr[2]);
                    }
                }
            }
            spdlog::info("DARE {}: *** Bank-35/MTT id=0x{:08X} *** snd='{}' map '{}'  [MTT ch0 tracks={} handles=0x{:08X},0x{:08X},0x{:08X}]",
                         via, id, nm, g_currentMapName[0] ? g_currentMapName : "(none)",
                         trackCount, h0, h1, h2);
        }
        else
        {
            const char* tag = band;
            if (tag[0] == 'n' && tag[1] == 'u' && tag[2] == 'l' && tag[3] == 'l')
            {
                static bool s_nullSeen = false;
                if (!s_nullSeen)
                {
                    spdlog::info("DARE {}: id=0x{:08X} [{}] snd='{}'  (benign null-id poll; further occurrences suppressed)",
                                 via, id, band, nm);
                    s_nullSeen = true;
                }
                return;
            }
            const bool spammy = (tag[0] == 'S' && tag[1] == 'F' && tag[2] == 'X'
                                 && (tag[4] == 'p' || tag[4] == 'r'));
            if (!spammy)
            {
                spdlog::info("DARE {}: id=0x{:08X} [{}] snd='{}' map '{}'",
                             via, id, band, nm, g_currentMapName[0] ? g_currentMapName : "(none)");
            }
            else
            {
                static int s_logged = 0;
                if (s_logged < 200)
                {
                    spdlog::info("DARE {}: actor={:#x} id=0x{:08X} [{}] snd='{}'",
                                 via, reinterpret_cast<unsigned>(actor), id, band, nm);
                    ++s_logged;
                }
            }
        }
    }

    bool ReadEventGuarded(const int* rec, uint32_t out[3])
    {
        __try { out[0] = rec[0]; out[1] = rec[1]; out[2] = rec[2]; return true; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }

    // A play that faults inside the sound DLL never reaches the post-call log, so the first play of
    // each id is logged beforehand with the event record the DLL is about to use (+4 kind, +8 ref)
    void LogFirstPlay(uint32_t id, void* sound)
    {
        static std::unordered_set<uint32_t> s_seen;
        if (id == 0 || !s_seen.insert(id).second)
            return;
        const int* rec = g_hookGetEvtHandle ? g_hookGetEvtHandle.stdcall<int*>(static_cast<int>(id)) : nullptr;
        uint32_t f[3] = { 0, 0, 0 };
        const bool readable = rec && ReadEventGuarded(rec, f);
        char nm[160];
        SoundNameOf(sound, nm, sizeof(nm));
        spdlog::info("DARE first-play: id=0x{:08X} snd='{}' event={:#x} kind={} ref=0x{:08X}{}",
                     id, nm, reinterpret_cast<uintptr_t>(rec), f[1], f[2],
                     rec ? (readable ? "" : "  (event unreadable)") : "  (no event)");
    }

    int __fastcall PlaySoundW_Detour(void* thisptr, void* edx, void* actor, void* sound, int flags)
    {
        const uint32_t dareId = DareIdOfSound(sound);
        LogFirstPlay(dareId, sound);
        const int r = g_hookPlaySoundW.unsafe_fastcall<int>(thisptr, edx, actor, sound, flags);
        // After the original, so the request exists for Subtitles and the MTT track count reflects it
        LogDarePlay("PlaySoundW", dareId, sound, actor);
        Subtitles::OnSoundPlayed(dareId);
        return r;
    }

    void __fastcall AddRequest_Detour(void* thisptr, void* edx, void* actor, void* sound, int flags, float prio)
    {
        const uint32_t dareId = DareIdOfSound(sound);
        LogFirstPlay(dareId, sound);
        g_hookAddRequest.unsafe_fastcall<void>(thisptr, edx, actor, sound, flags, prio);
        LogDarePlay("AddRequest", dareId, sound, actor);
        Subtitles::OnSoundPlayed(dareId);
    }

    SafetyHookInline g_hookGetActorSwitch{};

    const char* GaitSelTag(long s)
    {
        switch (s)
        {
        case 0:  return "PIVOT";
        case 1:  return "SNEAK";
        case 2:  return "WALK";
        case 3:  return "SNEAK-RUN";
        case 4:  return "RUN";
        case 6:  return "LAND";
        case 7:  return "QUIET-LAND";
        case 8:  return "BODY";
        default: return "other";
        }
    }

    long __stdcall GetActorSwitch_Detour(long actor, long query)
    {
        const long sel = g_hookGetActorSwitch.stdcall<long>(actor, query);
        // query 1 = FisherMove master gait switch
        if (query == 1)
        {
            static long s_lastSel = -999;
            if (sel == 8 || sel != s_lastSel)
            {
                s_lastSel = sel;
                const long anim = ReadPlayingAnimFName(actor);
                spdlog::info("DARE gait: GetActorSwitch(actor={:#x}, query=1) -> {} ({})  animFName=0x{:08x}",
                             static_cast<unsigned>(actor), sel, GaitSelTag(sel),
                             static_cast<unsigned>(anim));
            }
            if (sel == 8)
            {
                g_lastBodyActor   = reinterpret_cast<void*>(actor);
                g_bodyFollowArmed = 8;
            }
        }
        return sel;
    }

    using GetEvtHandleFn = int* (__stdcall*)(int editorId);

    int* __stdcall GetEvtHandle_Detour(int editorId)
    {
        int* r = g_hookGetEvtHandle.stdcall<int*>(editorId);
        const uint32_t id  = static_cast<uint32_t>(editorId);
        const uint32_t low = id & 0xFFFF;
        if ((low >= 0x5000 && low < 0x6000) || !r)
        {
            spdlog::log(r ? spdlog::level::info : spdlog::level::warn,
                         "DARE RESOLVE: editorId=0x{:08X} [{}] -> handle=0x{:08X}  {}",
                         id, DareBandTag(id),
                         reinterpret_cast<uintptr_t>(r),
                         r ? "HIT" : "*** MISS (not in any loaded bank) ***");
        }
        return r;
    }

    SafetyHookInline g_hookStaticLoadObject{};

    bool NameHasSpecialPackage(const uint16_t* name)
    {
        static const uint16_t kSpecialDot[8] = { 'S','p','e','c','i','a','l','.' };
        if (!name)
            return false;
        for (int i = 0; i < 8; ++i)
            if (name[i] != kSpecialDot[i])
                return false;
        return true;
    }

    // SetMapDependentEvents derives the camera voice region from the map name's first char, tying it to the
    // music region; LevelInfo.Country (MC_None, MC_USA, MC_China, MC_Georgia, MC_Russia) overrides it
    constexpr int kCameraRegionIndex = 19;

    bool NameHasCameraPackage(const uint16_t* name)
    {
        static const uint16_t kCameraPrefix[] = {
            'C','a','m','e','r','a','.','P','l','a','y','_','R','a','n','d','o','m','_' };
        if (!name)
            return false;
        for (int i = 0; i < kCameraRegionIndex; ++i)
            if (name[i] != kCameraPrefix[i])
                return false;
        return true;
    }

    bool IsRegionCode(const uint16_t* p)
    {
        return (p[0] == 'U' && p[1] == 'S')
            || (p[0] == 'C' && p[1] == 'H')
            || (p[0] == 'G' && p[1] == 'E')
            || (p[0] == 'R' && p[1] == 'U');
    }

    namespace cam
    {
        // UObject / UStruct layout, same as ScriptBoolReader
        constexpr unsigned kUObjNameOffset       = 0x20;
        constexpr unsigned kUObjClassOffset      = 0x24;
        constexpr unsigned kUStructChildrenOff   = 0x38;
        constexpr unsigned kUFieldNextOff        = 0x30;
        constexpr unsigned kUPropertyOffsetField = 0x44;

        // The viewport -> XLevel -> Actors(0) chain SetMapDependentEvents itself uses
        constexpr unsigned kViewportGlobalRVA    = 0xccd0;
        constexpr unsigned kViewportField34      = 0x34;
        constexpr unsigned kViewportField70      = 0x70;
        constexpr unsigned kLevelActorsData      = 0x2c;
        constexpr unsigned kLevelActorsCount     = 0x30;

        bool IsValidPtr(const void* p)
        {
            const uintptr_t v = reinterpret_cast<uintptr_t>(p);
            return v >= 0x00010000u && v < 0x80000000u;
        }

        void(__fastcall* g_FNameCtor)(int*, void*, const wchar_t*, int) = nullptr;
        int      g_countryFNameIdx     = 0;
        void*    g_resolvedClass       = nullptr;
        bool     g_hasOffset           = false;
        uint16_t g_offset              = 0;

        const wchar_t* ResolveRegion()
        {
            if (g_GameDLLs.DareAudio == nullptr || g_GameDLLs.Core == nullptr)
                return nullptr;

            const uintptr_t daBase = reinterpret_cast<uintptr_t>(g_GameDLLs.DareAudio);
            void* viewport = *reinterpret_cast<void**>(daBase + kViewportGlobalRVA);
            if (!IsValidPtr(viewport)) return nullptr;

            void* a = *reinterpret_cast<void**>(reinterpret_cast<char*>(viewport) + kViewportField34);
            if (!IsValidPtr(a)) return nullptr;
            void* level = *reinterpret_cast<void**>(reinterpret_cast<char*>(a) + kViewportField70);
            if (!IsValidPtr(level)) return nullptr;

            const int count = *reinterpret_cast<int*>(reinterpret_cast<char*>(level) + kLevelActorsCount);
            void** actors = *reinterpret_cast<void***>(reinterpret_cast<char*>(level) + kLevelActorsData);
            if (count < 1 || !IsValidPtr(actors)) return nullptr;

            void* levelInfo = actors[0];
            if (!IsValidPtr(levelInfo)) return nullptr;

            void* uclass = *reinterpret_cast<void**>(reinterpret_cast<char*>(levelInfo) + kUObjClassOffset);
            if (!IsValidPtr(uclass)) return nullptr;

            if (uclass != g_resolvedClass)
            {
                g_resolvedClass = uclass;
                g_hasOffset     = false;

                if (g_FNameCtor == nullptr)
                    g_FNameCtor = reinterpret_cast<decltype(g_FNameCtor)>(GetProcAddress(
                        g_GameDLLs.Core, "??0FName@@QAE@PBGW4EFindName@@@Z"));
                if (g_FNameCtor == nullptr)
                    return nullptr;
                if (g_countryFNameIdx == 0)
                    g_FNameCtor(&g_countryFNameIdx, nullptr, L"Country", 1 /* FNAME_Add */);
                if (g_countryFNameIdx == 0)
                    return nullptr;

                void* child = *reinterpret_cast<void**>(
                    reinterpret_cast<char*>(uclass) + kUStructChildrenOff);
                int walked = 0;
                while (IsValidPtr(child) && walked < 4096)
                {
                    const int childNameIdx = *reinterpret_cast<int*>(
                        reinterpret_cast<char*>(child) + kUObjNameOffset);
                    if (childNameIdx == g_countryFNameIdx)
                    {
                        g_offset    = *reinterpret_cast<uint16_t*>(
                            reinterpret_cast<char*>(child) + kUPropertyOffsetField);
                        g_hasOffset = true;
                        spdlog::info("CameraRegion: resolved LevelInfo.Country offset=0x{:x} "
                                     "(class=0x{:08x})", g_offset,
                                     reinterpret_cast<uintptr_t>(uclass));
                        break;
                    }
                    child = *reinterpret_cast<void**>(
                        reinterpret_cast<char*>(child) + kUFieldNextOff);
                    ++walked;
                }
                if (!g_hasOffset)
                    spdlog::warn("CameraRegion: 'Country' UByteProperty not found on "
                                 "LevelInfo class 0x{:08x} (walked {}) — passthrough.",
                                 reinterpret_cast<uintptr_t>(uclass), walked);
            }

            if (!g_hasOffset)
                return nullptr;

            const uint8_t ord = *reinterpret_cast<uint8_t*>(
                reinterpret_cast<char*>(levelInfo) + g_offset);
            switch (ord)
            {
                case 1: return L"US"; // MC_USA
                case 2: return L"CH"; // MC_China
                case 3: return L"GE"; // MC_Georgia
                case 4: return L"RU"; // MC_Russia
                default: return nullptr; // MC_None / unknown
            }
        }
    }

    void* __cdecl StaticLoadObject_Detour(void* cls, void* outer, const uint16_t* name,
                                          const uint16_t* filename, uint32_t loadFlags,
                                          void* sandbox)
    {
        // Region-swapped camera USounds resolve against the cameravoice events reDARE grafts into the map's LM0
        if (NameHasCameraPackage(name))
        {
            const wchar_t* wname  = reinterpret_cast<const wchar_t*>(name);
            const uint16_t* slot  = name + kCameraRegionIndex;
            const wchar_t* region = cam::ResolveRegion();

            static int s_camLogged = 0;
            const bool doLog = (s_camLogged < 32);

            if (region != nullptr)
            {
                wchar_t camName[256];
                bool    rebuilt = false;

                if (IsRegionCode(slot))
                {
                    // Stock map first chars 0-5 already produce a region code
                    if (slot[0] != static_cast<uint16_t>(region[0]) ||
                        slot[1] != static_cast<uint16_t>(region[1]))
                    {
                        wcsncpy_s(camName, wname, _TRUNCATE);
                        camName[kCameraRegionIndex]     = region[0];
                        camName[kCameraRegionIndex + 1] = region[1];
                        rebuilt = true;
                    }
                }
                else
                {
                    // Other first chars hit the binder's default case and produce no region code
                    const wchar_t* suffix = wname + kCameraRegionIndex;
                    wmemcpy(camName, wname, kCameraRegionIndex);
                    camName[kCameraRegionIndex]     = region[0];
                    camName[kCameraRegionIndex + 1] = region[1];
                    wcscpy_s(camName + kCameraRegionIndex + 2,
                             256 - (kCameraRegionIndex + 2), suffix);
                    rebuilt = true;
                }

                if (rebuilt)
                {
                    void* camResult = g_hookStaticLoadObject.ccall<void*>(
                        cls, outer, reinterpret_cast<const uint16_t*>(camName),
                        filename, loadFlags, sandbox);

                    if (doLog)
                    {
                        char from[160] = { 0 }, to[160] = { 0 };
                        WideCharToMultiByte(CP_ACP, 0, wname, -1, from, sizeof(from) - 1, nullptr, nullptr);
                        WideCharToMultiByte(CP_ACP, 0, camName, -1, to, sizeof(to) - 1, nullptr, nullptr);
                        unsigned editorId = 0;
                        if (camResult)
                            editorId = *reinterpret_cast<unsigned*>(reinterpret_cast<char*>(camResult) + 0x30);
                        spdlog::info("CameraRegion: '{}' -> '{}' ({})  load={}  editorId=0x{:x}",
                                     from, to, IsRegionCode(slot) ? "overwrite" : "insert",
                                     camResult ? "OK" : "NULL(object absent from Camera.uax)",
                                     editorId);
                        ++s_camLogged;
                    }

                    return camResult;
                }
            }
            else if (doLog)
            {
                char from[160] = { 0 };
                WideCharToMultiByte(CP_ACP, 0, wname, -1, from, sizeof(from) - 1, nullptr, nullptr);
                spdlog::info("CameraRegion: passthrough '{}' (region=none(MC_None/unresolved), slotIsCode={})",
                             from, IsRegionCode(slot));
                ++s_camLogged;
            }
        }

        // Stock Special.uax keeps entries for cut map prefixes (e.g. 3_2_1) whose switches target samples a restored
        // map's bank lacks, so a map with its own sound folder prefers Special_<MapName>.uax
        const bool soundMapDiffers =
            g_soundMapName[0] != '\0' && _stricmp(g_soundMapName, g_currentMapName) != 0;
        const bool mapHasOwnFolder =
            MapFolderExists(g_currentMapName) ||
            (soundMapDiffers && MapFolderExists(g_soundMapName));

        if (g_currentMapName[0] != '\0' && NameHasSpecialPackage(name) && mapHasOwnFolder)
        {
            // Play-in-editor loads the level as "Autoplay" and the binder appends first5 of that, so use SoundMapName
            const char* realMap = soundMapDiffers ? g_soundMapName : g_currentMapName;

            wchar_t wmap[128] = { 0 };
            const int mapLen = MultiByteToWideChar(CP_ACP, 0, realMap, -1, wmap, 128);
            if (mapLen > 0)
            {
                const wchar_t* innerSrc = reinterpret_cast<const wchar_t*>(name) + 8;

                // Only the Play_Switch_ variants carry the map suffix
                static const wchar_t kPlaySwitch[] = L"Play_Switch_";
                const bool isSwitch = (wcsncmp(innerSrc, kPlaySwitch, 12) == 0);

                wchar_t inner[200];
                if (soundMapDiffers && isSwitch)
                {
                    // mapLen includes the terminating NUL
                    const int innerLen = static_cast<int>(wcslen(innerSrc));
                    const int loadedLen = static_cast<int>(strlen(g_currentMapName));
                    const int dropLen  = loadedLen < 5 ? loadedLen : 5;
                    const int addLen   = (mapLen - 1) < 5 ? (mapLen - 1) : 5;
                    const int keep     = innerLen >= dropLen ? innerLen - dropLen : innerLen;
                    _snwprintf_s(inner, 200, _TRUNCATE, L"%.*s%.*s", keep, innerSrc, addLen, wmap);
                }
                else
                {
                    wcsncpy_s(inner, innerSrc, _TRUNCATE);
                }

                // Must match MintFootstepSpecialPackage in SoundEditor.h
                wchar_t altName[256];
                const int written = _snwprintf_s(
                    altName, 256, _TRUNCATE, L"Special_%s.%s", wmap, inner);
                if (written > 0)
                {
                    void* alt = g_hookStaticLoadObject.ccall<void*>(
                        cls, outer, reinterpret_cast<const uint16_t*>(altName),
                        filename, loadFlags, sandbox);
                    if (alt)
                    {
                        static int s_logged = 0;
                        if (s_logged < 16)
                        {
                            char narrow[160] = { 0 };
                            WideCharToMultiByte(CP_ACP, 0, reinterpret_cast<const wchar_t*>(name),
                                                -1, narrow, sizeof(narrow) - 1, nullptr, nullptr);
                            spdlog::info("SpecialPrefer: '{}' -> Special_{}.uax (per-map wins over stock Special.uax)",
                                         narrow, realMap);
                            ++s_logged;
                        }
                        return alt;
                    }
                }
            }
        }

        return g_hookStaticLoadObject.ccall<void*>(
            cls, outer, name, filename, loadFlags, sandbox);
    }

}

void MapSoundFolders::Initialize()
{
    spdlog::info("MapSoundFolders: Initializing Engine.dll hook...");

    if (g_GameDLLs.Engine == nullptr)
    {
        spdlog::warn("MapSoundFolders: Engine.dll handle is null; skipping.");
        return;
    }

    // UGameEngine::LoadMap (Engine.dll 0x103e98b0)
    if (uint8_t* p = Memory::PatternScan(g_GameDLLs.Engine,
            "55 8B EC 83 E4 F8 81 EC 44 0E 00 00 53 56 8B 75 0C 8B D9 57",
            "MapSoundFolders: Hook 1 pattern"))
    {
        g_hookCaptureMapName = safetyhook::create_inline(p, LoadMap_Detour);
        LOG_HOOK(g_hookCaptureMapName, "MapSoundFolders: Hook 1 (map-name capture)");
    }
    else
    {
        spdlog::warn("MapSoundFolders: Hook 1 pattern not found — per-map sound folders inactive.");
    }
}

void MapSoundFolders::InitDareAudioHooks()
{
    spdlog::info("MapSoundFolders: Initializing DareAudio.dll hook...");

    if (g_GameDLLs.DareAudio == nullptr)
    {
        spdlog::warn("MapSoundFolders: DareAudio.dll handle is null; skipping.");
        return;
    }

    // SNDDSound3DDLL_VBR +0x2740 FindMttChannel, +0x2630 RegisterMttChannels, +0x146F0 GetMttChannelTrack
    if (g_GameDLLs.SNDDSound3DDLL_VBR)
    {
        const auto sndBase = reinterpret_cast<uintptr_t>(g_GameDLLs.SNDDSound3DDLL_VBR);
        g_FindMttChannel    = reinterpret_cast<FindMttChannelFn>(sndBase + 0x2740);
        g_hookMttRegister   = safetyhook::create_inline(reinterpret_cast<void*>(sndBase + 0x2630), MttRegister_Detour);
        g_hookMttTrackQuery = safetyhook::create_inline(reinterpret_cast<void*>(sndBase + 0x146F0), MttTrackQuery_Detour);
        LOG_HOOK(g_hookMttRegister,   "MTT: channel-register log hook (+0x2630)");
        LOG_HOOK(g_hookMttTrackQuery, "MTT: empty-channel track-query fix (+0x146F0)");
    }
    else
    {
        spdlog::warn("MTT fix: SNDDSound3DDLL_VBR handle null; empty-channel fix inactive.");
    }

    // +0x5A40 is the bank-load worker; ReLoadData calls it directly rather than through _SND_fn_bLoadMap
    if (g_GameDLLs.SNDDSound3DDLL_VBR)
    {
        const auto sndBase = reinterpret_cast<uintptr_t>(g_GameDLLs.SNDDSound3DDLL_VBR);
        g_hookLoadMapWorker = safetyhook::create_inline(reinterpret_cast<void*>(sndBase + 0x5A40), LoadMapWorker_Detour);
        LOG_HOOK(g_hookLoadMapWorker, "DARE diag: bank-load (LoadMap) logging (+0x5A40)");

        FARPROC pResolve = GetProcAddress(g_GameDLLs.SNDDSound3DDLL_VBR, "_SND_fn_hGetSoundEventHandleFromEditorId@4");
        if (!pResolve)
            pResolve = reinterpret_cast<FARPROC>(sndBase + 0x3770);
        if (pResolve)
        {
            g_hookGetEvtHandle = safetyhook::create_inline(reinterpret_cast<void*>(pResolve), GetEvtHandle_Detour);
            LOG_HOOK(g_hookGetEvtHandle, "DARE diag: event-id resolver HIT/MISS logging (hGetSoundEventHandleFromEditorId)");
        }
    }

    if (g_GameDLLs.SNDext_VBR)
    {
        FARPROC pStart = GetProcAddress(g_GameDLLs.SNDext_VBR, "_SND_fn_vStartStreamAsyncSnd@12");
        if (!pStart)
            pStart = GetProcAddress(g_GameDLLs.SNDext_VBR, MAKEINTRESOURCEA(31));
        if (pStart)
        {
            g_hookStartStreamAsync = safetyhook::create_inline(reinterpret_cast<void*>(pStart), StartStreamAsync_Detour);
            LOG_HOOK(g_hookStartStreamAsync, "DARE diag: stream start offset/len logging (vStartStreamAsyncSnd)");
        }
        else
        {
            spdlog::warn("DARE diag: could not resolve _SND_fn_vStartStreamAsyncSnd@12; stream offset/len logging inactive.");
        }
    }
    else
    {
        spdlog::warn("DARE diag: SNDext_VBR handle null; stream offset/len logging inactive.");
    }

    if (g_GameDLLs.DareAudio)
    {
        const auto daBase = reinterpret_cast<uintptr_t>(g_GameDLLs.DareAudio);
        g_hookPlaySoundW = safetyhook::create_inline(reinterpret_cast<void*>(daBase + 0x21f0), PlaySoundW_Detour);
        g_hookAddRequest = safetyhook::create_inline(reinterpret_cast<void*>(daBase + 0x2090), AddRequest_Detour);
        g_hookGetActorSwitch = safetyhook::create_inline(reinterpret_cast<void*>(daBase + 0x3b20), GetActorSwitch_Detour);
        LOG_HOOK(g_hookPlaySoundW, "DARE diag: PlaySoundW event-id logging (+0x21f0)");
        LOG_HOOK(g_hookAddRequest, "DARE diag: AddRequest event-id logging (+0x2090)");
        LOG_HOOK(g_hookGetActorSwitch, "DARE diag: GetActorSwitch gait-selector logging (+0x3b20)");
    }

    if (g_GameDLLs.Core)
    {
        // UObject::StaticLoadObject (Core.dll 0x101649c0)
        if (uint8_t* p = Memory::PatternScan(g_GameDLLs.Core,
                "55 8B EC 6A FF 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 64 89 25 00 00 00 00 "
                "83 EC 20 A1 ?? ?? ?? ?? 53 56 57 33 FF 40 83 F8 01 89 65 F0 89 7D EC "
                "A3 ?? ?? ?? ?? 75 11 8B 0D ?? ?? ?? ?? 33 C0 3B CF 7E 05 40 3B C1 7C FB 6A",
                "MapSoundFolders: StaticLoadObject pattern"))
        {
            g_hookStaticLoadObject = safetyhook::create_inline(p, StaticLoadObject_Detour);
            LOG_HOOK(g_hookStaticLoadObject, "MapSoundFolders: Special_<MapName>.uax fallback (StaticLoadObject)");
        }
        else
        {
            spdlog::warn("MapSoundFolders: StaticLoadObject pattern not found — per-map Special package fallback inactive.");
        }
    }
    else
    {
        spdlog::warn("MapSoundFolders: Core.dll handle null — per-map Special package fallback inactive.");
    }

    if (g_GameDLLs.SNDDSound3DDLL_VBR)
    {
        g_AddRootDirectory = reinterpret_cast<AddRootDirectoryFn>(
            GetProcAddress(g_GameDLLs.SNDDSound3DDLL_VBR, "_SND_fn_vAddRootDirectory@4"));
        if (!g_AddRootDirectory)
            g_AddRootDirectory = reinterpret_cast<AddRootDirectoryFn>(
                GetProcAddress(g_GameDLLs.SNDDSound3DDLL_VBR, MAKEINTRESOURCEA(138)));
    }

    if (!g_AddRootDirectory)
    {
        spdlog::error("MapSoundFolders: could not resolve _SND_fn_vAddRootDirectory; DareAudio hook aborted.");
        return;
    }

    if (g_GameDLLs.SNDDSound3DDLL_VBR)
    {
        g_LoadMapExport = reinterpret_cast<LoadMapExportFn>(
            GetProcAddress(g_GameDLLs.SNDDSound3DDLL_VBR, "_SND_fn_bLoadMap@4"));
        if (!g_LoadMapExport)
            g_LoadMapExport = reinterpret_cast<LoadMapExportFn>(
                GetProcAddress(g_GameDLLs.SNDDSound3DDLL_VBR, MAKEINTRESOURCEA(27)));
    }
    if (!g_LoadMapExport)
        spdlog::warn("MapSoundFolders: could not resolve _SND_fn_bLoadMap@4; 'fix' reload disabled.");

    // UDareAudioSubsystem::ReLoadData (DareAudio.dll 0x10001e00)
    g_ReLoadData = reinterpret_cast<ReLoadDataFn>(
        reinterpret_cast<uintptr_t>(g_GameDLLs.DareAudio) + 0x1e00u);

    // UDareAudioSubsystem::LoadData (DareAudio.dll 0x10001c20)
    if (uint8_t* p = Memory::PatternScan(g_GameDLLs.DareAudio,
            "55 8B EC 81 EC 98 00 00 00 8B 15 ?? ?? ?? ?? 53 56 57",
            "MapSoundFolders: Hook 2 pattern"))
    {
        g_hookLoadData = safetyhook::create_inline(p, LoadData_Detour);
        LOG_HOOK(g_hookLoadData, "MapSoundFolders: Hook 2 (LoadData root inject)");
    }
    else
    {
        spdlog::warn("MapSoundFolders: Hook 2 pattern not found — per-map sound folders inactive.");
    }

    // UDareAudioSubsystem::LoadMap (DareAudio.dll 0x10001fd0)
    if (uint8_t* p = Memory::PatternScan(g_GameDLLs.DareAudio,
            "55 8B EC 8B 45 0C 53 56 57 85 C0 8B 45 08",
            "MapSoundFolders: Hook 3 pattern"))
    {
        g_hookLoadMapBank = safetyhook::create_inline(p, LoadMapBank_Detour);
        LOG_HOOK(g_hookLoadMapBank, "MapSoundFolders: Hook 3 (LoadMap bank-load + SoundMapName)");
    }
    else
    {
        spdlog::warn("MapSoundFolders: Hook 3 pattern not found — cross-map fallback inactive.");
    }
}
