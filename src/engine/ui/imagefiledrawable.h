// imagefiledrawable.h: the pictures of the interface that come from image
// files, and the factory that makes them. A file is read once: its pixels
// are kept, by the file's name, for as long as a drawable shows them.
//
// Original path: not known; engine/ui/imagefiledrawable.h is provisional.
// The class names are from RTTI (ui::ImageFileDrawable, ui::ImageFileData,
// ui::ImageFileDrawableLoader); the member names are ours. Partly
// reconstructed (imagefiledrawable.cpp says what is left).

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/ui/drawable.h"
#include "engine/ui/imagefactory.h"

namespace ui {

// The pixels of an image file (imagefiledrawable.cpp).
class ImageFileData;

// The picture of an image file, placed in the area it is drawn in (vtable
// 0x9b1408). A class with a pointer member: /sdl zeroes a new one before its
// constructor.
class ImageFileDrawable : public ImageDrawable {
public:
    ImageFileDrawable(ImageFileData *data, const ImagePlacement &placement);  // 0x475730
    // Slot 1, the deleting destructor, is 0x475940.
    virtual ~ImageFileDrawable();                                           // 0x4757e0

    // Draws the picture's pixels, placed in the area, into the area's
    // locked pixels (32-bit).
    void Draw(DrawContext *context, const Rect &area) override;             // slot 2, 0x475970
    void SetPlacement(const ImagePlacement &placement) override;            // slot 3, 0x476e80
    Position GetSize() const override;                                      // slot 4, 0x4761e0

    ref_ptr<ImageFileData> m_data;      // +0x8
    ImagePlacement m_placement;         // +0xc
};

// The factory of pictures from image files: the image's name is the path of
// its file (vtable 0x9b29ec; its deleting destructor is folded with
// ImageDrawable's, 0x475850). ui::System makes the one there is.
class ImageFileDrawableLoader : public ImageFactory {
public:
    Result MakeImage(const char *name, ref_ptr<Drawable> &image) override;  // slot 2, 0x476cb0
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ImageFileDrawable, m_data) == 0x8, "");
static_assert(offsetof(ImageFileDrawable, m_placement) == 0xc, "");
static_assert(sizeof(ImageFileDrawable) == 0x18, "");
static_assert(sizeof(ImageFileDrawableLoader) == 0x8, "");
#endif

} // namespace ui
