// drawablepanel.cpp: a panel that shows a drawable (drawablepanel.h).
//
// Original path: not known (provisional, after the class). The unit runs from
// 0x47a5d0 to 0x47a820: DialogPanel's file lies in front, DropDownPanel's
// begins with the instance of std::function's copy constructor it is the
// first to need (0x47a820). In the order of their decorated names: the
// constructor, the deleting destructor (0x47a6e0, compiler-written, claimed)
// and draw.

#include "engine/ui/drawablepanel.h"

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/ui/drawable.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/panel.h"
#include "engine/ui/panelposition.h"
#include "keptoutofline.h"

// 0x47a5d0
DrawablePanel::DrawablePanel(Panel *parent, const ui::Rect &rect, ref_ptr<ui::Drawable> drawable)
    : Panel(parent, PanelPosition(rect)), m_drawable(drawable)
{
}

// 0x47a6e0 (deleting)
// The compiler's destructor (implicit), expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(DrawablePanel::~DrawablePanel);

// 0x47a760
void DrawablePanel::draw()
{
    ui::DrawContext context(m_renderArea);
    if (m_drawable.pointer != NULL)
        m_drawable.pointer->Draw(&context, get_rect());
}
