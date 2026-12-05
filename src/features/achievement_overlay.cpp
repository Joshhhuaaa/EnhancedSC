#include "stdafx.h"
#include "achievement_overlay.hpp"
#include "achievement_table.hpp"

#include "common.hpp"
#include "enhanced_profile.hpp"
#include "hook_dlls.hpp"
#include "logging.hpp"
#include "resolution.hpp"
#include "script_bool_reader.hpp"
#include "sdl_controller.hpp"
#include "wrapper_link.hpp"

#include <d3d9.h>
#include <wincodec.h>
#include <mmsystem.h>
#include <cfloat>
#include <cmath>

#include "imgui.h"
#include "imgui_impl_dx9.h"
#include "imgui_impl_win32.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace
{
    constexpr int kCount   = AchievementTable::kCount;
    constexpr int kTracked = EnhancedProfile::kAchievementCount;

    constexpr const wchar_t* kConfigBool  = L"bAchievementSupport";
    constexpr const wchar_t* kNotifyBool  = L"bAchievementNotifications";
    constexpr int            kNativeIndex = 2340; // EchelonGameInfo.GetAchievementGoal
    constexpr int            kNativeShowIndex = 2341; // EchelonGameInfo.ShowAchievementList
    constexpr uint8_t        kEX_DebugInfo = 0x42;

    constexpr unsigned long long kToastSlideMs = 350;
    constexpr unsigned long long kToastHoldMs  = 5500;
    constexpr unsigned long long kToastTotalMs = 6200;
    constexpr unsigned long long kCursorIdleHideMs = 3000;
    constexpr unsigned long long kRenderStaleMs = 500;

    constexpr ImVec4 Rgb(int r, int g, int b, float a = 1.0f) { return ImVec4(r / 255.0f, g / 255.0f, b / 255.0f, a); }
    const ImVec4 kColGreen        = Rgb(61, 82, 47);
    const ImVec4 kColBrightGreen  = Rgb(70, 90, 55);
    const ImVec4 kColBarFill      = Rgb(96, 140, 72);
    const ImVec4 kColTrack        = Rgb(61, 82, 47, 0.54f);
    const ImVec4 kColProgress     = Rgb(236, 237, 168);
    const ImVec4 kColText         = Rgb(255, 255, 255);
    const ImVec4 kColTextDim      = Rgb(200, 200, 200);
    const ImVec4 kColNameLocked   = Rgb(217, 217, 217);
    const ImVec4 kColOnFill       = Rgb(20, 30, 15);
    const ImVec4 kColPanel        = Rgb(35, 35, 35);
    const ImVec4 kColPanelEdge    = Rgb(90, 90, 90);

    constexpr int kVisibleRows = 10;

    enum Filter { Filter_All, Filter_Unlocked, Filter_Locked };
    constexpr const char* kFilterLabels[] = { "All", "Unlocked", "Locked" };

    constexpr float kPadFlick           = 0.5f;
    constexpr float kPadScrollRowsPerSec = 12.0f;

    constexpr float kFadeMs = 180.0f;
    constexpr float kDimAlpha = 0.45f;

    constexpr unsigned kUObjectNameOffset     = 0x20;
    constexpr unsigned kUObjectClassOffset    = 0x24;
    constexpr unsigned kUFieldNextOffset      = 0x30;
    constexpr unsigned kUStructChildrenOffset = 0x38;
    constexpr unsigned kUPropertyOffsetField  = 0x44;

    struct FFrame
    {
        void*    VTable;
        void*    Node;
        void*    Object;
        uint8_t* Code;
        uint8_t* Locals;
    };
    using Native = void(__fastcall*)(void* Self, void* Edx, FFrame& Stack, void* Result);

    void(__fastcall* g_FFrameStep)(FFrame*, void*, void*, void*) = nullptr;
    uint8_t(__cdecl* g_GRegisterNative)(int, Native*) = nullptr;
    Native* g_GNatives = nullptr;
    Native  g_execUndefined = nullptr;
    void(__fastcall* g_FNameCtor)(int*, void*, const wchar_t*, int) = nullptr;
    const wchar_t*(__cdecl* g_Localize)(const wchar_t*, const wchar_t*, const wchar_t*, const wchar_t*, int) = nullptr;

    template <typename T>
    T CoreSym(const char* mangled)
    {
        return reinterpret_cast<T>(GetProcAddress(g_GameDLLs.Core, mangled));
    }

    bool IsValidPtr(const void* p)
    {
        const uintptr_t v = reinterpret_cast<uintptr_t>(p);
        return v >= 0x00010000u && v < 0x80000000u;
    }

    void* g_playerController = nullptr;

    // First keyboard key whose binding is "Achievements", 0 if none. EInputKey keyboard values are virtual-key codes;
    // below 0x08 are mouse buttons and from 0xC4 analog/joystick keys.
    uint8_t FindAchievementKey()
    {
        struct FStringRaw
        {
            const wchar_t* data;
            int            num;
            int            max;
        };
        __try
        {
            void* viewport = *reinterpret_cast<void**>(static_cast<char*>(g_playerController) + 0x39C); // APlayerController::Player
            if (!IsValidPtr(viewport))
                return 0;
            char* input = *reinterpret_cast<char**>(static_cast<char*>(viewport) + 0x60); // UViewport::Input
            if (!IsValidPtr(input))
                return 0;
            for (int key = 0x08; key < 0xC4; ++key)
            {
                const FStringRaw* binding = reinterpret_cast<const FStringRaw*>(input + 0x2B0 + key * 12); // UInput::Bindings
                if (binding->num == 13 && IsValidPtr(binding->data) && _wcsicmp(binding->data, L"Achievements") == 0)
                    return static_cast<uint8_t>(key);
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
        return 0;
    }

    // Own class only, no super walk.
    bool ResolveOffset(void* obj, const wchar_t* name, uint16_t& out)
    {
        if (!IsValidPtr(obj) || g_FNameCtor == nullptr)
            return false;

        int fname = 0;
        g_FNameCtor(&fname, nullptr, name, 1 /* FNAME_Add */);
        if (fname == 0)
            return false;

        void* uclass = *reinterpret_cast<void* const*>(static_cast<char*>(obj) + kUObjectClassOffset);
        if (!IsValidPtr(uclass))
            return false;

        void* child = *reinterpret_cast<void**>(static_cast<char*>(uclass) + kUStructChildrenOffset);
        for (int walked = 0; IsValidPtr(child) && walked < 4096; ++walked)
        {
            if (*reinterpret_cast<int*>(static_cast<char*>(child) + kUObjectNameOffset) == fname)
            {
                out = *reinterpret_cast<uint16_t*>(static_cast<char*>(child) + kUPropertyOffsetField);
                return true;
            }
            child = *reinterpret_cast<void**>(static_cast<char*>(child) + kUFieldNextOffset);
        }
        return false;
    }

    struct Icon
    {
        IDirect3DTexture9* tex = nullptr;
    };

    struct Toast
    {
        int                id;
        unsigned long long start;
        unsigned int       uid;
        float              height;
        float              animY;
        bool               placed;
    };

    bool g_nativeRegistered = false;
    bool g_showNativeRegistered = false;
    bool g_wrapperRegistered = false;
    bool g_visible = false;

    uint8_t  g_status[kCount]   = {};
    uint8_t  g_progress[kCount] = {};
    uint8_t  g_pending[kCount]  = {};
    uint32_t g_generation = 0;
    bool     g_resync = false;

    uint16_t g_playerStatsOffset = 0;
    uint16_t g_achPendingOffset  = 0;
    bool     g_pendingResolved   = false;
    bool     g_pendingWarned     = false;

    std::vector<Toast> g_toasts;
    unsigned int g_toastNextId = 1;

    std::string g_names[kCount];
    std::string g_descs[kCount];
    bool g_textLoaded = false;

    Icon g_icons[kCount];
    bool g_iconsLoaded = false;

    std::vector<char> g_unlockSound; // must outlive async playback

    HHOOK g_msgHook = nullptr;
    unsigned long long g_lastMouseInputTick = 0;
    unsigned long long g_lastDrawTick = 0;

    IDirect3DDevice9* g_device = nullptr;
    HWND  g_hwnd = nullptr;
    bool  g_imguiInitialized = false;
    bool  g_deviceLost = false;
    float g_uiScale = 1.0f;
    float g_pendingScale = 0.0f;
    float g_savedScrollY = 0.0f;
    float g_fade = 0.0f;
    unsigned long long g_fadeTick = 0;
    bool  g_restoreScroll = false;
    int   g_restoreScrollFrames = 0;

    bool  g_padSync = true;             // adopt the pad's state without acting on it
    bool  g_padCancelHeld = false;
    bool  g_padPrevTabHeld = false;
    bool  g_padNextTabHeld = false;
    int   g_padTabDir = 0;
    bool  g_padPageUpHeld = false;
    bool  g_padPageDownHeld = false;
    int   g_padTabWanted = -1;
    int   g_padPages = 0;
    float g_padScrollRows = 0.0f;
    int   g_filter = 0;

    // Device refs held by our D3D9 objects, reported to the wrapper's InternalDeviceRefs.
    LONG g_refs = 0;

    ULONG DeviceRefs(IDirect3DDevice9* dev)
    {
        dev->AddRef();
        return dev->Release();
    }

    template <typename F>
    void Counted(IDirect3DDevice9* dev, F&& op)
    {
        if (dev == nullptr) // Orphaned device, our objects may hold its last references
        {
            op();
            return;
        }
        const ULONG before = DeviceRefs(dev);
        op();
        const ULONG after = DeviceRefs(dev);
        g_refs += static_cast<LONG>(after) - static_cast<LONG>(before);
    }

    bool Enabled()
    {
        return ScriptBoolReader::Read(kConfigBool);
    }

    bool IsRendering()
    {
        return g_lastDrawTick != 0 && GetTickCount64() - g_lastDrawTick < kRenderStaleMs;
    }

    void LoadText()
    {
        if (g_textLoaded || g_Localize == nullptr)
            return;
        g_textLoaded = true;

        for (int i = 0; i < kCount; ++i)
        {
            const std::wstring stem = AchievementTable::kEntries[i].enumName;
            const wchar_t* name = g_Localize(L"Achievements", (stem + L"_Name").c_str(), L"Localization\\Enhanced", nullptr, 1);
            g_names[i] = name ? Util::WideToUTF8(name) : std::string(); // Localize reuses its buffer
            const wchar_t* desc = g_Localize(L"Achievements", (stem + L"_Desc").c_str(), L"Localization\\Enhanced", nullptr, 1);
            g_descs[i] = desc ? Util::WideToUTF8(desc) : std::string();
            if (g_names[i].empty())
                g_names[i] = Util::WideToUTF8(stem);
        }
    }

    bool LoadIconTexture(IDirect3DDevice9* dev, const std::filesystem::path& path, int targetSize, Icon& out)
    {
        static bool s_comInit = false;
        if (!s_comInit)
        {
            const HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
            if (FAILED(hr) && hr != RPC_E_CHANGED_MODE)
                return false;
            s_comInit = true;
        }

        IWICImagingFactory* factory = nullptr;
        if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))))
            return false;

        bool ok = false;
        IWICBitmapDecoder* decoder = nullptr;
        IWICBitmapFrameDecode* frame = nullptr;
        IWICBitmapScaler* scaler = nullptr;
        IWICFormatConverter* conv = nullptr;
        IDirect3DTexture9* tex = nullptr;

        if (SUCCEEDED(factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder)) &&
            SUCCEEDED(decoder->GetFrame(0, &frame)) && SUCCEEDED(factory->CreateFormatConverter(&conv)))
        {
            IWICBitmapSource* src = frame;
            if (targetSize > 0 && SUCCEEDED(factory->CreateBitmapScaler(&scaler)) &&
                SUCCEEDED(scaler->Initialize(frame, targetSize, targetSize, WICBitmapInterpolationModeFant)))
                src = scaler;

            if (SUCCEEDED(conv->Initialize(src, GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom)))
            {
                UINT w = 0, h = 0;
                conv->GetSize(&w, &h);
                if (w > 0 && h > 0 && SUCCEEDED(dev->CreateTexture(w, h, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &tex, nullptr)))
                {
                    D3DLOCKED_RECT rect{};
                    if (SUCCEEDED(tex->LockRect(0, &rect, nullptr, 0)))
                    {
                        const HRESULT cp = conv->CopyPixels(nullptr, static_cast<UINT>(rect.Pitch), static_cast<UINT>(rect.Pitch) * h, static_cast<BYTE*>(rect.pBits));
                        tex->UnlockRect(0);
                        if (SUCCEEDED(cp))
                        {
                            out.tex = tex;
                            ok = true;
                        }
                    }
                }
            }
        }

        if (!ok && tex) tex->Release();
        if (conv) conv->Release();
        if (scaler) scaler->Release();
        if (frame) frame->Release();
        if (decoder) decoder->Release();
        factory->Release();
        return ok;
    }

    void ReleaseIcons(IDirect3DDevice9* dev)
    {
        if (!g_iconsLoaded)
            return;
        Counted(dev, [&]
        {
            for (Icon& icon : g_icons)
            {
                if (icon.tex) icon.tex->Release();
                icon.tex = nullptr;
            }
        });
        g_iconsLoaded = false;
    }

    void LoadIcons(IDirect3DDevice9* dev)
    {
        if (g_iconsLoaded)
            return;
        g_iconsLoaded = true;

        const int target = static_cast<int>(64.0f * g_uiScale + 0.5f);
        const std::filesystem::path dir = sExePath / L"Enhanced" / L"Achievements";
        int loaded = 0;
        Counted(dev, [&]
        {
            for (int i = 0; i < kCount; ++i)
                if (LoadIconTexture(dev, dir / (std::to_wstring(i) + L".png"), target, g_icons[i]))
                    ++loaded;
        });
        spdlog::info("[Achievements] {} of {} icons loaded from {}", loaded, kCount, dir);
    }

    void LoadUnlockSound()
    {
        const std::filesystem::path path = sExePath / L"Enhanced" / L"Achievements" / L"NotifyPopup.wav";
        std::ifstream in(path, std::ios::binary);
        if (in)
            g_unlockSound.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        spdlog::info("[Achievements] unlock sound: {} bytes from {}", g_unlockSound.size(), path);
    }

    void PlayUnlockSound()
    {
        if (!g_unlockSound.empty())
            PlaySoundW(reinterpret_cast<LPCWSTR>(g_unlockSound.data()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
    }

    float ComputeUiScale(IDirect3DDevice9* dev)
    {
        float height = 1080.0f;
        IDirect3DSurface9* bb = nullptr;
        if (SUCCEEDED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb)) && bb)
        {
            D3DSURFACE_DESC d{};
            if (SUCCEEDED(bb->GetDesc(&d)))
                height = static_cast<float>(d.Height);
            bb->Release();
        }
        RECT rc{};
        if (GetClientRect(g_hwnd, &rc) && rc.bottom > 0 && rc.bottom < height)
            height = static_cast<float>(rc.bottom);
        return height > 1080.0f ? height / 1080.0f : 1.0f;
    }

    // GetLanguage() code -> system fonts tried in order (Batang may not be installed)
    struct CjkFont
    {
        const wchar_t* code;
        const wchar_t* files[3];
    };

    constexpr CjkFont kCjkFonts[] = {
        { L"chn", { L"msyh.ttc",    L"simsun.ttc",   nullptr } },
        { L"kor", { L"malgun.ttf",  L"gulim.ttc",    L"batang.ttc" } },
        { L"jpn", { L"YuGothM.ttc", L"msgothic.ttc", nullptr } },
    };

    bool HasNonAsciiText()
    {
        LoadText();
        for (int i = 0; i < kCount; ++i)
            for (const std::string* text : { &g_names[i], &g_descs[i] })
                for (unsigned char ch : *text)
                    if (ch >= 0x80)
                        return true;
        return false;
    }

    // The default ImGui fonts are ASCII only. ImGui 1.92 rasterizes glyphs on demand, so no ranges are needed.
    void AddFonts(ImGuiIO& io)
    {
        if (HasNonAsciiText())
        {
            const std::filesystem::path liberation = sExePath / L"Enhanced" / L"Achievements" / L"Fonts" / L"LiberationSans-Regular.ttf";
            if (io.Fonts->AddFontFromFileTTF(Util::WideToUTF8(liberation.wstring()).c_str()))
            {
                using GetLanguageFn = const wchar_t*(__cdecl*)();
                const auto getLanguage = CoreSym<GetLanguageFn>("?GetLanguage@UObject@@SAPBGXZ");
                const wchar_t* lang = getLanguage ? getLanguage() : nullptr;

                wchar_t windows[MAX_PATH]{};
                GetWindowsDirectoryW(windows, MAX_PATH);
                for (const CjkFont& cjk : kCjkFonts)
                {
                    if (lang == nullptr || _wcsicmp(lang, cjk.code) != 0)
                        continue;
                    ImFontConfig merge;
                    merge.MergeMode = true;
                    for (const wchar_t* file : cjk.files)
                    {
                        const std::filesystem::path path = std::filesystem::path(windows) / L"Fonts" / (file ? file : L"");
                        if (file && std::filesystem::exists(path) &&
                            io.Fonts->AddFontFromFileTTF(Util::WideToUTF8(path.wstring()).c_str(), 0.0f, &merge))
                        {
                            spdlog::info("[Achievements] CJK glyphs from {}", Util::WideToUTF8(file));
                            break;
                        }
                    }
                }
                spdlog::info("[Achievements] Non-ASCII text, using Liberation Sans");
                return;
            }
            spdlog::warn("[Achievements] {} not loaded; non-ASCII text will show as '?'", Util::WideToUTF8(liberation.wstring()));
        }

        if (g_uiScale < 1.15f)
            io.Fonts->AddFontDefaultBitmap();
        else
            io.Fonts->AddFontDefaultVector();
    }

    void InitImGui(IDirect3DDevice9* dev)
    {
        if (g_imguiInitialized)
            return;

        D3DDEVICE_CREATION_PARAMETERS cp{};
        if (FAILED(dev->GetCreationParameters(&cp)) || cp.hFocusWindow == nullptr)
            return;
        g_hwnd = cp.hFocusWindow;

        g_uiScale = (g_pendingScale > 0.0f) ? g_pendingScale : ComputeUiScale(dev);

        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;

        ImGuiStyle& style = ImGui::GetStyle();
        ImGui::StyleColorsDark();
        ImVec4* c = style.Colors;
        c[ImGuiCol_TitleBg]              = kColGreen;
        c[ImGuiCol_TitleBgActive]        = kColGreen;
        c[ImGuiCol_TitleBgCollapsed]     = kColGreen;
        c[ImGuiCol_FrameBg]              = kColTrack;
        c[ImGuiCol_FrameBgHovered]       = kColTrack;
        c[ImGuiCol_FrameBgActive]        = kColTrack;
        c[ImGuiCol_Button]               = kColGreen;
        c[ImGuiCol_ButtonHovered]        = kColBrightGreen;
        c[ImGuiCol_ButtonActive]         = kColBarFill;
        c[ImGuiCol_Header]               = kColGreen;
        c[ImGuiCol_HeaderHovered]        = kColBrightGreen;
        c[ImGuiCol_HeaderActive]         = kColBarFill;
        c[ImGuiCol_CheckMark]            = kColBarFill;
        c[ImGuiCol_SliderGrab]           = kColBarFill;
        c[ImGuiCol_SliderGrabActive]     = kColBarFill;
        c[ImGuiCol_ScrollbarGrabActive]  = kColBarFill;
        c[ImGuiCol_SeparatorHovered]     = kColBrightGreen;
        c[ImGuiCol_SeparatorActive]      = kColBarFill;
        c[ImGuiCol_TextSelectedBg]       = kColGreen;
        c[ImGuiCol_PlotHistogram]        = kColBarFill;
        c[ImGuiCol_Tab]                  = kColTrack;
        c[ImGuiCol_TabHovered]           = kColBrightGreen;
        c[ImGuiCol_TabSelected]          = kColGreen;
        c[ImGuiCol_TabSelectedOverline]  = kColBarFill;
        c[ImGuiCol_TabDimmed]            = kColTrack;
        c[ImGuiCol_TabDimmedSelected]    = kColGreen;
        c[ImGuiCol_TabDimmedSelectedOverline] = kColBarFill;
        style.ScaleAllSizes(g_uiScale);
        style.FontScaleDpi = g_uiScale;
        style.AntiAliasedLinesUseTex = false; // textured lines need bilinear

        AddFonts(io);

        ImGui_ImplWin32_Init(g_hwnd);
        Counted(dev, [&] { ImGui_ImplDX9_Init(dev); });

        g_imguiInitialized = true;
        g_deviceLost = false;
        g_device = dev;
        spdlog::info("[Achievements] ImGui up on device 0x{:08x} (scale {:.2f})", reinterpret_cast<uintptr_t>(dev), g_uiScale);
    }

    void ShutdownImGui()
    {
        if (!g_imguiInitialized)
            return;

        Counted(g_device, [] { ImGui_ImplDX9_Shutdown(); });
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();

        g_imguiInitialized = false;
        g_deviceLost = false;
        g_device = nullptr;
    }

    // The wrapper's Reset hook can miss an alt-tab out of exclusive fullscreen.
    bool PollDeviceHealth(IDirect3DDevice9* dev)
    {
        if (dev->TestCooperativeLevel() != D3D_OK)
        {
            if (g_imguiInitialized && !g_deviceLost)
            {
                Counted(dev, [] { ImGui_ImplDX9_InvalidateDeviceObjects(); });
                g_deviceLost = true;
            }
            return false;
        }

        if (g_imguiInitialized && g_deviceLost)
        {
            Counted(dev, [] { ImGui_ImplDX9_CreateDeviceObjects(); });
            g_deviceLost = false;
        }
        return true;
    }

    LRESULT CALLBACK GetMessageHook(int code, WPARAM wParam, LPARAM lParam)
    {
        MSG* msg = reinterpret_cast<MSG*>(lParam);
        if (code == HC_ACTION && wParam == PM_REMOVE && msg != nullptr && g_imguiInitialized && !g_deviceLost)
        {
            const bool release = msg->message == WM_KEYUP || msg->message == WM_SYSKEYUP ||
                msg->message == WM_LBUTTONUP || msg->message == WM_RBUTTONUP || msg->message == WM_MBUTTONUP;
            const bool open = g_visible && IsRendering();

            // Bypass the backend for mouse buttons: its SetCapture makes the viewport drop mouse look.
            int button = -1;
            bool down = false;
            switch (msg->message)
            {
            case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: button = 0; down = true; break;
            case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK: button = 1; down = true; break;
            case WM_MBUTTONDOWN: case WM_MBUTTONDBLCLK: button = 2; down = true; break;
            case WM_LBUTTONUP: button = 0; break;
            case WM_RBUTTONUP: button = 1; break;
            case WM_MBUTTONUP: button = 2; break;
            default: break;
            }

            if (button >= 0)
            {
                if (open || !down)
                    ImGui::GetIO().AddMouseButtonEvent(button, down);
            }
            else if (open || release)
            {
                ImGui_ImplWin32_WndProcHandler(msg->hwnd, msg->message, msg->wParam, msg->lParam);
            }
            if (!open)
                return CallNextHookEx(g_msgHook, code, wParam, lParam);

            switch (msg->message)
            {
            case WM_KEYUP: case WM_SYSKEYUP:
            case WM_LBUTTONUP: case WM_RBUTTONUP: case WM_MBUTTONUP:
                break;

            case WM_SYSKEYDOWN:
                if (msg->wParam == VK_F4) break;
                msg->message = WM_NULL;
                break;

            case WM_KEYDOWN:
                if (msg->wParam == VK_ESCAPE) g_visible = false;
                msg->message = WM_NULL;
                break;

            case WM_MOUSEMOVE:
            case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
            case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK:
            case WM_MBUTTONDOWN: case WM_MBUTTONDBLCLK:
            case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL:
            case WM_CHAR:
                msg->message = WM_NULL;
                break;

            default: break;
            }
        }
        return CallNextHookEx(g_msgHook, code, wParam, lParam);
    }

    bool InputBlocked()
    {
        return g_imguiInitialized && g_visible && !g_deviceLost && IsRendering();
    }

    // Clearing the down bit lets the engine release keys held before the list opened.
    // Alt stays real for the viewport's alt-tab handling.
    bool g_winDrvHooked = false;
    SHORT(WINAPI* g_origGetKeyState)(int) = nullptr;

    SHORT WINAPI GetKeyState_Hook(int vKey)
    {
        const SHORT state = g_origGetKeyState(vKey);
        return (vKey != VK_MENU && InputBlocked()) ? static_cast<SHORT>(state & 0x7FFF) : state;
    }

    void InstallWinDrvHooks()
    {
        if (g_winDrvHooked || g_GameDLLs.WinDrv == nullptr)
            return;
        g_winDrvHooked = true;

        g_origGetKeyState = reinterpret_cast<decltype(g_origGetKeyState)>(Memory::ReadIAT(g_GameDLLs.WinDrv, "USER32.dll", "GetKeyState"));
        const bool ok = g_origGetKeyState && Memory::WriteIAT(g_GameDLLs.WinDrv, "USER32.dll", "GetKeyState", reinterpret_cast<void*>(&GetKeyState_Hook));
        spdlog::info("[Achievements] WinDrv GetKeyState hook: {}", ok);
    }

    void InstallMessageHook()
    {
        if (g_msgHook != nullptr)
            return;
        g_msgHook = SetWindowsHookExW(WH_GETMESSAGE, &GetMessageHook, nullptr, GetCurrentThreadId());
        if (g_msgHook == nullptr)
            spdlog::warn("[Achievements] WH_GETMESSAGE hook failed ({}); overlay input unavailable", GetLastError());
    }

    void Toggle()
    {
        g_visible = !g_visible;
        spdlog::info("[Achievements] list -> {} (capture={})", g_visible ? "open" : "closed",
                     GetCapture() == nullptr ? "none" : (GetCapture() == g_hwnd ? "game" : "other"));
        if (g_visible)
        {
            g_restoreScroll = true;
            g_restoreScrollFrames = 0;
            g_padSync = true; // a button held from the game must not act on the list
        }
    }

    void ReadPending(void* pc)
    {
        std::memset(g_pending, 0, sizeof(g_pending));
        if (!IsValidPtr(pc))
            return;

        if (!g_pendingResolved)
        {
            if (!ResolveOffset(pc, L"playerStats", g_playerStatsOffset))
                return;
            void* stats = *reinterpret_cast<void**>(static_cast<char*>(pc) + g_playerStatsOffset);
            if (!IsValidPtr(stats))
                return; // EPlayerController spawns playerStats a few ticks in
            if (!ResolveOffset(stats, L"AchPending", g_achPendingOffset))
            {
                if (!g_pendingWarned)
                {
                    g_pendingWarned = true;
                    spdlog::warn("[Achievements] EPlayerStats.AchPending not found; quiet counters will show on commit only");
                }
                return;
            }
            g_pendingResolved = true;
            spdlog::info("[Achievements] resolved playerStats=0x{:x} AchPending=0x{:x}", g_playerStatsOffset, g_achPendingOffset);
        }

        void* stats = *reinterpret_cast<void**>(static_cast<char*>(pc) + g_playerStatsOffset);
        if (IsValidPtr(stats))
            std::memcpy(g_pending, static_cast<char*>(stats) + g_achPendingOffset, kTracked);
    }

    void RefreshSnapshot()
    {
        uint8_t status[kTracked];
        uint8_t progress[kTracked];
        const uint32_t generation = EnhancedProfile::AchievementSnapshot(status, progress);

        const bool sameProfile = (generation != 0 && generation == g_generation);
        const bool toast = sameProfile && !g_resync && ScriptBoolReader::Read(kNotifyBool);
        g_resync = false;
        bool unlocked = false;
        for (int i = 0; i < kTracked; ++i)
        {
            if (toast && status[i] != 0 && g_status[i] == 0)
            {
                Toast t{};
                t.id = i;
                t.start = GetTickCount64();
                t.uid = g_toastNextId++;
                g_toasts.push_back(t);
                unlocked = true;
            }
            g_status[i] = status[i];
            g_progress[i] = progress[i];
        }
        g_generation = generation;

        if (unlocked)
            PlayUnlockSound(); // once per batch: PlaySound cancels the previous one
    }

    void RegisterWithWrapper();

    void OnFrame(void* playerController)
    {
        g_playerController = IsValidPtr(playerController) ? playerController : nullptr;
        if (!Enabled())
        {
            g_visible = false;
            return;
        }

        RegisterWithWrapper();
        InstallMessageHook();
        InstallWinDrvHooks();

        ReadPending(playerController);
    }

    void UpdatePadInput()
    {
        g_padScrollRows = 0.0f;

        SDLControllerUIState pad{};
        if (!SDLController_PollUI(pad))
        {
            g_padSync = true; // pad gone or unfocused: re-sync rather than fire on return
            return;
        }

        const float x = pad.right ? 1.0f : (pad.left ? -1.0f : pad.moveX);
        const int   dir = (x > kPadFlick) ? 1 : ((x < -kPadFlick) ? -1 : 0);

        if (g_padSync)
        {
            g_padSync = false;
            g_padCancelHeld   = pad.cancel;
            g_padPrevTabHeld  = pad.prevTab;
            g_padNextTabHeld  = pad.nextTab;
            g_padPageUpHeld   = pad.pageUp;
            g_padPageDownHeld = pad.pageDown;
            g_padTabDir = dir;
            return;
        }

        if (pad.cancel && !g_padCancelHeld)
            g_visible = false;
        g_padCancelHeld = pad.cancel;

        int step = 0;
        if (pad.nextTab && !g_padNextTabHeld) ++step;
        if (pad.prevTab && !g_padPrevTabHeld) --step;
        g_padNextTabHeld = pad.nextTab;
        g_padPrevTabHeld = pad.prevTab;

        if (dir != 0 && g_padTabDir == 0)
            step += dir;
        g_padTabDir = dir;

        if (step != 0)
        {
            int wanted = g_filter + step;
            if (wanted < Filter_All)    wanted = Filter_All;
            if (wanted > Filter_Locked) wanted = Filter_Locked;
            g_padTabWanted = wanted;
        }

        if (pad.pageDown && !g_padPageDownHeld) ++g_padPages;
        if (pad.pageUp && !g_padPageUpHeld)     --g_padPages;
        g_padPageDownHeld = pad.pageDown;
        g_padPageUpHeld   = pad.pageUp;

        // Squared for fine control at small deflections
        const float y = pad.down ? 1.0f : (pad.up ? -1.0f : pad.moveY);
        g_padScrollRows = y * std::fabs(y) * kPadScrollRowsPerSec * ImGui::GetIO().DeltaTime;
    }

    void DrawList()
    {
        ImGuiIO& io = ImGui::GetIO();
        const ImVec2 disp = io.DisplaySize;

        ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), disp, IM_COL32(0, 0, 0, static_cast<int>(255.0f * kDimAlpha * g_fade)));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, g_fade);

        const ImGuiStyle& style = ImGui::GetStyle();
        const float iconSize = 64.0f * g_uiScale;
        const float lineH = ImGui::GetTextLineHeightWithSpacing();
        const float rowH = iconSize + style.ItemSpacing.y * 2.0f + 1.0f;          // icon, separator, spacing
        const float headerH = ImGui::GetFrameHeight() * 3.0f + lineH * 2.0f + style.ItemSpacing.y * 4.0f; // title bar + counts + bar + profile + filter tabs

        ImVec2 winSize(900.0f * g_uiScale, headerH + rowH * kVisibleRows + style.WindowPadding.y * 2.0f);
        if (winSize.x > disp.x - 40.0f) winSize.x = disp.x - 40.0f;
        if (winSize.y > disp.y - 40.0f) winSize.y = disp.y - 40.0f;

        ImGui::SetNextWindowSize(winSize, ImGuiCond_Always);
        ImGui::SetNextWindowPos(ImVec2(disp.x * 0.5f, disp.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));

        if (g_restoreScroll)
            ImGui::SetNextWindowScroll(ImVec2(-1.0f, g_savedScrollY));

        ImGuiWindowFlags flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav;
        if (!g_visible)
            flags |= ImGuiWindowFlags_NoInputs; // fading out

        if (ImGui::Begin("Achievements", g_visible ? &g_visible : nullptr, flags))
        {
            if ((g_padScrollRows != 0.0f || g_padPages != 0) && !g_restoreScroll)
            {
                // A page keeps the last visible row on screen
                float page = ImGui::GetWindowHeight() - ImGui::GetFrameHeight() - style.WindowPadding.y * 2.0f - rowH;
                if (page < rowH)
                    page = rowH;
                ImGui::SetScrollY(ImGui::GetScrollY() + g_padScrollRows * rowH + g_padPages * page);
            }
            g_padPages = 0;

            if (g_restoreScroll)
            {
                float wanted = g_savedScrollY;
                const float maxY = ImGui::GetScrollMaxY();
                if (wanted > maxY) wanted = maxY;
                float diff = ImGui::GetScrollY() - wanted;
                if (diff < 0.0f) diff = -diff;
                if (diff < 0.5f || io.MouseWheel != 0.0f || ++g_restoreScrollFrames > 10)
                {
                    g_restoreScroll = false;
                    g_restoreScrollFrames = 0;
                }
            }

            int unlocked = 0;
            for (int i = 0; i < kCount; ++i)
                if (g_status[i]) ++unlocked;
            const int percent = (unlocked * 100) / kCount;
            const std::string profile = Util::WideToUTF8(EnhancedProfile::ActiveProfileName());

            char pct[16];
            snprintf(pct, sizeof(pct), "(%d%%)", percent);
            ImGui::Text("%d of %d Achievements Unlocked", unlocked, kCount);
            ImGui::SameLine(ImGui::GetContentRegionAvail().x + ImGui::GetCursorPosX() - ImGui::CalcTextSize(pct).x);
            ImGui::TextUnformatted(pct);
            ImGui::ProgressBar(static_cast<float>(unlocked) / static_cast<float>(kCount), ImVec2(-FLT_MIN, 0.0f), "");
            ImGui::TextDisabled("%s", profile.empty() ? "(no profile)" : profile.c_str());

            // "###" keeps tab ids stable as their counts change
            int filter = Filter_All;
            if (ImGui::BeginTabBar("##filter"))
            {
                const int counts[] = { kCount, unlocked, kCount - unlocked };
                for (int f = Filter_All; f <= Filter_Locked; ++f)
                {
                    char label[48];
                    snprintf(label, sizeof(label), "%s (%d)###filter%d", kFilterLabels[f], counts[f], f);
                    const ImGuiTabItemFlags tabFlags = (f == g_padTabWanted) ? ImGuiTabItemFlags_SetSelected : 0;
                    if (ImGui::BeginTabItem(label, nullptr, tabFlags))
                    {
                        filter = f;
                        ImGui::EndTabItem();
                    }
                }
                ImGui::EndTabBar();
            }
            g_padTabWanted = -1;
            g_filter = filter;

            int shownRows = 0;
            for (int i = 0; i < kCount; ++i)
            {
                const bool unlockedRow = g_status[i] != 0;
                if ((filter == Filter_Unlocked && !unlockedRow) || (filter == Filter_Locked && unlockedRow))
                    continue;
                ++shownRows;

                ImGui::PushID(i);

                const int goal = AchievementTable::Goal(i);
                int cur = g_progress[i] + g_pending[i];
                if (cur > 255) cur = 255;

                if (g_icons[i].tex)
                {
                    const ImVec4 tint = unlockedRow ? ImVec4(1, 1, 1, 1) : ImVec4(0.35f, 0.35f, 0.35f, 1.0f);
                    ImGui::ImageWithBg(static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(g_icons[i].tex)), ImVec2(iconSize, iconSize), ImVec2(0, 0), ImVec2(1, 1), ImVec4(0, 0, 0, 0), tint);
                }
                else
                {
                    const ImVec2 p = ImGui::GetCursorScreenPos();
                    const ImVec2 p2(p.x + iconSize, p.y + iconSize);
                    ImDrawList* dl = ImGui::GetWindowDrawList();
                    dl->AddRectFilled(p, p2, ImGui::GetColorU32(kColPanelEdge));
                    dl->AddRectFilled(ImVec2(p.x + 1, p.y + 1), ImVec2(p2.x - 1, p2.y - 1), ImGui::GetColorU32(kColPanel));
                    const ImVec2 ts = ImGui::CalcTextSize("?");
                    dl->AddText(ImVec2(p.x + (iconSize - ts.x) * 0.5f, p.y + (iconSize - ts.y) * 0.5f), ImGui::GetColorU32(kColTextDim), "?");
                    ImGui::Dummy(ImVec2(iconSize, iconSize));
                }

                ImGui::SameLine();
                ImGui::BeginGroup();

                ImGui::TextColored(unlockedRow ? kColProgress : kColNameLocked, "%s", g_names[i].c_str());
                ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x);
                ImGui::TextWrapped("%s", g_descs[i].c_str());
                ImGui::PopTextWrapPos();

                // Counter achievements show the live count, plain unlocks show 0/1 or 1/1.
                const int shown = (goal > 1) ? (unlockedRow && cur < goal ? goal : cur) : (unlockedRow ? 1 : 0);
                float frac = goal > 0 ? static_cast<float>(shown) / static_cast<float>(goal) : (unlockedRow ? 1.0f : 0.0f);
                if (frac > 1.0f) frac = 1.0f;

                char overlay[32];
                snprintf(overlay, sizeof(overlay), "%d/%d", shown, goal);

                const ImVec2 barPos = ImGui::GetCursorScreenPos();
                const float barW = ImGui::GetContentRegionAvail().x;
                ImGui::ProgressBar(frac, ImVec2(-FLT_MIN, 0.0f), "");

                const ImVec2 ots = ImGui::CalcTextSize(overlay);
                const float barH = ImGui::GetFrameHeight();
                const float textX = 6.0f * g_uiScale;
                const bool onFill = barW * frac >= textX + ots.x;
                ImGui::GetWindowDrawList()->AddText(ImVec2(barPos.x + textX, barPos.y + (barH - ots.y) * 0.5f),
                    ImGui::GetColorU32(onFill ? kColOnFill : kColText), overlay);

                ImGui::EndGroup();
                ImGui::PopID();
                ImGui::Separator();
            }

            if (shownRows == 0)
                ImGui::TextDisabled(filter == Filter_Locked ? "Every achievement is unlocked." : "No achievements unlocked yet.");

            if (!g_restoreScroll)
                g_savedScrollY = ImGui::GetScrollY();
        }
        ImGui::End();
        ImGui::PopStyleVar();
    }

    void DrawToasts()
    {
        if (g_toasts.empty())
            return;

        const unsigned long long now = GetTickCount64();
        for (size_t i = 0; i < g_toasts.size();)
        {
            if (now - g_toasts[i].start >= kToastTotalMs)
                g_toasts.erase(g_toasts.begin() + i);
            else
                ++i;
        }
        if (g_toasts.empty())
            return;

        ImGuiIO& io = ImGui::GetIO();
        const float scale = g_uiScale;
        const float toastW = 420.0f * scale;
        const float margin = 20.0f * scale;
        const float spacing = 8.0f * scale;
        const float onX = io.DisplaySize.x - toastW - margin;
        const float offX = io.DisplaySize.x + 10.0f;

        const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoInputs;

        float targetY = margin;
        for (Toast& it : g_toasts)
        {
            const float t = static_cast<float>(now - it.start);
            float x, alpha;
            if (t < kToastSlideMs)
            {
                float k = t / static_cast<float>(kToastSlideMs);
                k = 1.0f - (1.0f - k) * (1.0f - k);
                x = offX + (onX - offX) * k;
                alpha = k;
            }
            else if (t < kToastHoldMs)
            {
                x = onX;
                alpha = 1.0f;
            }
            else
            {
                const float k = (t - kToastHoldMs) / static_cast<float>(kToastTotalMs - kToastHoldMs);
                x = onX + (offX - onX) * (k * k);
                alpha = 1.0f - k;
            }

            if (!it.placed)
            {
                it.animY = targetY;
                it.placed = true;
            }
            else
            {
                it.animY += (targetY - it.animY) * 0.25f;
            }

            ImGui::SetNextWindowPos(ImVec2(x, it.animY));
            ImGui::SetNextWindowSize(ImVec2(toastW, 0.0f));

            char wname[32];
            snprintf(wname, sizeof(wname), "##toast_%u", it.uid);

            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
            if (ImGui::Begin(wname, nullptr, flags))
            {
                const int id = it.id;
                const float iconSize = 64.0f * scale;
                if (id >= 0 && id < kCount && g_icons[id].tex)
                {
                    ImGui::ImageWithBg(static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(g_icons[id].tex)), ImVec2(iconSize, iconSize), ImVec2(0, 0), ImVec2(1, 1), ImVec4(0, 0, 0, 0), ImVec4(1, 1, 1, 1));
                    ImGui::SameLine();
                }
                ImGui::BeginGroup();
                ImGui::TextColored(kColProgress, "Achievement Unlocked");
                ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x);
                ImGui::TextWrapped("%s", (id >= 0 && id < kCount) ? g_names[id].c_str() : "");
                if (id >= 0 && id < kCount && !g_descs[id].empty())
                    ImGui::TextColored(kColTextDim, "%s", g_descs[id].c_str());
                ImGui::PopTextWrapPos();
                ImGui::EndGroup();
            }
            it.height = ImGui::GetWindowHeight();
            ImGui::End();
            ImGui::PopStyleVar();

            targetY += (it.height > 1.0f ? it.height : 90.0f * scale) + spacing;
        }
    }

    // Hide the cursor when idle so pad players don't see a stray arrow
    void UpdateCursor()
    {
        ImGuiIO& io = ImGui::GetIO();
        const bool mouseActive = io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f || io.MouseWheel != 0.0f || ImGui::IsAnyMouseDown();
        if (mouseActive)
            g_lastMouseInputTick = GetTickCount64();
        if (!g_lastMouseInputTick || GetTickCount64() - g_lastMouseInputTick > kCursorIdleHideMs)
            ImGui::SetMouseCursor(ImGuiMouseCursor_None);
    }

    void Render(IDirect3DDevice9* dev)
    {
        ImGui_ImplDX9_NewFrame();
        ImGui_ImplWin32_NewFrame();

        ImGuiIO& io = ImGui::GetIO();
        const float clientW = io.DisplaySize.x;
        const float clientH = io.DisplaySize.y;

        // Backbuffer pixels when it is smaller than the client (scaled up). A larger windowed backbuffer is
        // desktop-sized with only its client-sized top-left corner presented, so the client is the screen.
        float renderW = clientW, renderH = clientH;
        IDirect3DSurface9* bb = nullptr;
        if (SUCCEEDED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb)) && bb)
        {
            D3DSURFACE_DESC d{};
            if (SUCCEEDED(bb->GetDesc(&d)) && d.Width > 0 && d.Height > 0)
            {
                if (clientW <= 0.0f || clientW > d.Width)
                    renderW = static_cast<float>(d.Width);
                if (clientH <= 0.0f || clientH > d.Height)
                    renderH = static_cast<float>(d.Height);
            }
            bb->Release();
        }
        io.DisplaySize = ImVec2(renderW, renderH);
        g_pendingScale = renderH > 1080.0f ? renderH / 1080.0f : 1.0f;

        if (clientW > 0.0f && clientH > 0.0f && (renderW != clientW || renderH != clientH))
        {
            POINT pt;
            if (GetCursorPos(&pt) && ScreenToClient(g_hwnd, &pt))
                io.AddMousePosEvent(static_cast<float>(pt.x) * (renderW / clientW), static_cast<float>(pt.y) * (renderH / clientH));
        }

        ImGui::NewFrame();

        if (ImDrawCallback setNearest = ImGui::GetPlatformIO().DrawCallback_SetSamplerNearest)
            ImGui::GetBackgroundDrawList()->AddCallback(setNearest, nullptr);

        const unsigned long long now = GetTickCount64();
        const float step = g_fadeTick ? static_cast<float>(now - g_fadeTick) / kFadeMs : 1.0f;
        g_fadeTick = now;
        const float target = g_visible ? 1.0f : 0.0f;
        if (g_fade < target) g_fade = (g_fade + step > target) ? target : g_fade + step;
        else if (g_fade > target) g_fade = (g_fade - step < target) ? target : g_fade - step;

        if (g_visible)
        {
            UpdatePadInput();
            UpdateCursor();
        }
        else
        {
            g_lastMouseInputTick = 0;
            g_padScrollRows = 0.0f;
            g_padPages = 0;
        }

        if (g_fade > 0.0f)
            DrawList();

        DrawToasts();

        ImGui::EndFrame();
        ImGui::Render();
        ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
    }

    // Wrapper callbacks run on the game thread
    void WINAPI OnPresent(IDirect3DDevice9* dev)
    {
        // The clear SetRes presents on the device it is about to reset and release: not a frame to draw on
        if (dev == nullptr || Resolution::InSetRes())
            return;
        if (!Enabled())
        {
            g_resync = true; // unlocks still land while hidden
            return;
        }

        RefreshSnapshot();

        // Polled from Present because a paused level stops actor ticks. The viewport's
        // KeyState() sweep eats the transition bit, so edge-detect the down bit.
        // Read from the live bindings each frame, so a rebind applies at once, even while paused
        const uint8_t key = g_playerController != nullptr ? FindAchievementKey() : 0;
        static bool s_keyWasDown = false;
        static uint8_t s_lastKey = 0;
        const bool keyDown = key != 0 && (GetAsyncKeyState(key) & 0x8000) != 0;
        if (key != s_lastKey)
        {
            s_lastKey = key;
            s_keyWasDown = keyDown; // Controls binds the key while it is still held from the capture
        }
        const bool focused = g_hwnd != nullptr && GetForegroundWindow() == GetAncestor(g_hwnd, GA_ROOT); // GetAsyncKeyState is system-wide
        if (keyDown && !s_keyWasDown && focused && (g_visible || g_generation != 0)) // nothing to show before a profile is loaded
            Toggle();
        s_keyWasDown = keyDown;

        // Present stopped (movie, load) while open: don't reappear over gameplay
        if (g_visible && !IsRendering())
        {
            g_visible = false;
            spdlog::info("[Achievements] list closed: no Present for {} ms", GetTickCount64() - g_lastDrawTick);
        }
        g_lastDrawTick = GetTickCount64();

        if (!PollDeviceHealth(dev))
            return;

        if (g_imguiInitialized && dev != g_device)
        {
            // Replaced without OnDeviceDestroy, using it after our releases would touch a freed device
            spdlog::warn("[Achievements] device 0x{:08x} replaced without a destroy notification ({} refs counted)",
                         reinterpret_cast<uintptr_t>(g_device), g_refs);
            g_device = nullptr;
            ReleaseIcons(nullptr);
            ShutdownImGui();
            g_refs = 0;
        }
        else if (g_imguiInitialized && g_pendingScale > 0.0f && std::fabs(g_pendingScale - g_uiScale) > 0.01f)
        {
            ReleaseIcons(dev); // resolution changed
            ShutdownImGui();
        }

        if (!g_imguiInitialized)
            InitImGui(dev);
        if (!g_imguiInitialized)
            return;

        LoadIcons(dev);
        LoadText();

        // Drop held input on close so a drag doesn't resume on reopen
        static bool s_wasVisible = false;
        if (s_wasVisible && !g_visible)
        {
            ImGui::GetIO().ClearInputKeys();
            ImGui::GetIO().ClearInputMouse();
        }
        s_wasVisible = g_visible;

        if (!g_visible && g_fade <= 0.0f && g_toasts.empty())
        {
            g_fadeTick = 0;
            return;
        }

        ImGui::GetIO().MouseDrawCursor = g_visible;

        IDirect3DStateBlock9* stateBlock = nullptr;
        if (FAILED(dev->CreateStateBlock(D3DSBT_ALL, &stateBlock)))
            stateBlock = nullptr;
        if (stateBlock)
            stateBlock->Capture();

        IDirect3DSurface9* prevRT = nullptr;
        IDirect3DSurface9* bb = nullptr;
        D3DVIEWPORT9 prevViewport{};
        RECT prevScissor{};
        const bool haveViewport = SUCCEEDED(dev->GetViewport(&prevViewport));
        const bool haveScissor = SUCCEEDED(dev->GetScissorRect(&prevScissor));

        if (SUCCEEDED(dev->GetRenderTarget(0, &prevRT)) && prevRT &&
            SUCCEEDED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb)) && bb &&
            SUCCEEDED(dev->SetRenderTarget(0, bb)))
        {
            DWORD prevColorWrite = 0;
            dev->GetRenderState(D3DRS_COLORWRITEENABLE, &prevColorWrite);
            dev->SetRenderState(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE | D3DCOLORWRITEENABLE_ALPHA);

            const HRESULT sceneHr = dev->BeginScene(); // fails harmlessly if the game's scene is open
            Counted(dev, [&] { Render(dev); });        // lazily creates VB/IB/atlas
            if (SUCCEEDED(sceneHr))
                dev->EndScene();

            dev->SetRenderState(D3DRS_COLORWRITEENABLE, prevColorWrite);
            dev->SetRenderTarget(0, prevRT);
            if (haveViewport) dev->SetViewport(&prevViewport);
            if (haveScissor) dev->SetScissorRect(&prevScissor);
        }

        if (stateBlock)
        {
            stateBlock->Apply();
            stateBlock->Release();
        }
        if (bb) bb->Release();
        if (prevRT) prevRT->Release();
    }

    void WINAPI OnDeviceLost()
    {
        if (g_imguiInitialized && !g_deviceLost)
        {
            Counted(g_device, [] { ImGui_ImplDX9_InvalidateDeviceObjects(); });
            g_deviceLost = true;
        }
    }

    void WINAPI OnDeviceReady(IDirect3DDevice9* dev)
    {
        if (g_imguiInitialized && dev == g_device && g_deviceLost)
        {
            Counted(dev, [] { ImGui_ImplDX9_CreateDeviceObjects(); });
            g_deviceLost = false;
        }
    }

    void WINAPI OnDeviceDestroy()
    {
        spdlog::info("[Achievements] device 0x{:08x} destroy notification ({} refs counted)",
                     reinterpret_cast<uintptr_t>(g_device), g_refs);
        if (g_device != nullptr)
            ReleaseIcons(g_device);
        ShutdownImGui();
        if (g_refs != 0)
        {
            spdlog::warn("[Achievements] {} device refs still counted after teardown", g_refs);
            g_refs = 0;
        }
    }

    DWORD WINAPI InternalRefs()
    {
        return g_refs > 0 ? static_cast<DWORD>(g_refs) : 0;
    }

    void RegisterWithWrapper()
    {
        if (g_wrapperRegistered)
            return;
        if (!WrapperLink::Verify() || !WrapperLink::HasFeature(SC_FEAT_OVERLAY))
            return;

        using SetCallbacks_t = void(WINAPI*)(const SCOverlayCallbacks*);
        const auto set = reinterpret_cast<SetCallbacks_t>(WrapperLink::GetProc("SC_SetOverlayCallbacks"));
        if (set == nullptr)
        {
            g_wrapperRegistered = true; // don't retry every frame
            spdlog::warn("[Achievements] wrapper advertises SC_FEAT_OVERLAY but SC_SetOverlayCallbacks did not resolve");
            return;
        }

        SCOverlayCallbacks cb{};
        cb.StructSize = sizeof(cb);
        cb.OnPresent = &OnPresent;
        cb.OnDeviceLost = &OnDeviceLost;
        cb.OnDeviceReady = &OnDeviceReady;
        cb.OnDeviceDestroy = &OnDeviceDestroy;
        cb.InternalRefs = &InternalRefs;
        set(&cb);
        g_wrapperRegistered = true;
        spdlog::info("[Achievements] overlay callbacks registered with wrapper '{}'", WrapperLink::Name());
    }

    // native(2340) final function int GetAchievementGoal(int Index);  (EchelonGameInfo)
    void __fastcall execGetAchievementGoal(void* /*Self*/, void* /*Edx*/, FFrame& Stack, void* Result)
    {
        int index = 0;
        g_FFrameStep(&Stack, nullptr, Stack.Object, &index); // P_GET_INT

        ++Stack.Code;                                       // P_FINISH
        if (*Stack.Code == kEX_DebugInfo)
            g_FFrameStep(&Stack, nullptr, Stack.Object, nullptr);

        *static_cast<int*>(Result) = AchievementTable::Goal(index);
    }

    // native(2341) final function ShowAchievementList();  (EchelonGameInfo)
    void __fastcall execShowAchievementList(void* /*Self*/, void* /*Edx*/, FFrame& Stack, void* /*Result*/)
    {
        ++Stack.Code;                                       // P_FINISH
        if (*Stack.Code == kEX_DebugInfo)
            g_FFrameStep(&Stack, nullptr, Stack.Object, nullptr);

        if (Enabled() && !g_visible && g_generation != 0)
            Toggle();
    }

    bool RegisterOneNative(int index, Native fn, const char* name)
    {
        if (g_GNatives[index] != g_execUndefined)
        {
            spdlog::error("[Achievements] native slot {} already taken; {} not registered", index, name);
            return false;
        }

        Native slot = fn;
        g_GRegisterNative(index, &slot);
        if (g_GNatives[index] != fn)
        {
            spdlog::error("[Achievements] GRegisterNative({}) did not take", index);
            return false;
        }
        return true;
    }

    void RegisterNative()
    {
        g_FFrameStep      = CoreSym<decltype(g_FFrameStep)>("?Step@FFrame@@QAEXPAVUObject@@QAX@Z");
        g_GRegisterNative = CoreSym<decltype(g_GRegisterNative)>("?GRegisterNative@@YAEHABQ8UObject@@AEXAAUFFrame@@QAX@Z@Z");
        g_GNatives        = CoreSym<Native*>("?GNatives@@3PAP8UObject@@AEXAAUFFrame@@QAX@ZA");
        g_execUndefined   = CoreSym<Native>("?execUndefined@UObject@@QAEXAAUFFrame@@QAX@Z");
        g_FNameCtor       = CoreSym<decltype(g_FNameCtor)>("??0FName@@QAE@PBGW4EFindName@@@Z");
        g_Localize        = CoreSym<decltype(g_Localize)>("?Localize@@YAPBGPBG000H@Z");

        if (!g_FFrameStep || !g_GRegisterNative || !g_GNatives || !g_execUndefined || !g_FNameCtor || !g_Localize)
        {
            spdlog::error("[Achievements] Core exports missing; natives not registered");
            return;
        }

        g_nativeRegistered = RegisterOneNative(kNativeIndex, &execGetAchievementGoal, "GetAchievementGoal");
        g_showNativeRegistered = RegisterOneNative(kNativeShowIndex, &execShowAchievementList, "ShowAchievementList");
    }
}

bool AchievementOverlay::IsCapturingInput()
{
    return InputBlocked();
}

// Loading screens still Present after the old level's PlayerController is freed
void AchievementOverlay::OnLevelChange()
{
    g_playerController = nullptr;
}

void AchievementOverlay::Initialize()
{
    RegisterNative();
    LoadUnlockSound();
    ScriptBoolReader::RegisterBool(kConfigBool, /*default*/ true);
    ScriptBoolReader::RegisterBool(kNotifyBool, /*default*/ true);
    ScriptBoolReader::RegisterPerFrameCallback(&OnFrame);
    spdlog::info("[Achievements] Initialized (natives {} {}, {} {}; the Achievements bind toggles the list)",
                 kNativeIndex, g_nativeRegistered ? "registered" : "MISSING",
                 kNativeShowIndex, g_showNativeRegistered ? "registered" : "MISSING");
}
