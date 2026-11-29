// absolutepositiondrawable.cpp: a drawable drawn at an offset of its area
// (absolutepositiondrawable.h).
//
// Original path: not known (provisional, as the header's).

#include "engine/ui/absolutepositiondrawable.h"
#include "keptoutofline.h"

// 0x49f6d0
ui::AbsolutePositionDrawable::AbsolutePositionDrawable(const ref_ptr<Drawable> &drawable, const Rect &rect)
    : m_drawable(drawable), m_rect(rect)
{
}

// 0x49f770 (deleting)
// The compiler's destructor, expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(ui::AbsolutePositionDrawable::~AbsolutePositionDrawable);

// 0x49f7f0
void ui::AbsolutePositionDrawable::Draw(DrawContext *context, const Rect &area)
{
    m_drawable.pointer->Draw(context, Rect(m_rect.x + area.x, area.y + m_rect.y, area.width + m_rect.width,
                                           area.height + m_rect.height));
}
