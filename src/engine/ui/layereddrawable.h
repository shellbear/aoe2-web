// layereddrawable.h: drawables drawn one over the other
// (ui::LayeredDrawable, by RTTI). The lists of the drop-down lists
// StyledPanel makes have a background of the screen's under a colour.
//
// Original path: not known; engine/ui/layereddrawable.h is provisional
// (layereddrawable.cpp says where its file lies).

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/ui/drawable.h"

namespace ui {

// vtable 0x9b3788; 0x14 bytes. Its deleting destructor is the compiler's
// (0x49f540).
class LayeredDrawable : public Drawable {
public:
    // The drawables, the first drawn first.
    LayeredDrawable(std::vector<ref_ptr<Drawable> > drawables);         // 0x49f4b0
    // Adds a drawable, drawn over the others.
    void AddDrawable(Drawable *drawable);                               // 0x49f5b0
    // Each drawable in the area, in order.
    void Draw(DrawContext *context, const Rect &area) override;         // slot 2, 0x49f640

    std::vector<ref_ptr<Drawable> > m_drawables;    // +0x8
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(LayeredDrawable, m_drawables) == 0x8, "");
static_assert(sizeof(LayeredDrawable) == 0x14, "");
#endif

} // namespace ui
