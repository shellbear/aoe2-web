// panelbackgrounddrawable.h: the background of a panel as a drawable
// (ui::PanelBackgroundDrawable, by RTTI): what the panel draws as its
// background, drawn in another area. The lists of the drop-down lists
// StyledPanel makes show the background of the screen behind them.
//
// Original path: not known; engine/ui/panelbackgrounddrawable.h is
// provisional (panelbackgrounddrawable.cpp says where its file lies).

#pragma once

#include <stddef.h>

#include "engine/reflect/pending.h"
#include "engine/ui/drawable.h"

class Panel;

namespace ui {

// vtable 0x9b37e4; 0xc bytes. Its deleting destructor is the compiler's,
// folded with others (0x467d50).
class PanelBackgroundDrawable : public Drawable {
public:
    PanelBackgroundDrawable(Panel *panel);                              // 0x49fb20
    // The panel's background (Panel::draw_background) clipped to the area;
    // the context's state is put back after.
    void Draw(DrawContext *context, const Rect &area) override;         // slot 2, 0x49fb90

    Panel *m_panel;         // +0x8
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(PanelBackgroundDrawable, m_panel) == 0x8, "");
static_assert(sizeof(PanelBackgroundDrawable) == 0xc, "");
#endif

} // namespace ui
