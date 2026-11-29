// scopedpalette.h: a palette set on the draw system for as long as an object
// lives (ScopedPalette).
//
// Original path and names: not known; engine/render/scopedpalette.h and the
// class name are provisional. Its two functions make a file of their own
// between the mouse's (0x456210 to 0x456690) and the shapes'
// (engine/render/shape.cpp, from 0x4567d0): as a constructor and a
// destructor they cannot follow the mouse's methods in one file, nor precede
// the shapes' instances of templates.

#pragma once

#include "engine/core/refcounted.h"
#include "engine/render/drawsystem.h"

// Sets a draw system's palette for as long as it lives, then gives the draw
// system back the palette it had (12 bytes).
class ScopedPalette {
public:
    ScopedPalette(TDrawSystem *drawSystem, ref_ptr<Palette> palette);   // 0x4566a0
    ~ScopedPalette();                                                   // 0x456740

    TDrawSystem *m_drawSystem;      // +0x0
    ref_ptr<Palette> m_palette;     // +0x4
    ref_ptr<Palette> m_previous;    // +0x8, the draw system's palette before
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(ScopedPalette) == 0xc, "");
#endif
