// shapeimagedrawable.h: a drawable of a frame of a shape of the game's
// graphics, which the buttons draw their pictures with.
//
// Original path: not known (provisional, after the class). The class name is
// from RTTI: ui::ShapeImageDrawable, an ImageDrawable (engine/ui/drawable.h)
// of 0x1c bytes. Its functions lie from 0x49ff80 on, among the files of the
// other drawables (shapeimagedrawable.cpp); its destructor is inline
// (buttonpanel.cpp keeps a copy, 0x4780d0).

#pragma once

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/render/shape.h"
#include "engine/ui/drawable.h"

namespace ui {

class ShapeImageDrawable : public ImageDrawable {
public:
    ShapeImageDrawable(ref_ptr<TShape> shape, int frame, const ImagePlacement &placement);  // 0x49ff80
    void Draw(DrawContext *context, const Rect &area) override;                                // 0x4a00c0
    void SetPlacement(const ImagePlacement &placement) override;                               // 0x4a0330
    Position GetSize() const override;                                                         // 0x4a02d0

    ref_ptr<TShape> m_shape;            // +0x8
    int m_frame;                        // +0xc
    ImagePlacement m_placement;         // +0x10
};

} // namespace ui
