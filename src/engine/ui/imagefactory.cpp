// imagefactory.cpp: the manager of the image factories (imagefactory.h).
//
// Original path: not known (provisional). The unit runs from 0x49ece0 to
// 0x49f300: six functions in the order of their decorated names, which the
// names here are chosen to fit: the constructor, the destructor, then Create,
// CreateImage, Destroy and GetImage. In front of it engine/ui/font.cpp ends
// with a method (0x49eca0), after which a constructor cannot follow in one
// file. Behind it, 0x49f300 is std::vector<ref_ptr<...> >::_Emplace_reallocate
// for a moved ref_ptr, which only 0x49f5b0 calls: the instance of a template
// (`??$`) that opens the next file, ui::LayeredDrawable's (constructor
// 0x49f4b0). Its global is the manager (0xada9f4).
//
// One difference from the executable is understood: CreateImage returns its
// failure through Result's copy constructor, which the executable expands in
// place (it is inline in the original's header, as in the Definitive
// Edition's) and engine/result.cpp defines out of line, where the executable
// calls it in Main. Here it is called: same 0.83, and 0.997 with the copy
// constructor inline in result.h (tried apart), the rest being the numbering
// of the exception states.

#include "engine/ui/imagefactory.h"

#include <stddef.h>

#include <string>
#include <vector>

#include "engine/core/errors.h"
#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "engine/ui/drawable.h"
#include "engine/ui/nullimagedrawable.h"

// Defined here.

ui::ImageFactoryManager *ui::g_imageFactoryManager;

// 0x49ece0
ui::ImageFactoryManager::ImageFactoryManager()
{
    g_imageFactoryManager = this;
}

// 0x49ed40
ui::ImageFactoryManager::~ImageFactoryManager()
{
    g_imageFactoryManager = NULL;
}

// 0x49eda0
void ui::ImageFactoryManager::Create()
{
    new ImageFactoryManager();
}

// 0x49ee10
Result ui::ImageFactoryManager::CreateImage(const char *name, ref_ptr<Drawable> &image)
{
    // TODO(decomp): a counted pointer the function never uses: the
    // executable makes it empty first and keeps it in its exception states
    // to the end, so the source had one. Its type is not known.
    ref_ptr<Drawable> unused;
    for (ref_ptr<ImageFactory> factory : m_factories) {
        Result result = factory.pointer->MakeImage(name, image);
        if (result)
            return Result();
    }
    Result failure(0, "", 0, "Failed to load image '%s'", name);
    image = new NullImageDrawable(failure.description().c_str());
    return failure;
}

// 0x49f1d0
void ui::ImageFactoryManager::Destroy()
{
    delete g_imageFactoryManager;
}

// 0x49f1f0
ref_ptr<ui::Drawable> ui::ImageFactoryManager::GetImage(const char *name)
{
    ref_ptr<Drawable> image;
    FatalOnFailure(CreateImage(name, image));
    return image;
}
