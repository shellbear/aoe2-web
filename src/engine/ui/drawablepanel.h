// drawablepanel.h: a panel that shows a drawable (DrawablePanel, by RTTI):
// a picture of the interface, such as the main menu's banners of the
// expansions.
//
// Original path: not known; engine/ui/drawablepanel.h is provisional, after
// the class. Its functions lie in their own file, engine/ui/drawablepanel.cpp
// (0x47a5d0 to 0x47a820), between DialogPanel's file and DropDownPanel's.

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/ui/drawable.h"
#include "engine/ui/panel.h"

class DrawablePanel : public Panel {
public:
    // A panel at a fixed rectangle in its parent, showing the drawable (null
    // for none). The destructor is the compiler's.
    DrawablePanel(Panel *parent, const ui::Rect &rect, ref_ptr<ui::Drawable> drawable);   // 0x47a5d0

    // Draws the drawable over the panel's rectangle.
    void draw() override;                                                       // slot 15, 0x47a760

    ref_ptr<ui::Drawable> m_drawable;   // +0x130
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(DrawablePanel, m_drawable) == 0x130, "");
static_assert(sizeof(DrawablePanel) == 0x134, "");
#endif
