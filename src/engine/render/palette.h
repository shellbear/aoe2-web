// palette.h: the colours of the game (Palette): 256 colours, each 0xAARRGGBB,
// made from a palette of Windows (an HPALETTE) or from a table of RGBQUADs,
// and read by the draw system and the draw areas.
//
// Original path: not known; engine/render/palette.cpp is provisional. Its
// unit (palette.cpp says where it lies) is in front of the resources' and
// behind the sprites' code. The class name is from RTTI; the names of the
// members and functions are ours.

#pragma once

#include <stddef.h>

#include <windows.h>

#include "engine/core/refcounted.h"

// The colours new palettes start with, of another file (an interface's,
// 0x71c8ff passes both by address): 0xadaa04 is black (.bss) and goes into
// every entry of a new palette and into entry 0 of a palette resource;
// 0xaacecc is white (0x00ffffff in .data) and goes into its entry 255. Both
// are 0x00RRGGBB.
extern unsigned int DAT_00adaa04;
extern unsigned int g_rgbWhite;

// The colours of the game (Palette, by RTTI; 0x40c bytes). Whether the alpha
// is inverted is kept with the colours: with 1, as a palette is made, an
// alpha byte of 0 is opaque; otherwise 0xff is.
class Palette : public RefCounted {
public:
    struct Colours {
        unsigned int entries[256];
    };

    // Every colour the default one (0xadaa04), opaque. The default one is
    // inline (the draw system's constructor expands `new Palette()`,
    // 0x451940); the other is this file's (0x461070), which its functions
    // call.
    Palette()
    {
        for (int i = 0; i < 256; i++)
            m_colours.entries[i] = 0;
        m_invertAlpha = 1;
        for (int i = 0; i < 256; i++)
            m_colours.entries[i] = opaqueColour(DAT_00adaa04);
    }
    Palette(int invertAlpha);                                                   // 0x461070
    // A copy starts with no references (BaseGame::setup_base_palette).
    Palette(const Palette &other) : m_colours(other.m_colours), m_invertAlpha(other.m_invertAlpha) {}

    // A palette of the colours of a palette of Windows, and of 256 RGBQUADs
    // (a bitmap's colour table).
    static ref_ptr<Palette> Create(int invertAlpha, HPALETTE palette);         // 0x461140
    static ref_ptr<Palette> Create(int invertAlpha, const RGBQUAD *colours);   // 0x461290

    // The opaque colour of a red, a green and a blue, as 0x00RRGGBB.
    static unsigned int rgb(unsigned char red, unsigned char green, unsigned char blue)
    {
        return (red << 8 | green) << 8 | blue;
    }

    // A colour of the palette for an opaque colour given as 0x00RRGGBB (one
    // of the defaults above), its alpha as the palette keeps it.
    unsigned int opaqueColour(const unsigned int &colour) const
    {
        return (((m_invertAlpha != 1 ? 0xff : 0) << 8 | (colour >> 16 & 0xff)) << 8 | (colour >> 8 & 0xff)) << 8
               | colour & 0xff;
    }

    // Sets an entry to an opaque colour (0x00RRGGBB), its alpha as the
    // palette keeps it.
    void setColour(int index, const unsigned int &colour)
    {
        unsigned char red = (unsigned char)(colour >> 16);
        unsigned char green = (unsigned char)(colour >> 8);
        unsigned char blue = (unsigned char)colour;
        m_colours.entries[index] = (((m_invertAlpha != 1 ? 0xff : 0) << 8 | red) << 8 | green) << 8 | blue;
    }

    // A colour as 0xAARRGGBB (4 bytes; getColour returns it through a hidden
    // pointer, as a member function returns any class).
    struct Colour {
        Colour(unsigned int argb) : argb(argb) {}

        unsigned int argb;
    };

    // A colour with its alpha as `invertAlpha` asks: the entry as it is when
    // that is how the palette keeps it, the alpha inverted otherwise. Not
    // inline: TDrawArea::PtrClear calls it (engine/render/drawarea.cpp, where
    // it lies, its name sorting after TDrawArea's).
    Colour getColour(int index, int invertAlpha) const;            // 0x451570
    // The index of the entry nearest a colour (by the three components' squared
    // differences; 0x100 for none). It lies in the tech tree screen's code, its
    // only user (game/ui/techtreescreen.cpp).
    unsigned int findNearest(const unsigned int &color);           // 0x70c3b0

    Colours m_colours;              // +0x8
    int m_invertAlpha;              // +0x408, 1: an alpha of 0 is opaque
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(Palette, m_colours) == 0x8, "");
static_assert(offsetof(Palette, m_invertAlpha) == 0x408, "");
static_assert(sizeof(Palette) == 0x40c, "");
#endif
