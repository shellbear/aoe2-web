// progressbardrawable.h: a bar filled to a fraction of its width
// (ui::ProgressBarDrawable, by RTTI), in a colour, inside insets, with a
// border around it. The age panel of the game screen shows the research of
// an age with one (TRIBE_Action_Make_Tech's slot 24).
//
// Original path: not known; engine/ui/progressbardrawable.h is provisional
// (progressbardrawable.cpp says where its file lies). The member names are
// ours.

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/ui/border.h"
#include "engine/ui/drawable.h"
#include "engine/ui/nullborder.h"
#include "engine/ui/uicolor.h"

namespace ui {

// vtable 0x9b504c; 0x28 bytes. Its deleting destructor is the compiler's
// (0x4c4710, among TRIBE_Action_Make_Tech's functions, the first code that
// made one).
class ProgressBarDrawable : public Drawable {
public:
    // Inline (TRIBE_Action_Make_Tech's slot 24 expands it): empty, red, no
    // insets and the border that draws nothing.
    ProgressBarDrawable()
        : m_fraction(0.0f), m_color(ColorPreset::Get(ColorPreset::Red)), m_insets(0, 0, 0, 0),
          m_border(g_nullBorder.pointer)
    {
    }
    // The area less the insets: filled in the colour from its left for the
    // fraction of its width, and its border drawn around all of it.
    void Draw(DrawContext *context, const Rect &area) override;         // slot 2, 0x49fcf0

    float m_fraction;               // +0x8, 0 to 1
    Color m_color;                  // +0xc
    // +0x14: the insets, as a border's (GetInsets): left, right, top and
    // bottom in that order.
    Rect m_insets;
    ref_ptr<Border> m_border;       // +0x24
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ProgressBarDrawable, m_color) == 0xc, "");
static_assert(offsetof(ProgressBarDrawable, m_insets) == 0x14, "");
static_assert(offsetof(ProgressBarDrawable, m_border) == 0x24, "");
static_assert(sizeof(ProgressBarDrawable) == 0x28, "");
#endif

} // namespace ui
