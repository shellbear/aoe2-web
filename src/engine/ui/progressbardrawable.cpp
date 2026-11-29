// progressbardrawable.cpp: ui::ProgressBarDrawable (progressbardrawable.h).
//
// Original path: not known; engine/ui/progressbardrawable.cpp is
// provisional. Among the drawables' files of engine/ui, which lie in the
// order of their classes' names, it holds only Draw (0x49fcf0), between
// PanelBackgroundDrawable's file and rect.cpp.

#include "engine/ui/progressbardrawable.h"

#include "engine/ui/drawcontext.h"

// 0x49fcf0
void ui::ProgressBarDrawable::Draw(DrawContext *context, const Rect &area)
{
    Rect inner;
    inner.x = area.x + m_insets.x;
    inner.width = area.width - m_insets.y - m_insets.x;
    inner.y = area.y + m_insets.width;
    inner.height = area.height - m_insets.height - m_insets.width;
    Rect filled = inner;
    filled.width = (int)((float)inner.width * m_fraction);
    context->DrawFilledRect(filled, m_color);
    m_border.pointer->Draw(context, inner);
}
