// solidcolordrawable.h: a drawable of one colour (ui::SolidColorDrawable, by
// RTTI): its area filled with the colour. The buttons, the lists and the
// scroll bars StyledPanel makes have such backgrounds.
//
// Original path: not known; engine/ui/solidcolordrawable.h is provisional
// (solidcolordrawable.cpp says where its file lies).

#pragma once

#include <stddef.h>

#include "engine/reflect/pending.h"
#include "engine/ui/drawable.h"

namespace ui {

// vtable 0x9b3820; 0x10 bytes. Its deleting destructor is the compiler's
// (0x4a03d0).
class SolidColorDrawable : public Drawable {
public:
    SolidColorDrawable(const Color &color);                             // 0x4a0350
    void Draw(DrawContext *context, const Rect &area) override;         // slot 2, 0x4a0430

    Color m_color;          // +0x8
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(SolidColorDrawable, m_color) == 0x8, "");
static_assert(sizeof(SolidColorDrawable) == 0x10, "");
#endif

} // namespace ui
