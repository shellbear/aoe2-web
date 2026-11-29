// drawable.h: what the interface draws: a picture, a text, a colour, a
// layout of other drawables. Panels hold them as shared objects.
//
// Original path: not known; engine/ui/drawable.h is provisional. The class
// names are from RTTI: ui::Drawable (a RefCounted, with one pure virtual
// function after the destructor) and ui::ImageDrawable (a Drawable with two
// more), which ui::ImageFileDrawable (imagefiledrawable.h),
// ui::NullImageDrawable and ui::ShapeImageDrawable derive from. The other
// drawables (LayeredDrawable, AbsolutePositionDrawable, NullDrawable,
// PanelBackgroundDrawable, SolidColorDrawable, TextDrawable) have their own
// files, from 0x49f300 on, not reconstructed yet. The function names are
// ours.

#pragma once

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"

namespace ui {

// The drawing context a drawable draws in (engine/ui/drawcontext.h).
class DrawContext;

// Every drawable's virtual table starts like this one (0x9b13e0). The
// destructors are defaulted: the destructors of the drawables store only
// RefCounted's virtual table after their own (0x4757e0), while their
// constructors keep each base's exception state (0x475730, 0x49f8f0).
// Drawable's deleting destructor is folded with RefCounted's (0x433110).
class Drawable : public RefCounted {
public:
    virtual ~Drawable() = default;                                      // slot 1
    // Draws the drawable in an area of the context.
    virtual void Draw(DrawContext *context, const Rect &area) = 0;      // slot 2
};

// How an image is placed in the area it is drawn in, 12 bytes: how it is
// scaled (0 at its own size, 1 fitted with its proportions kept, 3
// stretched; 0x498550) and two alignments (alignment.h's, 1 centred), which
// Draw passes on in the order +0x8, +0x4.
struct ImagePlacement {
    int m_scaling;            // +0x0, the scaling
    int m_verticalAlignment;            // +0x4
    int m_horizontalAlignment;            // +0x8
};

// A drawable that is a picture of a size (vtable 0x9b13f0; the deleting
// destructor 0x475850 lies in engine/ui/imagefiledrawable.cpp, the first file
// that needed the virtual table).
class ImageDrawable : public Drawable {
public:
    virtual ~ImageDrawable() = default;                                 // slot 1
    // Sets how the image is placed in the area it is drawn in.
    virtual void SetPlacement(const ImagePlacement &placement) = 0;     // slot 3
    // The size of the picture in pixels: its width (+0x0) and height (+0x4).
    virtual Position GetSize() const = 0;                               // slot 4
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(ImagePlacement) == 0xc, "");
static_assert(sizeof(Drawable) == 0x8, "");
static_assert(sizeof(ImageDrawable) == 0x8, "");
#endif

} // namespace ui
