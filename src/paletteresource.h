// paletteresource.h: the palettes of the game's data (PaletteResource): a
// palette file of the resources read once into the game's colours
// (engine/render/palette.h) and kept, by the name of its resource, for as
// long as somebody holds it.
//
// Original path: not known; paletteresource.cpp is provisional (the unit lies
// among the files directly under Source, paletteresource.cpp says where;
// the Definitive Edition's placeholder for the same unit is
// Game/Sprites/PaletteResource.cpp). The class name is from RTTI; the names
// of the members and functions are ours.

#pragma once

#include <stddef.h>

#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/render/palette.h"
#include "engine/resource/resourcename.h"

// A palette of the resources (PaletteResource, by RTTI; 0x34 bytes, a class
// /sdl zeroes before its constructor). It is in the tree of palettes from
// its constructor to its destructor, so that a name is read once.
class PaletteResource : public RefCounted {
public:
    // Puts the palette into the tree under its name.
    PaletteResource(const ResourceName &name, const ref_ptr<Palette> &palette);    // 0x760860
    // Takes it out of the tree. Slot 1 is the deleting destructor (0x7609d0).
    ~PaletteResource() override;                                                    // 0x760930

    // The palette of a name: the one in the tree, or else read (Read).
    static ref_ptr<PaletteResource> Load(const ResourceName &name);                // 0x760d70
    // Reads the palette file of a name (a JASC-PAL file: by its number in
    // the resources, or by its file's name). Its colours are opaque, entry 0
    // black and entry 255 white (the defaults of palette.h). Null when the
    // file could not be read.
    static ref_ptr<PaletteResource> Read(const ResourceName &name);                // 0x760e70

    ref_ptr<Palette> m_palette;     // +0x8
    ResourceName m_name;            // +0xc
    IntrusiveTreeLink m_link;       // +0x24, in the tree of palettes
};

// The order of the tree of palettes: by their resource names.
struct PaletteResourceOrder {
    int operator()(const PaletteResource &palette, const PaletteResource &other) const
    {
        return compareResourceNames(palette.m_name, other.m_name);
    }
    int operator()(const PaletteResource &palette, const ResourceName &name) const
    {
        return compareResourceNames(palette.m_name, name);
    }
    // The same, expanded: the order of the tree's loops (intrusivetree.h).
    struct InLoop {
        __forceinline int operator()(const PaletteResource &palette, const PaletteResource &other) const
        {
            return compareResourceNamesExpanded(palette.m_name, other.m_name);
        }
        __forceinline int operator()(const PaletteResource &palette, const ResourceName &name) const
        {
            return compareResourceNamesExpanded(palette.m_name, name);
        }
    };
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(PaletteResource, m_palette) == 0x8, "");
static_assert(offsetof(PaletteResource, m_name) == 0xc, "");
static_assert(offsetof(PaletteResource, m_link) == 0x24, "");
static_assert(sizeof(PaletteResource) == 0x34, "");
#endif
