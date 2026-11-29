// solidcolordrawable.cpp: a drawable of one colour (solidcolordrawable.h).
//
// Original path: not known; engine/ui/solidcolordrawable.cpp is provisional.
// Among the drawables' files of engine/ui, which lie in the order of their
// classes' names, it runs from 0x4a0350 to 0x4a0450: ShapeImageDrawable's
// file lies in front (its SetPlacement, 0x4a0330), TextDrawable's begins
// behind it (its constructor, 0x4a0450). Its functions lie in the order of
// their decorated names: the constructor, the deleting destructor (0x4a03d0,
// the compiler's) and Draw.

#include "engine/ui/solidcolordrawable.h"

#include "engine/ui/drawcontext.h"
#include "keptoutofline.h"

// 0x4a0350
ui::SolidColorDrawable::SolidColorDrawable(const Color &color) : m_color(color)
{
}

// 0x4a03d0 (deleting)
// The compiler's destructor (the linker folded other classes' deleting
// destructors of the same code into it).
KEPT_OUT_OF_LINE_CALLED(ui::SolidColorDrawable::~SolidColorDrawable);

// 0x4a0430
void ui::SolidColorDrawable::Draw(DrawContext *context, const Rect &area)
{
    context->DrawFilledRect(area, m_color);
}
