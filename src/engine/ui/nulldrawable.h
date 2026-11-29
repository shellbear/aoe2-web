// nulldrawable.h: the drawable that draws nothing (ui::NullDrawable, by
// RTTI), and its one object: the background of a panel that has none, and
// what a look holds until it is given another background.
//
// Original path: not known; engine/ui/nulldrawable.h is provisional
// (nulldrawable.cpp says where its file lies).

#pragma once

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/ui/drawable.h"

namespace ui {

// Nothing drawn (vtable 0x9b37bc). Its destructor is declared: the
// deleting one calls it out of line.
class NullDrawable : public Drawable {
public:
    ~NullDrawable() override;                                       // 0x49f8a0 (0x49f870 deleting)
    void Draw(DrawContext *context, const Rect &area) override;     // slot 2, 0x43c7b0 (folded)
};

// The one there is (0xada9fc).
extern ref_ptr<Drawable> g_nullDrawable;

} // namespace ui
