// imagefactory.h: the makers of the interface's images. A factory makes the
// drawable of an image's name, or fails; the manager asks each of its
// factories in turn. ui::System (system.h) creates the manager and gives it
// the one factory there is, the loader of image files
// (ImageFileDrawableLoader, imagefiledrawable.h).
//
// Original path: not known; engine/ui/imagefactory.h is provisional. The name
// ui::ImageFactory is from RTTI; the manager has no virtual table and its
// name, like every member name here, is ours.

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "engine/ui/drawable.h"

namespace ui {

// What makes the images of the interface from their names (vtable
// 0x9b29dc). The destructor's out-of-line copy is RefCounted's (0x433110).
class ImageFactory : public RefCounted {
public:
    virtual ~ImageFactory() {}                                                  // slot 1
    // Makes the drawable of an image: sets `image` and succeeds, or fails
    // and leaves it as it is.
    virtual Result MakeImage(const char *name, ref_ptr<Drawable> &image) = 0;   // slot 2
};

class ImageFactoryManager;
// The manager (0xada9f4): its constructor sets it, its destructor clears it.
extern ImageFactoryManager *g_imageFactoryManager;

// A class with a pointer member: /sdl zeroes the new one before its
// constructor (0x49eda0).
class ImageFactoryManager {
public:
    ImageFactoryManager();                      // 0x49ece0
    ~ImageFactoryManager();                     // 0x49ed40

    // Creates the manager, without factories (ui::System adds them).
    static void Create();                       // 0x49eda0
    // The drawable of an image, from the first factory that makes it. When
    // none does, `image` becomes a NullImageDrawable that shows the failure,
    // and the failure is returned.
    Result CreateImage(const char *name, ref_ptr<Drawable> &image);   // 0x49ee10
    // Deletes the manager, when there is one.
    static void Destroy();                      // 0x49f1d0
    // The drawable of an image; ends the program with the failure's
    // description when no factory makes it.
    ref_ptr<Drawable> GetImage(const char *name);   // 0x49f1f0

    std::vector<ref_ptr<ImageFactory> > m_factories;    // +0x0, asked in order
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(ImageFactoryManager) == 0xc, "");
#endif

} // namespace ui
