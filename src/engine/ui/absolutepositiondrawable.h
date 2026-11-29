// absolutepositiondrawable.h: a drawable drawn at an offset of the area it
// is given (ui::AbsolutePositionDrawable, by RTTI; 0x1c bytes, its deleting
// destructor 0x49f770 the compiler's): the lines of the campaign menu's list
// place their texts and icons so.
//
// Original path: not known; engine/ui/absolutepositiondrawable.h is
// provisional. Its file lies behind LayeredDrawable's (engine/ui/
// layereddrawable.cpp) and in front of NullBorder's.

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/ui/drawable.h"

namespace ui {

class AbsolutePositionDrawable : public Drawable {
public:
    AbsolutePositionDrawable(const ref_ptr<Drawable> &drawable, const Rect &rect); // 0x49f6d0
    void Draw(DrawContext *context, const Rect &area) override;         // slot 2, 0x49f7f0

    ref_ptr<Drawable> m_drawable;   // +0x8
    Rect m_rect;                    // +0xc, added to the area
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(AbsolutePositionDrawable, m_drawable) == 0x8, "");
static_assert(offsetof(AbsolutePositionDrawable, m_rect) == 0xc, "");
static_assert(sizeof(AbsolutePositionDrawable) == 0x1c, "");
#endif

} // namespace ui
