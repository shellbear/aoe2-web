// palette.cpp: the colours of the game (Palette, palette.h): a palette made
// from a palette of Windows or from a bitmap's colour table.
//
// Original path: not known; engine/render/palette.cpp is provisional. The
// unit runs from 0x461070 to 0x4613a0: Palette's constructor (the first
// decorated name, ??0Palette), then two functions that make palettes; in
// front of it lie the sprites' span functions (to 0x461070), and at 0x4613a0
// the instances of std::sort's templates for the resources' files start the
// resource manager's unit (engine/resource/resourcemanager.cpp). The two
// makers are overloads of one name, which orders them as the executable does
// (the HPALETTE's encoding sorts in front of the RGBQUAD pointer's).

#include "engine/render/palette.h"

// 0x461070
Palette::Palette(int invertAlpha)
{
    for (int i = 0; i < 256; i++)
        m_colours.entries[i] = 0;
    m_invertAlpha = invertAlpha;
    for (int i = 0; i < 256; i++)
        m_colours.entries[i] = opaqueColour(DAT_00adaa04);
}

// 0x461140
// The colours of the 256 entries of a palette of Windows.
ref_ptr<Palette> Palette::Create(int invertAlpha, HPALETTE palette)
{
    PALETTEENTRY entries[256];
    GetPaletteEntries(palette, 0, 256, entries);
    ref_ptr<Palette> colours(new Palette(invertAlpha));
    for (int i = 0; i < 256; i++) {
        const PALETTEENTRY &entry = entries[i];
        colours.pointer->setColour(i, rgb(entry.peRed, entry.peGreen, entry.peBlue));
    }
    return colours;
}

// 0x461290
// The colours of a table of 256 RGBQUADs.
ref_ptr<Palette> Palette::Create(int invertAlpha, const RGBQUAD *colours)
{
    ref_ptr<Palette> palette(new Palette(invertAlpha));
    for (int i = 0; i < 256; i++)
        palette.pointer->setColour(i, rgb(colours[i].rgbRed, colours[i].rgbGreen, colours[i].rgbBlue));
    return palette;
}
