#include "stdafx.h"
#include "fmv.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"
#include "script_bool_reader.hpp"
#include "config.hpp"

#include <d3d8.h>

namespace
{
    constexpr unsigned kDevice              = 0x4684; // UD3DRenderDevice, IDirect3DDevice8*
    constexpr unsigned kCanvasViewport      = 0x90;   // UCanvas::Viewport
    constexpr unsigned kCanvasBink          = 0x98;   // HBINK, Width at +0x00, Height at +0x04
    constexpr unsigned kCanvasVideoOnScreen = 0xC8;   // set by StartVideo for the back-buffer path
    constexpr unsigned kCanvasVideoTexture  = 0xB0;   // texture path playback texture, 256x256 from StartVideo
    constexpr unsigned kViewportSizeX       = 0x7C;
    constexpr unsigned kViewportSizeY       = 0x80;
    constexpr unsigned kFullScreenVideo     = 0x5D58; // UD3DRenderDevice, FullScreenVideo ini flag
    constexpr unsigned kLastVideoFrame      = 0x5D54;
    constexpr int      kStockVideoWidth     = 640;
    constexpr int      kStockVideoHeight    = 480;
    constexpr int      kStockPictureHeight  = 360; // 16:9 picture between the baked-in 60-line bars
    constexpr int      kStockTextureSize    = 256;

    constexpr const wchar_t* kLetterboxBool = L"bLetterboxFMVs";
    Config::Value bLetterboxFMVs{ "Echelon.EchelonGameInfo", "bLetterboxFMVs", false }; // boot videos play before any tick
    bool g_LetterboxFMVs   = false; // cached per tick: load videos play while the GameInfo is being replaced
    bool g_ZoomableVideo   = false; // set per video by OpenVideo; INACTIVITY videos are left as they are

    constexpr const wchar_t* kSubtitlesBool = L"bEnableSubtitles";
    Config::Value bEnableSubtitles{ "Echelon.EchelonGameInfo", "bEnableSubtitles", false };
    bool g_EnableSubtitles = false;

    // Where the picture was drawn in the canvas's 480-unit space, without the stock videos' baked-in bars
    float g_PictureTop    = 0.0f;
    float g_PictureBottom = 480.0f;
    float g_RowOrigin     = 0.0f; // video frame row 0, so {\pos} follows the picture through zoom
    float g_RowScale      = 1.0f;

    void SetPictureRect(float y0, float drawH, float shownTop, float shownRows, int videoH, bool bakedBars, float screenH)
    {
        const float bar = bakedBars ? (kStockVideoHeight - kStockPictureHeight) / 2.0f : 0.0f;
        const float scale = drawH / shownRows;
        g_RowOrigin     = (y0 - shownTop * scale) * 480.0f / screenH;
        g_RowScale      = scale * 480.0f / screenH;
        g_PictureTop    = (y0 + ((std::max)(bar, shownTop) - shownTop) * scale) * 480.0f / screenH;
        g_PictureBottom = (y0 + ((std::min)(videoH - bar, shownTop + shownRows) - shownTop) * scale) * 480.0f / screenH;
    }

    // BinkCopyToBuffer(bink, dest, pitch, destheight, destx, desty, flags), hooked on the call
    constexpr unsigned kArgDestX = 0x10;
    constexpr unsigned kArgDestY = 0x14;

    bool FrameRect(char* canvas, RECT& rect)
    {
        char* viewport = *reinterpret_cast<char**>(canvas + kCanvasViewport);
        const int* bink = *reinterpret_cast<int**>(canvas + kCanvasBink);
        if (viewport == nullptr || bink == nullptr || bink[0] <= 0 || bink[1] <= 0)
            return false;
        const int width  = *reinterpret_cast<int*>(viewport + kViewportSizeX);
        const int height = *reinterpret_cast<int*>(viewport + kViewportSizeY);
        rect.left   = (std::max)(0, (width - bink[0]) / 2);
        rect.top    = (std::max)(0, (height - bink[1]) / 2);
        rect.right  = rect.left + (std::min)(bink[0], width);
        rect.bottom = rect.top + (std::min)(bink[1], height);
        return true;
    }

    // StartVideo centers in pixels for a 640x480 mode, then DisplayVideo scales that by SizeX/640 and SizeY/480.
    // Without the mode switch the copy lands outside the render target.
    void CenterBackBufferVideo(SafetyHookContext& ctx)
    {
        RECT rect;
        if (!FrameRect(reinterpret_cast<char*>(ctx.esi), rect))
            return;
        *reinterpret_cast<int*>(ctx.esp + kArgDestX) = rect.left;
        *reinterpret_cast<int*>(ctx.esp + kArgDestY) = rect.top;
    }

    struct Vertex
    {
        float x, y, z, rhw, u, v;
    };

    void SetDrawState(IDirect3DDevice8* device, UINT width, UINT height)
    {
        const D3DVIEWPORT8 viewport = { 0, 0, width, height, 0.0f, 1.0f };
        device->SetViewport(&viewport);
        device->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
        device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        device->SetRenderState(D3DRS_STENCILENABLE, FALSE);
        device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        device->SetRenderState(D3DRS_LIGHTING, FALSE);
        device->SetRenderState(D3DRS_FOGENABLE, FALSE);
        device->SetRenderState(D3DRS_COLORWRITEENABLE, 0xF);
        device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        device->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
        device->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
        device->SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
        device->SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
        device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
        device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
        device->SetTextureStageState(0, D3DTSS_MIPFILTER, D3DTEXF_NONE);
        device->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
        device->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        device->SetPixelShader(0);
        device->SetVertexShader(D3DFVF_XYZRHW | D3DFVF_TEX1);
    }

    // The frame texture is created per frame: a DEFAULT-pool object alive across the game's Reset makes it fail
    void StretchFrame(IDirect3DDevice8* device, char* canvas)
    {
        RECT source;
        if (!FrameRect(canvas, source) || device->TestCooperativeLevel() != D3D_OK)
            return;

        IDirect3DSurface8* target = nullptr;
        IDirect3DTexture8* frame = nullptr;
        IDirect3DSurface8* frameSurface = nullptr;
        D3DSURFACE_DESC desc = {};
        const UINT frameW = source.right - source.left;
        UINT frameH = source.bottom - source.top;
        const POINT origin = { 0, 0 };

        // Windowed, the back buffer is desktop sized and only the viewport's corner of it is presented
        const char* viewport = *reinterpret_cast<char**>(canvas + kCanvasViewport);
        const UINT areaW = static_cast<UINT>(*reinterpret_cast<const int*>(viewport + kViewportSizeX));
        const UINT areaH = static_cast<UINT>(*reinterpret_cast<const int*>(viewport + kViewportSizeY));

        const LONG videoTop = source.top;
        const int videoH = static_cast<int>(frameH);

        // Zoom only as far as the baked-in bars go, so no picture is cropped: 4:3 keeps the full frame
        if (!g_LetterboxFMVs && g_ZoomableVideo && frameW == kStockVideoWidth && frameH == kStockVideoHeight && areaW > 0)
        {
            const UINT fitH = frameW * areaH / areaW;
            const UINT cropH = (std::min)(frameH, (std::max)(static_cast<UINT>(kStockPictureHeight), fitH)) & ~1u;
            source.top += (frameH - cropH) / 2;
            source.bottom = source.top + cropH;
            frameH = cropH;
        }

        if (SUCCEEDED(device->GetRenderTarget(&target)) && SUCCEEDED(target->GetDesc(&desc)) &&
            SUCCEEDED(device->CreateTexture(frameW, frameH, 1, D3DUSAGE_RENDERTARGET, desc.Format, D3DPOOL_DEFAULT, &frame)) &&
            SUCCEEDED(frame->GetSurfaceLevel(0, &frameSurface)) &&
            SUCCEEDED(device->CopyRects(target, &source, 1, frameSurface, &origin)))
        {
            const UINT width  = (std::min)(areaW, desc.Width);
            const UINT height = (std::min)(areaH, desc.Height);
            float drawW = static_cast<float>(height) * frameW / frameH;
            float drawH = static_cast<float>(height);
            if (drawW > width)
            {
                drawW = static_cast<float>(width);
                drawH = drawW * frameH / frameW;
            }
            const float x0 = (width - drawW) * 0.5f - 0.5f;
            const float y0 = (height - drawH) * 0.5f - 0.5f;
            const Vertex quad[4] =
            {
                { x0,         y0,         0.0f, 1.0f, 0.0f, 0.0f },
                { x0 + drawW, y0,         0.0f, 1.0f, 1.0f, 0.0f },
                { x0,         y0 + drawH, 0.0f, 1.0f, 0.0f, 1.0f },
                { x0 + drawW, y0 + drawH, 0.0f, 1.0f, 1.0f, 1.0f },
            };
            SetPictureRect(y0 + 0.5f, drawH, static_cast<float>(source.top - videoTop), static_cast<float>(frameH), videoH,
                           frameW == kStockVideoWidth && videoH == kStockVideoHeight, static_cast<float>(height));

            DWORD stateBlock = 0;
            if (FAILED(device->CreateStateBlock(D3DSBT_ALL, &stateBlock)))
                stateBlock = 0;

            SetDrawState(device, width, height);
            device->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_XRGB(0, 0, 0), 1.0f, 0);
            device->SetTexture(0, frame);
            device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(Vertex));
            device->SetTexture(0, nullptr);

            if (stateBlock != 0)
            {
                device->ApplyStateBlock(stateBlock);
                device->DeleteStateBlock(stateBlock);
            }
        }

        if (frameSurface) frameSurface->Release();
        if (frame) frame->Release();
        if (target) target->Release();
    }

    // Videos that are not 640 wide (gadget screens, replacement hi-res cutscenes) take the texture path
    using PrepareTextureFn = void*(__thiscall*)(void* renderDevice, int width, int height);
    using BinkCopyToBufferFn = int(__stdcall*)(void* bink, void* dest, int pitch, unsigned height, unsigned x,
                                               unsigned y, unsigned flags);
    PrepareTextureFn   g_PrepareTexture   = nullptr;
    BinkCopyToBufferFn g_BinkCopyToBuffer = nullptr;

    char*              g_LargeVideoCanvas = nullptr; // canvas whose playback texture was replaced
    bool               g_FullscreenTextureVideo = false;
    IDirect3DTexture8* g_Frame       = nullptr;
    IDirect3DDevice8*  g_FrameDevice = nullptr;
    int                g_FrameW      = 0;
    int                g_FrameH      = 0;

    int NextPow2(int v)
    {
        int r = 1;
        while (r < v)
            r <<= 1;
        return r;
    }

    void ReleaseFrame()
    {
        if (g_Frame != nullptr)
            g_Frame->Release();
        g_Frame = nullptr;
        g_FrameDevice = nullptr;
        g_FrameW = g_FrameH = 0;
    }

    // Decodes the current frame again into a frame-sized texture and draws it aspect-fit over the viewport
    void DrawTextureVideo(IDirect3DDevice8* device, char* canvas)
    {
        void* bink = *reinterpret_cast<void**>(canvas + kCanvasBink);
        char* viewport = *reinterpret_cast<char**>(canvas + kCanvasViewport);
        if (bink == nullptr || viewport == nullptr || g_BinkCopyToBuffer == nullptr || device->TestCooperativeLevel() != D3D_OK)
            return;
        const int frameW = static_cast<const int*>(bink)[0];
        const int frameH = static_cast<const int*>(bink)[1];
        const int areaW = *reinterpret_cast<int*>(viewport + kViewportSizeX);
        const int areaH = *reinterpret_cast<int*>(viewport + kViewportSizeY);
        if (frameW <= 0 || frameH <= 0 || areaW <= 0 || areaH <= 0)
            return;

        if (g_Frame == nullptr || g_FrameDevice != device || g_FrameW != frameW || g_FrameH != frameH)
        {
            ReleaseFrame();
            if (FAILED(device->CreateTexture(frameW, frameH, 1, 0, D3DFMT_X8R8G8B8, D3DPOOL_MANAGED, &g_Frame)))
            {
                g_Frame = nullptr;
                return;
            }
            g_FrameDevice = device;
            g_FrameW = frameW;
            g_FrameH = frameH;
        }

        D3DLOCKED_RECT locked;
        if (FAILED(g_Frame->LockRect(0, &locked, nullptr, 0)))
            return;
        g_BinkCopyToBuffer(bink, locked.pBits, locked.Pitch, static_cast<unsigned>(frameH), 0, 0, 0x80000005u);
        g_Frame->UnlockRect(0);

        float drawW = static_cast<float>(areaH) * frameW / frameH;
        float drawH = static_cast<float>(areaH);
        if (drawW > areaW)
        {
            drawW = static_cast<float>(areaW);
            drawH = drawW * frameH / frameW;
        }
        const float x0 = (areaW - drawW) * 0.5f - 0.5f;
        const float y0 = (areaH - drawH) * 0.5f - 0.5f;
        const Vertex quad[4] =
        {
            { x0,         y0,         0.0f, 1.0f, 0.0f, 0.0f },
            { x0 + drawW, y0,         0.0f, 1.0f, 1.0f, 0.0f },
            { x0,         y0 + drawH, 0.0f, 1.0f, 0.0f, 1.0f },
            { x0 + drawW, y0 + drawH, 0.0f, 1.0f, 1.0f, 1.0f },
        };
        SetPictureRect(y0 + 0.5f, drawH, 0.0f, static_cast<float>(frameH), frameH, false, static_cast<float>(areaH));

        DWORD stateBlock = 0;
        if (FAILED(device->CreateStateBlock(D3DSBT_ALL, &stateBlock)))
            stateBlock = 0;
        SetDrawState(device, areaW, areaH);
        device->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_XRGB(0, 0, 0), 1.0f, 0);
        device->SetTexture(0, g_Frame);
        device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(Vertex));
        device->SetTexture(0, nullptr);
        if (stateBlock != 0)
        {
            device->ApplyStateBlock(stateBlock);
            device->DeleteStateBlock(stateBlock);
        }
    }

    constexpr unsigned kCanvasFont     = 0x48;
    constexpr unsigned kCanvasOrgX     = 0x54;
    constexpr unsigned kCanvasOrgY     = 0x58;
    constexpr unsigned kCanvasClipX    = 0x5C;
    constexpr unsigned kCanvasClipY    = 0x60;
    constexpr unsigned kCanvasCurX     = 0x64;
    constexpr unsigned kCanvasCurY     = 0x68;
    constexpr unsigned kCanvasZ        = 0x6C;
    constexpr unsigned kCanvasCurYL    = 0x74;
    constexpr unsigned kCanvasColor    = 0x78; // FColor, BGRA
    constexpr unsigned kCanvasBits     = 0x7C; // bCenter is bit 0
    constexpr unsigned kCanvasUtil     = 0x94; // FCanvasUtil*, made once by UCanvas::Init
    constexpr unsigned kCanvasTextSize = 0x80 - kCanvasFont;
    constexpr unsigned kUtilRI         = 0x1C; // FCanvasUtil::RI, null outside the engine's own frame draw
    constexpr unsigned kViewportRI     = 0x13C; // set by UViewport::Lock

    // HBINK: FrameNum +0x0C (1-based), FrameRate +0x14, FrameRateDiv +0x18
    constexpr int kBinkFrameNum = 3, kBinkFrameRate = 5, kBinkFrameRateDiv = 6;

    struct Cue
    {
        float start = 0.0f;
        float end   = 0.0f;
        bool  top   = false; // {\an7} to {\an9}
        float posY  = -1.0f; // {\pos(x,y)}: y is the video frame row under the text, unless a letterbox bar can hold it
        std::vector<std::wstring> lines;
    };
    std::vector<Cue> g_Cues;

    // A bar narrower than this can't hold the text, which then sits inside the picture instead
    constexpr float kMinSubtitleBar = 40.0f;
    constexpr float kSubtitleMargin = 8.0f;

    using DrawTextFn     = void(__thiscall*)(void* canvas, const wchar_t* text, unsigned long cr);
    using TextSizeFn     = void(__cdecl*)(void* canvas, void* font, int* xl, int* yl, const wchar_t* format, ...);
    using CanvasFlushFn  = void(__thiscall*)(void* util, int force);
    using FNameCtorFn    = void(__fastcall*)(int* name, void* edx, const wchar_t* text, int findType);
    using GetLanguageFn  = const wchar_t*(__cdecl*)();
    DrawTextFn    g_DrawText    = nullptr;
    TextSizeFn    g_TextSize    = nullptr;
    CanvasFlushFn g_CanvasFlush = nullptr;
    FNameCtorFn   g_FNameCtor   = nullptr;
    GetLanguageFn g_GetLanguage = nullptr;

    float SrtTime(const std::wstring& text)
    {
        int h = 0, m = 0, s = 0, ms = 0;
        if (swscanf_s(text.c_str(), L"%d:%d:%d%*[,.]%d", &h, &m, &s, &ms) != 4)
            return -1.0f;
        return h * 3600.0f + m * 60.0f + s + ms / 1000.0f;
    }

    // The font has no italics or colors, so formatting tags are dropped
    std::wstring StripTags(const std::wstring& line, Cue& cue)
    {
        std::wstring out;
        for (size_t i = 0; i < line.size(); ++i)
        {
            const wchar_t close = line[i] == L'{' ? L'}' : line[i] == L'<' ? L'>' : 0;
            const size_t end = close != 0 ? line.find(close, i) : std::wstring::npos;
            if (end == std::wstring::npos)
            {
                out += line[i];
                continue;
            }
            if (line.compare(i, 4, L"{\\an") == 0 && i + 4 < end)
                cue.top = line[i + 4] >= L'7' && line[i + 4] <= L'9';
            float x = 0.0f;
            swscanf_s(line.c_str() + i, L"{\\pos(%f,%f)", &x, &cue.posY);
            i = end;
        }
        return out;
    }

    // <video folder>\<language>\<video>.srt, UTF-8
    std::vector<Cue> LoadSubtitles(const char* videoPath)
    {
        std::vector<Cue> cues;
        if (videoPath == nullptr || g_GetLanguage == nullptr)
            return cues;

        const std::string video = videoPath;
        const size_t nameStart = video.find_last_of("\\/") + 1;
        const std::string stem = video.substr(nameStart, video.find_last_of('.') - nameStart);
        const std::wstring file = std::wstring(video.begin(), video.begin() + nameStart) + g_GetLanguage() + L"\\" +
                                  std::wstring(stem.begin(), stem.end()) + L".srt";

        std::ifstream in(file, std::ios::binary);
        if (!in)
            return cues;
        std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (bytes.compare(0, 3, "\xEF\xBB\xBF") == 0)
            bytes.erase(0, 3);
        std::wstring text(MultiByteToWideChar(CP_UTF8, 0, bytes.data(), static_cast<int>(bytes.size()), nullptr, 0), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, bytes.data(), static_cast<int>(bytes.size()), text.data(), static_cast<int>(text.size()));

        std::wistringstream lines(text);
        std::wstring line;
        bool inCue = false;
        while (std::getline(lines, line))
        {
            if (!line.empty() && line.back() == L'\r')
                line.pop_back();
            const size_t arrow = line.find(L"-->");
            if (arrow != std::wstring::npos)
            {
                Cue cue;
                cue.start = SrtTime(line.substr(0, arrow));
                cue.end = SrtTime(line.substr(arrow + 3));
                inCue = cue.start >= 0.0f && cue.end > cue.start;
                if (inCue)
                    cues.push_back(cue);
            }
            else if (line.empty())
                inCue = false;
            else if (inCue)
                cues.back().lines.push_back(StripTags(line, cues.back()));
        }
        spdlog::info("[FMV] Subtitles: {} cues from {}", cues.size(), Util::WideToUTF8(file));
        return cues;
    }

    // ECanvas.SubtitleFont follows the language's font set; plain Canvas has no such property
    void* SubtitleFont(char* canvas)
    {
        static uint16_t s_offset = 0;
        static bool s_resolved = false;
        if (!s_resolved && g_FNameCtor != nullptr)
        {
            s_resolved = true;
            int name = 0;
            g_FNameCtor(&name, nullptr, L"SubtitleFont", 1);
            char* uclass = *reinterpret_cast<char**>(canvas + 0x24);
            char* child = uclass ? *reinterpret_cast<char**>(uclass + 0x38) : nullptr;
            for (int walked = 0; child != nullptr && walked < 4096; ++walked)
            {
                if (*reinterpret_cast<int*>(child + 0x20) == name)
                {
                    s_offset = *reinterpret_cast<uint16_t*>(child + 0x44);
                    break;
                }
                child = *reinterpret_cast<char**>(child + 0x30);
            }        }
        void* font = s_offset != 0 ? *reinterpret_cast<void**>(canvas + s_offset) : nullptr;
        return font != nullptr ? font : *reinterpret_cast<void**>(canvas + kCanvasFont);
    }

    // Wrapped at ClipX, so a long line can span several rows
    int MeasureCanvasText(char* canvas, void* font, const wchar_t* text)
    {
        int xl = 0, yl = 0;
        __try
        {
            g_TextSize(canvas, font, &xl, &yl, L"%s", text);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            yl = 0;
        }
        return yl;
    }

    bool DrawCanvasText(char* canvas, void* util, const wchar_t* text)
    {
        __try
        {
            g_DrawText(canvas, text, 0);
            g_CanvasFlush(util, 0);
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return false;
        }
    }

    // Timed on the video's own frame counter, so stalls and skips can't desync it
    void DrawSubtitle(char* canvas)
    {
        const int* bink = *reinterpret_cast<int**>(canvas + kCanvasBink);
        char* util = *reinterpret_cast<char**>(canvas + kCanvasUtil);
        char* viewport = *reinterpret_cast<char**>(canvas + kCanvasViewport);
        if (bink == nullptr || util == nullptr || viewport == nullptr || g_DrawText == nullptr || g_TextSize == nullptr
            || g_CanvasFlush == nullptr || bink[kBinkFrameRate] == 0 || g_Cues.empty() || !g_EnableSubtitles)
            return;
        void* ri = *reinterpret_cast<void**>(viewport + kViewportRI);

        const float seconds = (bink[kBinkFrameNum] - 1) * static_cast<float>(bink[kBinkFrameRateDiv]) / bink[kBinkFrameRate];
        const auto cue = std::find_if(g_Cues.begin(), g_Cues.end(),
                                      [seconds](const Cue& c) { return seconds >= c.start && seconds < c.end; });
        if (cue == g_Cues.end() || cue->lines.empty())
            return;
        void* font = SubtitleFont(canvas);
        if (font == nullptr || ri == nullptr)
            return;

        // Script owns this state between frames
        uint8_t saved[kCanvasTextSize];
        std::memcpy(saved, canvas + kCanvasFont, sizeof(saved));
        *reinterpret_cast<void**>(canvas + kCanvasFont) = font;
        *reinterpret_cast<float*>(canvas + kCanvasOrgX)  = 0.0f;
        *reinterpret_cast<float*>(canvas + kCanvasOrgY)  = 0.0f;
        *reinterpret_cast<float*>(canvas + kCanvasCurX)  = 0.0f;
        *reinterpret_cast<float*>(canvas + kCanvasCurY)  = 0.0f;
        *reinterpret_cast<float*>(canvas + kCanvasClipX) = 640.0f;
        *reinterpret_cast<float*>(canvas + kCanvasClipY) = 480.0f;
        *reinterpret_cast<float*>(canvas + kCanvasZ)     = 1.0f;
        *reinterpret_cast<uint32_t*>(canvas + kCanvasBits) |= 1u;

        std::vector<int> heights;
        int blockH = 0;
        for (const std::wstring& line : cue->lines)
        {
            heights.push_back(MeasureCanvasText(canvas, font, line.c_str()));
            blockH += heights.back();
        }

        // In a letterbox bar the block is centered in it; without one it sits just inside the picture
        float y;
        if (cue->top)
            y = g_PictureTop >= kMinSubtitleBar ? (g_PictureTop - blockH) * 0.5f : g_PictureTop + kSubtitleMargin;
        else if (480.0f - g_PictureBottom >= kMinSubtitleBar)
            y = g_PictureBottom + (480.0f - g_PictureBottom - blockH) * 0.5f;
        else if (cue->posY >= 0.0f)
            y = g_RowOrigin + cue->posY * g_RowScale - blockH;
        else
            y = g_PictureBottom - kSubtitleMargin - blockH;

        void* savedRI = *reinterpret_cast<void**>(util + kUtilRI);
        *reinterpret_cast<void**>(util + kUtilRI) = ri;
        bool ok = true;
        for (size_t i = 0; i < cue->lines.size() && ok; ++i)
        {
            for (int pass = 0; pass < 2 && ok; ++pass)
            {
                const float shadow = pass == 0 ? 1.0f : 0.0f;
                *reinterpret_cast<float*>(canvas + kCanvasOrgX)  = shadow;
                *reinterpret_cast<float*>(canvas + kCanvasOrgY)  = y + shadow;
                *reinterpret_cast<float*>(canvas + kCanvasCurX)  = 0.0f;
                *reinterpret_cast<float*>(canvas + kCanvasCurY)  = 0.0f;
                *reinterpret_cast<float*>(canvas + kCanvasCurYL) = 0.0f;
                *reinterpret_cast<uint32_t*>(canvas + kCanvasColor) = pass == 0 ? 0xFF000000u : 0xFFFFFFFFu;
                ok = DrawCanvasText(canvas, util, cue->lines[i].c_str());
            }
            y += heights[i];
        }
        *reinterpret_cast<void**>(util + kUtilRI) = savedRI;
        std::memcpy(canvas + kCanvasFont, saved, sizeof(saved));

        static bool s_faultLogged = false;
        if (!ok && !s_faultLogged)
        {
            s_faultLogged = true;
            spdlog::error("[FMV] Subtitle draw faulted at {:.2f}s", seconds);
        }
    }

    // The stock 256x256 playback texture is reused for every texture-path video and a larger frame overruns it
    safetyhook::InlineHook g_StartVideoHook{};
    void __fastcall StartVideo_Hook(char* renderDevice, void* /*edx*/, char* canvas, int posX, int posY, int centered)
    {
        g_FullscreenTextureVideo = false;
        const int* bink = *reinterpret_cast<int**>(canvas + kCanvasBink);
        if (bink != nullptr && bink[0] > 0 && bink[1] > 0 && bink[0] != kStockVideoWidth
            && *reinterpret_cast<int*>(renderDevice + kFullScreenVideo) == 0)
        {
            // Gadget screens play at their HUD position, cutscenes at 0,0
            g_FullscreenTextureVideo = posX == 0 && posY == 0;

            if ((bink[0] > kStockTextureSize || bink[1] > kStockTextureSize) && g_PrepareTexture != nullptr
                && g_LargeVideoCanvas == nullptr)
            {
                if (void* texture = g_PrepareTexture(renderDevice, NextPow2(bink[0]), NextPow2(bink[1])))
                {
                    g_LargeVideoCanvas = canvas;
                    *reinterpret_cast<void**>(canvas + kCanvasVideoTexture) = texture;
                    *reinterpret_cast<int*>(renderDevice + kLastVideoFrame) = 0;
                }
            }
        }
        g_StartVideoHook.thiscall<void>(renderDevice, canvas, posX, posY, centered);
    }

    safetyhook::InlineHook g_OpenVideoHook{};
    void __fastcall OpenVideo_Hook(char* renderDevice, void* /*edx*/, char* canvas, char* path, int a, int b, int c)
    {
        std::string lower = path != nullptr ? path : "";
        for (char& ch : lower)
            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        g_ZoomableVideo = lower.find("inactivity") == std::string::npos;
        spdlog::info("[FMV] OpenVideo {} (zoomable={}, letterbox={})", path != nullptr ? path : "<null>", g_ZoomableVideo,
                     g_LetterboxFMVs);
        g_OpenVideoHook.thiscall<void>(renderDevice, canvas, path, a, b, c);
        // After the original: it closes the previous video first, and CloseVideo clears the cues
        g_Cues = LoadSubtitles(path);
    }

    void CacheSettings(void* /*playerController*/)
    {
        g_LetterboxFMVs = ScriptBoolReader::Read(kLetterboxBool);
        g_EnableSubtitles = ScriptBoolReader::Read(kSubtitlesBool);
    }

    safetyhook::InlineHook g_CloseVideoHook{};
    void __fastcall CloseVideo_Hook(char* renderDevice, void* /*edx*/, char* canvas)
    {
        g_CloseVideoHook.thiscall<void>(renderDevice, canvas);
        // Null rather than the old one, which nothing referenced while swapped out: the next StartVideo makes a stock one
        if (canvas == g_LargeVideoCanvas)
        {
            *reinterpret_cast<void**>(canvas + kCanvasVideoTexture) = nullptr;
            g_LargeVideoCanvas = nullptr;
        }
        g_FullscreenTextureVideo = false;
        g_Cues.clear();
        ReleaseFrame();
    }

    safetyhook::InlineHook g_DisplayVideoHook{};
    void __fastcall DisplayVideo_Hook(char* renderDevice, void* /*edx*/, char* canvas, void* param)
    {
        g_DisplayVideoHook.thiscall<void>(renderDevice, canvas, param);

        auto* device = *reinterpret_cast<IDirect3DDevice8**>(renderDevice + kDevice);
        if (device == nullptr)
            return;
        if (*reinterpret_cast<int*>(canvas + kCanvasVideoOnScreen) != 0)
            StretchFrame(device, canvas);
        else if (g_FullscreenTextureVideo)
            DrawTextureVideo(device, canvas);
        else
            return;
        DrawSubtitle(canvas);
    }
}

// Each video mode switch is a full device rebuild (a white flash in borderless/windowed), so they are removed
void FMV::Initialize()
{
    struct Site { const char* pattern; const char* name; };
    constexpr Site sites[] =
    {
        { "3B F7 0F 84 ? ? ? ? 66 39 3D ? ? ? ? 74 ? 68",          "Intro videos SETRES restore" },
        { "85 F6 0F 84 ? ? ? ? 8B 0D ? ? ? ? 8B 41 30 8D 71 30",   "Ending video SETRES 640x480" },
        { "85 F6 0F 84 ? ? ? ? 66 83 3D ? ? ? ? 00 74 ? 68",       "Credits SETRES restore" },
    };

    g_LetterboxFMVs = bLetterboxFMVs != 0;
    g_EnableSubtitles = bEnableSubtitles != 0;
    ScriptBoolReader::RegisterBool(kLetterboxBool, g_LetterboxFMVs);
    ScriptBoolReader::RegisterBool(kSubtitlesBool, g_EnableSubtitles);
    ScriptBoolReader::RegisterPerFrameCallback(&CacheSettings);

    int patched = 0;
    for (const Site& site : sites)
    {
        // JZ rel32 -> NOP + JMP rel32, same target
        if (uint8_t* result = Memory::PatternScan(g_GameDLLs.Engine, site.pattern, site.name))
        {
            Memory::PatchBytes(reinterpret_cast<uintptr_t>(result + 2), "\x90\xE9", 2);
            ++patched;
        }
    }
    spdlog::log(patched == 3 ? spdlog::level::info : spdlog::level::warn, "[FMV] Engine video SETRES removed ({}/3)", patched);
}

void FMV::InitD3DDrvHooks()
{
    if (g_GameDLLs.D3DDrv == nullptr)
        return;

    // StartVideo: never switch to 640x480, so RestoreResAfterVideo has nothing to restore either
    if (uint8_t* result = Memory::PatternScan(g_GameDLLs.D3DDrv, "75 0C 81 B9 80 00 00 00 E0 01 00 00 74 ? 89 87 48 5D 00 00", "StartVideo SetRes 640x480"))
    {
        Memory::PatchBytes(reinterpret_cast<uintptr_t>(result), "\x90\x90", 2);
        Memory::PatchBytes(reinterpret_cast<uintptr_t>(result + 12), "\xEB", 1);
    }

    int hooks = 0;
    if (uint8_t* result = Memory::PatternScan(g_GameDLLs.D3DDrv, "FF 15 ? ? ? ? 85 C0 74 ? 8B 96 98 00 00 00 52", "Back buffer video copy"))
    {
        static SafetyHookMid VideoCopyMidHook{};
        VideoCopyMidHook = safetyhook::create_mid(result, &CenterBackBufferVideo);
        hooks += VideoCopyMidHook ? 1 : 0;
    }
    if (uint8_t* result = Memory::PatternScan(g_GameDLLs.D3DDrv, "FF 15 ? ? ? ? 85 C0 75 ? 8B 44 24 ? 50 8B 08 FF 51 28", "Back buffer video copy loop"))
    {
        static SafetyHookMid VideoCopyLoopMidHook{};
        VideoCopyLoopMidHook = safetyhook::create_mid(result, &CenterBackBufferVideo);
        hooks += VideoCopyLoopMidHook ? 1 : 0;
    }
    if (void* fn = reinterpret_cast<void*>(
            GetProcAddress(g_GameDLLs.D3DDrv, "?DisplayVideo@UD3DRenderDevice@@UAEXPAVUCanvas@@PAX@Z")))
    {
        g_DisplayVideoHook = safetyhook::create_inline(fn, &DisplayVideo_Hook);
        hooks += g_DisplayVideoHook ? 1 : 0;
    }

    g_DrawText = reinterpret_cast<DrawTextFn>(GetProcAddress(g_GameDLLs.Engine, "?DrawTextC@UCanvas@@UAEXPBGK@Z"));
    g_TextSize = reinterpret_cast<TextSizeFn>(GetProcAddress(g_GameDLLs.Engine, "?WrappedStrLenf@UCanvas@@UAAXPAVUFont@@AAH1PBGZZ"));
    g_CanvasFlush = reinterpret_cast<CanvasFlushFn>(GetProcAddress(g_GameDLLs.Engine, "?Flush@FCanvasUtil@@QAEXH@Z"));
    g_FNameCtor = reinterpret_cast<FNameCtorFn>(GetProcAddress(g_GameDLLs.Core, "??0FName@@QAE@PBGW4EFindName@@@Z"));
    g_GetLanguage = reinterpret_cast<GetLanguageFn>(GetProcAddress(g_GameDLLs.Core, "?GetLanguage@UObject@@SAPBGXZ"));
    spdlog::info("[FMV] Subtitle exports: DrawTextC={} WrappedStrLenf={} Flush={} FName={} GetLanguage={}",
                 g_DrawText != nullptr, g_TextSize != nullptr, g_CanvasFlush != nullptr, g_FNameCtor != nullptr,
                 g_GetLanguage != nullptr);

    g_PrepareTexture = reinterpret_cast<PrepareTextureFn>(
        GetProcAddress(g_GameDLLs.D3DDrv, "?PrepareTexture@UD3DRenderDevice@@QAEPAVUTexture@@HH@Z"));
    if (HMODULE bink = GetModuleHandleW(L"binkw32.dll"))
        g_BinkCopyToBuffer = reinterpret_cast<BinkCopyToBufferFn>(GetProcAddress(bink, "_BinkCopyToBuffer@28"));
    if (void* fn = reinterpret_cast<void*>(
            GetProcAddress(g_GameDLLs.D3DDrv, "?StartVideo@UD3DRenderDevice@@UAEXPAVUCanvas@@HHH@Z")))
    {
        g_StartVideoHook = safetyhook::create_inline(fn, &StartVideo_Hook);
        hooks += g_StartVideoHook ? 1 : 0;
    }
    if (void* fn = reinterpret_cast<void*>(
            GetProcAddress(g_GameDLLs.D3DDrv, "?OpenVideo@UD3DRenderDevice@@UAEXPAVUCanvas@@PADHHH@Z")))
    {
        g_OpenVideoHook = safetyhook::create_inline(fn, &OpenVideo_Hook);
        hooks += g_OpenVideoHook ? 1 : 0;
    }
    if (void* fn = reinterpret_cast<void*>(
            GetProcAddress(g_GameDLLs.D3DDrv, "?CloseVideo@UD3DRenderDevice@@UAEXPAVUCanvas@@@Z")))
    {
        g_CloseVideoHook = safetyhook::create_inline(fn, &CloseVideo_Hook);
        hooks += g_CloseVideoHook ? 1 : 0;
    }

    const bool ok = hooks == 6 && g_PrepareTexture != nullptr && g_BinkCopyToBuffer != nullptr;
    spdlog::log(ok ? spdlog::level::info : spdlog::level::warn, "[FMV] Initialized ({}/6 hooks, PrepareTexture={}, BinkCopyToBuffer={})",
                hooks, g_PrepareTexture != nullptr, g_BinkCopyToBuffer != nullptr);
}
