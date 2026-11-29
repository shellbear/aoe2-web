// imagefiledrawable.cpp: the pictures of image files (imagefiledrawable.h):
// the loading of a file and the drawing of its picture.
//
// Original path: not known (provisional). The unit runs from 0x4754e0 to
// 0x476f70. In front of it lies the file of a layout of panels in rows
// (0x475350 to 0x4754b0, which steps to the next cell); from 0x476f70 the
// constructor of ButtonDrawableControlPanel starts the next file. Its
// functions lie in the order of their decorated names: the instances of
// templates first (std::vector<unsigned int>::_Resize, 0x4754e0), then the
// constructors (the vector's copy, 0x475660; ImageFileDrawable's), the
// destructors (the tree's, 0x4757d0, a jump to its RemoveAll;
// ImageFileDrawable's), the deleting destructors (ImageDrawable,
// ImageFileData, ImageFileDrawable), then the methods: Draw, the tree's Find,
// FromLink, GetFirst and GetNext, GetSize, the tree's Insert and InsertHelp,
// LoadImageFile, MakeImage, the tree's Remove and RemoveAll, SetPlacement,
// the tree's ToLink, and last checkDXResult, the only name in lower case. The
// names of the functions written here are ours, chosen to sort there. Its
// static is the tree of the image files, the 152nd static initialiser
// (0x411b80), at 0xada3cc.
//
// The members of the tree of the image files (engine/core/intrusivetree.h)
// that differ from other trees' are named at their addresses at the end; the
// others are folded with engine/core/commandline.cpp's. Not written here, as
// they come from templates or from the compiler:
//   0x4754e0, 0x475660     std::vector<unsigned int>::_Resize (resize()
//                          calls it) and the vector's copy constructor
// The deleting destructors (ImageDrawable's, ImageFileData's and
// ImageFileDrawable's: 0x475850, 0x4758b0, 0x475940) are claimed after the
// destructor's comment.
//
// Draw (same 0.74) is the executable's code, the blending loop vectorised as
// it is there, but for the stack slots of its rectangles and offsets: the
// executable keeps each Max and Min argument in a slot of its own, in
// another order.
//
// LoadImageFile is the same code as the executable's (same 0.97) but for the
// registers and stack slots of the loop that converts the pixels: the
// executable reads each pixel from the texture three times in the loop's
// tail, where this compiles to one read kept on the stack. Read three times
// in the source, the loop is no longer vectorised as the executable's is.

#include "engine/ui/imagefiledrawable.h"

#include <stddef.h>
#include <string.h>

#include <vector>

#include <windows.h>
#include <comdef.h>
#include <d3d9.h>
#include <d3dx9.h>

#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/render/drawarea.h"
#include "engine/render/drawsystem.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "engine/ui/alignment.h"
#include "engine/ui/drawable.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/imagefactory.h"
#include "keptoutofline.h"

// Defined here.

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

namespace ui {

// The pixels of an image file, kept in the tree of the image files by the
// file's name while a drawable holds them (vtable 0x9b1420). Each pixel is
// 0xTTRRGGBB: the transparency (255 less the alpha) and the colour already
// multiplied by the alpha. The constructor and the destructor are inline:
// LoadImageFile expands the first, the deleting destructor (0x4758b0) the
// second.
class ImageFileData : public RefCounted {
public:
    inline ImageFileData(String name, int width, int height, const std::vector<unsigned int> &pixels);
    inline virtual ~ImageFileData();

    int m_width;                        // +0x8
    int m_height;                       // +0xc
    std::vector<unsigned int> m_pixels; // +0x10, row by row
    String m_name;                      // +0x1c, the path of the file
    IntrusiveTreeLink m_link;           // +0x28, in s_imageFiles
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ImageFileData, m_width) == 0x8, "");
static_assert(offsetof(ImageFileData, m_pixels) == 0x10, "");
static_assert(offsetof(ImageFileData, m_name) == 0x1c, "");
static_assert(offsetof(ImageFileData, m_link) == 0x28, "");
static_assert(sizeof(ImageFileData) == 0x38, "");
#endif

} // namespace ui

// Orders the image files by their names, as strcmp does.
struct ImageFileNameOrder {
    int operator()(const ui::ImageFileData &element, const ui::ImageFileData &other) const
    {
        return strcmp(element.m_name.cString(), other.m_name.cString());
    }
    int operator()(const ui::ImageFileData &element, const String &name) const
    {
        return strcmp(element.m_name.cString(), name.cString());
    }
};

// 0x411b80 (static initialiser 152)
// The image files that are loaded (0xada3cc). It does not own them: each
// takes itself out when the last drawable that shows it goes.
static IntrusiveTree<ui::ImageFileData, &ui::ImageFileData::m_link, ImageFileNameOrder> s_imageFiles;

inline ui::ImageFileData::ImageFileData(String name, int width, int height, const std::vector<unsigned int> &pixels)
    : m_width(width), m_height(height), m_pixels(pixels), m_name(static_cast<String &&>(name))
{
    s_imageFiles.Insert(this);
}

inline ui::ImageFileData::~ImageFileData()
{
    s_imageFiles.Remove(this);
}

static Result checkDXResult(HRESULT result);

// 0x475730
ui::ImageFileDrawable::ImageFileDrawable(ImageFileData *data, const ImagePlacement &placement)
    : m_data(data), m_placement(placement)
{
}

// 0x4757e0, 0x475940 (deleting)
ui::ImageFileDrawable::~ImageFileDrawable()
{
}

// 0x475850 (deleting)
// ImageDrawable's deleting destructor (its destructor is the header's
// default), which this file, the first to need the class's virtual table,
// emits.
KEPT_OUT_OF_LINE_CALLED(ui::ImageDrawable::~ImageDrawable);

// 0x4758b0 (deleting)
// ImageFileData's deleting destructor, which expands the inline destructor
// above.
KEPT_OUT_OF_LINE_CALLED(ui::ImageFileData::~ImageFileData);

// 0x475970
// The picture is placed in the area, cut to the area to draw into and to the
// context's clip, and blended into the area's pixels: each pixel's colour is
// the picture's (multiplied by its alpha already) plus the area's scaled by
// the picture's transparency.
// 0.743: both builds vectorize the blend (four pixels a step, SSE2, behind
// the CPU check); the executable's vector code computes 255 minus the
// area's alpha with psubd and keeps its masks and shifts in other slots,
// and this build tests the CPU's level at more places (read from
// the diff only; the vectorizer's output, not chased further). 0.752 with
// the clip test's operands in the executable's order (lever ll).
void ui::ImageFileDrawable::Draw(DrawContext *context, const Rect &area)
{
    TDrawArea *drawArea = context->GetDrawArea();
    Rect rect(0, 0, drawArea->m_width, drawArea->m_height);
    int pitch = drawArea->m_pitch;
    Rect target = area.clip(rect);
    Position imageSize(m_data.pointer->m_width, m_data.pointer->m_height);
    Rect placed = Alignment::fitImage(imageSize, target, m_placement.m_scaling,
                                      (Alignment::Horizontal)m_placement.m_horizontalAlignment,
                                      (Alignment::Vertical)m_placement.m_verticalAlignment);
    int offsetX = Max(0, target.x - placed.x);
    int offsetY = Max(0, target.y - placed.y);
    rect.x = Max(target.x, placed.x);
    rect.y = Max(target.y, placed.y);
    rect.width = Min(target.width, imageSize.x - offsetX);
    rect.height = Min(target.height, imageSize.y - offsetY);
    Rect clip = context->GetClip();
    Rect drawn = rect;
    if (!(DrawContext::s_noClip.x == clip.x && DrawContext::s_noClip.y == clip.y &&
          DrawContext::s_noClip.width == clip.width && DrawContext::s_noClip.height == clip.height)) {
        drawn = drawn.clip(clip);
        offsetX += drawn.x - rect.x;
        offsetY += drawn.y - rect.y;
    }
    int width = drawn.width;
    const unsigned int *source = &m_data.pointer->m_pixels.at(0);
    unsigned int pitchPixels = (unsigned int)pitch / 4;
    unsigned int destinationSkip = pitchPixels - width;
    int sourceSkip = imageSize.x - width;
    unsigned int *destination = (unsigned int *)drawArea->m_bits + (drawn.y * pitchPixels + drawn.x);
    source += offsetY * imageSize.x + offsetX;
    for (int rows = drawn.height; rows > 0; rows--) {
        for (int i = 0; i < width; i++) {
            unsigned int pixel = *source;
            unsigned int alpha = pixel >> 24;
            unsigned int under = *destination;
            *destination = ((under >> 16 & 0xff) * alpha / 255 << 16) + (pixel & 0xff0000) |
                           ((under >> 8 & 0xff) * alpha / 255 << 8) + (pixel & 0xff00) |
                           (alpha - (0xff - (under >> 24)) * alpha / 255) << 24 |
                           (under & 0xff) * alpha / 255 + (pixel & 0xff);
            source++;
            destination++;
        }
        source += sourceSkip;
        destination += destinationSkip;
    }
}

// 0x4761e0
ui::Position ui::ImageFileDrawable::GetSize() const
{
    Position size;
    size.x = m_data.pointer->m_width;
    size.y = m_data.pointer->m_height;
    return size;
}

// 0x4763e0
// Reads the file through Direct3D's utility library as a texture in system
// memory, converts its pixels and keeps them under the file's name; a file
// read before is not read again. The new picture is centred at its own size.
static Result LoadImageFile(const char *path, ref_ptr<ui::ImageDrawable> &image)
{
    String name(path);
    ref_ptr<ui::ImageFileData> data = s_imageFiles.Find(name);
    if (data.pointer == NULL) {
        IDirect3DTexture9Ptr texture;
        D3DXIMAGE_INFO info;
        if (FAILED(D3DXCreateTextureFromFileExA(g_device, path, D3DX_DEFAULT, D3DX_DEFAULT, 1, 0,
                                                D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, D3DX_FILTER_NONE,
                                                D3DX_FILTER_NONE, 0, &info, NULL, &texture)))
            return Result(0, "", 0, "Failed to load texture: '%s'", path);
        IDirect3DSurface9Ptr surface;
        RESULT_CHECK(checkDXResult(texture.GetInterfacePtr()->GetSurfaceLevel(0, &surface)));
        D3DSURFACE_DESC description;
        RESULT_CHECK(checkDXResult(surface.GetInterfacePtr()->GetDesc(&description)));
        D3DLOCKED_RECT locked;
        RESULT_CHECK(checkDXResult(surface.GetInterfacePtr()->LockRect(&locked, NULL, D3DLOCK_READONLY)));
        int width = info.Width;
        int height = info.Height;
        std::vector<unsigned int> pixels;
        pixels.resize(width * height);
        unsigned int *destination = &pixels[0];
        const unsigned int *source = static_cast<const unsigned int *>(locked.pBits);
        // What is left of a row of the texture after the image's pixels.
        int padding = locked.Pitch / 4 - width;
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                unsigned int color = *source++;
                unsigned int alpha = color >> 24;
                unsigned int red = (color >> 16 & 0xff) * alpha / 0xff;
                unsigned int green = (color >> 8 & 0xff) * alpha / 0xff;
                unsigned int blue = (color & 0xff) * alpha / 0xff;
                unsigned int transparency = 0xff - alpha;
                *destination++ = ((transparency << 8 | red) << 8 | green) << 8 | blue;
            }
            if (padding > 0)
                source += padding;
        }
        RESULT_CHECK(checkDXResult(surface.GetInterfacePtr()->UnlockRect()));
        data = new ui::ImageFileData(path, width, height, pixels);
    }
    image = new ui::ImageFileDrawable(data.pointer, ui::ImagePlacement{0, 1, 1});
    return Result();
}

// 0x476cb0
// The picture is handed out only when the file was read.
Result ui::ImageFileDrawableLoader::MakeImage(const char *name, ref_ptr<Drawable> &image)
{
    ref_ptr<ImageDrawable> loaded;
    Result result = LoadImageFile(name, loaded);
    if (!result.failure)
        image = loaded.pointer;
    return result;
}

// 0x476e80
void ui::ImageFileDrawable::SetPlacement(const ImagePlacement &placement)
{
    m_placement = placement;
}

// 0x476eb0
// A failed HRESULT of Direct3D as a failure with its number.
static Result checkDXResult(HRESULT result)
{
    if (FAILED(result))
        return Result(0, "", 0, "DX Failure: %d", result);
    return Result();
}

// The instances of the tree's templates this file is the first to use (the
// calls make them; these lines name them at their addresses).

// 0x4757d0 (a jump to RemoveAll)
template
IntrusiveTree<ui::ImageFileData, &ui::ImageFileData::m_link, ImageFileNameOrder>::~IntrusiveTree();

// 0x476020
template
ui::ImageFileData *IntrusiveTree<ui::ImageFileData, &ui::ImageFileData::m_link, ImageFileNameOrder>::Find<String>(const String &key);

// 0x476150
template
ui::ImageFileData *IntrusiveTree<ui::ImageFileData, &ui::ImageFileData::m_link, ImageFileNameOrder>::FromLink(IntrusiveTreeLink *link);

// 0x476160
template
ui::ImageFileData *IntrusiveTree<ui::ImageFileData, &ui::ImageFileData::m_link, ImageFileNameOrder>::GetFirst();

// 0x4761a0
template
ui::ImageFileData *IntrusiveTree<ui::ImageFileData, &ui::ImageFileData::m_link, ImageFileNameOrder>::GetNext(ui::ImageFileData *element);

// 0x476200
template
void IntrusiveTree<ui::ImageFileData, &ui::ImageFileData::m_link, ImageFileNameOrder>::Insert(ui::ImageFileData *element);

// 0x4762f0
template
void IntrusiveTree<ui::ImageFileData, &ui::ImageFileData::m_link, ImageFileNameOrder>::InsertHelp(IntrusiveTreeLink *z);

// 0x476d70
template
void IntrusiveTree<ui::ImageFileData, &ui::ImageFileData::m_link, ImageFileNameOrder>::Remove(ui::ImageFileData *element);

// 0x476e30
template
void IntrusiveTree<ui::ImageFileData, &ui::ImageFileData::m_link, ImageFileNameOrder>::RemoveAll();

// 0x476ea0
template
IntrusiveTreeLink *IntrusiveTree<ui::ImageFileData, &ui::ImageFileData::m_link, ImageFileNameOrder>::ToLink(ui::ImageFileData *element);
