#include "stdafx.h"
#include "hud.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"
#include "script_bool_reader.hpp"

#include <cmath>

namespace
{
    constexpr const wchar_t* kPropHudOffsetX = L"HUD_OFFSET_X";
    constexpr const wchar_t* kPropWidescreen = L"bWidescreenMode";
    constexpr const wchar_t* kPropHudAspect  = L"HudAspectRatio";
    constexpr const wchar_t* kPropTrainingY    = L"TrainingContinueY";
    constexpr const wchar_t* kPropTrainingText = L"TrainingContinueText";

    constexpr unsigned kCanvasViewport = 0x90;
    constexpr unsigned kViewportSizeX  = 0x7C;
    constexpr unsigned kViewportSizeY  = 0x80;

    constexpr float kVirtualWidth  = 640.0f;
    constexpr float kVirtualHeight = 480.0f;
    constexpr float kBaseAspect    = 4.0f / 3.0f;
    constexpr int   kHudOffsetX    = 24; // EchelonGameInfo default

    // EHudAspectRatio; 0 = Auto (the screen). 21:9 panels are 64:27.
    constexpr float kHudAspects[] = { 0.0f, 4.0f / 3.0f, 16.0f / 9.0f, 64.0f / 27.0f };

    float HudAspect(float screenAspect)
    {
        const unsigned choice = ScriptBoolReader::ReadByte(kPropHudAspect);
        if (choice == 0 || choice >= std::size(kHudAspects))
            return screenAspect;
        return std::min(screenAspect, kHudAspects[choice]);
    }

    // Edge tiles: solid fills stretch to the screen edge, pictures get black bars beside them
    constexpr float    kEdgeTolerance   = 1.5f;
    constexpr float    kMinEdgeWidth    = 16.0f; // virtual units, keeps border lines out
    constexpr float    kMinBarHeight    = 8.0f;  // virtual units, keeps divider lines out
    constexpr float    kMinPicHeight    = 64.0f; // virtual units, keeps the UWindow cursor (32) out
    constexpr float    kSolidFillTexels = 16.0f;
    constexpr uint32_t kBlack           = 0xFF000000;

    // Above 640x480, magnified atlas tiles bilinear-blend the neighboring tile's texels at their edges
    constexpr bool kClampTileEdges = true;

    // Read in place of 1/640 by the canvas tile and text transforms
    float g_ScaleX   = 1.0f / kVirtualWidth;
    float g_OffsetPx = 0.0f; // pillar width, the 640x480 layout is centered by this
    float g_LayoutPx = 0.0f; // 640 virtual units in pixels
    float g_UnitPx   = 1.0f; // pixels per virtual unit
    float g_ScreenPx = 0.0f;

    using DrawTileFn = void(__thiscall*)(void*, float, float, float, float, float, float, float, float, float, void*, uint32_t);
    DrawTileFn g_DrawTile = nullptr; // FCanvasUtil::DrawTile

    void* FollowThunk(void* fn)
    {
        auto* p = static_cast<uint8_t*>(fn);
        return (p != nullptr && *p == 0xE9) ? reinterpret_cast<void*>(Memory::GetAbsolute(reinterpret_cast<uintptr_t>(p + 1))) : fn;
    }

    void* EngineExport(const char* name)
    {
        return FollowThunk(reinterpret_cast<void*>(GetProcAddress(g_GameDLLs.Engine, name)));
    }

    // fmul st(1) / fmul [1/640]: the virtual-to-pixel X scale, inlined in the tile and text paths
    int PatchScaleOperands()
    {
        auto* base = reinterpret_cast<uint8_t*>(g_GameDLLs.Engine);
        auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
        const IMAGE_SECTION_HEADER* section = IMAGE_FIRST_SECTION(nt);
        int patched = 0;
        for (unsigned s = 0; s < nt->FileHeader.NumberOfSections; ++s, ++section)
        {
            if ((section->Characteristics & IMAGE_SCN_CNT_CODE) == 0)
                continue;
            uint8_t* p = base + section->VirtualAddress;
            uint8_t* end = p + section->Misc.VirtualSize - 8;
            for (; p < end; ++p)
            {
                if (p[0] != 0xD8 || p[1] != 0xC9 || p[2] != 0xD8 || p[3] != 0x0D)
                    continue;
                const auto* operand = *reinterpret_cast<const float* const*>(p + 4);
                const auto address = reinterpret_cast<uintptr_t>(operand);
                if (address < reinterpret_cast<uintptr_t>(base) || address >= reinterpret_cast<uintptr_t>(base) + nt->OptionalHeader.SizeOfImage)
                    continue;
                if (*operand != 1.0f / kVirtualWidth)
                    continue;
                Memory::Write<uintptr_t>(reinterpret_cast<uintptr_t>(p + 4), reinterpret_cast<uintptr_t>(&g_ScaleX));
                ++patched;
            }
        }
        return patched;
    }

    void WriteScriptInt(const wchar_t* name, int value)
    {
        if (int* prop = static_cast<int*>(ScriptBoolReader::GetAddress(name, nullptr)))
            *prop = value;
    }

    void UpdateLayout(int width, int height)
    {
        if (width <= 0 || height <= 0)
            return;

        const float w = static_cast<float>(width);
        const float h = static_cast<float>(height);
        const float aspect = w / h;
        int hudOffsetX = kHudOffsetX;
        if (aspect > kBaseAspect)
        {
            g_ScaleX   = h / (kVirtualHeight * w);
            g_UnitPx   = h / kVirtualHeight;
            g_LayoutPx = h * kBaseAspect;
            g_OffsetPx = (w - g_LayoutPx) * 0.5f;
            // Negative: the edge-anchored HUD moves out of the 4:3 area to the screen edges
            hudOffsetX -= static_cast<int>((h * HudAspect(aspect) - g_LayoutPx) * 0.5f / g_UnitPx);
        }
        else
        {
            g_ScaleX   = 1.0f / kVirtualWidth;
            g_UnitPx   = w / kVirtualWidth;
            g_LayoutPx = w;
            g_OffsetPx = 0.0f;
        }
        g_ScreenPx = w;

        WriteScriptInt(kPropHudOffsetX, hudOffsetX);
        WriteScriptInt(kPropWidescreen, aspect >= 1.5f ? 1 : 0);
    }

    safetyhook::InlineHook g_UpdateHook{};
    void __fastcall Update_Hook(char* canvas, void* /*edx*/)
    {
        g_UpdateHook.thiscall<void>(canvas);
        if (char* viewport = *reinterpret_cast<char**>(canvas + kCanvasViewport))
            UpdateLayout(*reinterpret_cast<int*>(viewport + kViewportSizeX), *reinterpret_cast<int*>(viewport + kViewportSizeY));
    }

    // The clip is relative to the origin; the widened layout runs past 640 on the right
    safetyhook::InlineHook g_SetClipHook{};
    void __fastcall SetClip_Hook(void* canvas, void* /*edx*/, float x, float y)
    {
        if (x == kVirtualWidth && y == kVirtualHeight)
            x += 2.0f * g_OffsetPx / g_UnitPx;
        g_SetClipHook.thiscall<void>(canvas, x, y);
    }

    void __fastcall DrawGlyph(void* util, void* /*edx*/, float x1, float y1, float x2, float y2,
                              float u1, float v1, float u2, float v2, float z, void* material, uint32_t color)
    {
        g_DrawTile(util, x1 + g_OffsetPx, y1, x2 + g_OffsetPx, y2, u1, v1, u2, v2, z, material, color);
    }

    struct TileSpan
    {
        float p1, p2, t1, t2;
    };

    // Magnified axis: unchanged mapping, edge texel centers held over the outer pixels so bilinear never reaches the
    // neighboring tile (an inset would squeeze 2-texel frame corners). Spans may be negative (flipped tiles).
    int SplitAxis(float p1, float p2, float t1, float t2, TileSpan* out)
    {
        const float extent = p2 - p1;
        const float span = t2 - t1;
        if (std::fabs(extent) <= std::fabs(span) * 1.01f)
        {
            out[0] = { p1, p2, t1, t2 };
            return 1;
        }
        const float half = std::copysign(0.5f, span);
        if (std::fabs(span) <= 1.0f)
        {
            out[0] = { p1, p2, (t1 + t2) * 0.5f, (t1 + t2) * 0.5f };
            return 1;
        }

        // Whole pixels so DrawTile truncates shared edges alike; the first inner pixel center is past the edge texel center
        const float strip = std::copysign(std::ceil(0.5f * std::fabs(extent / span) - 0.5f), extent);
        if (2.0f * std::fabs(strip) >= std::fabs(extent))
        {
            out[0] = { p1, p2, t1 + half, t2 - half };
            return 1;
        }
        const float inner = span * (strip / extent);
        out[0] = { p1, p1 + strip, t1 + half, t1 + half };
        out[1] = { p1 + strip, p2 - strip, t1 + inner, t2 - inner };
        out[2] = { p2 - strip, p2, t2 - half, t2 - half };
        return 3;
    }

    void DrawTextured(void* util, float x1, float y1, float x2, float y2,
                      float u1, float v1, float u2, float v2, float z, void* material, uint32_t color)
    {
        if (!kClampTileEdges || material == nullptr || g_UnitPx <= 1.0f)
        {
            g_DrawTile(util, x1, y1, x2, y2, u1, v1, u2, v2, z, material, color);
            return;
        }

        TileSpan xs[3], ys[3];
        const int nx = SplitAxis(x1, x2, u1, u2, xs);
        const int ny = SplitAxis(y1, y2, v1, v2, ys);
        for (int j = 0; j < ny; ++j)
            for (int i = 0; i < nx; ++i)
                g_DrawTile(util, xs[i].p1, ys[j].p1, xs[i].p2, ys[j].p2, xs[i].t1, ys[j].t1, xs[i].t2, ys[j].t2, z, material, color);
    }

    void __fastcall DrawTile(void* util, void* /*edx*/, float x1, float y1, float x2, float y2,
                             float u1, float v1, float u2, float v2, float z, void* material, uint32_t color)
    {
        // Thin textured lines spanning the whole 640 width (mission complete/failed noise lines)
        // map across the screen, the slide-out moves with them
        if (g_OffsetPx > 0.0f && std::fabs((x2 - x1) - g_LayoutPx) < kEdgeTolerance
            && y2 - y1 < kMinBarHeight * g_UnitPx && std::fabs(u2 - u1) > kSolidFillTexels)
        {
            const float stretch = g_ScreenPx / g_LayoutPx;
            DrawTextured(util, x1 * stretch, y1, x2 * stretch, y2, u1, v1, u2, v2, z, material, color);
            return;
        }

        x1 += g_OffsetPx;
        x2 += g_OffsetPx;

        if (g_OffsetPx > 0.0f && x2 - x1 >= kMinEdgeWidth * g_UnitPx)
        {
            const float right = g_OffsetPx + g_LayoutPx;
            const bool atLeft  = std::fabs(x1 - g_OffsetPx) < kEdgeTolerance;
            const bool atRight = std::fabs(x2 - right) < kEdgeTolerance;
            // Thin fills are meters (Camera Jammer charge) whose end can land on the boundary by chance
            if (std::fabs(u2 - u1) <= kSolidFillTexels && y2 - y1 >= kMinBarHeight * g_UnitPx)
            {
                if (atLeft)
                    x1 = 0.0f;
                if (atRight)
                    x2 = g_ScreenPx;
            }
            else if (y2 - y1 >= kMinPicHeight * g_UnitPx)
            {
                if (atLeft)
                    g_DrawTile(util, 0.0f, y1, g_OffsetPx, y2, 0.0f, 0.0f, 1.0f, 1.0f, z, nullptr, kBlack);
                if (atRight)
                    g_DrawTile(util, right, y1, g_ScreenPx, y2, 0.0f, 0.0f, 1.0f, 1.0f, z, nullptr, kBlack);
            }
        }

        DrawTextured(util, x1, y1, x2, y2, u1, v1, u2, v2, z, material, color);
    }

    constexpr unsigned kCanvasSizeX = 0x80;
    constexpr unsigned kCanvasSizeY = 0x84;

    bool CanvasSize(uintptr_t canvas, float& sizeX, float& sizeY)
    {
        if (canvas == 0)
            return false;
        const int x = *reinterpret_cast<int*>(canvas + kCanvasSizeX);
        const int y = *reinterpret_cast<int*>(canvas + kCanvasSizeY);
        sizeX = static_cast<float>(x);
        sizeY = static_cast<float>(y);
        return x > 0 && y > 0;
    }

    // Mission complete/failed titles size their font by SizeX/640 and place it in raw pixels
    void ScaleCompleteTitle(SafetyHookContext& ctx)
    {
        float sizeX, sizeY;
        if (!CanvasSize(*reinterpret_cast<uintptr_t*>(ctx.esp + 0x10), sizeX, sizeY))
            return;
        const float ratio = (kVirtualWidth * sizeY) / (kVirtualHeight * sizeX);
        *reinterpret_cast<float*>(ctx.esp + 0x20) *= ratio;
        *reinterpret_cast<float*>(ctx.esp + 0x30) *= ratio;
    }

    void PlaceCompleteTitle(SafetyHookContext& ctx)
    {
        float sizeX, sizeY;
        if (!CanvasSize(ctx.ecx, sizeX, sizeY))
            return;
        float& x = *reinterpret_cast<float*>(ctx.esp + 0x00);
        float& y = *reinterpret_cast<float*>(ctx.esp + 0x04);
        const float scaleY = sizeY / kVirtualHeight;
        const float halfX = static_cast<float>(static_cast<int>(sizeX) / 2);

        // Only the 2.5-5 s phase centers the title on SizeX/2, unscaled
        const float elapsed = *reinterpret_cast<float*>(ctx.ebp + 0x474);
        if (elapsed >= 2.5f && elapsed < 5.0f)
            x = halfX - (halfX - x) * scaleY + scaleY;

        y = (y - static_cast<float>(static_cast<int>(sizeY) / 2) + kVirtualHeight * 0.5f) * scaleY;
    }

    void ScaleFailedTitle(SafetyHookContext& ctx)
    {
        float sizeX, sizeY;
        if (!CanvasSize(*reinterpret_cast<uintptr_t*>(ctx.esp + 0x18), sizeX, sizeY))
            return;
        *reinterpret_cast<float*>(ctx.esp + 0x2C) *= (kVirtualWidth * sizeY) / (kVirtualHeight * sizeX);
    }

    void PlaceFailedTitle(SafetyHookContext& ctx)
    {
        float sizeX, sizeY;
        if (!CanvasSize(ctx.ecx, sizeX, sizeY))
            return;
        float& x = *reinterpret_cast<float*>(ctx.esp + 0x00);
        float& y = *reinterpret_cast<float*>(ctx.esp + 0x04);
        const float scaleY = sizeY / kVirtualHeight;
        y = y - static_cast<float>(static_cast<int>(sizeY) / 2) + 4.0f + (kVirtualHeight * 0.5f - 4.0f) * scaleY;
        x += *reinterpret_cast<float*>(ctx.esp + 0x2C); // glyph advance correction
    }

    // The training box hardcodes "Space bar to continue". Script supplies the text with the bound key filled in,
    // and draws the controller prompt itself at the exported Y. Without the script variables the stock text stays.
    void PlaceTrainingContinue(SafetyHookContext& ctx)
    {
        if (float* y = static_cast<float*>(ScriptBoolReader::GetAddress(kPropTrainingY, nullptr)))
            *y = *reinterpret_cast<float*>(ctx.esp + 0x04);
    }

    void SwapTrainingContinueText(SafetyHookContext& ctx)
    {
        static const wchar_t kEmpty[] = L"";
        const auto* text = static_cast<const uintptr_t*>(ScriptBoolReader::GetAddress(kPropTrainingText, nullptr));
        if (text != nullptr)
            *reinterpret_cast<uintptr_t*>(ctx.esp) = (text[0] != 0 && text[1] > 1) ? text[0] : reinterpret_cast<uintptr_t>(kEmpty); // FString Data, ArrayNum
    }

    bool RedirectCall(uint8_t* call, void* target)
    {
        if (call == nullptr || call[0] != 0xE8)
            return false;
        void* original = FollowThunk(reinterpret_cast<void*>(Memory::GetAbsolute(reinterpret_cast<uintptr_t>(call + 1))));
        if (g_DrawTile == nullptr)
            g_DrawTile = reinterpret_cast<DrawTileFn>(original);
        else if (reinterpret_cast<void*>(g_DrawTile) != original)
            return false;
        Memory::Write<int32_t>(reinterpret_cast<uintptr_t>(call + 1),
                               static_cast<int32_t>(reinterpret_cast<uintptr_t>(target) - reinterpret_cast<uintptr_t>(call + 5)));
        return true;
    }
}

void Hud::Initialize()
{
    if (g_GameDLLs.Engine == nullptr)
        return;

    ScriptBoolReader::RegisterInt(kPropHudOffsetX, kHudOffsetX);
    ScriptBoolReader::RegisterInt(kPropWidescreen, 0);
    ScriptBoolReader::RegisterByte(kPropHudAspect, 0);
    ScriptBoolReader::RegisterFloat(kPropTrainingY, 0.0f);
    ScriptBoolReader::RegisterInt(kPropTrainingText, 0); // a string, only its address is used

    const int patched = PatchScaleOperands();

    // FCanvasUtil::DrawTile callers: UCanvas::DrawTile, then the two glyph paths of the text renderer
    int redirected = 0;
    if (uint8_t* p = Memory::PatternScan(g_GameDLLs.Engine, "51 8B 8E 94 00 00 00 E8 ? ? ? ? 5F 5E 5B 83 C4 0C C2 48 00", "Canvas tile draw"))
        redirected += RedirectCall(p + 7, reinterpret_cast<void*>(&DrawTile));
    if (uint8_t* p = Memory::PatternScan(g_GameDLLs.Engine, "8B 8F 94 00 00 00 52 E8", "Canvas glyph draw"))
        redirected += RedirectCall(p + 7, reinterpret_cast<void*>(&DrawGlyph));
    if (uint8_t* p = Memory::PatternScan(g_GameDLLs.Engine, "8B 8E 94 00 00 00 52 E8", "Canvas glyph draw (styled)"))
        redirected += RedirectCall(p + 7, reinterpret_cast<void*>(&DrawGlyph));

    if (void* fn = EngineExport("?Update@UCanvas@@UAEXXZ"))
        g_UpdateHook = safetyhook::create_inline(fn, &Update_Hook);
    if (void* fn = EngineExport("?SetClip@UCanvas@@UAEXMM@Z"))
        g_SetClipHook = safetyhook::create_inline(fn, &SetClip_Hook);

    const bool ok = patched == 4 && redirected == 3 && g_UpdateHook && g_SetClipHook;
    spdlog::log(ok ? spdlog::level::info : spdlog::level::warn,
                "[HUD] Initialized (scale operands {}/4, draw calls {}/3, Update={}, SetClip={})", patched, redirected,
                g_UpdateHook ? "ok" : "FAILED", g_SetClipHook ? "ok" : "FAILED");
}

void Hud::OnSetRes(int width, int height)
{
    UpdateLayout(width, height);
}

void Hud::InitEchelonHUDHooks()
{
    if (g_GameDLLs.EchelonHUD == nullptr)
        return;

    struct Site { const char* pattern; int offset; void(*fn)(SafetyHookContext&); const char* name; };
    static const Site sites[] =
    {
        { "D9 5C 24 40 FF 92 98 00 00 00 8B 44 24 10 8B 48 40 89 48 48", 10, &ScaleCompleteTitle, "Mission complete title scale" },
        { "DB 44 24 24 52 51 D9 1C 24 FF 90 90 00 00 00", 9, &PlaceCompleteTitle, "Mission complete title position" },
        { "DB 44 24 38 89 50 48 8B 4C 24 18 D9 5C 24 30", 4, &ScaleFailedTitle, "Mission failed title scale" },
        { "D8 6C 24 34 D9 1C 24 FF 90 90 00 00 00", 7, &PlaceFailedTitle, "Mission failed title position" },
        { "D8 64 24 24 8B 4C 24 10 51 D8 0D ? ? ? ? 8B 11 DA 44 24 1C D9 1C 24 68 00 00 A0 43 FF 92 90 00 00 00", 29, &PlaceTrainingContinue, "Training continue position" },
        { "89 48 78 FF 15 ? ? ? ? 8B 4C 24 30 83 C4 14 50 FF 15", 17, &SwapTrainingContinueText, "Training continue text" },
    };
    static SafetyHookMid hooks[std::size(sites)];

    int installed = 0;
    for (size_t i = 0; i < std::size(sites); ++i)
    {
        if (uint8_t* p = Memory::PatternScan(g_GameDLLs.EchelonHUD, sites[i].pattern, sites[i].name))
        {
            hooks[i] = safetyhook::create_mid(p + sites[i].offset, sites[i].fn);
            installed += hooks[i] ? 1 : 0;
        }
    }
    spdlog::log(installed == static_cast<int>(std::size(sites)) ? spdlog::level::info : spdlog::level::warn, "[HUD] EchelonHUD hooks {}/{}", installed, std::size(sites));
}
