// The GDI functions the game calls, implemented for the browser: its fonts and
// its text, its palettes (read from palette files, engine/render/palette.cpp),
// and the device contexts: the screen's, and those Direct3D's surfaces hand
// out for GDI to draw in (IDirect3DSurface9::GetDC, platform/web/d3d9.cpp).
//
// Text. The game draws all its text with GDI (engine/ui/textdrawable.cpp):
// TextOutW and DrawTextW into the device context of a surface, in a font of
// its table (engine/ui/fontmanager.cpp) and a colour, after measuring it
// with GetTextMetricsW and GetTextExtentPoint32W. Here:
//   - the game's own font files (AddFontResourceExA) are read for what GDI
//     takes from them: the measures of the font (OS/2, hhea, head, VDMX) and
//     the width of each character at a size (cmap, hmtx, hdmx), so a text is
//     measured as Windows measures it, with or without a browser; and each
//     file is given to the page as a FontFace, under a family of its own;
//   - a font the game does not ship (Arial, Arial Narrow) is measured from
//     the measures of Windows' file, kept here, and its characters by the
//     page's canvas;
//   - the characters are drawn one by one at the positions those widths
//     give, by a canvas 2D context, and laid into the pixels of the surface
//     as GDI lays its text into a 32-bit surface: the colour mixed with what
//     is there by the coverage of the pixel, and alpha 0, which the
//     interface's composition takes as opaque (its alpha is inverted: 255 is
//     transparent, UIOverlay.fxo's test keeps what is under 255).
// Under Node there is no canvas: texts are measured but not drawn
// ("deferred: text without a canvas").

#include <windows.h>

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <emscripten.h>

void Deferred(const char *what);

// An object of GDI: what its handle points to.
struct WebGdiObject {
    enum Kind {
        Font,
        Palette,
        Region
    };

    explicit WebGdiObject(Kind kind) : kind(kind) {}
    virtual ~WebGdiObject() {}

    Kind kind;
};

// The objects made and not deleted yet: DeleteObject deletes only those
// (a stock object's handle is none of them).
static std::set<WebGdiObject *> s_objects;

// A palette: its colours.
struct WebPalette : WebGdiObject {
    WebPalette() : WebGdiObject(Palette) {}

    std::vector<PALETTEENTRY> entries;
};

// A rectangular region (the only kind the game makes).
struct WebRegion : WebGdiObject {
    WebRegion() : WebGdiObject(Region) {}

    RECT rect;
};

// A device context, and what is selected into it: the screen's, or one over
// the pixels of a surface (32-bit, Direct3D's A8R8G8B8: blue, green, red and
// alpha bytes, laid out from the top row down), which what is drawn in it
// changes.
struct WebDeviceContext {
    HGDIOBJ font;           // null for the default font
    void *bits;
    int pitch;
    int width;
    int height;
    int bitsPerPixel;
    COLORREF textColor;     // black at first
    int backgroundMode;     // OPAQUE at first
    COLORREF backgroundColor;   // white at first
    UINT textAlign;         // TA_LEFT | TA_TOP at first
    bool clipped;
    RECT clip;              // a copy of the region selected, when clipped
};
static WebDeviceContext s_screen = {NULL, NULL, 0, 0, 0, 0, 0, OPAQUE, 0xffffff, 0, false, {0, 0, 0, 0}};

// --- the font files ---------------------------------------------------------------------

// A font file of the game's, as GDI reads it: its face, and what its tables
// say of its measures and its characters.
struct WebFontFile {
    std::string path;           // as the game gave it
    int references;             // AddFontResourceExA calls not undone
    std::vector<unsigned char> data;
    std::string family;         // the name of its face (name 1)
    std::string pageFamily;     // the FontFace's family in the page
    int weight;                 // OS/2 usWeightClass
    bool italic;                // OS/2 fsSelection bit 0
    int unitsPerEm;
    int xMin, xMax;             // head: the bounds of every glyph
    int ascender, descender, lineGap;   // hhea
    int winAscent, winDescent;  // OS/2
    int averageWidth;           // OS/2 xAvgCharWidth
    WCHAR firstChar, lastChar;  // OS/2
    int glyphCount;             // maxp
    int horizontalMetrics;      // hhea numberOfHMetrics
    size_t hmtx, cmap, hdmx, vdmx;      // where those tables lie, 0 for none
};
static std::vector<WebFontFile *> s_fontFiles;

static unsigned ReadU16(const std::vector<unsigned char> &data, size_t at)
{
    return at + 2 <= data.size() ? (unsigned)data[at] << 8 | data[at + 1] : 0;
}

static int ReadS16(const std::vector<unsigned char> &data, size_t at)
{
    return (short)ReadU16(data, at);
}

static unsigned ReadU32(const std::vector<unsigned char> &data, size_t at)
{
    return ReadU16(data, at) << 16 | ReadU16(data, at + 2);
}

// The family of the face (name 1), in English, from Windows' names (UTF-16)
// or else the Macintosh ones.
static std::string FamilyName(const std::vector<unsigned char> &data, size_t name)
{
    unsigned count = ReadU16(data, name + 2);
    size_t strings = name + ReadU16(data, name + 4);
    std::string mac;
    for (unsigned i = 0; i < count; i++) {
        size_t record = name + 6 + i * 12;
        unsigned platform = ReadU16(data, record), language = ReadU16(data, record + 4);
        unsigned id = ReadU16(data, record + 6), length = ReadU16(data, record + 8);
        size_t at = strings + ReadU16(data, record + 10);
        if (id != 1 || at + length > data.size())
            continue;
        if (platform == 3 && language == 0x409) {
            std::string family;
            for (unsigned j = 0; j + 1 < length; j += 2) {
                unsigned c = ReadU16(data, at + j);
                family += c < 0x80 ? (char)c : '?';
            }
            return family;
        }
        if (platform == 1 && language == 0 && mac.empty())
            mac.assign(data.begin() + at, data.begin() + at + length);
    }
    return mac;
}

// Reads the tables of a TrueType file; false when it is not one.
static bool ReadFontFile(WebFontFile &file)
{
    const std::vector<unsigned char> &data = file.data;
    if (data.size() < 12)
        return false;
    unsigned tables = ReadU16(data, 4);
    size_t head = 0, hhea = 0, os2 = 0, name = 0, maxp = 0;
    file.hmtx = file.cmap = file.hdmx = file.vdmx = 0;
    for (unsigned i = 0; i < tables; i++) {
        size_t record = 12 + i * 16;
        std::string tag(data.begin() + std::min(record, data.size()), data.begin() + std::min(record + 4, data.size()));
        size_t offset = ReadU32(data, record + 8);
        if (offset >= data.size())
            continue;
        if (tag == "head")
            head = offset;
        else if (tag == "hhea")
            hhea = offset;
        else if (tag == "OS/2")
            os2 = offset;
        else if (tag == "name")
            name = offset;
        else if (tag == "maxp")
            maxp = offset;
        else if (tag == "hmtx")
            file.hmtx = offset;
        else if (tag == "cmap")
            file.cmap = offset;
        else if (tag == "hdmx")
            file.hdmx = offset;
        else if (tag == "VDMX")
            file.vdmx = offset;
    }
    if (head == 0 || hhea == 0 || os2 == 0 || name == 0 || maxp == 0 || file.hmtx == 0 || file.cmap == 0)
        return false;
    file.family = FamilyName(data, name);
    file.unitsPerEm = ReadU16(data, head + 18);
    file.xMin = ReadS16(data, head + 36);
    file.xMax = ReadS16(data, head + 40);
    file.ascender = ReadS16(data, hhea + 4);
    file.descender = ReadS16(data, hhea + 6);
    file.lineGap = ReadS16(data, hhea + 8);
    file.horizontalMetrics = ReadU16(data, hhea + 34);
    file.averageWidth = ReadS16(data, os2 + 2);
    file.weight = ReadU16(data, os2 + 4);
    file.italic = (ReadU16(data, os2 + 62) & 1) != 0;
    file.firstChar = (WCHAR)ReadU16(data, os2 + 64);
    file.lastChar = (WCHAR)ReadU16(data, os2 + 66);
    file.winAscent = ReadU16(data, os2 + 74);
    file.winDescent = ReadU16(data, os2 + 76);
    file.glyphCount = ReadU16(data, maxp + 4);
    // Windows' map of the characters (3, 1), format 4.
    size_t cmap = file.cmap;
    file.cmap = 0;
    for (unsigned i = 0, count = ReadU16(data, cmap + 2); i < count; i++) {
        size_t record = cmap + 4 + i * 8;
        size_t subtable = cmap + ReadU32(data, record + 4);
        if (ReadU16(data, record) == 3 && ReadU16(data, record + 2) == 1 && ReadU16(data, subtable) == 4)
            file.cmap = subtable;
    }
    return !file.family.empty() && file.unitsPerEm != 0 && file.cmap != 0 && file.horizontalMetrics != 0;
}

// The glyph of a character, 0 for none.
static unsigned GlyphOf(const WebFontFile &file, unsigned character)
{
    const std::vector<unsigned char> &data = file.data;
    size_t table = file.cmap;
    unsigned segments = ReadU16(data, table + 6) / 2;
    size_t ends = table + 14, starts = ends + segments * 2 + 2;
    size_t deltas = starts + segments * 2, offsets = deltas + segments * 2;
    for (unsigned i = 0; i < segments; i++) {
        if (character > ReadU16(data, ends + i * 2))
            continue;
        unsigned start = ReadU16(data, starts + i * 2);
        if (character < start)
            return 0;
        unsigned delta = ReadU16(data, deltas + i * 2);
        unsigned offset = ReadU16(data, offsets + i * 2);
        if (offset == 0)
            return (character + delta) & 0xffff;
        unsigned glyph = ReadU16(data, offsets + i * 2 + offset + (character - start) * 2);
        return glyph != 0 ? (glyph + delta) & 0xffff : 0;
    }
    return 0;
}

// The width of a glyph at a size in pixels: the hinted width the file keeps
// for that size (hdmx), else its width scaled and rounded.
static int GlyphWidth(const WebFontFile &file, unsigned glyph, int pixels)
{
    const std::vector<unsigned char> &data = file.data;
    if (file.hdmx != 0 && glyph < (unsigned)file.glyphCount) {
        unsigned records = ReadU16(data, file.hdmx + 2);
        size_t size = ReadU32(data, file.hdmx + 4);
        for (unsigned i = 0; i < records; i++) {
            size_t record = file.hdmx + 8 + i * size;
            if (record < data.size() && data[record] == pixels)
                return data[std::min(record + 2 + glyph, data.size() - 1)];
        }
    }
    unsigned metric = std::min(glyph, (unsigned)file.horizontalMetrics - 1);
    unsigned advance = ReadU16(data, file.hmtx + metric * 4);
    return (int)floor((double)advance * pixels / file.unitsPerEm + 0.5);
}

// The highest and lowest pixel of the font's glyphs at a size, from its
// table of them (VDMX's ratio 1:1); false when it has none for the size.
// With `cell` set, the size is the height of a line and `pixels` is set to
// the largest size whose glyphs fit in it.
static bool VerticalExtent(const WebFontFile &file, int height, bool cell, int *pixels, int *top, int *bottom)
{
    const std::vector<unsigned char> &data = file.data;
    if (file.vdmx == 0)
        return false;
    unsigned ratios = ReadU16(data, file.vdmx + 4);
    size_t group = 0;
    for (unsigned i = 0; i < ratios && group == 0; i++) {
        size_t ratio = file.vdmx + 6 + i * 4;
        unsigned x = data[std::min(ratio + 1, data.size() - 1)];
        unsigned start = data[std::min(ratio + 2, data.size() - 1)];
        unsigned end = data[std::min(ratio + 3, data.size() - 1)];
        if ((x == 0 && start == 0 && end == 0) || (x != 0 && start <= x && x <= end))
            group = file.vdmx + ReadU16(data, file.vdmx + 6 + ratios * 4 + i * 2);
    }
    if (group == 0)
        return false;
    unsigned entries = ReadU16(data, group);
    bool found = false;
    for (unsigned i = 0; i < entries; i++) {
        size_t entry = group + 4 + i * 6;
        int size = ReadU16(data, entry);
        int high = ReadS16(data, entry + 2), low = ReadS16(data, entry + 4);
        if (cell ? high - low <= height : size == height) {
            *pixels = size;
            *top = high;
            *bottom = low;
            found = true;
            if (!cell)
                break;
        }
    }
    return found;
}

// Gives a font file's face to the page, under a family of its own.
// clang-format off
EM_JS(void, WebAddFontFace, (const char *family, const unsigned char *bytes, int length, int weight, int italic), {
    var fonts = typeof document !== 'undefined' ? document.fonts : (typeof self !== 'undefined' ? self.fonts : null);
    if (!fonts || typeof FontFace === 'undefined')
        return;
    try {
        var face = new FontFace(UTF8ToString(family), HEAPU8.slice(bytes, bytes + length),
                                { weight: String(weight), style: italic ? 'italic' : 'normal' });
        fonts.add(face);
        face.load().catch(function (error) { console.warn('font ' + face.family + ': ' + error); });
    } catch (error) {
        console.warn('font ' + UTF8ToString(family) + ': ' + error);
    }
});
// clang-format on

// A font file of the game's: Windows adds its face for the program alone.
// The number of faces added (one), 0 for a file that cannot be read.
int WINAPI AddFontResourceExA(LPCSTR path, DWORD, LPVOID)
{
    if (path == NULL)
        return 0;
    for (WebFontFile *known : s_fontFiles) {
        if (strcasecmp(known->path.c_str(), path) == 0) {
            known->references++;
            return 1;
        }
    }
    HANDLE handle = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (handle == INVALID_HANDLE_VALUE)
        return 0;
    WebFontFile *file = new WebFontFile();
    std::vector<unsigned char> buffer(65536);
    DWORD read = 0;
    while (ReadFile(handle, buffer.data(), (DWORD)buffer.size(), &read, NULL) && read != 0)
        file->data.insert(file->data.end(), buffer.begin(), buffer.begin() + read);
    CloseHandle(handle);
    if (!ReadFontFile(*file)) {
        delete file;
        return 0;
    }
    file->path = path;
    file->references = 1;
    file->pageFamily = "aoe2 " + file->family;
    s_fontFiles.push_back(file);
    WebAddFontFace(file->pageFamily.c_str(), file->data.data(), (int)file->data.size(), file->weight, file->italic);
    return 1;
}

// The face stays in the page: only the game's own measuring forgets it.
BOOL WINAPI RemoveFontResourceExA(LPCSTR path, DWORD, LPVOID)
{
    for (size_t i = 0; path != NULL && i < s_fontFiles.size(); i++) {
        if (strcasecmp(s_fontFiles[i]->path.c_str(), path) == 0) {
            if (--s_fontFiles[i]->references == 0) {
                delete s_fontFiles[i];
                s_fontFiles.erase(s_fontFiles.begin() + i);
            }
            return TRUE;
        }
    }
    return FALSE;
}

// --- fonts --------------------------------------------------------------------------------

// The measures of a face the game asks for but does not ship, from Windows'
// files (units of the em square): the faces of the font table's texts.
struct WebSystemFace {
    const char *family;
    int weight;
    int unitsPerEm, winAscent, winDescent, ascender, descender, lineGap, averageWidth, xMin, xMax;
};
static const WebSystemFace s_systemFaces[] = {
    {"Arial", 400, 2048, 1854, 434, 1854, -434, 67, 904, -1361, 4096},
    {"Arial", 700, 2048, 1854, 434, 1854, -434, 67, 980, -1286, 4096},
    {"Arial Narrow", 400, 2048, 1888, 431, 1916, -434, 0, 741, -373, 2047},
    {"Arial Narrow", 700, 2048, 1910, 431, 1916, -434, 0, 803, -281, 2047},
};

// A font as the game describes it, and what it comes to: the face that
// draws it, its measures, the widths of its characters. Fonts of the same
// description share one (the font manager makes its 38 fonts again every
// 0.8 seconds).
struct WebFontFace {
    std::string css;            // the canvas's font
    const WebFontFile *file;    // null for a face the game does not ship
    int pixels;                 // the size of the em square
    bool emboldened;            // bold asked of a face that is not
    bool underline, strikeOut;
    TEXTMETRICW metrics;
    std::map<unsigned, int> widths;
};
static std::map<std::string, WebFontFace *> s_faces;

// A font: what CreateFontIndirectA or CreateFontW was given, and its face.
struct WebFont : WebGdiObject {
    WebFont() : WebGdiObject(Font), face(NULL) {}

    LOGFONTA description;
    WebFontFace *face;
};

static int Round(double value)
{
    return (int)floor(value + 0.5);
}

// The game's file of a face nearest the weight and the slant asked.
static const WebFontFile *FindFontFileOf(const char *family, int weight, bool italic)
{
    const WebFontFile *best = NULL;
    int bestScore = 0;
    for (const WebFontFile *file : s_fontFiles) {
        if (strcasecmp(file->family.c_str(), family) != 0)
            continue;
        int score = abs(file->weight - weight) + (file->italic != italic ? 1000 : 0);
        if (best == NULL || score < bestScore) {
            best = file;
            bestScore = score;
        }
    }
    return best;
}

// Faces the game ships that another of its files stands in for when their
// own are missing: Centaur MT (centrg_, centbd_, centit_.ttf, HD's, which
// the font manager gives for Lucida Blackletter) is not in the Conquerors
// trial the browser demo runs on (docs/web-assets.md); Georgia, which the
// trial has in its regular, bold and italic files, takes its place there.
// With HD's files the face is found and nothing changes.
static const struct {
    const char *family;
    const char *standIn;
} s_fontStandIns[] = {
    {"Centaur MT", "Georgia"},
};

static const WebFontFile *FindFontFile(const char *family, int weight, bool italic)
{
    const WebFontFile *file = FindFontFileOf(family, weight, italic);
    for (size_t i = 0; file == NULL && i < sizeof s_fontStandIns / sizeof s_fontStandIns[0]; i++) {
        if (strcasecmp(s_fontStandIns[i].family, family) == 0)
            file = FindFontFileOf(s_fontStandIns[i].standIn, weight, italic);
    }
    return file;
}

// Works out a font's face and measures as GDI does for a TrueType font: a
// negative height is the size of the em square, a positive one the height
// of a line (ascent and descent), 0 a default line of 16 pixels.
static WebFontFace *FaceOf(const LOGFONTA &description)
{
    int weight = description.lfWeight != 0 ? description.lfWeight : FW_NORMAL;
    bool italic = description.lfItalic != 0;
    char key[128];
    snprintf(key, sizeof key, "%s|%d|%d|%d|%d|%d", description.lfFaceName, (int)description.lfHeight, weight, italic,
             description.lfUnderline != 0, description.lfStrikeOut != 0);
    std::map<std::string, WebFontFace *>::iterator found = s_faces.find(key);
    if (found != s_faces.end())
        return found->second;

    WebFontFace *face = new WebFontFace();
    s_faces[key] = face;
    face->file = FindFontFile(description.lfFaceName, weight, italic);
    face->underline = description.lfUnderline != 0;
    face->strikeOut = description.lfStrikeOut != 0;
    WebSystemFace measures = {"", FW_NORMAL, 2048, 1854, 434, 1854, -434, 67, 904, -1361, 4096};
    std::string family;
    int faceWeight = FW_NORMAL;
    if (face->file != NULL) {
        const WebFontFile &file = *face->file;
        measures = {file.family.c_str(), file.weight, file.unitsPerEm, file.winAscent, file.winDescent,
                    file.ascender, file.descender, file.lineGap, file.averageWidth, file.xMin, file.xMax};
        // The page's face of the file; the browser's own of that name, if it
        // has one, until the file's is ready.
        family = "\"" + file.pageFamily + "\", \"" + file.family + "\", sans-serif";
        faceWeight = file.weight;
    }
    else {
        for (const WebSystemFace &system : s_systemFaces) {
            if (strcasecmp(system.family, description.lfFaceName) == 0 &&
                (strcmp(measures.family, "") == 0 || abs(system.weight - weight) < abs(measures.weight - weight)))
                measures = system;
        }
        family = description.lfFaceName[0] != 0 ? "\"" + std::string(description.lfFaceName) + "\", " : "";
        family += "sans-serif";
        faceWeight = measures.weight;
    }
    face->emboldened = weight >= 600 && faceWeight < 600;

    // The size: the em square's, or the largest whose line fits the height.
    LONG height = description.lfHeight != 0 ? description.lfHeight : 16;
    int top = 0, bottom = 0;
    bool extent = false;
    if (height < 0) {
        face->pixels = -height;
        extent = face->file != NULL && VerticalExtent(*face->file, face->pixels, false, &face->pixels, &top, &bottom);
    }
    else {
        extent = face->file != NULL && VerticalExtent(*face->file, height, true, &face->pixels, &top, &bottom);
        if (!extent)
            face->pixels = Round((double)height * measures.unitsPerEm / (measures.winAscent + measures.winDescent));
    }
    double scale = (double)face->pixels / measures.unitsPerEm;
    TEXTMETRICW &metrics = face->metrics;
    memset(&metrics, 0, sizeof metrics);
    metrics.tmAscent = extent ? top : Round(measures.winAscent * scale);
    metrics.tmDescent = extent ? -bottom : Round(measures.winDescent * scale);
    metrics.tmHeight = metrics.tmAscent + metrics.tmDescent;
    metrics.tmInternalLeading = metrics.tmHeight - face->pixels;
    metrics.tmExternalLeading = std::max(0, Round((measures.lineGap - ((measures.winAscent + measures.winDescent) -
                                                                       (measures.ascender - measures.descender))) * scale));
    metrics.tmAveCharWidth = std::max(1, Round(measures.averageWidth * scale)) + (face->emboldened ? 1 : 0);
    metrics.tmMaxCharWidth = Round((measures.xMax - measures.xMin) * scale) + (face->emboldened ? 1 : 0);
    metrics.tmWeight = face->emboldened ? FW_BOLD : faceWeight;
    metrics.tmOverhang = 0;
    metrics.tmDigitizedAspectX = 96;
    metrics.tmDigitizedAspectY = 96;
    metrics.tmFirstChar = face->file != NULL ? face->file->firstChar : 0x20;
    metrics.tmLastChar = face->file != NULL ? face->file->lastChar : 0xfffc;
    metrics.tmDefaultChar = 0x1f;
    metrics.tmBreakChar = 0x20;
    metrics.tmItalic = italic;
    metrics.tmUnderlined = face->underline;
    metrics.tmStruckOut = face->strikeOut;
    metrics.tmPitchAndFamily = 0x06 | 0x01;    // TrueType, vector, variable pitch
    metrics.tmCharSet = description.lfCharSet;

    char css[160];
    snprintf(css, sizeof css, "%s%d %dpx %s", italic ? "italic " : "", weight, face->pixels, family.c_str());
    face->css = css;
    return face;
}

static WebFont *NewFont(const LOGFONTA &description)
{
    WebFont *font = new WebFont();
    font->description = description;
    font->face = FaceOf(description);
    s_objects.insert(font);
    return font;
}

HFONT WINAPI CreateFontIndirectA(const LOGFONTA *description)
{
    if (description == NULL)
        return NULL;
    return reinterpret_cast<HFONT>(static_cast<WebGdiObject *>(NewFont(*description)));
}

HFONT WINAPI CreateFontW(int height, int width, int escapement, int orientation, int weight, DWORD italic,
                         DWORD underline, DWORD strikeOut, DWORD characterSet, DWORD outPrecision,
                         DWORD clipPrecision, DWORD quality, DWORD pitchAndFamily, LPCWSTR face)
{
    LOGFONTA description = {};
    description.lfHeight = height;
    description.lfWidth = width;
    description.lfEscapement = escapement;
    description.lfOrientation = orientation;
    description.lfWeight = weight;
    description.lfItalic = (BYTE)italic;
    description.lfUnderline = (BYTE)underline;
    description.lfStrikeOut = (BYTE)strikeOut;
    description.lfCharSet = (BYTE)characterSet;
    description.lfOutPrecision = (BYTE)outPrecision;
    description.lfClipPrecision = (BYTE)clipPrecision;
    description.lfQuality = (BYTE)quality;
    description.lfPitchAndFamily = (BYTE)pitchAndFamily;
    for (int i = 0; face != NULL && face[i] != 0 && i < LF_FACESIZE - 1; i++)
        description.lfFaceName[i] = face[i] < 0x80 ? (CHAR)face[i] : '?';
    return reinterpret_cast<HFONT>(static_cast<WebGdiObject *>(NewFont(description)));
}

// The face of the font selected in a context: the default font (System's
// measures, 16 pixels a line) when it has none.
static WebFontFace *SelectedFace(const WebDeviceContext *device)
{
    WebGdiObject *object = static_cast<WebGdiObject *>(device->font);
    if (s_objects.count(object) != 0 && object->kind == WebGdiObject::Font)
        return static_cast<WebFont *>(object)->face;
    static WebFontFace *system = NULL;
    if (system == NULL) {
        LOGFONTA description = {};
        description.lfHeight = 16;
        description.lfWeight = FW_BOLD;
        strcpy(description.lfFaceName, "System");
        system = FaceOf(description);
    }
    return system;
}

// The canvas's CSS font of a font (window.cpp shows the edit controls'
// text in it); "" for one that is not a font.
std::string WebFontCss(HFONT font)
{
    WebGdiObject *object = reinterpret_cast<WebGdiObject *>(font);
    if (s_objects.count(object) == 0 || object->kind != WebGdiObject::Font)
        return std::string();
    return static_cast<WebFont *>(object)->face->css;
}

// --- the page's canvas ---------------------------------------------------------------------

// clang-format off
// Whether the page can draw text: a canvas 2D context, kept for the text.
EM_JS(int, WebTextCanvas, (void), {
    if (Module.webTextContext === undefined) {
        Module.webTextContext = null;
        var canvas = null;
        if (typeof OffscreenCanvas !== 'undefined')
            canvas = new OffscreenCanvas(256, 64);
        else if (typeof document !== 'undefined' && document.createElement)
            canvas = document.createElement('canvas');
        if (canvas)
            Module.webTextContext = canvas.getContext('2d', { willReadFrequently: true });
    }
    return Module.webTextContext ? 1 : 0;
});

// The width of a character in a font, rounded to pixels as GDI's are.
EM_JS(int, WebCharacterWidth, (const char *css, int character), {
    var context = Module.webTextContext;
    context.font = UTF8ToString(css);
    if ('fontKerning' in context)
        context.fontKerning = 'none';
    return Math.round(context.measureText(String.fromCodePoint(character)).width);
});

// Draws `count` characters (code points) in a font, each at its position
// from `x` (pixels, its left at positions[i]) with its baseline `ascent`
// below `y`, in a colour (a COLORREF), into 32-bit pixels (blue, green, red,
// alpha) clipped to a rectangle: each pixel the text covers takes the colour
// by its coverage and alpha 0, as GDI's text does. A line across the text
// (underline, strike out) is drawn as a rectangle of the text's width.
EM_JS(void, WebDrawText, (const char *cssText, const unsigned *characters, int count, const int *positions,
                          int width, int ascent, int height, int x, int y, unsigned color, unsigned char *bits,
                          int pitch, int left, int top, int right, int bottom, int lineTop, int lineHeight), {
    var context = Module.webTextContext;
    var canvas = context.canvas;
    var pad = Math.ceil(height / 2) + 2;
    var w = width + 2 * pad, h = height + 2 * pad;
    if (canvas.width < w || canvas.height < h) {
        canvas.width = Math.max(canvas.width, w);
        canvas.height = Math.max(canvas.height, h);
    }
    context.clearRect(0, 0, w, h);
    context.font = UTF8ToString(cssText);
    if ('fontKerning' in context)
        context.fontKerning = 'none';
    context.textBaseline = 'alphabetic';
    context.textAlign = 'left';
    context.fillStyle = '#ffffff';
    for (var i = 0; i < count; i++) {
        var character = HEAPU32[(characters >> 2) + i];
        var text = character <= 0x10ffff && (character < 0xd800 || character >= 0xe000)
                       ? String.fromCodePoint(character) : '\ufffd';
        context.fillText(text, pad + HEAP32[(positions >> 2) + i], pad + ascent);
    }
    if (lineHeight > 0)
        context.fillRect(pad, pad + lineTop, width, lineHeight);
    var startX = Math.max(left, x - pad), endX = Math.min(right, x - pad + w);
    var startY = Math.max(top, y - pad), endY = Math.min(bottom, y - pad + h);
    if (startX >= endX || startY >= endY)
        return;
    var coverage = context.getImageData(startX - (x - pad), startY - (y - pad), endX - startX, endY - startY).data;
    var red = color & 0xff, green = (color >>> 8) & 0xff, blue = (color >>> 16) & 0xff;
    var span = endX - startX;
    for (var row = startY; row < endY; row++) {
        var source = (row - startY) * span * 4 + 3;
        var target = bits + row * pitch + startX * 4;
        for (var column = 0; column < span; column++, source += 4, target += 4) {
            var a = coverage[source];
            if (a === 0)
                continue;
            if (a === 255) {
                HEAPU8[target] = blue;
                HEAPU8[target + 1] = green;
                HEAPU8[target + 2] = red;
            } else {
                HEAPU8[target] += Math.round((blue - HEAPU8[target]) * a / 255);
                HEAPU8[target + 1] += Math.round((green - HEAPU8[target + 1]) * a / 255);
                HEAPU8[target + 2] += Math.round((red - HEAPU8[target + 2]) * a / 255);
            }
            HEAPU8[target + 3] = 0;
        }
    }
});
// clang-format on

// Whether texts are drawn: once there is a canvas. Without one (under Node)
// they are measured only.
static bool CanDrawText()
{
    static int canvas = -1;
    if (canvas < 0)
        canvas = WebTextCanvas();
    if (canvas == 0)
        Deferred("text without a canvas");
    return canvas != 0;
}

// The character a text's element i starts: an element is a UTF-16 unit or
// a whole code point (wchar_t is 32 bits wide in the browser); 0 for the
// second half of a pair of UTF-16 units, which the first half takes.
static unsigned CharacterAt(const WCHAR *text, int length, int i)
{
    unsigned character = (unsigned)text[i];
    if (character >= 0xdc00 && character < 0xe000 && i > 0 && (unsigned)text[i - 1] >= 0xd800 &&
        (unsigned)text[i - 1] < 0xdc00)
        return 0;
    if (character >= 0xd800 && character < 0xdc00 && i + 1 < length && (unsigned)text[i + 1] >= 0xdc00 &&
        (unsigned)text[i + 1] < 0xe000)
        return 0x10000 + ((character - 0xd800) << 10) + ((unsigned)text[i + 1] - 0xdc00);
    return character;
}

// The width of a text's element i (0 for the second half of a pair).
static int CharacterWidth(WebFontFace *face, const WCHAR *text, int length, int i)
{
    unsigned character = CharacterAt(text, length, i);
    if (character == 0 && text[i] != 0)
        return 0;
    std::map<unsigned, int>::iterator known = face->widths.find(character);
    if (known != face->widths.end())
        return known->second;
    int width;
    if (face->file != NULL)
        width = GlyphWidth(*face->file, character < 0x10000 ? GlyphOf(*face->file, character) : 0, face->pixels);
    else if (WebTextCanvas())
        width = WebCharacterWidth(face->css.c_str(), (int)character);
    else
        width = face->metrics.tmAveCharWidth - (face->emboldened ? 1 : 0);
    width += face->emboldened ? 1 : 0;
    face->widths[character] = width;
    return width;
}

// The width of a text, and where each of its characters starts.
static int TextWidth(WebFontFace *face, const WCHAR *text, int length, std::vector<int> *positions)
{
    int width = 0;
    if (positions != NULL)
        positions->resize(length);
    for (int i = 0; i < length; i++) {
        if (positions != NULL)
            (*positions)[i] = width;
        width += CharacterWidth(face, text, length, i);
    }
    return width;
}

// The rectangle a context draws in: its pixels, its clipping region and,
// when given, another rectangle.
static bool DrawingBounds(const WebDeviceContext *device, const RECT *also, RECT *bounds)
{
    if (device->bits == NULL || device->bitsPerPixel != 32)
        return false;
    *bounds = {0, 0, device->width, device->height};
    if (device->clipped) {
        bounds->left = std::max(bounds->left, device->clip.left);
        bounds->top = std::max(bounds->top, device->clip.top);
        bounds->right = std::min(bounds->right, device->clip.right);
        bounds->bottom = std::min(bounds->bottom, device->clip.bottom);
    }
    if (also != NULL) {
        bounds->left = std::max(bounds->left, also->left);
        bounds->top = std::max(bounds->top, also->top);
        bounds->right = std::min(bounds->right, also->right);
        bounds->bottom = std::min(bounds->bottom, also->bottom);
    }
    return bounds->left < bounds->right && bounds->top < bounds->bottom;
}

// Draws a line of text with its cell's top left corner at x, y: the cell
// filled with the background colour first in OPAQUE mode, and the line
// under or through it the font asks for.
static void DrawLine(WebDeviceContext *device, WebFontFace *face, const WCHAR *text, int length, int x, int y,
                     const RECT *clip, int underlined = -1)
{
    RECT bounds;
    if (length <= 0 || !DrawingBounds(device, clip, &bounds))
        return;
    std::vector<int> positions;
    int width = TextWidth(face, text, length, &positions);
    const TEXTMETRICW &metrics = face->metrics;
    if (device->backgroundMode == OPAQUE) {
        int left = std::max<int>(x, bounds.left), right = std::min<int>(x + width, bounds.right);
        int top = std::max<int>(y, bounds.top), bottom = std::min<int>(y + metrics.tmHeight, bounds.bottom);
        COLORREF color = device->backgroundColor;
        for (int row = top; row < bottom; row++) {
            unsigned char *pixel = static_cast<unsigned char *>(device->bits) + row * device->pitch + left * 4;
            for (int column = left; column < right; column++, pixel += 4) {
                pixel[0] = (unsigned char)(color >> 16);
                pixel[1] = (unsigned char)(color >> 8);
                pixel[2] = (unsigned char)color;
                pixel[3] = 0;
            }
        }
    }
    if (!CanDrawText())
        return;
    int lineTop = 0, lineHeight = 0, lineWidth = width;
    int thickness = std::max(1, Round(face->pixels / 14.0));
    if (face->underline || underlined >= 0) {
        lineTop = metrics.tmAscent + std::max(1, Round(face->pixels / 12.0));
        lineHeight = thickness;
    }
    else if (face->strikeOut) {
        lineTop = metrics.tmAscent - Round(face->pixels * 0.3);
        lineHeight = thickness;
    }
    std::vector<unsigned> characters;
    std::vector<int> starts;
    if (underlined >= 0 && !face->underline) {
        // Only the line under the character after the prefix.
        x += positions[underlined];
        lineWidth = CharacterWidth(face, text, length, underlined);
    }
    else {
        for (int i = 0; i < length; i++) {
            unsigned character = CharacterAt(text, length, i);
            if (character == 0 && text[i] != 0)
                continue;
            characters.push_back(character);
            starts.push_back(positions[i]);
        }
    }
    WebDrawText(face->css.c_str(), characters.data(), (int)characters.size(), starts.data(), lineWidth,
                metrics.tmAscent, metrics.tmHeight, x, y, device->textColor,
                static_cast<unsigned char *>(device->bits), device->pitch, bounds.left, bounds.top, bounds.right,
                bounds.bottom, lineTop, lineHeight);
}

// --- objects and contexts ---------------------------------------------------------------------

HPALETTE WINAPI CreatePalette(const LOGPALETTE *description)
{
    if (description == NULL || description->palNumEntries == 0)
        return NULL;
    WebPalette *palette = new WebPalette();
    palette->entries.assign(description->palPalEntry, description->palPalEntry + description->palNumEntries);
    s_objects.insert(palette);
    return reinterpret_cast<HPALETTE>(static_cast<WebGdiObject *>(palette));
}

// The halftone palette of a device: 256 colours, the 6x6x6 cube of
// Windows' halftone palette's colour levels with greys after it (the exact
// entries of Windows' do not matter here: the game makes it only for a
// bitmap without colours of its own).
HPALETTE WINAPI CreateHalftonePalette(HDC dc)
{
    WebPalette *palette = new WebPalette();
    palette->entries.resize(256);
    for (int i = 0; i < 216; i++) {
        PALETTEENTRY &entry = palette->entries[i];
        entry.peRed = (BYTE)(i / 36 * 51);
        entry.peGreen = (BYTE)(i / 6 % 6 * 51);
        entry.peBlue = (BYTE)(i % 6 * 51);
        entry.peFlags = 0;
    }
    for (int i = 216; i < 256; i++) {
        BYTE grey = (BYTE)((i - 216) * 255 / 39);
        PALETTEENTRY &entry = palette->entries[i];
        entry.peRed = grey;
        entry.peGreen = grey;
        entry.peBlue = grey;
        entry.peFlags = 0;
    }
    s_objects.insert(palette);
    return reinterpret_cast<HPALETTE>(static_cast<WebGdiObject *>(palette));
}

// The colours from `start` on, as many as there are; 0 for a handle that is
// not a palette.
UINT WINAPI GetPaletteEntries(HPALETTE handle, UINT start, UINT count, LPPALETTEENTRY entries)
{
    WebGdiObject *object = reinterpret_cast<WebGdiObject *>(handle);
    if (s_objects.count(object) == 0 || object->kind != WebGdiObject::Palette)
        return 0;
    const std::vector<PALETTEENTRY> &colours = static_cast<WebPalette *>(object)->entries;
    if (entries == NULL)
        return (UINT)colours.size();
    UINT copied = 0;
    for (UINT i = start; i < colours.size() && copied < count; i++)
        entries[copied++] = colours[i];
    return copied;
}

// The page has no system palette: nothing is read (the caller then takes
// the 20 colours Windows reserves).
UINT WINAPI GetSystemPaletteEntries(HDC, UINT, UINT, LPPALETTEENTRY)
{
    return 0;
}

UINT WINAPI SetPaletteEntries(HPALETTE handle, UINT start, UINT count, const PALETTEENTRY *entries)
{
    WebGdiObject *object = reinterpret_cast<WebGdiObject *>(handle);
    if (s_objects.count(object) == 0 || object->kind != WebGdiObject::Palette)
        return 0;
    std::vector<PALETTEENTRY> &colours = static_cast<WebPalette *>(object)->entries;
    UINT set = 0;
    for (UINT i = start; i < colours.size() && set < count; i++)
        colours[i] = entries[set++];
    return set;
}

BOOL WINAPI ResizePalette(HPALETTE handle, UINT count)
{
    WebGdiObject *object = reinterpret_cast<WebGdiObject *>(handle);
    if (s_objects.count(object) == 0 || object->kind != WebGdiObject::Palette)
        return FALSE;
    PALETTEENTRY black = {0, 0, 0, 0};
    static_cast<WebPalette *>(object)->entries.resize(count, black);
    return TRUE;
}

// The index of the palette's colour nearest a colour (the first of the
// nearest, by the sum of the squares of the differences), as Windows picks
// it; CLR_INVALID for a handle that is not a palette.
UINT WINAPI GetNearestPaletteIndex(HPALETTE handle, COLORREF color)
{
    WebGdiObject *object = reinterpret_cast<WebGdiObject *>(handle);
    if (s_objects.count(object) == 0 || object->kind != WebGdiObject::Palette)
        return 0xffffffff;
    const std::vector<PALETTEENTRY> &colours = static_cast<WebPalette *>(object)->entries;
    int red = color & 0xff;
    int green = (color >> 8) & 0xff;
    int blue = (color >> 16) & 0xff;
    UINT nearest = 0;
    int best = 0x7fffffff;
    for (UINT i = 0; i < colours.size(); i++) {
        int dr = colours[i].peRed - red;
        int dg = colours[i].peGreen - green;
        int db = colours[i].peBlue - blue;
        int distance = dr * dr + dg * dg + db * db;
        if (distance < best) {
            best = distance;
            nearest = i;
            if (distance == 0)
                break;
        }
    }
    return nearest;
}

// Of a palette, its number of colours (a WORD, as Windows writes it); the
// game asks nothing else of it. 0 for anything else.
int WINAPI GetObjectW(HANDLE handle, int size, LPVOID buffer)
{
    WebGdiObject *object = reinterpret_cast<WebGdiObject *>(handle);
    if (s_objects.count(object) == 0 || object->kind != WebGdiObject::Palette || size < 2)
        return 0;
    if (buffer != NULL)
        *static_cast<WORD *>(buffer) = (WORD)static_cast<WebPalette *>(object)->entries.size();
    return 2;
}

BOOL WINAPI DeleteObject(HGDIOBJ handle)
{
    WebGdiObject *object = static_cast<WebGdiObject *>(handle);
    if (s_objects.erase(object) == 0)
        return handle != NULL;
    delete object;
    return TRUE;
}

// A font becomes the context's font; any other handle the game selects (a
// stock object, the font a context had at first, null) too, standing for
// the default font. A palette or a region is not one a context selects
// this way: nothing changes.
HGDIOBJ WINAPI SelectObject(HDC context, HGDIOBJ object)
{
    WebDeviceContext *device = reinterpret_cast<WebDeviceContext *>(context);
    WebGdiObject *selected = static_cast<WebGdiObject *>(object);
    if (s_objects.count(selected) != 0 && selected->kind != WebGdiObject::Font)
        return NULL;
    HGDIOBJ previous = device->font;
    device->font = object;
    return previous;
}

// The measures of the selected font.
BOOL WINAPI GetTextMetricsW(HDC context, LPTEXTMETRICW metrics)
{
    WebDeviceContext *device = reinterpret_cast<WebDeviceContext *>(context);
    if (device == NULL || metrics == NULL)
        return FALSE;
    *metrics = SelectedFace(device)->metrics;
    return TRUE;
}

HRGN WINAPI CreateRectRgn(int left, int top, int right, int bottom)
{
    WebRegion *region = new WebRegion();
    region->rect.left = left < right ? left : right;
    region->rect.right = left < right ? right : left;
    region->rect.top = top < bottom ? top : bottom;
    region->rect.bottom = top < bottom ? bottom : top;
    s_objects.insert(region);
    return reinterpret_cast<HRGN>(static_cast<WebGdiObject *>(region));
}

// The context clips to a copy of the region (null: not at all). Returns
// SIMPLEREGION (2), NULLREGION (1) for an empty one, ERROR (0).
int WINAPI SelectClipRgn(HDC context, HRGN handle)
{
    WebDeviceContext *device = reinterpret_cast<WebDeviceContext *>(context);
    if (handle == NULL) {
        device->clipped = false;
        return 2;
    }
    WebGdiObject *object = reinterpret_cast<WebGdiObject *>(handle);
    if (s_objects.count(object) == 0 || object->kind != WebGdiObject::Region)
        return 0;
    device->clipped = true;
    device->clip = static_cast<WebRegion *>(object)->rect;
    return device->clip.left < device->clip.right && device->clip.top < device->clip.bottom ? 2 : 1;
}

COLORREF WINAPI SetTextColor(HDC context, COLORREF color)
{
    WebDeviceContext *device = reinterpret_cast<WebDeviceContext *>(context);
    COLORREF previous = device->textColor;
    device->textColor = color;
    return previous;
}

int WINAPI SetBkMode(HDC context, int mode)
{
    WebDeviceContext *device = reinterpret_cast<WebDeviceContext *>(context);
    int previous = device->backgroundMode;
    device->backgroundMode = mode;
    return previous;
}

COLORREF WINAPI SetBkColor(HDC context, COLORREF color)
{
    WebDeviceContext *device = reinterpret_cast<WebDeviceContext *>(context);
    COLORREF previous = device->backgroundColor;
    device->backgroundColor = color;
    return previous;
}

COLORREF WINAPI GetTextColor(HDC context)
{
    return reinterpret_cast<WebDeviceContext *>(context)->textColor;
}

COLORREF WINAPI GetBkColor(HDC context)
{
    return reinterpret_cast<WebDeviceContext *>(context)->backgroundColor;
}

UINT WINAPI SetTextAlign(HDC context, UINT align)
{
    WebDeviceContext *device = reinterpret_cast<WebDeviceContext *>(context);
    UINT previous = device->textAlign;
    device->textAlign = align;
    return previous;
}

// --- text ------------------------------------------------------------------------------------

// The size of a text: its width, and the height of a line.
BOOL WINAPI GetTextExtentPoint32W(HDC context, LPCWSTR text, int length, LPSIZE size)
{
    WebDeviceContext *device = reinterpret_cast<WebDeviceContext *>(context);
    if (device == NULL || size == NULL || length < 0 || (text == NULL && length > 0))
        return FALSE;
    WebFontFace *face = SelectedFace(device);
    size->cx = TextWidth(face, text, length, NULL);
    size->cy = face->metrics.tmHeight;
    return TRUE;
}

// A line of text at a point, placed there by the text alignment: its left,
// right or centre, and the top or the bottom of its cell or its baseline.
// The current position (TA_UPDATECP) is not kept: the game does not ask for
// it.
BOOL WINAPI TextOutW(HDC context, int x, int y, LPCWSTR text, int length)
{
    WebDeviceContext *device = reinterpret_cast<WebDeviceContext *>(context);
    if (device == NULL || length < 0 || (text == NULL && length > 0))
        return FALSE;
    WebFontFace *face = SelectedFace(device);
    UINT horizontal = device->textAlign & (TA_LEFT | TA_RIGHT | TA_CENTER);
    UINT vertical = device->textAlign & (TA_TOP | TA_BOTTOM | TA_BASELINE);
    if (horizontal != TA_LEFT) {
        int width = TextWidth(face, text, length, NULL);
        x -= horizontal == TA_CENTER ? width / 2 : width;
    }
    if (vertical == TA_BASELINE)
        y -= face->metrics.tmAscent;
    else if (vertical == TA_BOTTOM)
        y -= face->metrics.tmHeight;
    DrawLine(device, face, text, length, x, y, NULL);
    return TRUE;
}

// A line of DrawText: where it lies in the text, its width, and the
// character the prefix underlines (-1 for none).
struct WebTextLine {
    std::wstring text;
    int width;
    int underlined;
};

// Cuts a line to fit a width, ending it with an ellipsis.
static void Ellipsize(WebFontFace *face, WebTextLine &line, int width)
{
    if (line.width <= width)
        return;
    static const WCHAR ellipsis[] = L"...";
    int dots = TextWidth(face, ellipsis, 3, NULL);
    while (!line.text.empty() && TextWidth(face, line.text.c_str(), (int)line.text.size(), NULL) + dots > width)
        line.text.erase(line.text.size() - 1);
    line.text += ellipsis;
    line.width = TextWidth(face, line.text.c_str(), (int)line.text.size(), NULL);
    if (line.underlined >= (int)line.text.size() - 3)
        line.underlined = -1;
}

// Text in a rectangle, as DrawText lays it out: lines broken at line breaks
// (unless DT_SINGLELINE) and at spaces to fit the width (DT_WORDBREAK), each
// placed left, centred or right; a single line at the top, centred or at the
// bottom; tabs expanded (DT_EXPANDTABS, 8 average characters); an ampersand
// underlining the next character (unless DT_NOPREFIX; two make one); an
// ellipsis at the end of what does not fit (DT_END_ELLIPSIS,
// DT_WORD_ELLIPSIS, DT_PATH_ELLIPSIS); clipped to the rectangle unless
// DT_NOCLIP. DT_CALCRECT measures only: the rectangle's right and bottom
// are set to the text's. Returns the height of the text, or with DT_VCENTER
// or DT_BOTTOM how far below the rectangle's top its bottom lies.
int WINAPI DrawTextW(HDC context, LPCWSTR text, int length, LPRECT rect, UINT format)
{
    WebDeviceContext *device = reinterpret_cast<WebDeviceContext *>(context);
    if (device == NULL || rect == NULL || text == NULL)
        return 0;
    if (length < 0)
        length = (int)wcslen(text);
    WebFontFace *face = SelectedFace(device);
    const TEXTMETRICW &metrics = face->metrics;
    int lineHeight = metrics.tmHeight + ((format & DT_EXTERNALLEADING) ? metrics.tmExternalLeading : 0);
    // No text: nothing drawn, a rectangle of no width (and one line high
    // for a single line).
    if (length == 0) {
        if (format & DT_CALCRECT) {
            rect->right = rect->left;
            rect->bottom = rect->top + ((format & DT_SINGLELINE) ? lineHeight : 0);
        }
        return 0;
    }
    int boxWidth = rect->right - rect->left;

    // The characters, the prefixes and the tabs dealt with, the lines apart.
    std::vector<WebTextLine> lines(1);
    lines[0].underlined = -1;
    for (int i = 0; i < length; i++) {
        WCHAR character = text[i];
        if (!(format & DT_SINGLELINE) && (character == '\r' || character == '\n')) {
            if (character == '\r' && i + 1 < length && text[i + 1] == '\n')
                i++;
            lines.push_back(WebTextLine());
            lines.back().underlined = -1;
            continue;
        }
        if (!(format & DT_NOPREFIX) && character == '&') {
            if (i + 1 < length && text[i + 1] == '&')
                i++;
            else {
                if (!(format & DT_HIDEPREFIX) && i + 1 < length)
                    lines.back().underlined = (int)lines.back().text.size();
                continue;
            }
        }
        if ((format & DT_EXPANDTABS) && character == '\t') {
            int tab = std::max<int>(1, 8 * metrics.tmAveCharWidth);
            int at = TextWidth(face, lines.back().text.c_str(), (int)lines.back().text.size(), NULL);
            int space = std::max(1, CharacterWidth(face, L" ", 1, 0));
            for (int next = (at / tab + 1) * tab; at < next; at += space)
                lines.back().text += L' ';
            continue;
        }
        lines.back().text += character;
    }

    // The lines broken at spaces to fit the width: a word wider than the
    // width stays whole.
    if ((format & DT_WORDBREAK) && !(format & DT_SINGLELINE)) {
        std::vector<WebTextLine> broken;
        for (const WebTextLine &line : lines) {
            const std::wstring &all = line.text;
            size_t start = 0;
            do {
                size_t end = start, fits = std::wstring::npos;
                while (end < all.size()) {
                    size_t wordEnd = all.find(L' ', end);
                    if (wordEnd == std::wstring::npos)
                        wordEnd = all.size();
                    if (TextWidth(face, all.c_str() + start, (int)(wordEnd - start), NULL) > boxWidth &&
                        fits != std::wstring::npos)
                        break;
                    fits = wordEnd;
                    end = wordEnd < all.size() ? wordEnd + 1 : wordEnd;
                }
                if (fits == std::wstring::npos)
                    fits = all.size();
                WebTextLine piece;
                piece.text = all.substr(start, fits - start);
                piece.underlined = line.underlined >= (int)start && line.underlined < (int)fits
                                       ? line.underlined - (int)start
                                       : -1;
                broken.push_back(piece);
                start = fits;
                while (start < all.size() && all[start] == L' ')
                    start++;
            } while (start < all.size());
        }
        lines.swap(broken);
    }

    int widest = 0;
    for (WebTextLine &line : lines) {
        line.width = TextWidth(face, line.text.c_str(), (int)line.text.size(), NULL);
        if (format & (DT_END_ELLIPSIS | DT_WORD_ELLIPSIS | DT_PATH_ELLIPSIS))
            Ellipsize(face, line, boxWidth);
        widest = std::max(widest, line.width);
    }
    int height = (int)lines.size() * lineHeight;
    if (format & DT_CALCRECT) {
        rect->right = rect->left + widest;
        rect->bottom = rect->top + height;
        return height;
    }

    int top = rect->top;
    if (format & DT_SINGLELINE) {
        if (format & DT_VCENTER)
            top = rect->top + (rect->bottom - rect->top - lineHeight) / 2;
        else if (format & DT_BOTTOM)
            top = rect->bottom - lineHeight;
    }
    const RECT *clip = (format & DT_NOCLIP) ? NULL : rect;
    int y = top;
    for (const WebTextLine &line : lines) {
        int x = rect->left;
        if (format & DT_CENTER)
            x = rect->left + (boxWidth - line.width) / 2;
        else if (format & DT_RIGHT)
            x = rect->right - line.width;
        if (!(format & DT_PREFIXONLY))
            DrawLine(device, face, line.text.c_str(), (int)line.text.size(), x, y, clip);
        if (line.underlined >= 0)
            DrawLine(device, face, line.text.c_str(), (int)line.text.size(), x, y, clip, line.underlined);
        y += lineHeight;
    }
    if (format & (DT_VCENTER | DT_BOTTOM))
        return top - rect->top + height;
    return height;
}

// An ANSI text (Windows-1252) drawn as DrawTextW draws it.
int WINAPI DrawTextA(HDC context, LPCSTR text, int length, LPRECT rect, UINT format)
{
    static const WCHAR s_1252[32] = {
        0x20ac, 0x81, 0x201a, 0x192, 0x201e, 0x2026, 0x2020, 0x2021, 0x2c6, 0x2030, 0x160, 0x2039, 0x152, 0x8d, 0x17d,
        0x8f, 0x90, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014, 0x2dc, 0x2122, 0x161, 0x203a, 0x153, 0x9d,
        0x17e, 0x178,
    };
    if (text == NULL)
        return 0;
    if (length < 0)
        length = (int)strlen(text);
    std::wstring wide;
    for (int i = 0; i < length; i++) {
        unsigned char byte = (unsigned char)text[i];
        wide += byte >= 0x80 && byte < 0xa0 ? s_1252[byte - 0x80] : (WCHAR)byte;
    }
    return DrawTextW(context, wide.c_str(), (int)wide.size(), rect, format);
}

// --- device contexts -------------------------------------------------------------------------

// The screen's device context, whatever the window: what is drawn in it
// goes nowhere.
HDC WINAPI GetDC(HWND)
{
    return reinterpret_cast<HDC>(&s_screen);
}

int WINAPI ReleaseDC(HWND, HDC)
{
    return 1;
}

// A device context over a surface's pixels, until the surface takes it back
// (IDirect3DSurface9::GetDC and ReleaseDC, d3d9.cpp): as a new context of
// Windows, with the default font, black text on an opaque white background,
// and no clipping.
HDC WebCreateSurfaceDC(void *bits, int pitch, int width, int height, int bitsPerPixel)
{
    WebDeviceContext *context = new WebDeviceContext();
    *context = s_screen;
    context->font = NULL;
    context->textColor = 0;
    context->backgroundMode = OPAQUE;
    context->backgroundColor = 0xffffff;
    context->textAlign = 0;
    context->clipped = false;
    context->bits = bits;
    context->pitch = pitch;
    context->width = width;
    context->height = height;
    context->bitsPerPixel = bitsPerPixel;
    return reinterpret_cast<HDC>(context);
}

void WebDeleteSurfaceDC(HDC context)
{
    delete reinterpret_cast<WebDeviceContext *>(context);
}
