// nullborder.h: the border that draws nothing (ui::NullBorder, by RTTI), and
// its one object, which a look holds until it is given another border.
//
// Original path: not known; engine/ui/nullborder.h is provisional (the
// drawables' files lie in the order of their classes' names: nullborder.cpp
// says where).

#pragma once

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/ui/border.h"

namespace ui {

// No width on any side, nothing drawn (vtable 0x9b37a8; its deleting
// destructor is the compiler's, folded with ImageDrawable's, 0x475850).
class NullBorder : public Border {
public:
    void Draw(DrawContext *context, const Rect &area) override;     // slot 2, 0x43c7b0 (folded)
    Rect GetInsets() override;                                      // slot 3, 0x49f840
};

// The one there is (0xada9f8).
extern ref_ptr<Border> g_nullBorder;

} // namespace ui
