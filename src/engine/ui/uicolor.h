// uicolor.h: the colours of the interface. A colour (ui::Color), the
// interface's named colours (ColorPreset: their table g_uiColors, filled
// with the defaults when the program starts and then from UiColors.txt), and
// the colours of each of the eight players that follow from them
// (ColorPlayerSet, g_uiPlayerColors).
//
// Original path: not known; engine/ui/uicolor.h is assumed after
// engine/ui/uicolor.cpp, the path the reading of the colours passes. The
// names ColorPreset, ColorPreset::NumColors and sColor (the map of the names)
// are the ones its log gives ("sColor map with %d entries mismatches
// ColorPreset::NumColors"); the names of the presets are the names
// UiColors.txt gives them ("ColorTagNames are hard-coded"). Everything else
// is named by us.

#pragma once

#include <stddef.h>

#include "engine/strings/strings.h"

namespace ui {

// A colour, 8 bytes; the default one is all 0 (0x499860 zeroes six of them).
// A colour keeps its alpha inverted: 0 is opaque.
class Color {
public:
    Color() : m_colorOrIndex(0), m_isPaletteIndex(false) {}
    // A colour, or a palette index (TDrawArea's drawing of palette colours
    // makes them as temporaries).
    Color(unsigned int value, bool index) : m_colorOrIndex(value), m_isPaletteIndex(index) {}
    // A colour of its red, green, blue and alpha (0 to 255, 255 opaque).
    // Inline: ColorPreset's constructor and the reading of UiColors.txt
    // expand it. __forceinline: in the reading of UiColors.txt the compiler
    // here runs out of its budget for inlining before this call, where the
    // executable's did not (with plain inline it is called there, same 0.87
    // instead of 0.89).
    __forceinline Color(unsigned int red, unsigned int green, unsigned int blue, unsigned int alpha) : m_isPaletteIndex(false)
    {
        unsigned int argb = ((alpha << 8 | red) << 8 | green) << 8 | blue;
        m_colorOrIndex = ~(argb >> 24) << 24 | argb & 0xffffff;
    }

    // An opaque colour of its red, green and blue. Inline: the reading of a
    // colour from JSON expands it (0x49dc90).
    Color(unsigned char red, unsigned char green, unsigned char blue)
        : m_colorOrIndex((red << 8 | green) << 8 | blue), m_isPaletteIndex(false)
    {
    }

    // The same value and kind. Inline: the compiler kept a copy out of line
    // in TMessagePanel's file (0x663dd0).
    bool operator==(const Color &other) const { return m_colorOrIndex == other.m_colorOrIndex && m_isPaletteIndex == other.m_isPaletteIndex; }

    // The colour as GDI takes it (a COLORREF, 0x00BBGGRR).
    unsigned long ToColorRef() const;                       // 0x49c310
    // The colour as 0xAARRGGBB, the alpha inverted as a colour keeps it: the
    // value itself, or the entry of the game's palette its index names when
    // m_isPaletteIndex is set.
    unsigned int ToD3DColor() const;                        // 0x49c330
    // That colour with its red, green and blue scaled by its opacity.
    unsigned int ToD3DColorPremultiplied() const;           // 0x49c370
    // "<red> <green> <blue> <alpha>", for the log.
    String describe() const;                                // 0x49c5e0

    unsigned int m_colorOrIndex;   // +0x0, a colour, or a palette index when m_isPaletteIndex is set
    bool m_isPaletteIndex;           // +0x4
};

} // namespace ui

// A named colour of the interface: its number in g_uiColors and its red,
// green, blue and alpha (8 bytes). Making one sets its entry of the table.
class ColorPreset {
public:
    enum Id {
        Black25 = 0,
        Black50 = 1,
        Black75 = 2,
        Black = 3,
        White = 4,
        Red = 5,
        Green = 6,
        Blue = 7,
        Yellow = 8,
        EditorInvalid = 9,
        EditorValid = 10,
        YellowCalm = 11,
        BlueCalm = 12,
        Pink = 13,
        Cream = 14,
        Beige = 15,
        ConnectionDead = 16,
        ConnectionHandShaking = 17,
        ConnectionLowPing = 18,
        ConnectionMediumPing = 19,
        ConnectionHighPing = 20,
        FileTransferBarNotStarted = 21,
        FileTransferBarInProgress = 22,
        FileTransferBarComplete = 23,
        PlayerSlotNotRealPerson = 24,
        PlayerSlotNotReady = 25,
        PlayerSlotReady = 26,
        LifeBarHealthy = 27,
        LifeBarDamaged = 28,
        TextInputBackground = 29,
        TextInputColor1 = 30,
        TextInputColor2 = 31,
        TextInputHighlight1 = 32,
        TextInputHighlight2 = 33,
        Player1 = 34,
        Player2 = 35,
        Player3 = 36,
        Player4 = 37,
        Player5 = 38,
        Player6 = 39,
        Player7 = 40,
        Player8 = 41,
        Player1Outline = 42,
        Player2Outline = 43,
        Player3Outline = 44,
        Player4Outline = 45,
        Player5Outline = 46,
        Player6Outline = 47,
        Player7Outline = 48,
        Player8Outline = 49,
        Player1Bright = 50,
        Player2Bright = 51,
        Player3Bright = 52,
        Player4Bright = 53,
        Player5Bright = 54,
        Player6Bright = 55,
        Player7Bright = 56,
        Player8Bright = 57,
        Player1AchievementsText = 58,
        Player2AchievementsText = 59,
        Player3AchievementsText = 60,
        Player4AchievementsText = 61,
        Player5AchievementsText = 62,
        Player6AchievementsText = 63,
        Player7AchievementsText = 64,
        Player8AchievementsText = 65,
        Player1ChatText = 66,
        Player2ChatText = 67,
        Player3ChatText = 68,
        Player4ChatText = 69,
        Player5ChatText = 70,
        Player6ChatText = 71,
        Player7ChatText = 72,
        Player8ChatText = 73,
        Player1Timeline = 74,
        Player2Timeline = 75,
        Player3Timeline = 76,
        Player4Timeline = 77,
        Player5Timeline = 78,
        Player6Timeline = 79,
        Player7Timeline = 80,
        Player8Timeline = 81,
        Player1TimelineDark = 82,
        Player2TimelineDark = 83,
        Player3TimelineDark = 84,
        Player4TimelineDark = 85,
        Player5TimelineDark = 86,
        Player6TimelineDark = 87,
        Player7TimelineDark = 88,
        Player8TimelineDark = 89,
        // Not colours: the palette indices of the players' colours in the
        // chat, players 1 to 4 and 5 to 8 in the red, green, blue and alpha.
        Player1234PaletteIndices = 90,
        Player5678PaletteIndices = 91,
        NumColors = 92,
    };

    ColorPreset(Id id, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha); // 0x49bfa0

    // The colour of a preset, by value (inline: the reading of UiColors.txt
    // expands it).
    static ui::Color Get(Id id);

    Id m_id;                    // +0x0
    unsigned char m_red;        // +0x4
    unsigned char m_green;      // +0x5
    unsigned char m_blue;       // +0x6
    unsigned char m_alpha;      // +0x7
};

// The colours of a player in the interface, and the palette index and the
// tag ("<BLUE>") of its colour in the chat. 0x40 bytes.
class ColorPlayerSet {
public:
    // Logs what it is made of.
    ColorPlayerSet(ui::Color normal, ui::Color outline, ui::Color bright, ui::Color chatText, ui::Color timeline,
                   ui::Color timelineDark, unsigned char paletteIndex, String tag);     // 0x49bd50
    // All blue, the palette index 0 and the tag "--".
    ColorPlayerSet();                                                                   // 0x49bed0
    // The destructor and the assignment are the compiler's (0x49c1b0, and
    // the move assignment 0x49c200, kept out of line).

    ui::Color m_bright;         // +0x0, the dots of the minimap
    ui::Color m_outline;        // +0x8
    ui::Color m_normal;         // +0x10
    ui::Color m_chatText;       // +0x18
    ui::Color m_timeline;       // +0x20
    ui::Color m_timelineDark;   // +0x28
    unsigned char m_paletteIndex;   // +0x30, the colour in the chat
    String m_tag;               // +0x34, "<BLUE>", "<RED>" ...
};

// The interface's colours by ColorPreset::Id (0xada4e8).
extern ui::Color g_uiColors[ColorPreset::NumColors];
// The colours of the eight players (0xada7e8), made again each time
// UiColors.txt is read.
extern ColorPlayerSet g_uiPlayerColors[8];

inline ui::Color ColorPreset::Get(Id id)
{
    return g_uiColors[id];
}

// Reads the interface's colours: UiColors.txt of the game, then that of each
// enabled mod that has one, last to first (0x49c780; ModManager's
// onModsValidated calls it).
void loadUiColors();

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(ui::Color) == 0x8, "");
static_assert(sizeof(ColorPreset) == 0x8, "");
static_assert(offsetof(ColorPlayerSet, m_normal) == 0x10, "");
static_assert(offsetof(ColorPlayerSet, m_paletteIndex) == 0x30, "");
static_assert(offsetof(ColorPlayerSet, m_tag) == 0x34, "");
static_assert(sizeof(ColorPlayerSet) == 0x40, "");
#endif
