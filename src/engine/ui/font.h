// font.h: a font the interface draws with: a font of Windows' GDI and the
// measures of its characters. The font manager (fontmanager.h) makes one for
// each of the 38 fonts of its table and gives it a new GDI font when the
// window changes.
//
// Original path: not known; engine/ui/font.h is provisional. The class name
// is from RTTI (ui::Font, a RefCounted); the member names are ours.

#pragma once

#include <stddef.h>

#include <windows.h>

#include "engine/core/refcounted.h"

namespace ui {

// A class with a pointer member: /sdl zeroes a new one before its
// constructor (FontManager::LoadFonts).
class Font : public RefCounted {
public:
    // Takes the GDI font, which the font then owns.
    Font(HFONT font, int width, int height);            // 0x49eb90
    // Deletes the GDI font. Slot 1, the deleting destructor, is 0x49ec70.
    virtual ~Font();                                    // 0x49ec00

    // Replaces the GDI font, deleting the old one, and its measures; nothing
    // changes when it is the same font.
    void update(HFONT font, int width, int height);     // 0x49eca0

    HFONT m_font;       // +0x8
    int m_width;        // +0xc, the average width of a character
    int m_height;       // +0x10, the height of a line
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(Font, m_font) == 0x8, "");
static_assert(offsetof(Font, m_width) == 0xc, "");
static_assert(offsetof(Font, m_height) == 0x10, "");
static_assert(sizeof(Font) == 0x14, "");
#endif

} // namespace ui
