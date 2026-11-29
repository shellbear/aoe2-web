// cliprect.h: a draw area's clipping changed for a scope (ClipRect): the
// area is clipped to a rectangle for as long as the object lives, and gets
// its clipping back after.
//
// Original path and names: not known; engine/render/cliprect.cpp and every
// name here are ours. The file lies between RegistryOptions' and the
// cursors' (engine/render/cursor.cpp), which fits a name in front of
// "cursor" if the files are in the order of their names.

#pragma once

#include <stddef.h>

#include "engine/reflect/pending.h"

class TDrawArea;

// (0x14 bytes, a class /sdl zeroes before its constructor.)
class ClipRect {
public:
    // Keeps the area's clipping and clips it to the rectangle (x, y, width,
    // height).
    ClipRect(TDrawArea *area, const ui::Rect &clip);   // 0x44d010
    // Gives the area its clipping back.
    ~ClipRect();                                        // 0x44d050

    TDrawArea *m_area;          // +0x0
    ui::Rect m_previous;        // +0x4, x, y, width and height
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ClipRect, m_previous) == 0x4, "");
static_assert(sizeof(ClipRect) == 0x14, "");
#endif
