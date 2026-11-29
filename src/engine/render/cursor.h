// cursor.h: a cursor of the mouse (Cursor): one frame of a shape of the
// game's data, drawn with a palette into a draw area of its own, which the
// draw system hands the Direct3D device as the pointer's image.
//
// Original path: not known; engine/render/cursor.cpp is provisional (the
// next file, of the sets of cursors, is engine/render/cursorset.cpp, then
// engine/render/drawarea.cpp). The class name is from RTTI (Cursor,
// DeviceResourceUser<Cursor>); the names of the members are ours, CreateArea
// and ReleaseSurface chosen to sort where the executable has them
// (cursor.cpp says how).

#pragma once

#include <stddef.h>

#include <memory>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/render/drawarea.h"
#include "engine/render/drawsystem.h"
#include "engine/render/shape.h"
#include "engine/resource/resourcename.h"

// A cursor (Cursor, by RTTI; 0x48 bytes, a class /sdl zeroes before its
// constructor). The draw system tells it, through the user of the device it
// holds, when the device is lost (it lets go of its area) and when it is back
// (it draws the area again).
class Cursor : public RefCounted {
public:
    // The cursor of a frame of the shape `name`: reads the shape, and draws
    // the frame when that succeeded.
    Cursor(TDrawSystem *drawSystem, ResourceName name, unsigned int frame, ref_ptr<Palette> palette);   // 0x44d090
    // The destructor is the compiler's (not declared): the deleting
    // destructor (0x44d3d0, slot 1) expands it without a virtual table
    // store, which an empty one declared here adds.

    // Draws the frame, with the cursor's palette, into a new area as big as
    // the frame rounded up to powers of two, and keeps the frame's hot spot.
    void CreateArea();                                      // 0x44d4e0
    // Lets go of the area.
    void ReleaseSurface();                                  // 0x44d790

    TDrawSystem *m_drawSystem;                  // +0x8
    unsigned int m_frame;                       // +0xc
    ref_ptr<Palette> m_palette;                 // +0x10
    std::unique_ptr<TDrawArea> m_area;          // +0x14
    POINT m_hotspot;                            // +0x18
    ref_ptr<TShape> m_shape;                    // +0x20
    ResourceName m_name;                        // +0x24
    DeviceResourceUser<Cursor> m_deviceUser;    // +0x3c
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(Cursor, m_drawSystem) == 0x8, "");
static_assert(offsetof(Cursor, m_area) == 0x14, "");
static_assert(offsetof(Cursor, m_hotspot) == 0x18, "");
static_assert(offsetof(Cursor, m_shape) == 0x20, "");
static_assert(offsetof(Cursor, m_name) == 0x24, "");
static_assert(offsetof(Cursor, m_deviceUser) == 0x3c, "");
static_assert(sizeof(Cursor) == 0x48, "");
#endif
