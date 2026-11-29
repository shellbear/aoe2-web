// fontmanager.cpp: the fonts of the interface (fontmanager.h).
//
// The unit runs from 0x4717a0 to 0x472500, in front of the forms'
// (ui::FormField) file. Its statics are the initialisers 149 to 151
// (0x411960, 0x411a20, 0x410d30): the category "FondManager", its option
// OLD_SCHOOL, and the table of the 38 fonts (0xada358). Its data runs from
// the manager's global (0xada2a8) to the buffer of 100 characters at
// 0xada368 that every text looked up by its number is written to: probably
// the static of an inline function of the localization's header that this
// file is the first to use (its first use is CreateLocalizedFont's).
//
// In the unit but not written here, as they come from templates or from the
// compiler: std::vector<FontDefinition>'s constructor from a list and its helpers
// (0x471850, 0x471950, 0x471b70, 0x472190: _Tidy). The font's JSON writer,
// which only fails, is written last (0x4724a0). The option needs
// FlagCommandLineHandler's deleting destructor (0x4717a0; the first file
// that makes one holds it): claimed.
//
// The names are ours, chosen to sort as the compiler emitted the functions:
// the font at an index (0x472020) lies between CreateLocalizedFont and
// LoadFonts, the font of a name (0x472250) between the vector's _Tidy and
// the adder of the options (0x472320), which is then a free function
// (installFontManagerOptions) rather than a static member (addOptions would
// sort in front of anything after _Tidy), and last the reader of a font
// from JSON.
//
// CreateGdiFont: the executable copies the face with CopyText<32> (0x471830,
// ucs2utf8.h's array form, written below), which cuts a long name, and zeroes the LOGFONTA with inline stores, where this compiler expands the
// template and calls memset (`= {}`, `= {0}`, `= LOGFONTA()` and memset all
// give the call); the stores of the fields are the same.

#include "engine/ui/fontmanager.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <vector>

#include <windows.h>

#include "Decomp/Placeholders.h"
#include "engine/core/commandline.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/json/json.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/pending.h"
#include "engine/reflect/reflect.h"
#include "engine/result.h"
#include "engine/serialize/serializers/basicserializer.h"
#include "engine/strings/strings.h"
#include "engine/ui/font.h"
#include "ucs2utf8.h"
#include "keptoutofline.h"

// Defined here.

FontManager *g_fontManager;

// 0x411960 (static initialiser 149)
// The manager's options. OLD_SCHOOL keeps the old blackletter font.
static CommandLineCategory s_options("FondManager");
// 0x411a20 (static initialiser 150)
static FlagCommandLineHandler s_oldSchoolOption(&s_options, "OLD_SCHOOL", "Use the old Dungeons and Dragons Font");

// A font of the interface: its name, its index, and either the number of the
// first of three of the language's texts that give its face, size and style,
// or (with -2 there) a face and a size of its own.
struct FontDefinition {
    String name;                // +0x0
    int index;                  // +0xc
    int textId;                 // +0x10, -2 for none
    int style;                  // +0x14, 2 bold, 3 struck out
    const char *face;           // +0x18
    int size;                   // +0x1c, in points
};

// 0x410d30 (static initialiser 151)
// The table of the fonts (0xada358). Exact: the rows
// leave their trailing zero members to value-initialisation, so the
// compiler stores the index alone and the last four members as one block.
static std::vector<FontDefinition> s_fonts = {
    {"Button1", 0, 110},
    {"Title1", 1, 113},
    {"Title2", 2, 134},
    {"Label", 3, 137},
    {"List", 4, 116},
    {"Input", 5, -2, 0, "Arial"},
    {"Text", 6, 131},
    {"Game", 7, 119},
    {"Strikeout", 8, 128, 3},
    {"Arial1", 9, 122},
    {"Arial2", 10, 125},
    {"Arial3", 11, 128},
    {"OneButtonTechTree", 12, 140},
    {"Arial4", 13, 143},
    {"Config1", 14, 146},
    {"Config2", 15, 149},
    {"Config3", 16, 152},
    {"Arial2Bold", 17, 155},
    {"Arial2Italic", 18, 158},
    {"Arial2BoldItalic", 19, 161},
    {"Config4", 20, 164},
    {"Config5", 21, 167},
    {"Arial5", 22, 170},
    {"Config6", 23, 173},
    {"Title3", 24, 176},
    {"Button2", 25, 179},
    {"History", 26, 182},
    {"List2", 27, 185},
    {"Arial5Strikeout", 28, 188, 3},
    {"Achievment", 29, 191},
    {"ButtonAchievment", 30, 194},
    {"Credits", 31, 197},
    {"TechTreeNode", 32, 200},
    {"HistoryBold", 33, 203},
    {"HistoryItalic", 34, 206},
    {"HistoryBoldItalic", 35, 209},
    {"MainScreen1", 36, -2, 2, "Georgia", 14},
    {"CampaignSlides", 37, 212},
};

// The text of a number in the language, "" when it has none or for -2.
static inline const char *localizedText(int textId)
{
    if (textId == -2)
        return "";
    _itoa_s(textId, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// The game's font files, in the storage point of the fonts (0xaace28).
static const char *s_fontFiles[] = {
    "centbd_.ttf",
    "centit_.ttf",
    "centrg_.ttf",
    "comic.ttf",
    "comicbd.ttf",
    "georgia.ttf",
    "georgiab.ttf",
    "georgiai.ttf",
    "georgiaz.ttf",
    "lblack.ttf",
    "lbrite.ttf",
    "lbrited.ttf",
    "lbritedi.ttf",
    "lbritei.ttf",
    "lcallig.ttf",
    "papyrus.ttf",
    "poorich.ttf",
    "vineritc.ttf",
    "poorich.ttf",
};

// 0x4717a0 (deleting)
// The compiler's destructor (implicit), expanded in the deleting one; the option needs it.
KEPT_OUT_OF_LINE_CALLED(FlagCommandLineHandler::~FlagCommandLineHandler);

// 0x471830
template
void CopyText<32>(char (&buffer)[32], const char *text);

// 0x471a20
// A file is looked for in the mods first when there are mods; else it is the
// storage point's path as it was given (relative to the game's directory).
FontManager::FontManager()
{
    g_fontManager = this;
    for (const char *file : s_fontFiles) {
        String path;
        if (g_modManager != NULL) {
            path = g_modManager->getFilePath(StoragePoint::FONTS, String(file), 0);
        }
        else {
            path = g_fileSystem->GetStoragePointRelativePath(StoragePoint::FONTS);
            path += file;
        }
        AddFontResourceExA(path.cString(), FR_PRIVATE, NULL);
    }
}

// 0x471c20
FontManager::~FontManager()
{
    for (const char *file : s_fontFiles) {
        String path;
        if (g_modManager != NULL) {
            path = g_modManager->getFilePath(StoragePoint::FONTS, String(file), 0);
        }
        else {
            path = g_fileSystem->GetStoragePointRelativePath(StoragePoint::FONTS);
            path += file;
        }
        RemoveFontResourceExA(path.cString(), FR_PRIVATE, NULL);
    }
    g_fontManager = NULL;
}

// 0x471d70
HFONT FontManager::CreateFontByIndex(unsigned int index)
{
    FontDefinition &font = s_fonts[index];
    if (font.textId != -2)
        return CreateLocalizedFont(font.textId, font.style == 3);
    if (font.face == NULL)
        return NULL;
    return CreateGdiFont(font.face, font.size, font.style == 2 ? FW_BOLD : FW_DONTCARE, false, false);
}

// A local cleared byte by byte: the compiler makes the loop the
// executable's inline xmm stores (lever er), where `= {}` calls memset.
static inline void clearBytes(void *p, unsigned int n)
{
    unsigned char *b = (unsigned char *)p;
    for (unsigned int i = 0; i < n; i++)
        b[i] = 0;
}

// 0x471dd0
// The size is in points at 96 dots an inch.
// 0.982: the font's 60 bytes cleared by a byte
// loop give the executable's inline xmm stores (lever er; `= {0}` and
// memset() call memset). What is left is register choice.
HFONT FontManager::CreateGdiFont(const char *face, int size, int weight, bool strikeOut, bool italic)
{
    int characterSet = atoi(g_localization->GetString("101"));
    LOGFONTA font;
    clearBytes(&font, sizeof(font));
    font.lfHeight = -MulDiv(size, 96, 72);
    font.lfWidth = 0;
    font.lfWeight = weight;
    font.lfItalic = italic;
    font.lfUnderline = FALSE;
    font.lfStrikeOut = strikeOut;
    font.lfCharSet = static_cast<BYTE>(characterSet);
    font.lfEscapement = 0;
    font.lfOrientation = 0;
    font.lfOutPrecision = OUT_DEFAULT_PRECIS;
    font.lfClipPrecision = CLIP_DEFAULT_PRECIS;
    font.lfQuality = PROOF_QUALITY;
    font.lfPitchAndFamily = VARIABLE_PITCH;
    CopyText(font.lfFaceName, face);
    return CreateFontIndirectA(&font);
}

// 0x471e90
// Unless OLD_SCHOOL was given, Lucida Blackletter is replaced by Centaur MT.
HFONT FontManager::CreateLocalizedFont(int textId, bool strikeOut)
{
    const char *face = localizedText(textId);
    const char *size = localizedText(textId + 1);
    const char *style = localizedText(textId + 2);
    int weight = strstr(style, "B") != NULL || strstr(style, "b") != NULL ? FW_BOLD : FW_NORMAL;
    bool italic = strstr(style, "I") != NULL || strstr(style, "i") != NULL;
    int points = atoi(size);
    if (!s_oldSchoolOption.m_set) {
        struct Replacement {
            const char *face;
            const char *replacement;
        };
        Replacement replacements[] = {
            {"Lucida Blackletter", "Centaur MT"},
        };
        for (unsigned int i = 0; i < sizeof(replacements) / sizeof(replacements[0]); i++) {
            if (_stricmp(face, replacements[i].face) == 0) {
                face = replacements[i].replacement;
                break;
            }
        }
    }
    return CreateGdiFont(face, points, weight, strikeOut, italic);
}

// 0x472020
ui::Font *FontManager::GetFont(int index)
{
    return m_fonts[index].pointer;
}

// 0x472030
// A line is as high as a character and its external leading, or one pixel
// more when there is none.
void FontManager::LoadFonts(HWND window)
{
    HDC context = GetDC(window);
    if (context == NULL)
        return;
    for (unsigned int i = 0; i < 38; i++) {
        HFONT font = CreateFontByIndex(i);
        if (font == NULL)
            continue;
        HGDIOBJ previous = SelectObject(context, font);
        TEXTMETRICW metrics;
        GetTextMetricsW(context, &metrics);
        int width = metrics.tmAveCharWidth;
        int height = metrics.tmHeight + (metrics.tmExternalLeading != 0 ? metrics.tmExternalLeading : 1);
        if (m_fonts[i].pointer != NULL)
            m_fonts[i].pointer->update(font, width, height);
        else
            m_fonts[i] = new ui::Font(font, width, height);
        SelectObject(context, previous);
    }
    ReleaseDC(window, context);
}

// 0x472250
ui::Font *FontManager::findFont(const String &name)
{
    std::vector<FontDefinition>::iterator found =
        std::find_if(s_fonts.begin(), s_fonts.end(), [name](const FontDefinition &font) { return name == font.name; });
    return s_fonts.end() == found ? NULL : m_fonts[found->index].pointer;
}

// 0x472320
void installFontManagerOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_options);
}

// 0x472340
// A font is read from JSON by its name in the table.
template <>
Result Serializer<ref_ptr<const ui::Font> >::read(const OmJson &json, ref_ptr<const ui::Font> &value)
{
    if (json->getType() != OmJsonBase::TYPE_STRING)
        return Result("", 0, "Expected string");
    String name = json->getString();
    value = g_fontManager->findFont(name);
    if (value.pointer == NULL)
        return Result(0, "", 0, "No such font registered: '%s'", name.cString());
    return Result();
}

// 0x4724a0
// Nor is it written: a failure, with the font's own text (declared in
// basicserializer.h, so that the members' writers call this one, as
// 0x480ae0 does, where they would expand the general writer's text).
// This compiler takes the specialization as inline, as the class's member
// is defined in its body, and emits no copy in a file that does not call
// it: its address taken below (KEPT_OUT_OF_LINE, whose pointer is not const
// so that it is not dropped) makes the copy here.
template <>
Result Serializer<ref_ptr<const ui::Font> >::write(OmJson &json, const ref_ptr<const ui::Font> &value)
{
    return Result("", 0, "Serializer< ref_ptr< const ui::Font > >::write not implemented");
}
KEPT_OUT_OF_LINE(Serializer<ref_ptr<const ui::Font> >::write);
