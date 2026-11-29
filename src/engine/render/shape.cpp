// shape.cpp: the game's shapes (TShape, shape.h): reading an SLP file into
// memory, the tree of shared shapes, the spans of a frame, and the drawing of
// a frame into a draw area. The whole file is written.
//
// Original path: not known; engine/render/shape.cpp is provisional. The file
// runs from 0x4567d0 to 0x45af75. In front of it lie ScopedPalette's two
// functions (0x4566a0, 0x456740, engine/render/scopedpalette.cpp), behind it
// engine/render/sprite.cpp, which starts with RGE_Sprite's constructor
// (0x45b060) and the copy of ShapeDrawOptions' constructor the compiler kept
// out of line (0x45b9a0). Its data: TShape's static members (the span
// builder and the flag s_loadFiles, 0xad20c8 to 0xad20dc), the drawing state
// (0xad20e0 to 0xad20f4), the line buffer (0xad20f8, 8192 colours), the tree
// of shapes (0xada0f8, the static initialiser 136) and the outline and shadow
// colours of the drawing in progress (0xada118, 0xada11c). The compiler lays
// a file's data out in the order of their first declarations, which puts the
// static members (declared in shape.h) first, as in the executable.
//
// Known differences: the drawing of whole rows of 32-bit frames
// (draw32_line) copies colours with blocks of assembly in the executable,
// written as loops here (same 0.64); the drawers stop in the debugger
// (__debugbreak) on a malformed row, and tools/compare.py cuts the original
// at that int3, so the scores of draw32_line_clipped and draw8_line_clipped
// it prints are of the first instructions only (compared whole: 0.88, 0.81);
// the tree's Find and InsertHelp expand compareResourceNames inside their
// loops only, as the executable does (the orders' InLoop types:
// 0.997 and 0.918); LoadShared passes the
// text of the name where the executable passes the String itself to the
// formatter.
//
// The compiler emits a file's functions in the order of their decorated
// names: first the instances of templates (`??$`: std::operator!= of a
// shared_ptr and nullptr, CopyBytes, Max<int>, std::vector<char>'s _Resize,
// std::shared_ptr<RawMemoryResource>'s _Resetp), then the constructors, the
// destructors, the deleting destructors, and the methods with a capital
// initial (the tree's instances among TShape's: Find, FromLink, GetFirst,
// GetNext, Insert, InsertHelp, Remove, RemoveAll, ToLink), then those with a
// small one, ending with the two free functions shape_check_pixel32 and
// shape_check_pixel ("shape_check_pixel32" sorts in front of
// "shape_check_pixel@").
//
// Not written here, as they come from templates, headers or the compiler:
//   0x4567d0   std::operator!=(nullptr_t, const std::shared_ptr<Resource> &),
//              called by ResourceHandle::Set
//   0x456830   std::vector<char>::_Resize (RawMemoryResource's constructor)
//   0x4569e0   std::shared_ptr<RawMemoryResource>::_Resetp
//   0x457140   ResourceHandle's destructor, kept out of line
//   0x4572d0   std::_Ref_count<RawMemoryResource>'s deleting destructor
//   (RawMemoryResource's deleting destructor at 0x4572f0 is claimed below,
//              as are its slots 1, 3 and 4, inline in
//              engine/resource/resourcemanager.h and kept out of line here,
//              the first file that makes one, with KEPT_OUT_OF_LINE)
//   0x457320   Resource's deleting destructor (folded with
//              std::_Facet_base's)
//   (TShape's deleting destructor at 0x457350 is claimed at the
//              destructor)
//   0x458ae0   ResourceHandle::Set, kept out of line
// The other instances of the tree's template the file uses are folded with
// those of the first file that needed them (engine/core/commandline.cpp).

#include "engine/render/shape.h"

#include <stdlib.h>
#include <string.h>

#include <functional>
#include <memory>

#include "engine/core/intrusivetree.h"
#include "engine/filesystem.h"
#include "engine/filesystem/pathutils.h"
#include "engine/render/drawarea.h"
#include "engine/render/drawsystem.h"
#include "engine/resource/resourcemanager.h"
#include "engine/resource/resourcename.h"
#include "engine/strings/strings.h"
#include "view.h"
#include "keptoutofline.h"

// Not reconstructed yet.

// The drawers of frames (SpanDrawer, ShapeDrawer): shape.h.

// Defined here.

bool TShape::s_spanOpen;
bool TShape::s_loadFiles;
int TShape::s_spanStart;
int TShape::s_spanLength;
int *TShape::s_spans;
int TShape::s_spanCount;
int TShape::s_spanCapacity;

// The spans' buffers are arrays of pairs (a span's first and last pixel): the
// executable allocates them with new[] of 8-byte elements and every buffer of
// spans and rows is released with delete[] (malloc
// and free would score alike in compare.py).
struct ShapeSpanPair {
    int first;
    int last;
};

static __forceinline int *newSpans(unsigned int count)
{
    return reinterpret_cast<int *>(new ShapeSpanPair[count]);
}

int g_shapeDrawFlags;
int g_shapeDrawUnk1;
int g_shapeDrawUnk2;
int g_shapeDrawUnk3;
int g_shapeDrawRenderer;
DrawRecordList *g_shapeRenderer;

// A row of a frame decoded (0xad20f8).
static unsigned int s_line[8192];

// 0x410870 (static initialiser 136)
// The shared shapes (0xada0f8), by their resource's name.
IntrusiveTree<TShape, &TShape::m_link, ShapeOrder> g_shapes;

// The colours of the outline and of the shadows of the drawing in progress
// (0xada118, 0xada11c).
static unsigned int s_outlineColor;
static unsigned int s_shadowColor;

// 0x410890 (static initialiser 137)
// The drawer most drawings use, and its options (shape.h): the initialiser
// makes only the options (0xada164 to 0xada18c).
ShapeDrawer g_shapeDrawer;

// 0x456810
// Max<int> (engine/strings/strings.h), first made here.
template
int Max<int>(const int &first, const int &second);

// 0x4567e0
// A copy of `count` bytes.
template <class T>
void CopyBytes(T *destination, const T *source, int count)
{
    for (int i = 0; i < count; i++)
        destination[i] = source[i];
}

// 0x456a90
ShapeDrawer::ShapeDrawer(const ShapeDrawOptions &options) : m_options(options)
{
    m_lines = NULL;
    m_lineFirstSpans = NULL;
    m_lineLastSpans = NULL;
    m_colorTable = NULL;
    unk_0x18 = 0;
    for (int i = 0; i < 8; i++)
        unk_0x1c[i] = 0;
    m_rowHatchMask = 0;
    m_rowHatchFill = 0;
}

// A String temporary on a path the optimizer drops (as in
// gamesetuptab.cpp): the executable keeps an exception state with no action
// for it (0xc, under the file name's 0xb) and runs nothing.
static __forceinline bool neverTrue() { return false; }
#define UNBUILT_TEXT() ((void)(neverTrue() && String().Length() != 0))

// 0x456b20
// Same 0.966 (the unbuilt temporary after the
// extension's change, ehstates.py --null's state 0xc with no action; every
// later state then numbered as the executable's). Left: the third load's
// Result released inline here where the executable shares its release
// with the other branches (block placement), and SetExtension's call
// after the state store where the executable sets the state first.
TShape::TShape(bool shared, const char *name, unsigned int resourceId, StoragePoint storagePoint)
    : m_frameCount(0), m_name(resourceId, FilePath(storagePoint, String(name)), 'slp '), m_shared(shared)
{
    if (shared)
        g_shapes.Insert(this);
    String fileName(name);
    m_data = NULL;
    m_frames = NULL;
    m_loaded = false;
    m_spans = NULL;
    if (name != NULL) {
        SetExtension(fileName, ".slp");
        UNBUILT_TEXT();
        if (storagePoint == StoragePoint::DRS && g_fileSystem->FileExists(fileName.cString(), StoragePoint::SLP)) {
            static_cast<void>(static_cast<bool>(gResourceManager.LoadFile(&m_resource, fileName, StoragePoint::SLP)));
        }
        else if (g_fileSystem->FileExists(fileName.cString(), storagePoint)) {
            static_cast<void>(static_cast<bool>(gResourceManager.LoadFile(&m_resource, fileName, storagePoint)));
        }
        else {
            String path;
            if (resourceId != 0 && gResourceManager.GetPath(String("%d.slp", resourceId), &path))
                static_cast<void>(static_cast<bool>(gResourceManager.LoadFile(&m_resource, path, StoragePoint::DRS)));
        }
    }
    if ((!m_resource.m_resource || m_resource.m_resource->GetData() == NULL) && name == NULL)
        static_cast<void>(static_cast<bool>(gResourceManager.LoadResource(&m_resource, 'slp ', resourceId)));
    if (m_resource.m_resource && m_resource.m_resource->GetData() != NULL) {
        m_data = (SLPHeader *)m_resource.m_resource->GetData();
        m_frames = (SLPFrame *)(m_data + 1);
        m_frameCount = m_data->frameCount;
        m_loaded = true;
    }
    if (resourceId == 5303 || resourceId == 5302)
        set_special(resourceId);
}

// 0x456ed0
TShape::TShape(const ShapeData &data) : m_shared(false)
{
    std::shared_ptr<RawMemoryResource> resource = CreateResource(data.height * 8 + 0x40 + data.dataSize);
    m_resource.Set(resource);
    m_data = (SLPHeader *)m_resource.m_resource->GetData();
    m_loaded = true;
    m_frameCount = 1;
    m_spans = NULL;
    m_frames = (SLPFrame *)(m_data + 1);
    m_data->frameCount = 1;
    *(unsigned int *)m_data->version = 'N0.2'; // "2.0N"
    copyBytes(m_data->comment, "Dynamically GeneratedSLP", 24);
    m_frames->commandTable = data.height * 4 + 0x40;
    m_frames->outlineTable = 0x40;
    m_frames->paletteOffset = 0;
    m_frames->properties = 0;
    m_frames->width = data.width;
    m_frames->height = data.height;
    m_frames->hotspotX = data.hotspotX;
    m_frames->hotspotY = data.hotspotY;
    unsigned int *table = (unsigned int *)((char *)m_data + 0x40);
    const unsigned int *outline = data.outlines;
    for (int y = 0; y < data.height; y++)
        *table++ = *outline++;
    const unsigned int *command = data.commands;
    for (int y = 0; y < data.height; y++)
        *table++ = *command++;
}

// 0x457120
// The shapes' tree's destructor (engine/core/intrusivetree.h): a jump to
// RemoveAll.
template
IntrusiveTree<TShape, &TShape::m_link, ShapeOrder>::~IntrusiveTree();

// 0x457140
// ResourceHandle's destructor (inline in resourcemanager.h): the copy this
// file calls.
KEPT_OUT_OF_LINE_CALLED(ResourceHandle::~ResourceHandle);

// 0x4571c0, 0x457350 (deleting)
TShape::~TShape()
{
    if (m_spans != NULL) {
        for (unsigned int frame = 0; frame < (unsigned int)m_frameCount; frame++)
            ReleaseSpans(frame);
        if (m_spans != NULL) {
            delete[] m_spans;
            m_spans = NULL;
        }
    }
    if (m_shared)
        g_shapes.Remove(this);
}

// 0x4572f0 (deleting)
// The deleting destructor; the destructor (0x462270) is resourcemanager.cpp's.
KEPT_OUT_OF_LINE_CALLED(RawMemoryResource::~RawMemoryResource);

// 0x457380
// RawMemoryResource::Acquire (slot 1, inline in resourcemanager.h): the copy
// kept for the virtual table.
KEPT_OUT_OF_LINE(RawMemoryResource::Acquire);

// 0x457390
void TShape::AddSpanRun(bool drawn, int *x, int count)
{
    if (drawn) {
        if (!s_spanOpen) {
            s_spanOpen = true;
            s_spanStart = *x;
            s_spanLength = 0;
        }
        s_spanLength += count;
        *x += count;
    }
    else
        AddSpanSkip(x, count);
}

// 0x4573f0
void TShape::AddSpanSkip(int *x, int count)
{
    if (s_spanOpen) {
        save_span(s_spanStart, s_spanLength - 1 + s_spanStart);
        s_spanOpen = false;
        s_spanStart = 0;
        s_spanLength = 0;
    }
    *x += count;
}

// 0x457440
void TShape::BlendLine(unsigned int *line, const unsigned int *colors, int count)
{
    for (; count > 0; count--) {
        unsigned int color = *colors++;
        unsigned int pixel = *line;
        unsigned int alpha = color >> 24;
        *line++ = ((((pixel & 0xff0000) * alpha & 0xff000000) | ((pixel & 0xff00) * alpha & 0xff0000)
                    | ((pixel & 0xff) * alpha & 0xff00)) >> 8
                   | ((pixel >> 8 & 0xff0000) * alpha & 0xff000000))
                  + (color & 0xffffff);
    }
}

// 0x4574d0
std::shared_ptr<RawMemoryResource> TShape::CreateResource(unsigned int size)
{
    return std::shared_ptr<RawMemoryResource>(new RawMemoryResource(size));
}

// 0x4575b0
// 0.61: the executable expands compareResourceNames (its strcmp too) at two
// sites where this build calls it out of line. ShapeOrder's
// comparison forced inline gives 0.855 but three expanded sites (173
// instructions against 145): the executable's descent has one comparison
// site, a loop shape the shared template (whose other instances match)
// does not have. Not kept: the template's inlining, layout only.
// The template's descent written with one comparison site
// (`while ((order = Compare()(...)) != 0)`) changed nothing: unforced, this
// compiler expands compareResourceNames at none of the three sites, where
// the executable expands the two in loops and calls it at the entry (the
// palette's instance 0x760a00 is the same, 0.610). Left as layout only.
// An out-of-line copy of compareResourceNames made earlier in the
// file, and Find's instance placed behind InsertHelp's, changed nothing.
// compareResourceNames itself __forceinline gives 0.917 (and
// InsertHelp 0.918) with the entry's call expanded too; its strcmp on
// m_Data without cString() changes nothing unforced. Still layout only.
// Kept (lever at): the loops compare through ShapeOrder::InLoop, whose
// copy of compareResourceNames is forced inline, while compareResourceNames
// itself is never inlined (the executable's eight calls of 0x44dc50 are the
// four trees' comparisons outside their loops): 0.997.
template
TShape *IntrusiveTree<TShape, &TShape::m_link, ShapeOrder>::Find<ResourceName>(const ResourceName &key);

// 0x457730
template
TShape *IntrusiveTree<TShape, &TShape::m_link, ShapeOrder>::FromLink(IntrusiveTreeLink *link);

// 0x457740
// The spans of the frame's rows, from its commands: each row's runs of
// drawn pixels, a span for the pixels from one gap to the next.
// `drawn` is declared at the row loop's top
// (declup.py): 0.895.
bool TShape::GenerateSpans(int frame)
{
    if (m_spans[frame] == NULL) {
        unsigned char *data = (unsigned char *)m_data;
        ShapeSpans *spans = new ShapeSpans;
        int width = m_frames[frame].width;
        int height = m_frames[frame].height;
        m_spans[frame] = spans;
        spans->height = height;
        spans->width = width;
        spans->count = 0;
        int **rows = new int *[height + 1];
        spans->rows = rows;
        s_spanCapacity = (width / 100 + 1) * height * 4;
        s_spans = newSpans(s_spanCapacity);
        s_spanCount = 0;
        s_spanOpen = false;
        s_spanStart = 0;
        s_spanLength = 0;
        const SLPOutline *outline = (const SLPOutline *)(data + m_frames[frame].outlineTable);
        const unsigned int *commandOffsets = (const unsigned int *)(data + m_frames[frame].commandTable);
        for (int y = 0; y < height; y++, outline++) {
            bool drawn = true;
            int right = width - (unsigned short)outline->right - 1;
            const unsigned char *command = data + commandOffsets[y];
            rows[y] = (int *)s_spanCount;
            int x = (unsigned short)outline->left;
            save_span(-1, -1);
            bool more = true;
            while (x <= right && more) {
                unsigned char code = *command++;
                int count;
                switch (code & 0xf) {
                case 0:
                case 4:
                case 8:
                case 12:
                    AddSpanRun(drawn, &x, code >> 2);
                    command += code >> 2;
                    break;
                case 1:
                case 5:
                case 9:
                case 13:
                    AddSpanSkip(&x, code >> 2);
                    break;
                case 2:
                    count = (code & 0xf0) << 4 | *command;
                    AddSpanRun(drawn, &x, count);
                    command += count + 1;
                    break;
                case 3:
                    count = (code & 0xf0) << 4 | *command++;
                    AddSpanSkip(&x, count);
                    break;
                case 6:
                    count = code >> 4;
                    if (count == 0)
                        count = *command++;
                    AddSpanRun(drawn, &x, count);
                    command += count;
                    break;
                case 7:
                case 10:
                    count = code >> 4;
                    if (count == 0)
                        count = *command++;
                    AddSpanRun(drawn, &x, count);
                    command++;
                    break;
                case 11:
                    count = code >> 4;
                    if (count == 0)
                        count = *command++;
                    AddSpanRun(drawn, &x, count);
                    break;
                case 14:
                    switch (code) {
                    case 0x0e:
                    case 0x2e:
                    case 0x3e:
                        break;
                    case 0x1e:
                        drawn = false;
                        continue;
                    case 0x4e:
                    case 0x6e:
                        AddSpanSkip(&x, 1);
                        break;
                    case 0x5e:
                    case 0x7e:
                        AddSpanSkip(&x, *command++);
                        break;
                    case 0x8e:
                        count = *command;
                        AddSpanRun(drawn, &x, count * 2 - 1);
                        command += count + 1;
                        break;
                    default:
                        more = false;
                        break;
                    }
                    break;
                case 15:
                    AddSpanSkip(&x, 0);
                    more = false;
                    break;
                }
                drawn = true;
            }
            if (s_spanOpen) {
                save_span(s_spanStart, s_spanLength - 1 + s_spanStart);
                s_spanOpen = false;
                s_spanStart = 0;
                s_spanLength = 0;
            }
        }
        rows[height] = (int *)s_spanCount;
        save_span(-1, -1);
        PackSpans();
        for (int y = 0; y <= height; y++)
            rows[y] = s_spans + (int)rows[y] * 2;
        spans->spans = s_spans;
        spans->count = s_spanCount;
        s_spans = NULL;
    }
    return true;
}

// 0x457bb0
void TShape::GetCommandSize(const unsigned char *command, unsigned int *pixels, unsigned int *bytes)
{
    unsigned char code = command[0];
    switch (code & 0xf) {
    case 0:
    case 4:
    case 8:
    case 12:
        *pixels = code >> 2;
        *bytes = (code >> 2) * 4;
        return;
    case 2:
        *pixels = (code & 0xf0) << 4 | command[1];
        *bytes = *pixels * 4 + 1;
        return;
    case 1:
    case 5:
    case 9:
    case 13:
        *pixels = code >> 2;
        *bytes = 0;
        return;
    case 3:
        *pixels = (code & 0xf0) << 4 | command[1];
        *bytes = 1;
        return;
    case 6:
        *pixels = code >> 4;
        *bytes = code >> 4;
        if (*pixels == 0) {
            unsigned int count = command[1];
            *pixels = count;
            *bytes = count + 1;
        }
        break;
    case 7:
        *pixels = code >> 4;
        *bytes = 4;
        if (*pixels == 0) {
            *pixels = command[1];
            *bytes = 5;
            return;
        }
        break;
    case 10:
        *pixels = code >> 4;
        *bytes = 1;
        if (*pixels == 0) {
            *pixels = command[1];
            *bytes = 2;
            return;
        }
        break;
    case 11:
        *pixels = code >> 4;
        *bytes = 0;
        if (*pixels == 0) {
            *pixels = command[1];
            *bytes = 1;
            return;
        }
        break;
    case 14:
        switch (code) {
        case 0x0e:
        case 0x1e:
        case 0x2e:
        case 0x3e:
            return;
        case 0x4e:
        case 0x6e:
            *pixels = 1;
            *bytes = 0;
            return;
        case 0x5e:
        case 0x7e:
            *pixels = command[1];
            *bytes = 1;
            return;
        case 0x8e: {
            unsigned int count = command[1];
            *bytes = count;
            *pixels = count * 8 - 4;
            return;
        }
        case 0x9e: {
            unsigned int count = command[1];
            *pixels = count;
            *bytes = count * 4 + 1;
            return;
        }
        }
        break;
    case 15:
        *pixels = 0;
        *bytes = 0;
        return;
    }
}

// 0x457e40
ShapeSpans *TShape::GetDrawSpans(int frame)
{
    if (frame < 0 || frame >= m_frameCount)
        return NULL;
    if (m_spans == NULL) {
        m_spans = new ShapeSpans *[(unsigned int)m_frameCount];
        for (unsigned int i = 0; i < (unsigned int)m_frameCount; i++)
            m_spans[i] = NULL;
    }
    if (m_spans[frame] == NULL)
        GenerateSpans(frame);
    return m_spans[frame];
}

// 0x457ec0
template
TShape *IntrusiveTree<TShape, &TShape::m_link, ShapeOrder>::GetFirst();

// 0x457f00
// RawMemoryResource::GetData (slot 3, inline), likewise.
KEPT_OUT_OF_LINE(RawMemoryResource::GetData);

// 0x457f20
template
TShape *IntrusiveTree<TShape, &TShape::m_link, ShapeOrder>::GetNext(TShape *element);

// 0x457f60
// RawMemoryResource::GetDataSize (slot 4, inline), likewise.
KEPT_OUT_OF_LINE(RawMemoryResource::GetDataSize);

// 0x457f70
void TShape::GetRunSize(const unsigned char *command, unsigned int *pixels, unsigned int *bytes)
{
    unsigned char code = command[0];
    switch (code & 0xf) {
    case 0:
    case 4:
    case 8:
    case 12:
        *pixels = code >> 2;
        *bytes = code >> 2;
        return;
    case 2:
        *pixels = (code & 0xf0) << 4 | command[1];
        *bytes = *pixels + 1;
        return;
    case 1:
    case 5:
    case 9:
    case 13:
        *pixels = code >> 2;
        *bytes = 0;
        return;
    case 3:
        *pixels = (code & 0xf0) << 4 | command[1];
        *bytes = 1;
        return;
    case 6:
        *pixels = code >> 4;
        *bytes = code >> 4;
        if (*pixels == 0) {
            unsigned int count = command[1];
            *pixels = count;
            *bytes = count + 1;
        }
        break;
    case 7:
    case 10:
        *pixels = code >> 4;
        *bytes = 1;
        if (*pixels == 0) {
            *pixels = command[1];
            *bytes = 2;
            return;
        }
        break;
    case 11:
        *pixels = code >> 4;
        *bytes = 0;
        if (*pixels == 0) {
            *pixels = command[1];
            *bytes = 1;
            return;
        }
        break;
    case 14:
        switch (code) {
        case 0x0e:
        case 0x1e:
        case 0x2e:
        case 0x3e:
            return;
        case 0x4e:
        case 0x6e:
            *pixels = 1;
            *bytes = 0;
            return;
        case 0x5e:
        case 0x7e:
            *pixels = command[1];
            *bytes = 1;
            return;
        case 0x8e: {
            unsigned int count = command[1];
            *bytes = count;
            *pixels = count * 2 - 1;
            return;
        }
        }
        break;
    case 15:
        *pixels = 0;
        *bytes = 0;
        return;
    }
}

// 0x4581a0
POINT TShape::GetSize(int frame)
{
    POINT size;
    size.x = 0;
    size.y = 0;
    if (m_loaded) {
        size.x = m_frames[frame].width;
        size.y = m_frames[frame].height;
    }
    return size;
}

// 0x4581e0
void TShape::Hatch(unsigned int *line, int y, int left, int right, const ShapeDrawOptions *options)
{
    unsigned int mask = _rotr(options->m_hatch[y & 3], (left & 3) * 8);
    for (int x = left; x <= right; x++) {
        signed char keep = (signed char)mask;
        mask = _rotr(mask, 8);
        *line++ &= keep | 0xff000000;
    }
}

// 0x458230
template
void IntrusiveTree<TShape, &TShape::m_link, ShapeOrder>::Insert(TShape *element);

// 0x458320
// InsertHelp: its descent's comparison expanded, the one after the loop
// called (the order's InLoop, intrusivetree.h: 0.918).
// The executable reads the new element's place and number once before the
// loop, where this build reads them in it (the same calls of FromLink).
template
void IntrusiveTree<TShape, &TShape::m_link, ShapeOrder>::InsertHelp(IntrusiveTreeLink *z);

// 0x458420
TShape *TShape::Load(const char *name, unsigned int resourceId, StoragePoint storagePoint)
{
    TShape *shape = new TShape(false, name, resourceId, storagePoint);
    if (shape->m_loaded)
        return shape;
    delete shape;
    return NULL;
}

// 0x4584c0
ref_ptr<TShape> TShape::LoadShared(const char *name, unsigned int resourceId, StoragePoint storagePoint)
{
    ref_ptr<TShape> shape;
    if (!LoadShared(shape, ResourceName(resourceId, FilePath(storagePoint, String(name)), 'slp ')))
        return ref_ptr<TShape>();
    return shape;
}

// 0x4586b0
Result TShape::LoadShared(std::reference_wrapper<ref_ptr<TShape> > shape, const ResourceName &name)
{
    ref_ptr<TShape> found = g_shapes.Find(name);
    if (found.pointer != NULL) {
        shape.get() = found;
        return Result();
    }
    found = new TShape(true, name.m_filePath.m_fileName.cString(), name.m_resourceId, name.m_filePath.m_storagePoint);
    if (!found.pointer->m_loaded)
        // The executable passes the String itself to the formatter, which
        // reads its first word, the text; the text is passed here.
        return Result(0, "", 0, "Failed to load shape: %s", name.getDescription().cString());
    shape.get() = static_cast<ref_ptr<TShape> &&>(found);
    return Result();
}

// 0x4588e0
void TShape::PackSpans()
{
    if (s_spanCount < s_spanCapacity) {
        int *spans = newSpans(s_spanCount);
        copyBytes((char *)spans, (const char *)s_spans, s_spanCount * (2 * sizeof(int)));
        delete[] s_spans;
        s_spanCapacity = s_spanCount;
        s_spans = spans;
    }
}

// 0x458960
bool TShape::ReleaseSpans(int frame)
{
    if (m_spans[frame] == NULL)
        return false;
    if (m_spans[frame]->rows != NULL)
        delete[] m_spans[frame]->rows;
    if (m_spans[frame]->spans != NULL)
        delete[] m_spans[frame]->spans;
    delete m_spans[frame];
    return true;
}

// 0x4589d0
template
void IntrusiveTree<TShape, &TShape::m_link, ShapeOrder>::Remove(TShape *element);

// 0x458a90
template
void IntrusiveTree<TShape, &TShape::m_link, ShapeOrder>::RemoveAll();

// 0x458ae0
// ResourceHandle::Set (inline in resourcemanager.h), kept out of line here.
KEPT_OUT_OF_LINE(ResourceHandle::Set);

// 0x458bb0
template
IntrusiveTreeLink *IntrusiveTree<TShape, &TShape::m_link, ShapeOrder>::ToLink(TShape *element);

// 0x458bc0
// The commands of a row of a 32-bit frame into a line of a 32-bit area,
// `width` pixels from its start. A row must end with its end command; when it
// does not, the executable stops in the debugger and draws the row again.
// The copies of the colours (commands 0 and 2) are blocks of assembly in the
// executable that copy pairs of pixels; they are written as loops here.
// `x` is declared at the loop body's top
// (declup.py): 0.646.
bool TShape::draw32_line(const unsigned char *commands, unsigned int *line, int width,
                         const ShapeDrawOptions *options)
{
    for (;;) {
        int x = 0;
        const unsigned char *command = commands;
        unsigned int *out = line;
        while (x < width) {
            unsigned char code = *command++;
            unsigned int count;
            switch (code & 0xf) {
            case 0:
            case 4:
            case 8:
            case 12:
                count = code >> 2;
                for (unsigned int i = 0; i < count; i++) {
                    *out++ = *(const unsigned int *)command & 0xffffff;
                    command += 4;
                }
                x += count;
                break;
            case 1:
            case 5:
            case 9:
            case 13:
                x += code >> 2;
                out += code >> 2;
                break;
            case 2:
                count = (code & 0xf0) << 4 | *command++;
                for (unsigned int i = 0; i < count; i++) {
                    *out++ = *(const unsigned int *)command & 0xffffff;
                    command += 4;
                }
                x += count;
                break;
            case 3:
                count = (code & 0xf0) << 4 | *command++;
                x += count;
                out += count;
                break;
            case 6:
                count = code >> 4;
                if (count == 0)
                    count = *command++;
                x += count;
                for (int left = count; left > 0; left--) {
                    *out++ = 0;
                    command++;
                }
                break;
            case 7: {
                count = code >> 4;
                if (count == 0)
                    count = *command++;
                unsigned int color = *(const unsigned int *)command & 0xffffff;
                x += count;
                command += 4;
                for (int left = count; left > 0; left--)
                    *out++ = color;
                break;
            }
            case 10:
                count = code >> 4;
                if (count == 0)
                    count = *command++;
                x += count;
                command++;
                for (int left = count; left > 0; left--)
                    *out++ = 0;
                break;
            case 11:
                count = code >> 4;
                if (count == 0)
                    count = *command++;
                x += count;
                break;
            case 14:
                switch (code) {
                case 0x4e:
                case 0x6e:
                    if (options->m_outline)
                        *out = s_outlineColor;
                    out++;
                    x++;
                    break;
                case 0x5e:
                case 0x7e:
                    count = *command++;
                    if (options->m_outline) {
                        for (int i = 0; i < (int)count; i++)
                            out[i] = s_outlineColor;
                    }
                    out += count;
                    x += count;
                    break;
                case 0x8e:
                    x += *command * 2 - 1;
                    command += *command + 1;
                    break;
                case 0x9e: {
                    count = *command++;
                    x += count;
                    for (int left = count; left > 0; left--) {
                        unsigned int pixel = *out;
                        unsigned int color = *(const unsigned int *)command;
                        unsigned int alpha = color >> 24;
                        *out = ((pixel >> 16 & 0xff) * alpha / 255 << 16) + (color & 0xff0000)
                               | ((pixel >> 8 & 0xff) * alpha / 255 << 8) + (color & 0xff00)
                               | (~((255 - (pixel >> 24)) * alpha / 255) + 1 + alpha) << 24
                               | (pixel & 0xff) * alpha / 255 + (color & 0xff);
                        out++;
                        command += 4;
                    }
                    break;
                }
                }
                break;
            case 15:
                return true;
            }
        }
        if (*command == 0xf)
            return true;
        __debugbreak();
    }
}

// 0x4590b0
// The commands of a row of a 32-bit frame into the part of a line in a span
// and the spans behind it: `x` is the column of the line's start, `width` its
// pixels. A run that a span cuts is decoded once into the line buffer and
// copied span by span.
// 0.88 (scored whole: tools/compare.py would cut it at the
// __debugbreak's int3 otherwise): the tests and their order match; the
// executable calls BlendLine from three places where this build merges two
// of its four, reuses the arguments' stack slots for its locals and
// vectorises the copies with other registers.
void TShape::draw32_line_clipped(const unsigned char *commands, unsigned int *line, int width, int x,
                                 Span *spans)
{
    unsigned int pixels = 0;
    unsigned int bytes = 0;
    int last = x - 1 + width;
    bool decoded = false;
    bool blend = false;
    for (;;) {
        int spanLeft = spans->left;
        int spanRight = spans->right;
        for (;;) {
            if (x > last)
                return;
            unsigned char code = *commands & 0xf;
            if (code == 15)
                return;
            if (x > spanRight)
                break;
            GetCommandSize(commands, &pixels, &bytes);
            int next = pixels + x;
            int runLast = next - 1;
            if (runLast < spanLeft || (*commands & 3) == 1 || code == 3) {
                line += pixels;
                commands += bytes + 1;
                x = next;
                continue;
            }
            if (code == 11) {
                __debugbreak();
                line += pixels;
                commands += bytes + 1;
            }
            if (!decoded)
                expand32_run(commands, pixels, &blend);
            decoded = false;
            if (spanLeft <= x) {
                if (runLast <= spanRight) {
                    if (blend) {
                        BlendLine(line, s_line, pixels);
                    } else {
                        for (int i = 0; i < (int)pixels; i++)
                            line[i] = s_line[i] & 0xffffff;
                    }
                    line += pixels;
                    commands += bytes + 1;
                    x = next;
                    continue;
                }
                int count = spanRight - x + 1;
                if (!blend) {
                    for (int i = 0; i < count; i++)
                        line[i] = s_line[i] & 0xffffff;
                }
                else
                    BlendLine(line, s_line, count);
                decoded = true;
                spans = spans->next;
                goto nextSpan;
            }
            int offset = spanLeft - x;
            if (spanRight < runLast) {
                int count = spanRight - spanLeft + 1;
                if (!blend) {
                    for (int i = 0; i < count; i++)
                        line[offset + i] = s_line[offset + i] & 0xffffff;
                }
                else
                    BlendLine(line + offset, s_line + offset, count);
                decoded = true;
                spans = spans->next;
                goto nextSpan;
            }
            int count = runLast - spanLeft + 1;
            if (!blend) {
                for (int i = 0; i < count; i++)
                    line[offset + i] = s_line[offset + i] & 0xffffff;
            }
            else
                BlendLine(line + offset, s_line + offset, count);
            line += pixels;
            commands += bytes + 1;
            x = next;
        }
        spans = spans->next;
    nextSpan:
        if (spans == NULL)
            return;
    }
}

// 0x4596a0
// The commands of a row of an 8-bit frame into a line of a 32-bit area,
// through the palette; the player's colours are the indices ored with the
// player's colour. As draw32_line, a row without its end command stops in
// the debugger and is drawn again.
bool TShape::draw8_line(const unsigned char *commands, unsigned int *line, int width, const Palette *palette,
                        const ShapeDrawOptions *options)
{
    for (;;) {
        const unsigned char *command = commands;
        unsigned int *out = line;
        int x = 0;
        while (x < width) {
            unsigned int outline = s_outlineColor;
            unsigned char code = *command++;
            int count;
            switch (code & 0xf) {
            case 0:
            case 4:
            case 8:
            case 12:
                count = code >> 2;
                x += count;
                for (; count > 0; count--)
                    *out++ = palette->m_colours.entries[*command++];
                break;
            case 1:
            case 5:
            case 9:
            case 13:
                x += code >> 2;
                out += code >> 2;
                break;
            case 2:
                count = (code & 0xf0) << 4 | *command++;
                x += count;
                for (; count > 0; count--)
                    *out++ = palette->m_colours.entries[*command++];
                break;
            case 3:
                count = (code & 0xf0) << 4 | *command++;
                x += count;
                out += count;
                break;
            case 6:
                count = code >> 4;
                if (count == 0)
                    count = *command++;
                x += count;
                for (; count > 0; count--)
                    *out++ = palette->m_colours.entries[*command++ | options->m_playerColor];
                break;
            case 7: {
                count = code >> 4;
                if (count == 0)
                    count = *command++;
                unsigned int color = palette->m_colours.entries[*command++];
                x += count;
                for (; count != 0; count--)
                    *out++ = color;
                break;
            }
            case 10: {
                count = code >> 4;
                if (count == 0)
                    count = *command++;
                x += count;
                unsigned int color = palette->m_colours.entries[*command++ | options->m_playerColor];
                for (; count != 0; count--)
                    *out++ = color;
                break;
            }
            case 11:
                count = code >> 4;
                if (count == 0)
                    count = *command++;
                x += count;
                for (; count > 0; count--) {
                    *out = *out >> 1 & 0x7f7f7f;
                    out++;
                }
                break;
            case 14:
                switch (code) {
                case 0x4e:
                case 0x6e:
                    if (options->m_outline)
                        *out = s_outlineColor;
                    out++;
                    x++;
                    break;
                case 0x5e:
                case 0x7e:
                    count = *command++;
                    if (options->m_outline) {
                        for (int i = 0; i < count; i++)
                            out[i] = outline;
                    }
                    out += count;
                    x += count;
                    break;
                case 0x8e:
                    x += *command * 2 - 1;
                    command += *command + 1;
                    break;
                }
                break;
            case 15:
                return true;
            }
        }
        if (*command == 0xf)
            return true;
        __debugbreak();
    }
}

// 0x459970
// The commands of a row of an 8-bit frame into the parts of a line in its
// spans, as draw32_line_clipped.
// 0.81: the calls, the tests and their order match; the executable keeps
// its flags and counts in the arguments' stack slots (the decoded flag in a
// byte of one) where this build uses registers and its own frame.
void TShape::draw8_line_clipped(const unsigned char *commands, unsigned int *line, int width, int x,
                                Span *spans, const Palette *palette,
                                const ShapeDrawOptions *options)
{
    unsigned int pixels = 0;
    unsigned int bytes = 0;
    int last = x - 1 + width;
    bool decoded = false;
    for (;;) {
        int spanLeft = spans->left;
        int spanRight = spans->right;
        for (;;) {
            if (x > last)
                return;
            unsigned char code = *commands & 0xf;
            if (code == 15)
                return;
            if (x > spanRight)
                break;
            GetRunSize(commands, &pixels, &bytes);
            int next = pixels + x;
            int runLast = next - 1;
            if (runLast < spanLeft || (*commands & 3) == 1 || code == 3) {
                commands += bytes + 1;
                line += pixels;
                x = next;
                continue;
            }
            if (code == 11) {
                __debugbreak();
                commands += bytes + 1;
                line += pixels;
            }
            if (!decoded)
                expand8_run(commands, pixels, palette, options);
            decoded = false;
            if (x < spanLeft) {
                int offset = spanLeft - x;
                if (runLast <= spanRight) {
                    unsigned char *to = (unsigned char *)(line + offset);
                    const unsigned char *from = (const unsigned char *)(s_line + offset);
                    for (int i = 0; i < (runLast - spanLeft) * 4 + 4; i++)
                        to[i] = from[i];
                    commands += bytes + 1;
                    line += pixels;
                    x = next;
                    continue;
                }
                unsigned char *to = (unsigned char *)(line + offset);
                const unsigned char *from = (const unsigned char *)(s_line + offset);
                for (int i = 0; i < (spanRight - spanLeft) * 4 + 4; i++)
                    to[i] = from[i];
                spans = spans->next;
                goto nextSpan;
            }
            if (spanRight < runLast) {
                unsigned char *to = (unsigned char *)line;
                const unsigned char *from = (const unsigned char *)s_line;
                for (int i = 0; i < (spanRight - x) * 4 + 4; i++)
                    to[i] = from[i];
                spans = spans->next;
                goto nextSpan;
            }
            unsigned char *to = (unsigned char *)line;
            const unsigned char *from = (const unsigned char *)s_line;
            for (int i = 0; i < (int)pixels * 4; i++)
                to[i] = from[i];
            commands += bytes + 1;
            line += pixels;
            x = next;
        }
        spans = spans->next;
        if (spans == NULL)
            return;
        continue;
    nextSpan:
        decoded = true;
        if (spans == NULL)
            return;
    }
}

// 0x459bb0
// A run of a 32-bit frame decoded into the line buffer; `blend` says whether
// its colours are to be blended over the line rather than copied.
void TShape::expand32_run(const unsigned char *command, unsigned int pixels, bool *blend)
{
    unsigned char code = *command;
    int extended = (code & 0xf0) == 0;
    *blend = false;
    unsigned int outline = s_outlineColor;
    unsigned int shadow = s_shadowColor;
    if ((code & 3) == 0) {
        for (int i = 0; i < (int)(pixels * 4); i++)
            ((unsigned char *)s_line)[i] = command[i + 1];
        return;
    }
    unsigned char low = code & 0xf;
    if (low == 2) {
        for (int i = 0; i < (int)(pixels * 4); i++)
            ((unsigned char *)s_line)[i] = command[i + 2];
    }
    else if (low == 6) {
        for (int i = 0; i < (int)pixels; i++)
            s_line[i] = 0;
    }
    else if (low == 7) {
        unsigned int color = *(const unsigned int *)(command + extended + 1);
        for (int i = 0; i < (int)pixels; i++)
            s_line[i] = color;
    }
    else if (low == 10) {
        for (int i = 0; i < (int)pixels; i++)
            s_line[i] = 0;
    }
    else if (code == 0x4e)
        s_line[0] = s_outlineColor;
    else if (code == 0x6e)
        s_line[0] = s_shadowColor;
    else if (code == 0x5e) {
        for (int i = 0; i < (int)pixels; i++)
            s_line[i] = outline;
    }
    else if (code == 0x7e) {
        for (int i = 0; i < (int)pixels; i++)
            s_line[i] = shadow;
    }
    else if (code == 0x9e) {
        CopyBytes((unsigned char *)s_line, command + 2, pixels << 2);
        *blend = true;
    }
}

// 0x459d30
// A run of an 8-bit frame decoded into the line buffer through the palette.
void TShape::expand8_run(const unsigned char *command, int pixels, const Palette *palette,
                         const ShapeDrawOptions *options)
{
    unsigned int outline = s_outlineColor;
    unsigned int shadow = s_shadowColor;
    unsigned char code = *command;
    int extended = (code & 0xf0) == 0;
    if ((code & 3) == 0) {
        for (int i = 0; i < pixels; i++)
            s_line[i] = palette->m_colours.entries[command[i + 1]];
        return;
    }
    unsigned char low = code & 0xf;
    if (low == 2) {
        for (int i = 0; i < pixels; i++)
            s_line[i] = palette->m_colours.entries[command[i + 2]];
    }
    else if (low == 6) {
        for (int i = 0; i < pixels; i++)
            s_line[i] = palette->m_colours.entries[command[i + extended + 1] | options->m_playerColor];
    }
    else if (low == 7) {
        unsigned int color = palette->m_colours.entries[command[extended + 1]];
        for (int i = 0; i < pixels; i++)
            s_line[i] = color;
    }
    else if (low == 10) {
        unsigned int color = palette->m_colours.entries[command[extended + 1] | options->m_playerColor];
        for (int i = 0; i < pixels; i++)
            s_line[i] = color;
    }
    else if (code == 0x4e)
        s_line[0] = s_outlineColor;
    else if (code == 0x6e)
        s_line[0] = s_shadowColor;
    else if (code == 0x5e) {
        for (int i = 0; i < pixels; i++)
            s_line[i] = outline;
    }
    else if (code == 0x7e) {
        for (int i = 0; i < pixels; i++)
            s_line[i] = shadow;
    }
}

// 0x459ec0
// The frame's size grown to hold its hot spot: a hot spot left of (above)
// the frame adds its distance, one at or past the far edge makes the size
// reach one past it.
bool TShape::get_extent(int frame, int *width, int *height)
{
    if (m_loaded && frame >= 0 && frame < m_frameCount) {
        int hotspotX = m_frames[frame].hotspotX;
        int hotspotY = m_frames[frame].hotspotY;
        int frameWidth = m_frames[frame].width;
        int frameHeight = m_frames[frame].height;
        if (hotspotX < 0) {
            frameWidth -= hotspotX;
        } else {
            if (hotspotX >= frameWidth)
                frameWidth = hotspotX + 1;
        }
        *width = frameWidth;
        if (hotspotY < 0) {
            frameHeight -= hotspotY;
        } else {
            if (hotspotY >= frameHeight)
                frameHeight = hotspotY + 1;
        }
        *height = frameHeight;
        return true;
    }
    *width = 0;
    *height = 0;
    return false;
}

// 0x459f50
// The frame drawn row by row into the area's spans: a row whose outline puts
// it wholly inside a span is drawn whole, the others span by span. With
// drawing flags set, what was drawn is hatched.
// 0.895: the span's end passed to Min as a temporary
// (+spanRight, lever cc); the rest not read yet. The
// first row's clamp in the executable's sense (lever mm).
bool TShape::render32(TDrawArea *area, int x, int y, int frame, const Palette *palette,
                      const ShapeDrawOptions *options)
{
    s_outlineColor = palette->m_colours.entries[options->m_outlineColor];
    s_shadowColor = palette->m_colours.entries[options->m_shadowColor];
    unsigned char *data = (unsigned char *)m_data;
    SpanList *spans = area->m_currentSpans;
    int bottom = spans->m_bottom;
    SLPFrame *header = (SLPFrame *)data + frame + 1;
    unsigned int colors = header->properties & 7;
    int top = y - header->hotspotY;
    int end = header->height + top;
    if (end <= spans->m_top || top > bottom)
        return false;
    int left = x - header->hotspotX;
    int right = header->width + (left - 1);
    if (right < spans->m_left || left > spans->m_right)
        return false;
    if (end - 1 <= bottom)
        bottom = end - 1;
    const unsigned int *commandOffsets = (const unsigned int *)(data + header->commandTable);
    const SLPOutline *outlines = (const SLPOutline *)(data + header->outlineTable);
    int first = top < spans->m_top ? spans->m_top : top;
    int skip = top >= spans->m_top ? 0 : spans->m_top - top;
    const SLPOutline *outline = outlines + skip;
    for (int row = first; row <= bottom; row++, outline++) {
        if (outline->left < 0)
            continue;
        int lineLeft = outline->left + left;
        int lineRight = right - outline->right;
        const unsigned char *commands = data + *(const unsigned int *)((const char *)outline +
                                                                       ((const char *)commandOffsets -
                                                                        (const char *)outlines));
        unsigned int *line = (unsigned int *)area->GetPtr(lineLeft, row);
        for (Span *span = area->m_currentSpans->m_lineFirst[row]; span != NULL; span = span->next) {
            int spanRight = span->right;
            int spanLeft = span->left;
            if (spanRight < lineLeft)
                continue;
            if (spanLeft > lineRight)
                break;
            if (colors == 7) {
                if (spanLeft <= lineLeft && spanRight >= lineRight) {
                    draw32_line(commands, line, lineRight - lineLeft + 1, options);
                    if (g_shapeDrawFlags != 0)
                        Hatch(line, row, lineLeft, lineRight, options);
                    break;
                }
                draw32_line_clipped(commands, line, lineRight - lineLeft + 1, lineLeft, span);
            }
            else {
                if (spanLeft <= lineLeft && spanRight >= lineRight) {
                    draw8_line(commands, line, lineRight - lineLeft + 1, palette, options);
                    if (g_shapeDrawFlags != 0)
                        Hatch(line, row, lineLeft, lineRight, options);
                    break;
                }
                draw8_line_clipped(commands, line, lineRight - lineLeft + 1, lineLeft, span, palette, options);
            }
            if (g_shapeDrawFlags != 0) {
                int from = Max(spanLeft, lineLeft);
                int to = Min(+spanRight, lineRight);
                Hatch((unsigned int *)area->GetPtr(from, row), row, from, to, options);
            }
        }
    }
    return true;
}

// 0x45a1e0
void TShape::save_span(int left, int right)
{
    if (s_spanCount >= s_spanCapacity) {
        unsigned int capacity = s_spanCapacity * 2;
        int *spans = newSpans(capacity);
        copyBytes((char *)spans, (const char *)s_spans, s_spanCount * (2 * sizeof(int)));
        delete[] s_spans;
        s_spans = spans;
        s_spanCapacity = capacity;
    }
    s_spans[s_spanCount * 2] = left;
    s_spans[s_spanCount * 2 + 1] = right;
    s_spanCount++;
}

// 0x45a290
// The shapes 5302 and 5303 are moved into place: their bytes copied into a
// resource of their own, then 5303's frames cut at their first empty row and
// raised by 81 rows, and 5302's fifth frame moved 324 bytes on and raised.
void TShape::set_special(unsigned int resourceId)
{
    if (m_data == NULL)
        return;
    std::shared_ptr<RawMemoryResource> copy = CreateResource(m_resource.m_resource->GetDataSize());
    unsigned int size = m_resource.m_resource->GetDataSize();
    const char *source = (const char *)m_resource.m_resource->GetData();
    // The executable reads the copy's bytes without a virtual call.
    copyBytes((char *)copy->RawMemoryResource::GetData(), source, size);
    m_data = (SLPHeader *)copy->RawMemoryResource::GetData();
    m_resource.Set(copy);
    m_frames = (SLPFrame *)(m_data + 1);
    m_frameCount = m_data->frameCount;
    m_loaded = true;
    if (resourceId == 5303) {
        for (unsigned int frame = 0; frame < (unsigned int)m_frameCount; frame++) {
            const SLPOutline *outlines = (const SLPOutline *)((char *)m_data + m_frames[frame].outlineTable);
            int height = m_frames[frame].height;
            int rows = height - 1;
            for (int row = 0; row < height; row++) {
                if (outlines[row].left < 0) {
                    rows = row;
                    break;
                }
            }
            m_frames[frame].hotspotY -= 81;
            m_frames[frame].height = rows;
        }
    }
    else if (resourceId == 5302) {
        m_frames[4].commandTable += 324;
        m_frames[4].outlineTable += 324;
        m_frames[4].height -= 81;
        m_frames[4].hotspotY -= 81;
    }
}

// 0x45a490
bool TShape::shape_bounds(int frame, int *width, int *height)
{
    if (m_loaded) {
        *width = m_frames[frame].width;
        *height = m_frames[frame].height;
        return true;
    }
    *width = 0;
    *height = 0;
    return false;
}

// 0x45a4e0
bool TShape::shape_check(int x, int y, int frame, bool mirrored, bool includeOutline, bool fromHotspot)
{
    if (!m_loaded || frame < 0 || frame >= m_frameCount)
        return false;
    int frameX;
    int frameY;
    if (fromHotspot) {
        frameX = mirrored ? m_frames[frame].hotspotX - x : m_frames[frame].hotspotX + x;
        frameY = m_frames[frame].hotspotY + y;
    }
    else {
        frameX = mirrored ? -x : x;
        frameY = y;
    }
    return shape_check_pixel(m_data, &m_frames[frame], frameX, frameY, mirrored, includeOutline) == 3;
}

// 0x45a560
// The frame goes to the renderer while one is set, into a 32-bit area through
// render32 and the draw system's palette, and into an 8-bit area through the
// drawer of 8-bit frames, an 8-bit frame only. The drawer is given the
// default options, not the caller's.
bool TShape::shape_draw(TDrawArea *area, int x, int y, int frame, unsigned char *colorTable,
                        const ShapeDrawOptions *options)
{
    if (area == NULL || frame < 0 || frame >= m_frameCount || !m_loaded)
        return false;
    SLPFrame *header = (SLPFrame *)(m_data + 1) + frame;
    if (g_shapeDrawRenderer != 0) {
        g_shapeRenderer->addFrame(m_data, header, g_shapeDrawUnk1, x - header->hotspotX, y - header->hotspotY,
                                      g_shapeDrawFlags, colorTable, options->m_playerColor, g_shapeDrawUnk2,
                                      g_shapeDrawUnk3, this, frame);
        return true;
    }
    if (area->m_bitsPerPixel == 32)
        return render32(area, x, y, frame, area->m_drawSystem->m_palette.pointer, options);
    if ((header->properties & 7) != 0)
        return false;
    ShapeDrawer drawer = ShapeDrawer(ShapeDrawOptions());
    if (g_shapeDrawFlags & 4) {
        drawer.m_options.m_hatch[0] = 0xffffff;
        drawer.m_options.m_hatch[1] = 0xffff00ff;
        drawer.m_options.m_hatch[2] = 0xffffff;
        drawer.m_options.m_hatch[3] = 0xffff00ff;
        drawer.m_options.m_hatchFill[0] = 0;
        drawer.m_options.m_hatchFill[1] = 0;
        drawer.m_options.m_hatchFill[2] = 0;
        drawer.m_options.m_hatchFill[3] = 0;
    }
    if (g_shapeDrawFlags & 8) {
        unsigned int value = (unsigned char)(g_shapeDrawFlags >> 4);
        value = value << 16 | value;
        drawer.m_options.m_hatch[0] = 0xff00ff00;
        drawer.m_options.m_hatch[1] = 0xff00ff;
        drawer.m_options.m_hatch[2] = 0xff00ff00;
        drawer.m_options.m_hatch[3] = 0xff00ff;
        drawer.m_options.m_hatchFill[0] = value;
        drawer.m_options.m_hatchFill[1] = value << 8;
        drawer.m_options.m_hatchFill[2] = value;
        drawer.m_options.m_hatchFill[3] = value << 8;
    }
    SpanList *spans = area->m_currentSpans;
    drawer.setLinesAndSpans(area->m_currentLines, spans->m_lineFirst, spans->m_lineLast, 0, 0, spans->m_right,
                        Min(area->m_spans->m_height, spans->m_height) - 1);
    if (colorTable != NULL)
        drawer.m_colorTable = colorTable;
    SLPFrame *frames = (SLPFrame *)(m_data + 1);
    drawer.drawFrame(m_data, x - frames[frame].hotspotX, y - frames[frame].hotspotY, frames[frame].width,
                        frames[frame].height, frames[frame].commandTable, frames[frame].outlineTable,
                        g_shapeDrawFlags & 3);
    return true;
}

// 0x45a7d0
bool TShape::shape_minmax(int *left, int *top, int *right, int *bottom, int frame)
{
    if (m_loaded && frame >= 0 && frame < m_frameCount) {
        *left = -m_frames[frame].hotspotX;
        *top = -m_frames[frame].hotspotY;
        *right = m_frames[frame].width - m_frames[frame].hotspotX - 1;
        *bottom = m_frames[frame].height - m_frames[frame].hotspotY - 1;
        return true;
    }
    *left = 0;
    *top = 0;
    *right = 0;
    *bottom = 0;
    return false;
}

// 0x45a860
// The frame drawn mirrored, by the renderer or the drawer of 8-bit frames
// (with the drawing flag 2). The drawer is made with the caller's options;
// the lines and spans are set up on the drawer at 0xada128, not on it.
bool TShape::shape_mirror(TDrawArea *area, int x, int y, int frame, unsigned char *colorTable,
                          const ShapeDrawOptions *options)
{
    ShapeDrawer drawer = ShapeDrawer(*options);
    if (frame < 0 || frame >= m_frameCount || !m_loaded)
        return false;
    SLPFrame *header = (SLPFrame *)(m_data + 1) + frame;
    if (g_shapeDrawRenderer != 0) {
        g_shapeRenderer->addFrame(m_data, header, g_shapeDrawUnk1, header->hotspotX - header->width + x,
                                      y - header->hotspotY, g_shapeDrawFlags | 2, colorTable,
                                      drawer.m_options.m_playerColor, g_shapeDrawUnk2, g_shapeDrawUnk3, this, frame);
        return true;
    }
    if (g_shapeDrawFlags & 4) {
        drawer.m_options.m_hatch[0] = 0xffffff;
        drawer.m_options.m_hatch[1] = 0xffff00ff;
        drawer.m_options.m_hatch[2] = 0xffffff;
        drawer.m_options.m_hatch[3] = 0xffff00ff;
        drawer.m_options.m_hatchFill[0] = 0;
        drawer.m_options.m_hatchFill[1] = 0;
        drawer.m_options.m_hatchFill[2] = 0;
        drawer.m_options.m_hatchFill[3] = 0;
    }
    if (g_shapeDrawFlags & 8) {
        unsigned int value = (unsigned char)(g_shapeDrawFlags >> 4);
        value = value << 16 | value;
        drawer.m_options.m_hatch[0] = 0xff00ff00;
        drawer.m_options.m_hatch[1] = 0xff00ff;
        drawer.m_options.m_hatch[2] = 0xff00ff00;
        drawer.m_options.m_hatch[3] = 0xff00ff;
        drawer.m_options.m_hatchFill[0] = value;
        drawer.m_options.m_hatchFill[1] = value << 8;
        drawer.m_options.m_hatchFill[2] = value;
        drawer.m_options.m_hatchFill[3] = value << 8;
    }
    SpanList *spans = area->m_currentSpans;
    g_shapeDrawer.setLinesAndSpans(area->m_currentLines, spans->m_lineFirst, spans->m_lineLast, 0, 0, spans->m_right,
                              Min(area->m_spans->m_height, spans->m_height) - 1);
    if (colorTable != NULL)
        drawer.m_colorTable = colorTable;
    SLPFrame *frames = (SLPFrame *)(m_data + 1);
    drawer.drawFrame(m_data, frames[frame].hotspotX - frames[frame].width + x, y - frames[frame].hotspotY,
                        frames[frame].width, frames[frame].height, frames[frame].commandTable,
                        frames[frame].outlineTable, g_shapeDrawFlags & 1 | 2);
    return true;
}

// 0x45aa20
int shape_check_pixel32(const SLPHeader *data, const SLPFrame *frame, int x, int y, bool mirrored, bool includeOutline)
{
    if (frame == NULL || data == NULL || x < 0 || y < 0 || x >= frame->width || y >= frame->height)
        return 0;
    const unsigned char *base = (const unsigned char *)data;
    const SLPOutline *outline = (const SLPOutline *)(base + frame->outlineTable) + y;
    int pixel = (unsigned short)outline->left;
    if (x < pixel || x >= frame->width - (unsigned short)outline->right)
        return 1;
    int result = 3;
    const unsigned char *command = base + ((const unsigned int *)(base + frame->commandTable))[y];
    for (;;) {
        if (pixel >= frame->width || x < pixel)
            return 0;
        unsigned char code = *command++;
        int count;
        switch (code & 0xf) {
        case 0:
        case 4:
        case 8:
        case 12:
            pixel += code >> 2;
            if (x < pixel)
                return result;
            command += (code >> 2) * 4;
            break;
        case 1:
        case 5:
        case 9:
        case 13:
            pixel += code >> 2;
            if (x < pixel)
                return 2;
            break;
        case 2:
            count = (code & 0xf0) << 4 | *command;
            pixel += count;
            if (x < pixel)
                return result;
            command += count * 4 + 1;
            break;
        case 3:
            count = (code & 0xf0) << 4 | *command++;
            pixel += count;
            if (x < pixel)
                return 2;
            break;
        case 6:
            count = code >> 4;
            if (count == 0)
                count = *command++;
            pixel += count;
            if (x < pixel)
                return result;
            command += count;
            break;
        case 7:
            count = code >> 4;
            if (count == 0)
                count = *command++;
            pixel += count;
            if (x < pixel)
                return result;
            command += 4;
            break;
        case 10:
            count = code >> 4;
            if (count == 0)
                count = *command++;
            pixel += count;
            if (x < pixel)
                return result;
            command++;
            break;
        case 11:
            count = code >> 4;
            if (count == 0)
                count = *command++;
            pixel += count;
            if (x < pixel)
                return 4;
            break;
        case 14:
            switch (code) {
            case 0x0e:
                if (mirrored) {
                    result = 2;
                    continue;
                }
                break;
            case 0x1e:
                if (mirrored)
                    break;
                result = 2;
                continue;
            case 0x2e:
            case 0x3e:
                break;
            case 0x4e:
            case 0x6e:
                if (!includeOutline)
                    result = 2;
                if (x == pixel)
                    return result;
                pixel++;
                break;
            case 0x5e:
            case 0x7e:
                count = *command++;
                if (!includeOutline)
                    result = 2;
                pixel += count;
                if (x < pixel)
                    return result;
                break;
            case 0x8e:
                pixel += *command * 2 - 1;
                if (x < pixel)
                    return result;
                command += *command + 1;
                break;
            case 0x9e:
                pixel += *command;
                if (x < pixel)
                    return result;
                command += *command * 4 + 1;
                break;
            default:
                return 0;
            }
            break;
        case 15:
            return 1;
        }
        result = 3;
    }
}

// 0x45ad50
int shape_check_pixel(const SLPHeader *data, const SLPFrame *frame, int x, int y, bool mirrored, bool includeOutline)
{
    if (frame == NULL || data == NULL || x < 0 || y < 0 || x >= frame->width || y >= frame->height)
        return 0;
    if ((frame->properties & 7) == 7)
        return shape_check_pixel32(data, frame, x, y, mirrored, includeOutline);
    const unsigned char *base = (const unsigned char *)data;
    const SLPOutline *outline = (const SLPOutline *)(base + frame->outlineTable) + y;
    int pixel = (unsigned short)outline->left;
    if (x < pixel || x >= frame->width - (unsigned short)outline->right)
        return 1;
    int result = 3;
    const unsigned char *command = base + ((const unsigned int *)(base + frame->commandTable))[y];
    for (;;) {
        if (pixel >= frame->width || x < pixel)
            return 0;
        unsigned char code = *command++;
        int count;
        switch (code & 0xf) {
        case 0:
        case 4:
        case 8:
        case 12:
            pixel += code >> 2;
            if (x < pixel)
                return result;
            command += code >> 2;
            break;
        case 1:
        case 5:
        case 9:
        case 13:
            pixel += code >> 2;
            if (x < pixel)
                return 2;
            break;
        case 2:
            count = (code & 0xf0) << 4 | *command;
            pixel += count;
            if (x < pixel)
                return result;
            command += count + 1;
            break;
        case 3:
            count = (code & 0xf0) << 4 | *command++;
            pixel += count;
            if (x < pixel)
                return 2;
            break;
        case 6:
            count = code >> 4;
            if (count == 0)
                count = *command++;
            pixel += count;
            if (x < pixel)
                return result;
            command += count;
            break;
        case 7:
        case 10:
            count = code >> 4;
            if (count == 0)
                count = *command++;
            pixel += count;
            if (x < pixel)
                return result;
            command++;
            break;
        case 11:
            count = code >> 4;
            if (count == 0)
                count = *command++;
            pixel += count;
            if (x < pixel)
                return 4;
            break;
        case 14:
            switch (code) {
            case 0x0e:
                if (mirrored) {
                    result = 2;
                    continue;
                }
                break;
            case 0x1e:
                if (mirrored)
                    break;
                result = 2;
                continue;
            case 0x2e:
            case 0x3e:
                break;
            case 0x4e:
            case 0x6e:
                if (!includeOutline)
                    result = 2;
                if (x == pixel)
                    return result;
                pixel++;
                break;
            case 0x5e:
            case 0x7e:
                count = *command++;
                if (!includeOutline)
                    result = 2;
                pixel += count;
                if (x < pixel)
                    return result;
                break;
            case 0x8e:
                pixel += *command * 2 - 1;
                if (x < pixel)
                    return result;
                command += *command + 1;
                break;
            default:
                return 0;
            }
            break;
        case 15:
            return 1;
        }
        result = 3;
    }
}
