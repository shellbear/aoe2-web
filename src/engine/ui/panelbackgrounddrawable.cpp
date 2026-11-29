// panelbackgrounddrawable.cpp: the background of a panel as a drawable
// (panelbackgrounddrawable.h).
//
// Original path: not known; engine/ui/panelbackgrounddrawable.cpp is
// provisional. Among the drawables' files of engine/ui, which lie in the
// order of their classes' names, it runs from 0x49fb20 to 0x49fcf0:
// NullImageDrawable's file lies in front (its GetSize, 0x49fb00),
// ProgressBarDrawable's behind (its Draw, 0x49fcf0). Its functions lie in
// the order of their decorated names: the constructor and Draw. The
// deleting destructor is the compiler's, folded with others (0x467d50).

#include "engine/ui/panelbackgrounddrawable.h"

#include "engine/ui/drawcontext.h"
#include "engine/ui/panel.h"

// 0x49fb20
ui::PanelBackgroundDrawable::PanelBackgroundDrawable(Panel *panel) : m_panel(panel)
{
}

// 0x49fb90
void ui::PanelBackgroundDrawable::Draw(DrawContext *context, const Rect &area)
{
    DrawStateSaver saved(context);
    context->SetClip(area);
    m_panel->draw_background(*context);
}
