// cursor.cpp: a cursor of the mouse (cursor.h).
//
// Original path: not known (provisional). The unit runs from 0x44d090 to
// 0x44d9a0, its functions in the order of their decorated names: Cursor's
// constructor, then the destructors the compiler kept out of line for
// unwinding, the deleting destructors (slot 0 of DeviceResourceUser<Cursor>,
// slot 1 of Cursor), the methods (DeviceResourceUser<Cursor>'s slot 2,
// CreateArea, its slot 1, ReleaseSurface: the user's slots, named
// AcquireResources and ReleaseResources in drawsystem.h, bound the names of
// the two methods they call), and two instances of std::vector's templates.
// In front of it lies the file of the clipping held for a scope (0x44d010,
// cliprect.cpp); behind it, from 0x44d9a0, the sets of cursors
// (cursorset.cpp), whose first function, std::vector's copy constructor,
// starts the order of names over.
//
// Not written here, as they come from templates, from headers or from the
// compiler:
//   0x44d220   DeviceResourceUser<Cursor>'s destructor (inline in
//              drawsystem.h), kept out of line for unwinding
//   0x44d280   std::unique_ptr<TDrawArea>'s destructor
//   0x44d2a0   DrawAreaLock's destructor (below), kept out of line
//   0x44d2f0   ResourceName's destructor
//   0x44d350   DeviceResourceUser<Cursor>'s deleting destructor (slot 0)
// Cursor's deleting destructor (0x44d3d0, slot 1; ~Cursor is inline) is
// claimed below.
//   0x44d7c0,  std::vector<ref_ptr<Cursor> >::_Emplace_reallocate and
//   0x44d910   _Ucopy (push_back's growth; cursorset.cpp pushes the cursors)

#include "engine/render/cursor.h"

#include <functional>
#include <memory>

#include "engine/core/rect.h"
#include "engine/render/drawarea.h"
#include "engine/render/drawsystem.h"
#include "engine/render/scopedpalette.h"
#include "engine/render/shape.h"
#include "engine/strings/strings.h"
#include "keptoutofline.h"

// Not reconstructed yet.

// A draw area locked for as long as it lives (class name not known; 8 bytes,
// a class /sdl zeroes): unlocked at the end when the lock succeeded. All
// inline; 0x44d2a0 is the destructor kept out of line.
class DrawAreaLock {
public:
    DrawAreaLock(TDrawArea *area) : m_area(area), m_locked(area->Lock(NULL) != NULL) {}
    ~DrawAreaLock()
    {
        if (m_locked) {
            m_locked = false;
            m_area->Unlock(NULL);
        }
    }

    TDrawArea *m_area;      // +0x0
    bool m_locked;          // +0x4
};

// 0x44d090
Cursor::Cursor(TDrawSystem *drawSystem, ResourceName name, unsigned int frame, ref_ptr<Palette> palette)
    : m_drawSystem(drawSystem), m_frame(frame), m_palette(palette), m_area(), m_hotspot{0, 0}, m_shape(), m_name(name),
      m_deviceUser(drawSystem, this)
{
    if (TShape::LoadShared(m_shape, m_name))
        CreateArea();
}

// 0x44d3d0 (deleting)
// The inline destructor, expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(Cursor::~Cursor);

// 0x44d4d0
// DeviceResourceUser<Cursor>'s slot 2 (drawsystem.h): a jump to CreateArea.
template
void DeviceResourceUser<Cursor>::AcquireResources();

// 0x44d4e0
void Cursor::CreateArea()
{
    if (m_shape.pointer == NULL)
        return;
    m_area = std::make_unique<TDrawArea>(String("Mouse Cursor %d", m_frame).cString(), false);
    SLPFrame *frame = &m_shape.pointer->m_frames[m_frame];
    int width = NextPowerOfTwo(frame->width);
    int height = NextPowerOfTwo(frame->height);
    m_area->Init(m_drawSystem, width, height, 1, 0);
    ScopedPalette palette(m_drawSystem, m_palette);
    m_hotspot.x = frame->hotspotX;
    m_hotspot.y = frame->hotspotY;
    m_area->ClearIndex((const RECT *)NULL, 0, false);
    DrawAreaLock lock(m_area.get());
    ShapeDrawOptions options;
    m_shape.pointer->shape_draw(m_area.get(), m_hotspot.x, m_hotspot.y, m_frame, 0, &options);
}

// 0x44d780
// Its slot 1: ReleaseSurface.
template
void DeviceResourceUser<Cursor>::ReleaseResources();

// 0x44d790
void Cursor::ReleaseSurface()
{
    m_area.reset();
}
