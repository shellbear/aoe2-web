// rectborder.h: a border drawn as a rectangle of one colour (ui::RectBorder,
// by RTTI), as wide on every side. A disabled button has one (buttonlook.cpp),
// and a drop-down list StyledPanel makes while it is disabled.
//
// Original path: not known; engine/ui/rectborder.h is provisional
// (rectborder.cpp says where its file lies).

#pragma once

#include <stddef.h>

#include "engine/reflect/pending.h"
#include "engine/ui/border.h"

namespace ui {

// vtable 0x9b37f4; 0x14 bytes. Its deleting destructor is the compiler's,
// folded with others (0x4330b0).
class RectBorder : public Border {
public:
    RectBorder(const Color &color, int width);                          // 0x49fec0
    void Draw(DrawContext *context, const Rect &area) override;         // slot 2, 0x49ff40
    // The width on every side.
    Rect GetInsets() override;                                          // slot 3, 0x49ff60

    Color m_color;                      // +0x8
    int m_width;                        // +0x10
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RectBorder, m_color) == 0x8, "");
static_assert(offsetof(RectBorder, m_width) == 0x10, "");
static_assert(sizeof(RectBorder) == 0x14, "");
#endif

} // namespace ui
