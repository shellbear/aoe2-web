// uicolor.cpp: the colours of the interface (uicolor.h): their defaults, the
// reading of UiColors.txt, and the colours of the players.
//
// Original path: engine/ui/uicolor.cpp, the path loadUiColors' log calls
// pass (0x49c780). The file runs from 0x49b190 to 0x49d7d0: in front of it
// ends border.cpp (registerBorder, 0x49b090); from 0x49d7d0 the instances of
// templates of engine/ui/uicolorserializer.cpp (the path 0x49df90 passes)
// begin. The compiler emits a file's functions in the order of their
// decorated names: first the instances of templates (`??$`, 0x49b190 to
// 0x49bcc0: the std::unordered_map's _Buynode and _Insert, and the
// instances of Loggg's log templates for the lists of arguments the file's
// log calls use, which this file is the first to need), then the
// constructors (`??0`: std::string's copy at 0x49bcc0, ColorPlayerSet's two,
// ColorPreset's), the destructors (`??1`, 0x49c020 to 0x49c1b0: the map's
// and its list's, then ColorPlayerSet's, the compiler's), ColorPlayerSet's
// move assignment (`??4`, 0x49c200, the compiler's), the map's key
// comparison (`??R`, 0x49c280), ui::Color's members, the map's own members
// (`?_Buyheadnode` to `?insert`, 0x49c3f0 to 0x49c6f0, among which
// ui::Color's describe lies, 0x49c5e0), then loadUiColors and parseUiColors.
// Those two must have names that sort after `insert`; theirs and ui::Color's
// are ours, chosen to sort where the functions lie. The class, member and
// map names ColorPreset, NumColors and sColor are the log's.
//
// Its static initialisers are 157 (0x411f00, the table g_uiColors), 158
// (0x411f90, sColor, whose ColorPresets fill the table with the defaults)
// and 159 (0x411f30, g_uiPlayerColors); they run in that order, the order of
// the definitions, and lie in the order of their names (scored as static
// initialisers by tools/compare.py): 157 and 158 (11172
// bytes) are the same bytes as the executable's; 159 is the same call
// of the vector constructor iterator and atexit, but the executable's has
// an exception frame with no state (TODO(decomp): not explained; a
// destructor of ColorPlayerSet's own does not give it). The data run from
// 0xada4e8 (g_uiColors) to 0xada9e8 (sColor at 0xada7c8, g_uiPlayerColors
// at 0xada7e8).
//
// Not written here, as they come from templates or from the compiler:
//   0x49b190 to 0x49b500   the std::unordered_map's _Buynode, _Insert and
//                          erase helpers, std::string's construction
//   0x49b500 to 0x49bcc0   Loggg::Channel::log and Loggg::log for the lists
//                          of arguments (none), (String), (String, int, four
//                          unsigned char), (String, int, four unsigned char,
//                          four int), (five String, unsigned char) and
//                          (String, String) (engine/core/log.h)
//   0x49bcc0               std::string's copy constructor
//   0x49c020 to 0x49c110   the destructors of the map and its list
//   0x49c280               the map's key comparison
//   0x49c3f0 to 0x49c590,  the map's members (the list's head, the check of
//   0x49c6f0               the load factor, the release of a node, the hash
//                          of a key, the insertion of a list of values)

#include "engine/ui/uicolor.h"

#include <string>
#include <unordered_map>

#include "Decomp/Placeholders.h"
#include "engine/core/log.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/render/drawsystem.h"
#include "engine/render/palette.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/game.h"
#include "keptoutofline.h"

// Defined here.

// 0x411f00 (static initialiser 157)
ui::Color g_uiColors[ColorPreset::NumColors];

// 0x411f90 (static initialiser 158)
// The presets by their names in UiColors.txt. Making them sets the defaults
// of the table.
static std::unordered_map<std::string, ColorPreset> sColor = {
    {"Black", ColorPreset(ColorPreset::Black, 0, 0, 0, 255)},
    {"Black75", ColorPreset(ColorPreset::Black75, 0, 0, 0, 191)},
    {"Black50", ColorPreset(ColorPreset::Black50, 0, 0, 0, 127)},
    {"Black25", ColorPreset(ColorPreset::Black25, 0, 0, 0, 63)},
    {"White", ColorPreset(ColorPreset::White, 255, 255, 255, 255)},
    {"Red", ColorPreset(ColorPreset::Red, 255, 0, 0, 255)},
    {"Green", ColorPreset(ColorPreset::Green, 0, 255, 0, 255)},
    {"Blue", ColorPreset(ColorPreset::Blue, 0, 0, 255, 255)},
    {"Yellow", ColorPreset(ColorPreset::Yellow, 255, 255, 0, 255)},
    {"Pink", ColorPreset(ColorPreset::Pink, 255, 0, 255, 255)},
    {"Cream", ColorPreset(ColorPreset::Cream, 255, 240, 240, 255)},
    {"Beige", ColorPreset(ColorPreset::Beige, 220, 203, 112, 255)},
    {"EditorInvalid", ColorPreset(ColorPreset::EditorInvalid, 226, 54, 54, 255)},
    {"EditorValid", ColorPreset(ColorPreset::EditorValid, 101, 196, 38, 255)},
    {"BlueCalm", ColorPreset(ColorPreset::BlueCalm, 81, 163, 227, 255)},
    {"YellowCalm", ColorPreset(ColorPreset::YellowCalm, 220, 203, 112, 255)},
    {"ConnectionDead", ColorPreset(ColorPreset::ConnectionDead, 128, 128, 128, 255)},
    {"ConnectionHandShaking", ColorPreset(ColorPreset::ConnectionHandShaking, 200, 180, 20, 255)},
    {"ConnectionLowPing", ColorPreset(ColorPreset::ConnectionLowPing, 137, 193, 100, 255)},
    {"ConnectionMediumPing", ColorPreset(ColorPreset::ConnectionMediumPing, 200, 200, 30, 255)},
    {"ConnectionHighPing", ColorPreset(ColorPreset::ConnectionHighPing, 200, 30, 30, 255)},
    {"FileTransferBarNotStarted", ColorPreset(ColorPreset::FileTransferBarNotStarted, 220, 50, 30, 255)},
    {"FileTransferBarInProgress", ColorPreset(ColorPreset::FileTransferBarInProgress, 190, 190, 10, 255)},
    {"FileTransferBarComplete", ColorPreset(ColorPreset::FileTransferBarComplete, 137, 193, 100, 255)},
    {"PlayerSlotNotRealPerson", ColorPreset(ColorPreset::PlayerSlotNotRealPerson, 180, 200, 10, 255)},
    {"PlayerSlotNotReady", ColorPreset(ColorPreset::PlayerSlotNotReady, 190, 50, 50, 255)},
    {"PlayerSlotReady", ColorPreset(ColorPreset::PlayerSlotReady, 101, 196, 38, 255)},
    {"LifeBarDamaged", ColorPreset(ColorPreset::LifeBarDamaged, 255, 0, 0, 255)},
    {"LifeBarHealthy", ColorPreset(ColorPreset::LifeBarHealthy, 0, 255, 0, 255)},
    {"TextInputBackground", ColorPreset(ColorPreset::TextInputBackground, 0, 0, 0, 255)},
    {"TextInputColor1", ColorPreset(ColorPreset::TextInputColor1, 255, 255, 255, 255)},
    {"TextInputColor2", ColorPreset(ColorPreset::TextInputColor2, 0, 0, 0, 255)},
    {"TextInputHighlight1", ColorPreset(ColorPreset::TextInputHighlight1, 255, 255, 255, 255)},
    {"TextInputHighlight2", ColorPreset(ColorPreset::TextInputHighlight2, 0, 0, 0, 255)},
    {"Player1", ColorPreset(ColorPreset::Player1, 110, 166, 235, 255)},
    {"Player2", ColorPreset(ColorPreset::Player2, 255, 100, 100, 255)},
    {"Player3", ColorPreset(ColorPreset::Player3, 100, 255, 100, 255)},
    {"Player4", ColorPreset(ColorPreset::Player4, 255, 255, 0, 255)},
    {"Player5", ColorPreset(ColorPreset::Player5, 0, 255, 255, 255)},
    {"Player6", ColorPreset(ColorPreset::Player6, 241, 108, 232, 255)},
    {"Player7", ColorPreset(ColorPreset::Player7, 231, 189, 129, 255)},
    {"Player8", ColorPreset(ColorPreset::Player8, 255, 180, 21, 255)},
    {"Player1Outline", ColorPreset(ColorPreset::Player1Outline, 0, 0, 0, 255)},
    {"Player2Outline", ColorPreset(ColorPreset::Player2Outline, 0, 0, 0, 255)},
    {"Player3Outline", ColorPreset(ColorPreset::Player3Outline, 0, 0, 0, 255)},
    {"Player4Outline", ColorPreset(ColorPreset::Player4Outline, 0, 0, 0, 255)},
    {"Player5Outline", ColorPreset(ColorPreset::Player5Outline, 0, 0, 0, 255)},
    {"Player6Outline", ColorPreset(ColorPreset::Player6Outline, 0, 0, 0, 255)},
    {"Player7Outline", ColorPreset(ColorPreset::Player7Outline, 0, 0, 0, 255)},
    {"Player8Outline", ColorPreset(ColorPreset::Player8Outline, 0, 0, 0, 255)},
    {"Player1Bright", ColorPreset(ColorPreset::Player1Bright, 0, 0, 255, 255)},
    {"Player2Bright", ColorPreset(ColorPreset::Player2Bright, 255, 0, 0, 255)},
    {"Player3Bright", ColorPreset(ColorPreset::Player3Bright, 0, 255, 0, 255)},
    {"Player4Bright", ColorPreset(ColorPreset::Player4Bright, 255, 255, 0, 255)},
    {"Player5Bright", ColorPreset(ColorPreset::Player5Bright, 0, 255, 255, 255)},
    {"Player6Bright", ColorPreset(ColorPreset::Player6Bright, 255, 0, 255, 255)},
    {"Player7Bright", ColorPreset(ColorPreset::Player7Bright, 223, 223, 223, 255)},
    {"Player8Bright", ColorPreset(ColorPreset::Player8Bright, 255, 130, 1, 255)},
    {"Player1ChatText", ColorPreset(ColorPreset::Player1ChatText, 110, 166, 235, 255)},
    {"Player2ChatText", ColorPreset(ColorPreset::Player2ChatText, 255, 100, 100, 255)},
    {"Player3ChatText", ColorPreset(ColorPreset::Player3ChatText, 100, 255, 100, 255)},
    {"Player4ChatText", ColorPreset(ColorPreset::Player4ChatText, 255, 255, 0, 255)},
    {"Player5ChatText", ColorPreset(ColorPreset::Player5ChatText, 0, 255, 255, 255)},
    {"Player6ChatText", ColorPreset(ColorPreset::Player6ChatText, 241, 108, 232, 255)},
    {"Player7ChatText", ColorPreset(ColorPreset::Player7ChatText, 231, 189, 129, 255)},
    {"Player8ChatText", ColorPreset(ColorPreset::Player8ChatText, 255, 180, 21, 255)},
    {"Player1AchievementsText", ColorPreset(ColorPreset::Player1AchievementsText, 12, 45, 107, 255)},
    {"Player2AchievementsText", ColorPreset(ColorPreset::Player2AchievementsText, 107, 9, 6, 255)},
    {"Player3AchievementsText", ColorPreset(ColorPreset::Player3AchievementsText, 59, 49, 0, 255)},
    {"Player4AchievementsText", ColorPreset(ColorPreset::Player4AchievementsText, 42, 17, 48, 255)},
    {"Player5AchievementsText", ColorPreset(ColorPreset::Player5AchievementsText, 40, 24, 7, 255)},
    {"Player6AchievementsText", ColorPreset(ColorPreset::Player6AchievementsText, 6, 52, 9, 255)},
    {"Player7AchievementsText", ColorPreset(ColorPreset::Player7AchievementsText, 4, 2, 1, 255)},
    {"Player8AchievementsText", ColorPreset(ColorPreset::Player8AchievementsText, 11, 51, 53, 255)},
    {"Player1Timeline", ColorPreset(ColorPreset::Player1Timeline, 89, 140, 194, 255)},
    {"Player2Timeline", ColorPreset(ColorPreset::Player2Timeline, 250, 80, 73, 255)},
    {"Player3Timeline", ColorPreset(ColorPreset::Player3Timeline, 112, 161, 126, 255)},
    {"Player4Timeline", ColorPreset(ColorPreset::Player4Timeline, 254, 233, 145, 255)},
    {"Player5Timeline", ColorPreset(ColorPreset::Player5Timeline, 129, 159, 161, 255)},
    {"Player6Timeline", ColorPreset(ColorPreset::Player6Timeline, 110, 95, 141, 255)},
    {"Player7Timeline", ColorPreset(ColorPreset::Player7Timeline, 203, 203, 201, 255)},
    {"Player8Timeline", ColorPreset(ColorPreset::Player8Timeline, 232, 181, 124, 255)},
    {"Player1TimelineDark", ColorPreset(ColorPreset::Player1TimelineDark, 0, 34, 107, 255)},
    {"Player2TimelineDark", ColorPreset(ColorPreset::Player2TimelineDark, 165, 29, 22, 255)},
    {"Player3TimelineDark", ColorPreset(ColorPreset::Player3TimelineDark, 14, 71, 28, 255)},
    {"Player4TimelineDark", ColorPreset(ColorPreset::Player4TimelineDark, 255, 206, 62, 255)},
    {"Player5TimelineDark", ColorPreset(ColorPreset::Player5TimelineDark, 45, 122, 122, 255)},
    {"Player6TimelineDark", ColorPreset(ColorPreset::Player6TimelineDark, 34, 30, 72, 255)},
    {"Player7TimelineDark", ColorPreset(ColorPreset::Player7TimelineDark, 118, 118, 118, 255)},
    {"Player8TimelineDark", ColorPreset(ColorPreset::Player8TimelineDark, 255, 150, 46, 255)},
    {"Player1234PaletteIndices", ColorPreset(ColorPreset::Player1234PaletteIndices, 21, 37, 241, 243)},
    {"Player5678PaletteIndices", ColorPreset(ColorPreset::Player5678PaletteIndices, 251, 117, 133, 85)}
};

// 0x411f30 (static initialiser 159)
// Same 0.54: see the file's header (the exception frame).
ColorPlayerSet g_uiPlayerColors[8];

void parseUiColors(ref_ptr<TFile> file);

// engine/core/log.h's log templates, for each list of arguments this file's
// log calls pass (the first file that needs each holds its instance).

// 0x49b500
template
void Loggg::Channel::log<>(const wchar_t *file, int line, bool newLine, const char *format);

// 0x49b5b0
template
void Loggg::log<>(const wchar_t *file, int line, const char *channel, bool newLine,
                        const char *format);

// 0x49b5e0
template
void Loggg::Channel::log<String>(const wchar_t *file, int line, bool newLine, const char *format, const String &);

// 0x49b6a0
template
void Loggg::log<String>(const wchar_t *file, int line, const char *channel, bool newLine,
                        const char *format, const String &);

// 0x49b6d0
template
void Loggg::Channel::log<String, int, unsigned char, unsigned char, unsigned char, unsigned char>(const wchar_t *file, int line, bool newLine, const char *format, const String &, const int &, const unsigned char &, const unsigned char &, const unsigned char &, const unsigned char &);

// 0x49b810
template
void Loggg::log<String, int, unsigned char, unsigned char, unsigned char, unsigned char>(const wchar_t *file, int line, const char *channel, bool newLine,
                        const char *format, const String &, const int &, const unsigned char &, const unsigned char &, const unsigned char &, const unsigned char &);

// 0x49b850
template
void Loggg::Channel::log<String, int, unsigned char, unsigned char, unsigned char, unsigned char, int, int, int, int>(const wchar_t *file, int line, bool newLine, const char *format, const String &, const int &, const unsigned char &, const unsigned char &, const unsigned char &, const unsigned char &, const int &, const int &, const int &, const int &);

// 0x49ba10
template
void Loggg::log<String, int, unsigned char, unsigned char, unsigned char, unsigned char, int, int, int, int>(const wchar_t *file, int line, const char *channel, bool newLine,
                        const char *format, const String &, const int &, const unsigned char &, const unsigned char &, const unsigned char &, const unsigned char &, const int &, const int &, const int &, const int &);

// 0x49ba50
template
void Loggg::Channel::log<String, String, String, String, String, unsigned char>(const wchar_t *file, int line, bool newLine, const char *format, const String &, const String &, const String &, const String &, const String &, const unsigned char &);

// 0x49bb80
template
void Loggg::log<String, String, String, String, String, unsigned char>(const wchar_t *file, int line, const char *channel, bool newLine,
                        const char *format, const String &, const String &, const String &, const String &, const String &, const unsigned char &);

// 0x49bbc0
template
void Loggg::Channel::log<String, String>(const wchar_t *file, int line, bool newLine, const char *format, const String &, const String &);

// 0x49bc90
template
void Loggg::log<String, String>(const wchar_t *file, int line, const char *channel, bool newLine,
                        const char *format, const String &, const String &);

// 0x49bd50
ColorPlayerSet::ColorPlayerSet(ui::Color normal, ui::Color outline, ui::Color bright, ui::Color chatText,
                               ui::Color timeline, ui::Color timelineDark, unsigned char paletteIndex, String tag)
    : m_bright(bright), m_outline(outline), m_normal(normal), m_chatText(chatText), m_timeline(timeline),
      m_timelineDark(timelineDark), m_paletteIndex(paletteIndex), m_tag(tag)
{
    g_log->log(__FILEW__, __LINE__, "Mod", true, // :374
               "    ParsingColorDefinition: Player%s: Normal=%s, Outline=%s, Bright=%s, ChatText=%s, PaletteIndex=%d\n",
               m_tag, m_normal.describe(), m_outline.describe(), m_bright.describe(), m_chatText.describe(),
               m_paletteIndex);
}

// 0x49bed0
ColorPlayerSet::ColorPlayerSet()
    : m_bright(g_uiColors[ColorPreset::Blue]), m_outline(g_uiColors[ColorPreset::Blue]),
      m_normal(g_uiColors[ColorPreset::Blue]), m_chatText(g_uiColors[ColorPreset::Blue]),
      m_timeline(g_uiColors[ColorPreset::Blue]), m_timelineDark(g_uiColors[ColorPreset::Blue]), m_paletteIndex(0),
      m_tag("--")
{
}

// 0x49bfa0
ColorPreset::ColorPreset(Id id, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
    : m_id(id), m_red(red), m_green(green), m_blue(blue), m_alpha(alpha)
{
    g_uiColors[id] = ui::Color(red, green, blue, alpha);
}

// 0x49c1b0
// ColorPlayerSet's destructor (the compiler's: its text's), kept out of
// line for the players' colours' array.
KEPT_OUT_OF_LINE_CALLED(ColorPlayerSet::~ColorPlayerSet);

// 0x49c200
// ColorPlayerSet's move assignment (the compiler's), kept out of line here.
KEPT_OUT_OF_LINE_CALLED(ColorPlayerSet::operator=);

// 0x49c310
unsigned long ui::Color::ToColorRef() const
{
    unsigned int argb = ToD3DColor();
    return argb >> 16 & 0xff | (argb & 0xff) << 16 | argb & 0xff00;
}

// 0x49c330
// A palette index takes the colour of the game's palette (that of its draw
// system), with the alpha inverted unless the palette keeps it so.
unsigned int ui::Color::ToD3DColor() const
{
    if (!m_isPaletteIndex)
        return m_colorOrIndex;
    Palette *palette = g_game->draw_system->m_palette.pointer;
    unsigned int colour = palette->m_colours.entries[(unsigned char)m_colorOrIndex];
    if (palette->m_invertAlpha != 1)
        colour = ~(colour >> 24) << 24 | colour & 0xffffff;
    return colour;
}

// 0x49c370
unsigned int ui::Color::ToD3DColorPremultiplied() const
{
    unsigned int argb = ToD3DColor();
    unsigned int alpha = argb >> 24;
    unsigned int opacity = 0xff - alpha;
    unsigned int red = (argb >> 16 & 0xff) * opacity / 0xff;
    unsigned int green = (argb >> 8 & 0xff) * opacity / 0xff;
    unsigned int blue = (argb & 0xff) * opacity / 0xff;
    return ((alpha << 8 | red) << 8 | green) << 8 | blue;
}

// 0x49c5e0
// Same 0.97: the executable zeroes the String it returns on entry, before
// it formats the text into it (TODO(decomp): what in the source does that
// is not known).
String ui::Color::describe() const
{
    return String("%d %d %d %d", (unsigned char)(ToD3DColor() >> 16), (unsigned char)(ToD3DColor() >> 8),
                  (unsigned char)ToD3DColor(), (unsigned char)(ToD3DColor() >> 24));
}

// 0x49c780
// The game's UiColors.txt among its data files, then the mods' versions on
// top of it. Same 0.80: the same code, but for where the compiler puts the
// locals and temporaries in the frame (its String temporaries share a slot
// in the executable).
void loadUiColors()
{
    g_log->log(__FILEW__, __LINE__, "Mod", true, "Initializing UiColors.txt:"); // :208
    String path(g_modManager->getModPath(StoragePoint::DAT, "UiColors.txt", -1));
    ref_ptr<TFile> file;
    Result result = g_fileSystem->CreateFile(&file, path.cString(), StoragePoint::NONE, 0x1004);
    if (sColor.size() != ColorPreset::NumColors)
        g_log->log(__FILEW__, __LINE__, "Mod", true, // :217
                   String("  ERROR: sColor map with %d entries mismatches ColorPreset::NumColors of %d. Did you add a "
                          "new color definition but forgot to add it to sColor map?",
                          sColor.size(), (int)ColorPreset::NumColors)
                       .cString());
    if (result) {
        g_log->log(__FILEW__, __LINE__, "Mod", true, "  Loading unmodded root file: %s", file.pointer->m_name); // :224
        parseUiColors(file);
        file.pointer->close();
    }
    for (unsigned int mod = g_modManager->m_mods.size(); mod-- != 0;) {
        ModPackage *info = g_modManager->getMod(mod);
        if (info != NULL && info->m_isEnabled && info->hasFile(StoragePoint::DAT, "UiColors.txt")) {
            path = g_modManager->getModPath(StoragePoint::DAT, "UiColors.txt", mod);
            result = g_fileSystem->CreateFile(&file, path.cString(), StoragePoint::NONE, 0x1004);
            if (result) {
                g_log->log(__FILEW__, __LINE__, "Mod", true, "  Loading modded version additively %s: %s", // :242
                           info->m_name, file.pointer->m_name);
                parseUiColors(file);
                file.pointer->close();
            }
        }
    }
}

// 0x49cc10
// Each line that is not a comment names a preset and gives its red, green,
// blue and alpha; a line whose numbers are not all from 0 to 255 is passed
// over, a name that is not a preset's is logged. Then the players' colours
// are made anew from the presets. The palette indices of the players' chat
// are the bytes of two presets as ui::Color::ToD3DColor gives them, so the
// fourth and the eighth come with their alpha inverted (243 gives 12).
// 0.890 (0.919 with `+preset.m_red`): the unchanged colour's log call passes the
// preset's red as it is: `+preset.m_red` (lever cc) makes it an int, which
// calls another instance of the log template than the executable's
// (String, int, four unsigned char: 0x49b810). A cast or an inline copy
// of the byte does not give the executable's temporary (0.890, 0.876).
// Same 0.89: the same code, but for where the compiler puts the locals in
// the frame, and its use of the key (a temporary) through a register where
// the executable addresses it in the frame. The colours of the players are
// passed by value through ColorPreset::Get: the executable loads each into
// a register before the pushes, as it does for a value returned.
// The executable calls std::string's constructor from a text out
// of line here (0x465ac0); LIBRARY_INSTANCE for it (lever aj) leaves this
// at 0.890 and drops sColor's initialiser 0x411f90, which expands it, from
// exact to 0.690: not kept.
void parseUiColors(ref_ptr<TFile> file)
{
    String line;
    String token;
    String name;
    while (file.pointer->m_position < file.pointer->m_size && file.pointer->Read(&line)) {
        if (line.StartsWith("//"))
            continue;
        int next = line.NextToken(name, 0);
        if (name.Length() == 0)
            continue;
        next = line.NextToken(token, next);
        int red = token.ToInt(-1);
        if (red < 0 || red > 255)
            continue;
        next = line.NextToken(token, next);
        int green = token.ToInt(-1);
        if (green < 0 || green > 255)
            continue;
        next = line.NextToken(token, next);
        int blue = token.ToInt(-1);
        if (blue < 0 || blue > 255)
            continue;
        line.NextToken(token, next);
        int alpha = token.ToInt(-1);
        if (alpha < 0 || alpha > 255)
            continue;
        std::unordered_map<std::string, ColorPreset>::iterator found = sColor.find(std::string(name.cString()));
        if (found != sColor.end()) {
            ColorPreset preset = found->second;
            if (red != preset.m_red || green != preset.m_green || blue != preset.m_blue || alpha != preset.m_alpha) {
                g_log->log(__FILEW__, __LINE__, "Mod", true, // :315
                           "    ParsingColorDefinition: %-30s[%d]: Overridding r=%d, g=%d, b=%d, a=%d ----to---> "
                           "r=%d, g=%d, b=%d, a=%d",
                           name, (int)preset.m_id, preset.m_red, preset.m_green, preset.m_blue, preset.m_alpha, red,
                           green, blue, alpha);
                g_uiColors[preset.m_id] = ui::Color(red, green, blue, alpha);
            }
            else {
                g_log->log(__FILEW__, __LINE__, "Mod", true, // :321
                           "    ParsingColorDefinition: %-30s[%d]: Unchanged color r=%d, g=%d, b=%d, a=%d", name,
                           (int)preset.m_id, preset.m_red, preset.m_green, preset.m_blue, preset.m_alpha);
            }
        }
        else {
            g_log->log(__FILEW__, __LINE__, "Mod", true, "    ParsingColorDefinition: %-30s: NO MATCH FOUND", // :326
                       name);
        }
    }

    unsigned int argb1234 = ColorPreset::Get(ColorPreset::Player1234PaletteIndices).ToD3DColor();
    unsigned char blueIndex = (unsigned char)(argb1234 >> 16);
    unsigned char redIndex = (unsigned char)(argb1234 >> 8);
    unsigned char greenIndex = (unsigned char)argb1234;
    unsigned char yellowIndex = (unsigned char)(argb1234 >> 24);
    unsigned int argb5678 = ColorPreset::Get(ColorPreset::Player5678PaletteIndices).ToD3DColor();
    unsigned char aquaIndex = (unsigned char)(argb5678 >> 16);
    unsigned char purpleIndex = (unsigned char)(argb5678 >> 8);
    unsigned char greyIndex = (unsigned char)argb5678;
    unsigned char orangeIndex = (unsigned char)(argb5678 >> 24);
    g_uiPlayerColors[0] = ColorPlayerSet(ColorPreset::Get(ColorPreset::Player1), ColorPreset::Get(ColorPreset::Player1Outline),
                                         ColorPreset::Get(ColorPreset::Player1Bright), ColorPreset::Get(ColorPreset::Player1ChatText),
                                         ColorPreset::Get(ColorPreset::Player1Timeline),
                                         ColorPreset::Get(ColorPreset::Player1TimelineDark), blueIndex, "<BLUE>");
    g_uiPlayerColors[1] = ColorPlayerSet(ColorPreset::Get(ColorPreset::Player2), ColorPreset::Get(ColorPreset::Player2Outline),
                                         ColorPreset::Get(ColorPreset::Player2Bright), ColorPreset::Get(ColorPreset::Player2ChatText),
                                         ColorPreset::Get(ColorPreset::Player2Timeline),
                                         ColorPreset::Get(ColorPreset::Player2TimelineDark), redIndex, "<RED>");
    g_uiPlayerColors[2] = ColorPlayerSet(ColorPreset::Get(ColorPreset::Player3), ColorPreset::Get(ColorPreset::Player3Outline),
                                         ColorPreset::Get(ColorPreset::Player3Bright), ColorPreset::Get(ColorPreset::Player3ChatText),
                                         ColorPreset::Get(ColorPreset::Player3Timeline),
                                         ColorPreset::Get(ColorPreset::Player3TimelineDark), greenIndex, "<GREEN>");
    g_uiPlayerColors[3] = ColorPlayerSet(ColorPreset::Get(ColorPreset::Player4), ColorPreset::Get(ColorPreset::Player4Outline),
                                         ColorPreset::Get(ColorPreset::Player4Bright), ColorPreset::Get(ColorPreset::Player4ChatText),
                                         ColorPreset::Get(ColorPreset::Player4Timeline),
                                         ColorPreset::Get(ColorPreset::Player4TimelineDark), yellowIndex, "<YELLOW>");
    g_uiPlayerColors[4] = ColorPlayerSet(ColorPreset::Get(ColorPreset::Player5), ColorPreset::Get(ColorPreset::Player5Outline),
                                         ColorPreset::Get(ColorPreset::Player5Bright), ColorPreset::Get(ColorPreset::Player5ChatText),
                                         ColorPreset::Get(ColorPreset::Player5Timeline),
                                         ColorPreset::Get(ColorPreset::Player5TimelineDark), aquaIndex, "<AQUA>");
    g_uiPlayerColors[5] = ColorPlayerSet(ColorPreset::Get(ColorPreset::Player6), ColorPreset::Get(ColorPreset::Player6Outline),
                                         ColorPreset::Get(ColorPreset::Player6Bright), ColorPreset::Get(ColorPreset::Player6ChatText),
                                         ColorPreset::Get(ColorPreset::Player6Timeline),
                                         ColorPreset::Get(ColorPreset::Player6TimelineDark), purpleIndex, "<PURPLE>");
    g_uiPlayerColors[6] = ColorPlayerSet(ColorPreset::Get(ColorPreset::Player7), ColorPreset::Get(ColorPreset::Player7Outline),
                                         ColorPreset::Get(ColorPreset::Player7Bright), ColorPreset::Get(ColorPreset::Player7ChatText),
                                         ColorPreset::Get(ColorPreset::Player7Timeline),
                                         ColorPreset::Get(ColorPreset::Player7TimelineDark), greyIndex, "<GREY>");
    g_uiPlayerColors[7] = ColorPlayerSet(ColorPreset::Get(ColorPreset::Player8), ColorPreset::Get(ColorPreset::Player8Outline),
                                         ColorPreset::Get(ColorPreset::Player8Bright), ColorPreset::Get(ColorPreset::Player8ChatText),
                                         ColorPreset::Get(ColorPreset::Player8Timeline),
                                         ColorPreset::Get(ColorPreset::Player8TimelineDark), orangeIndex, "<ORANGE>");
}
