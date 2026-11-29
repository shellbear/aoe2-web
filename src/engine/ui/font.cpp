// font.cpp: a font of the interface (font.h).
//
// Original path: not known (provisional). The unit runs from 0x49eb90 to
// 0x49ece0, four functions in the order of their decorated names: the
// constructor, the destructor, the deleting destructor (slot 1) and update.
// In front of it lies the file of the drawing context (its constructors at
// 0x49e310 and 0x49e3c0, then its methods up to 0x49eb60, which sets the
// text colour), whose last names cannot sort before a constructor's; behind
// it the constructor of the image factories' manager (0x49ece0,
// engine/ui/imagefactory.cpp) starts the order again.

#include "engine/ui/font.h"

#include <stddef.h>

#include <windows.h>

// 0x49eb90
ui::Font::Font(HFONT font, int width, int height) : m_font(font), m_width(width), m_height(height)
{
}

// 0x49ec00, 0x49ec70 (deleting)
ui::Font::~Font()
{
    if (m_font != NULL)
        DeleteObject(m_font);
}

// 0x49eca0
void ui::Font::update(HFONT font, int width, int height)
{
    if (font != m_font) {
        if (m_font != NULL)
            DeleteObject(m_font);
        m_width = width;
        m_font = font;
        m_height = height;
    }
}
