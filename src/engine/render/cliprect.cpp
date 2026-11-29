// cliprect.cpp: a draw area's clipping changed for a scope (cliprect.h).
//
// Original path: not known (provisional). The unit runs from 0x44d010 to
// 0x44d090: the constructor and the destructor, after RegistryOptions'
// functions (the last, 0x44cfc0, sets an option) and in front of Cursor's
// constructor, which starts the order of names over. Only the interface's
// panels use it (0x4846bc). Everything in the unit is written here.

#include "engine/render/cliprect.h"

#include "engine/render/drawarea.h"

// 0x44d010
ClipRect::ClipRect(TDrawArea *area, const ui::Rect &clip)
    : m_area(area), m_previous(area->m_clipLeft, area->m_clipTop, area->m_clipRight - area->m_clipLeft,
                               area->m_clipBottom - area->m_clipTop)
{
    m_area->SetClipRect(&clip);
}

// 0x44d050
ClipRect::~ClipRect()
{
    m_area->SetClipRect(&m_previous);
}
