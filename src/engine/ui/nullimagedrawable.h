// nullimagedrawable.h: the image of a picture that could not be made: a
// grey square with the text of the failure (ui::NullImageDrawable, by
// RTTI). The image factories' manager makes one when no factory could make
// an image (engine/ui/imagefactory.cpp).
//
// Original path: not known; engine/ui/nullimagedrawable.h is provisional
// (nullimagedrawable.cpp says where its file lies).

#pragma once

#include <stddef.h>

#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "engine/ui/drawable.h"

namespace ui {

// vtable 0x9b37cc; 0x14 bytes. Its destructors are the compiler's (the
// deleting one 0x49f9a0).
class NullImageDrawable : public ImageDrawable {
public:
    NullImageDrawable(String text);                                     // 0x49f8f0
    // The area filled with the colour at 0xada550, the text written in it.
    void Draw(DrawContext *context, const Rect &area) override;         // slot 2, 0x49fa10
    void SetPlacement(const ImagePlacement &placement) override;        // slot 3, 0x43a3d0 (folded)
    // 50 by 50.
    Position GetSize() const override;                                  // slot 4, 0x49fb00

    String m_text;          // +0x8
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(NullImageDrawable, m_text) == 0x8, "");
static_assert(sizeof(NullImageDrawable) == 0x14, "");
#endif

} // namespace ui
