// shapeimagedrawable.cpp: a drawable of a frame of a shape
// (shapeimagedrawable.h).
//
// Original path: not known (provisional, after the class). The unit runs
// from 0x49ff80 to 0x4a0350, among the drawables' files of engine/ui, which
// lie in the order of their classes' names: RectBorder's file ends in front
// of it (0x49ff60), SolidColorDrawable's begins behind it (0x4a0350). Its
// functions lie in the order of their decorated names: the constructor, the
// deleting destructor (0x4a0040, the compiler's), Draw, GetSize and
// SetPlacement.
//
// Draw (same 0.82) is the executable's code but for the stack slots of its
// locals (the frame is 0x1c bytes larger here).

#include "engine/ui/shapeimagedrawable.h"

#include <windows.h>

#include "engine/render/shape.h"
#include "engine/ui/alignment.h"
#include "engine/ui/drawcontext.h"
#include "keptoutofline.h"

// 0x49ff80
ui::ShapeImageDrawable::ShapeImageDrawable(ref_ptr<TShape> shape, int frame, const ImagePlacement &placement)
    : m_shape(shape), m_frame(frame), m_placement(placement)
{
}

// 0x4a0040 (deleting)
// The compiler's destructor, expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(ui::ShapeImageDrawable::~ShapeImageDrawable);

// 0x4a00c0
// The frame is placed in the area and drawn at its place, clipped to the
// context's clip less its last column and line; the context's state is put
// back after.
void ui::ShapeImageDrawable::Draw(DrawContext *context, const Rect &area)
{
    // TODO(decomp): TShape::GetSize returns a POINT (engine/render/shape.h)
    // that the executable hands to fitImage as the Position it is in
    // layout: GetSize may return a ui::Position.
    POINT size = m_shape.pointer->GetSize(m_frame);
    Rect placed = Alignment::fitImage(reinterpret_cast<const Position &>(size), area, m_placement.m_scaling,
                                      (Alignment::Horizontal)m_placement.m_horizontalAlignment,
                                      (Alignment::Vertical)m_placement.m_verticalAlignment);
    DrawStateSaver saved(context);
    Rect clip = context->GetClip();
    clip.width--;
    clip.height--;
    context->SetClip(clip);
    ShapeDrawOptions options;
    m_shape.pointer->shape_draw(context->GetDrawArea(), placed.x, placed.y, m_frame, NULL, &options);
}

// 0x4a02d0
// The size of the shape's bounds, whatever the frame.
ui::Position ui::ShapeImageDrawable::GetSize() const
{
    int width = 0;
    int height = 0;
    m_shape.pointer->shape_bounds(m_frame, &width, &height);
    Position size;
    size.x = width;
    size.y = height;
    return size;
}

// 0x4a0330
void ui::ShapeImageDrawable::SetPlacement(const ImagePlacement &placement)
{
    m_placement = placement;
}
