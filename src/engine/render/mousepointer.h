// mousepointer.h: the mouse pointer (MousePointer): the cursor the pointer
// shows, drawn by the Direct3D device (the draw system's SetCursor and
// ShowCursor) or left to Windows (the arrow), and the pointer held to the
// game's window.
//
// Original path: not known; engine/render/mousepointer.cpp is provisional.
// The class has no virtual function, so no type information names it here;
// MousePointer is the Definitive Edition's name (by RTTI) for the class of
// the same object, made at the same step of the game's setup ("Setting up
// mouse") and given the same first cursor. The member names are ours, chosen
// to sort where the executable has the functions (mousepointer.cpp says how).

#pragma once

#include <stddef.h>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/render/cursor.h"
#include "engine/result.h"

class TDrawSystem;

class MousePointer;
// The mouse pointer (0xad20c0): create makes it, shutdown deletes it.
extern MousePointer *g_mousePointer;

// The mouse pointer (0x14 bytes, a class /sdl zeroes before its constructor).
class MousePointer {
public:
    // A pointer drawn by the device, visible, with no cursor yet; the arrow
    // of Windows kept for the other kind.
    MousePointer(TDrawSystem *drawSystem);                  // 0x456210
    ~MousePointer();                                        // 0x456290

    // Windows' functions of the pointer, as the pointer calls them.
    void GetCursorPos(POINT *point);                        // 0x4562e0
    // The cursor of the window's class (null: none, the device draws it).
    void SetClassCursor(HWND window, HCURSOR cursor);       // 0x4562f0
    void SetCursorPos(int x, int y);                        // 0x456310
    // Puts the pointer in the middle of the window.
    void centerCursor();                                    // 0x456320
    // Holds the pointer inside the window, when the option to (number 4 of
    // the registry's) is on.
    void clipCursor();                                      // 0x456380
    // Makes the game's pointer (g_mousePointer) for a draw system.
    static void create(TDrawSystem *drawSystem);            // 0x4563d0
    // Shows the cursor again: hands it to the device (the panels call it as
    // the mouse moves), or sets the arrow.
    void refresh();                                         // 0x456460
    // Gives the window's class the cursor of the pointer's kind: none when
    // the device draws it, the arrow otherwise.
    void reset();                                           // 0x4564a0
    // A new cursor; nothing happens when it is the one shown.
    void setCursor(ref_ptr<Cursor> cursor);                 // 0x456520
    // Deletes the game's pointer.
    static Result shutdown();                               // 0x4565e0
    // Lets the pointer leave the window again.
    void unclipCursor();                                    // 0x456690

    int m_type;                         // +0x0, 1: the device draws the cursor; otherwise Windows' arrow
    bool m_visible;                     // +0x4
    TDrawSystem *m_drawSystem;          // +0x8
    ref_ptr<Cursor> m_cursor;           // +0xc
    HCURSOR m_arrow;                    // +0x10
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(MousePointer, m_drawSystem) == 0x8, "");
static_assert(offsetof(MousePointer, m_cursor) == 0xc, "");
static_assert(sizeof(MousePointer) == 0x14, "");
#endif
