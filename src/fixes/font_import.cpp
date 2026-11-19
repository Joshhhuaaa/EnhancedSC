#include "stdafx.h"
#include "font_import.hpp"

#include "callbacks.h"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    // Cells after 0xFF in the stock .pcx fonts, in this order. Ó/ó are blank in several stock fonts.
    constexpr wchar_t kExtraChars[] = L"ĄĆĘŁŃŚŹŻąćęłńśźżÓó";
    constexpr int kStockChars = 0x100;
    constexpr int kMaxChars = 0x200;

    struct FArray
    {
        void* Data;
        int   Num;
        int   Max;
    };

    struct FFontCharacter
    {
        int StartU;
        int StartV;
        int USize;
        int VSize;
    };

    struct FFontPage
    {
        void*  Texture;
        FArray Characters;
    };

    using CharRemapAddFn = uint16_t*(__thiscall*)(void* map, const uint16_t* key, const uint16_t* value);

    CharRemapAddFn   g_CharRemapAdd = nullptr;
    SafetyHookInline g_hkPcxFontImport{};
    SafetyHookMid    g_hkCp437Reorder{};
    SafetyHookInline g_hkTrueTypeImport{};
    SafetyHookMid    g_hkGlyphHeight{};
    SafetyHookMid    g_hkGlyphDraw{};

    int CALLBACK FaceFound(const LOGFONTW*, const TEXTMETRICW*, DWORD, LPARAM found)
    {
        *reinterpret_cast<bool*>(found) = true;
        return 0;
    }

    // First character above Latin-1 in a Charset_*.txt (UTF-16 LE), or 0
    wchar_t FirstExtendedChar(const std::wstring& path)
    {
        std::ifstream file(path, std::ios::binary);
        std::vector<char> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        for (size_t i = 2; i + 1 < bytes.size(); i += 2)
        {
            const wchar_t ch = static_cast<wchar_t>(static_cast<uint8_t>(bytes[i]) | static_cast<uint8_t>(bytes[i + 1]) << 8);
            if (ch >= 0x100)
                return ch;
        }
        return 0;
    }

    // Same CreateFontW call as the factory. A font's embedded bitmaps can lack glyphs its outlines have.
    bool DrawsGlyph(const wchar_t* face, int height, bool antiAlias, wchar_t ch)
    {
        constexpr int kSize = 64;
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(info.bmiHeader);
        info.bmiHeader.biWidth = kSize;
        info.bmiHeader.biHeight = -kSize;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;

        void* bits = nullptr;
        HDC dc = CreateCompatibleDC(nullptr);
        HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        HFONT font = CreateFontW(-height, 0, 0, 0, FW_NORMAL, 0, 0, 0, ANSI_CHARSET, 0, 0,
                                 antiAlias ? ANTIALIASED_QUALITY : NONANTIALIASED_QUALITY, 0, face);
        bool ink = false;
        if (dc && bitmap && font && bits)
        {
            HGDIOBJ oldBitmap = SelectObject(dc, bitmap);
            HGDIOBJ oldFont = SelectObject(dc, font);
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, RGB(255, 255, 255));
            TextOutW(dc, 0, 0, &ch, 1);
            GdiFlush();
            const auto* pixels = static_cast<const uint32_t*>(bits);
            for (int i = 0; i < kSize * kSize && !ink; ++i)
                ink = (pixels[i] & 0x00FFFFFF) != 0;
            SelectObject(dc, oldFont);
            SelectObject(dc, oldBitmap);
        }
        if (font)
            DeleteObject(font);
        if (bitmap)
            DeleteObject(bitmap);
        if (dc)
            DeleteDC(dc);
        return ink;
    }

    // UTrueTypeFontFactory: +0x6C FontName (FString)
    // CreateFontW quietly substitutes a missing face, so without this a system
    // lacking the font produces the wrong glyphs with no error
    void* __fastcall TrueTypeFontImport(void* self, void* edx, void* cls, void* parent, int name, uint32_t flags,
                                        void* context, void* warn)
    {
        auto* factory = static_cast<uint8_t*>(self);
        const wchar_t* face = *reinterpret_cast<const wchar_t**>(factory + 0x6C);
        if (face != nullptr && *reinterpret_cast<int*>(factory + 0x70) > 0)
        {
            LOGFONTW query{};
            query.lfCharSet = DEFAULT_CHARSET;
            wcsncpy_s(query.lfFaceName, face, _TRUNCATE);

            bool found = false;
            HDC dc = GetDC(nullptr);
            EnumFontFamiliesExW(dc, &query, FaceFound, reinterpret_cast<LPARAM>(&found), 0);
            ReleaseDC(nullptr, dc);

            if (found)
                spdlog::info("[FontImport] TrueType font '{}' found", Util::WideToUTF8(face));
            else
                spdlog::error("[FontImport] TrueType font '{}' is not installed or registered; its glyphs will come from a substitute font",
                              Util::WideToUTF8(face));

            // +0x78 Height, +0xA4 AntiAlias, +0xB4 Wildcard, +0xC0 Path (FStrings: data, num)
            const int height = *reinterpret_cast<int*>(factory + 0x78);
            const bool antiAlias = *reinterpret_cast<int*>(factory + 0xA4) != 0;
            const wchar_t* wildcard = *reinterpret_cast<const wchar_t**>(factory + 0xB4);
            const wchar_t* path = *reinterpret_cast<const wchar_t**>(factory + 0xC0);
            if (found && wildcard && path && *reinterpret_cast<int*>(factory + 0xB8) > 0 &&
                *reinterpret_cast<int*>(factory + 0xC4) > 0 && !wcspbrk(wildcard, L"*?"))
            {
                const wchar_t sample = FirstExtendedChar(std::wstring(path) + L"\\" + wildcard);
                if (sample != 0 && !DrawsGlyph(face, height, antiAlias, sample))
                    spdlog::error("[FontImport] TrueType font '{}' draws U+{:04X} from {} blank at height {}; its text will be empty",
                                  Util::WideToUTF8(face), static_cast<unsigned>(sample), Util::WideToUTF8(wildcard), height);
            }
        }

        return g_hkTrueTypeImport.unsafe_fastcall<void*>(self, edx, cls, parent, name, flags, context, warn);
    }

    // UFont: +0x2C CharactersPerPage, +0x30 Pages, +0x3C CharRemap, +0x50 IsRemapped
    void* __fastcall PcxFontImport(void* self, void* edx, void* cls, void* parent, int name, uint32_t flags,
                                   void* context, const wchar_t* type, const uint8_t** buffer,
                                   const uint8_t* bufferEnd, void* warn)
    {
        auto* font = static_cast<uint8_t*>(g_hkPcxFontImport.unsafe_fastcall<void*>(
            self, edx, cls, parent, name, flags, context, type, buffer, bufferEnd, warn));
        if (font == nullptr)
            return font;

        auto& pages = *reinterpret_cast<FArray*>(font + 0x30);
        if (pages.Num != 1)
            return font;

        auto& chars = static_cast<FFontPage*>(pages.Data)->Characters;
        auto* cells = static_cast<FFontCharacter*>(chars.Data);
        int extra = 0;
        while (kStockChars + extra < chars.Num && extra < static_cast<int>(std::size(kExtraChars)) - 1 &&
               cells[kStockChars + extra].USize > 0)
            ++extra;

        // A font without extra cells stays exactly what the stock importer produces
        if (extra == 0)
        {
            chars.Num = kStockChars;
            *reinterpret_cast<int*>(font + 0x2C) = kStockChars;
            return font;
        }

        chars.Num = kStockChars + extra;
        *reinterpret_cast<int*>(font + 0x50) = 1;

        // RemapChar draws any character missing from the map as a space, so the stock range maps to itself.
        // TMap::Add doesn't replace, so codes an extra cell overrides are left out here.
        void* remap = font + 0x3C;
        for (uint16_t c = 0; c < kStockChars; ++c)
            if (std::wstring_view(kExtraChars, extra).find(static_cast<wchar_t>(c)) == std::wstring_view::npos)
                g_CharRemapAdd(remap, &c, &c);
        for (int i = 0; i < extra; ++i)
        {
            const uint16_t key = kExtraChars[i];
            const uint16_t value = static_cast<uint16_t>(kStockChars + i);
            g_CharRemapAdd(remap, &key, &value);
        }

        spdlog::info("[FontImport] PCX font remapped with {} extra glyphs", extra);
        return font;
    }

    // UFontFactory::FactoryCreateBinary stops at 256 cells. Let it scan up to 512 and keep the
    // CP437 reorder table (256 entries) to the stock range; the extra cells stay in scan order.
    bool PatchPcxImport(HMODULE editor)
    {
        uint8_t* perPage = Memory::PatternScan(editor, "8D 77 30 6A 10 6A 01 8B CE C7 47 2C 00 01 00 00", "FontImport: PCX CharactersPerPage");
        uint8_t* add     = Memory::PatternScan(editor, "6A 10 0C 01 68 00 01 00 00 89 87 90 00 00 00", "FontImport: PCX Characters.Add");
        uint8_t* zero    = Memory::PatternScan(editor, "8B 0F C7 44 24 4C 00 10 00 00 C1 E0 04", "FontImport: PCX Characters clear");
        uint8_t* reorder = Memory::PatternScan(editor, "8B 56 08 3B C2 7C C9 8B 0E 8D 44 24 20", "FontImport: PCX CP437 reorder");
        uint8_t* remap   = Memory::PatternScan(editor, "8D 55 10 8D 45 10 52 50 8D 4E 3C E8", "FontImport: CharRemap add");
        auto*    create  = reinterpret_cast<uint8_t*>(GetProcAddress(editor,
            "?FactoryCreateBinary@UFontFactory@@UAEPAVUObject@@PAVUClass@@PAV2@VFName@@K1PBGAAPBEPBEPAVFFeedbackContext@@@Z"));

        if (!perPage || !add || !zero || !reorder || !remap || !create)
        {
            if (!create)
                spdlog::error("FontImport: UFontFactory::FactoryCreateBinary export not found");
            return false;
        }

        g_CharRemapAdd = reinterpret_cast<CharRemapAddFn>(Memory::GetAbsolute(reinterpret_cast<uintptr_t>(remap + 12)));

        Memory::Write<uint32_t>(reinterpret_cast<uintptr_t>(perPage + 12), kMaxChars);
        Memory::Write<uint32_t>(reinterpret_cast<uintptr_t>(add + 5), kMaxChars);
        Memory::Write<uint32_t>(reinterpret_cast<uintptr_t>(zero + 6), kMaxChars * sizeof(FFontCharacter));

        g_hkCp437Reorder = safetyhook::create_mid(reorder + 3, [](SafetyHookContext& ctx)
        {
            if (ctx.edx > static_cast<uintptr_t>(kStockChars))
                ctx.edx = kStockChars;
        });
        g_hkPcxFontImport = safetyhook::create_inline(create, &PcxFontImport);
        return g_hkCp437Reorder && g_hkPcxFontImport;
    }
}

// UTrueTypeFontFactory and UFontFactory, run by UCC and UnrealEd only
static void PatchEditor()
{
    HMODULE editor = GetModuleHandleA("Editor.dll");

    // The 64 KB used-character table is cleared with sizeof(pointer), so heap garbage adds random glyph pages
    uint8_t* clear = Memory::PatternScan(editor, "B9 04 00 00 00 8B 7D 10 33 C0 8B D9 C1 E9 02", "FontImport: UnicodeCheck clear");
    if (clear)
        Memory::Write<uint32_t>(reinterpret_cast<uintptr_t>(clear + 1), 0x10000);

    // StartV is stored one row below where TextOutW drew the glyph, cutting off accents on capitals
    uint8_t* startV = Memory::PatternScan(editor, "8B 55 0C 8B 0C B2 8B 55 E4 41 8B 52 04", "FontImport: glyph StartV");
    if (startV)
        Memory::PatchBytes(reinterpret_cast<uintptr_t>(startV + 9), "\x90", 1);

    const bool pcx = PatchPcxImport(editor);

    if (auto* create = reinterpret_cast<uint8_t*>(GetProcAddress(editor,
            "?FactoryCreateNew@UTrueTypeFontFactory@@UAEPAVUObject@@PAVUClass@@PAV2@VFName@@K1PAVFFeedbackContext@@@Z")))
        g_hkTrueTypeImport = safetyhook::create_inline(create, &TrueTypeFontImport);
    const bool faceCheck = static_cast<bool>(g_hkTrueTypeImport);

    // TrueType glyphs are positioned at the top of the cell, while PCX glyphs sit lower.
    // This makes PCX text appear too high when drawn at the same Y position. YPad (factory +0x88),
    // which normally only adds space between texture rows, is used to add top padding and shift the glyph down.
    uint8_t* height = Memory::PatternScan(editor, "8B BD 7C FF FF FF 8B 45 AC 8B 14 B7 8D 4C 10 02", "FontImport: glyph height");
    uint8_t* draw   = Memory::PatternScan(editor, "6A 01 52 8B 14 B1 50 8B 04 B7 50 52", "FontImport: glyph TextOutW y");
    if (height && draw)
    {
        g_hkGlyphHeight = safetyhook::create_mid(height, [](SafetyHookContext& ctx)
        {
            *reinterpret_cast<int*>(ctx.ebp - 0x50) += *reinterpret_cast<int*>(ctx.ebx + 0x88); // GetTextExtentPoint32W cy
        });
        g_hkGlyphDraw = safetyhook::create_mid(draw + 6, [](SafetyHookContext& ctx)
        {
            ctx.eax += *reinterpret_cast<int*>(ctx.ebx + 0x88);
        });
    }
    const bool baseline = g_hkGlyphHeight && g_hkGlyphDraw;

    spdlog::log(clear && startV && pcx && faceCheck && baseline ? spdlog::level::info : spdlog::level::warn,
                "[FontImport] Initialized (clear={}, startV={}, pcx={}, faceCheck={}, baseline={})", clear ? "applied" : "FAILED",
                startV ? "applied" : "FAILED", pcx ? "applied" : "FAILED", faceCheck ? "applied" : "FAILED",
                baseline ? "applied" : "FAILED");
}

void FontImport::Initialize()
{
    CallbackHandler::RegisterCallback(L"Editor.dll", PatchEditor);
}
