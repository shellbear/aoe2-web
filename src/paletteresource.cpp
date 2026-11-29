// paletteresource.cpp: the palettes of the game's data (PaletteResource,
// paletteresource.h).
//
// Original path: not known; paletteresource.cpp is provisional. The unit
// runs from 0x760860 to 0x761010, among the files directly under Source:
// launchlevel.cpp's functions end in front of it (0x760420 is its last), and
// the next unit, from 0x761010, is not the palettes'. The compiler emits a
// file's functions in the order of their decorated names: the constructor,
// the destructor and the deleting one, the members of the tree's template
// that only this tree has (Find, Insert, InsertHelp; the others are the same
// bytes as other trees' and the linker kept those), then the class's static
// members, whose names (ours) sort behind them in that order. Its data is
// the tree of the palettes (0xaf530c), made by the static initialiser 480
// (0x424c70), which registers its destructor (0x9ab320, a jump to the
// trees' common one, 0x467e70).
//
// Not written here: the deleting destructor (0x7609d0), which the compiler
// makes.
//
// Known differences (tools/compare.py), all in code the compiler decides:
//   - Find and InsertHelp: the executable expands the comparison of
//     resource names (compareResourceNames) in their loops and calls its
//     out-of-line copy (0x44dc50) only outside them, which the order's
//     InLoop type now says (engine/core/intrusivetree.h: 0.997
//     and 0.918, InsertHelp's frame left);
//   - Load (same 0.93): the executable keeps one more exception state and
//     another bit for its temporaries; the calls, the stores and the order
//     are the same.

#include "paletteresource.h"

#include "dib.h"

#include <windows.h>

#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/render/palette.h"
#include "engine/resource/resourcename.h"

// Defined here.

// 0x424c70 (static initialiser 480)
// Every palette read, by its resource's name (0xaf530c).
static IntrusiveTree<PaletteResource, &PaletteResource::m_link, PaletteResourceOrder> s_paletteResources;

// 0x760860
PaletteResource::PaletteResource(const ResourceName &name, const ref_ptr<Palette> &palette)
    : m_palette(palette), m_name(name)
{
    s_paletteResources.Insert(this);
}

// 0x760930, 0x7609d0 (deleting)
PaletteResource::~PaletteResource()
{
    s_paletteResources.Remove(this);
}

// 0x760a00
template
PaletteResource *IntrusiveTree<PaletteResource, &PaletteResource::m_link, PaletteResourceOrder>::Find<ResourceName>(
    const ResourceName &key);

// 0x760b80
template
void IntrusiveTree<PaletteResource, &PaletteResource::m_link, PaletteResourceOrder>::Insert(PaletteResource *element);

// 0x760c70
// InsertHelp: its descent's comparison expanded, the one after the loop
// called (the order's InLoop, intrusivetree.h: 0.918).
// The executable reads the new element's place and number once before the
// loop, where this build reads them in it (the same calls of FromLink).
template
void IntrusiveTree<PaletteResource, &PaletteResource::m_link, PaletteResourceOrder>::InsertHelp(IntrusiveTreeLink *z);

// 0x760d70
ref_ptr<PaletteResource> PaletteResource::Load(const ResourceName &name)
{
    ref_ptr<PaletteResource> resource = s_paletteResources.Find(name);
    if (resource.pointer != NULL)
        return resource;
    resource = Read(name);
    return resource;
}

// 0x760e70
ref_ptr<PaletteResource> PaletteResource::Read(const ResourceName &name)
{
    HPALETTE handle = LoadPaletteFile(name.m_filePath.m_fileName.cString(), name.m_filePath.m_storagePoint,
                                      name.m_resourceId, 0);
    if (handle == NULL)
        return NULL;
    ref_ptr<Palette> palette = Palette::Create(1, handle);
    DeleteObject(handle);
    // Every colour opaque.
    Palette *colours = palette.pointer;
    unsigned int alpha = colours->m_invertAlpha != 1 ? 0xff000000 : 0;
    for (int i = 0; i < 256; i++)
        colours->m_colours.entries[i] = colours->m_colours.entries[i] & 0xffffff | alpha;
    palette.pointer->m_colours.entries[0] = palette.pointer->opaqueColour(DAT_00adaa04);
    palette.pointer->m_colours.entries[255] = palette.pointer->opaqueColour(g_rgbWhite);
    return new PaletteResource(name, palette);
}
