// border.h: the border drawn around a panel. Abstract: BevelledBorder
// (bevelledborder.h) is the kind there is.
//
// Original path: not known; engine/ui/border.h is provisional. The class name
// is from RTTI (ui::Border, a RefCounted, with two pure virtual functions
// after the destructor). Only what the registration uses is declared: the
// rest of the class is not reconstructed yet.

#pragma once

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"

namespace ui {

// The drawing context of the interface (engine/ui/drawcontext.h).
class DrawContext;

class Border : public RefCounted {
public:
    // Draws the border around an area of the context.
    virtual void Draw(DrawContext *context, const Rect &area) = 0;     // slot 2
    // The widths of the border on each side: left (+0x0), right (+0x4), top
    // (+0x8) and bottom (+0xc).
    virtual Rect GetInsets() = 0;                                       // slot 3
};

} // namespace ui

// Registers the class with the reflection (0x49b090).
void registerBorder();
