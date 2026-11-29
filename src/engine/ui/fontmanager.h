// fontmanager.h: the fonts of the interface. The manager makes the game's own
// font files known to Windows for the time the game runs, and keeps the 38
// fonts the interface draws with.
//
// Original path: not known; engine/ui/fontmanager.h is provisional. The class
// name is from RTTI (Singleton<FontManager>); its category of options is
// called "FondManager" (sic). The member names are ours. Partly
// reconstructed (fontmanager.cpp says what is left).

#pragma once

#include <stddef.h>

#include <array>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "engine/ui/font.h"

class CommandLine;

class FontManager;
// The font manager (0xada2a8): the constructor sets it, the destructor clears
// it.
extern FontManager *g_fontManager;

class FontManager {
public:
    // Adds the game's font files to the fonts of the program (as private
    // fonts of the process).
    FontManager();                      // 0x471a20
    // Removes them again.
    ~FontManager();                     // 0x471c20

    static Result create()
    {
        new FontManager();
        return Result("", 0);
    }
    static Result destroy()
    {
        delete g_fontManager;
        return Result("", 0);
    }
    // The GDI font of a font of the table: from the language's texts when
    // the table gives the number of the first of them, else from the face
    // the table names (null when it names none).
    HFONT CreateFontByIndex(unsigned int index);        // 0x471d70
    // A GDI font of a face, a size in points and a weight, in the character
    // set the language's text 101 gives.
    HFONT CreateGdiFont(const char *face, int size, int weight, bool strikeOut, bool italic); // 0x471dd0
    // A GDI font from three of the language's texts: the face, the size, and
    // the style ("B" or "b" for bold, "I" or "i" for italic).
    HFONT CreateLocalizedFont(int textId, bool strikeOut); // 0x471e90
    // The font at an index of the table (null until LoadFonts makes it).
    ui::Font *GetFont(int index);                       // 0x472020
    // Makes the 38 fonts for a window (or gives the fonts already made their
    // new GDI fonts), measuring each in the window.
    void LoadFonts(HWND window);                        // 0x472030
    // The font of a name of the table ("Button1", ...): null for a name the
    // table does not have, or before LoadFonts makes the font.
    ui::Font *findFont(const String &name);             // 0x472250

    // +0x0, the fonts the interface draws with, by their index in the table
    // of fonts; null until LoadFonts makes them.
    std::array<ref_ptr<ui::Font>, 38> m_fonts;
};

// Adds the manager's options to the command line.
void installFontManagerOptions(CommandLine *commandLine);   // 0x472320

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(FontManager) == 0x98, "");
#endif
