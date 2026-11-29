// scopedpalette.cpp: ScopedPalette (scopedpalette.h), the whole file:
// 0x4566a0 to 0x4567d0.
//
// Original path: not known (provisional); scopedpalette.h says why the two
// functions are a file of their own.

#include "engine/render/scopedpalette.h"

#include "engine/render/drawsystem.h"

// 0x4566a0
ScopedPalette::ScopedPalette(TDrawSystem *drawSystem, ref_ptr<Palette> palette)
    : m_drawSystem(drawSystem), m_palette(static_cast<ref_ptr<Palette> &&>(palette)),
      m_previous(drawSystem->m_palette)
{
    m_drawSystem->SetPalette(m_palette);
}

// 0x456740
ScopedPalette::~ScopedPalette()
{
    m_drawSystem->SetPalette(m_previous);
}
