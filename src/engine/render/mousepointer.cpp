// mousepointer.cpp: the mouse pointer (mousepointer.h).
//
// Original path: not known (provisional). The unit runs from 0x456210 to
// 0x4566a0, between the small file of the requests to hide the pointer
// (engine/render/pointerhider.cpp, 0x4561b0 to 0x45620d, whose global
// 0xad20bc lies just in front of the pointer's) and
// the file of the palette held for a scope (0x4566a0). Its functions lie in
// the order of their decorated names: the constructor and the destructor,
// the three that call Windows (their names, in upper case like Windows', sort
// first), then the others in lower case. MousePointer::create and shutdown
// bound refresh, reset and setCursor (setCursor is the Definitive Edition's
// MousePointer method that takes the first cursor), so their names sort
// between "create" and "shutdown"; unclipCursor, the last, sorts behind.
// Everything in the unit is written here.

#include "engine/render/mousepointer.h"

#include <windows.h>

#include "Decomp/Placeholders.h"
#include "engine/render/drawsystem.h"

// Defined here.

MousePointer *g_mousePointer;

// 0x456210
MousePointer::MousePointer(TDrawSystem *drawSystem) : m_type(1), m_visible(true), m_drawSystem(drawSystem)
{
    m_arrow = LoadCursorW(NULL, MAKEINTRESOURCEW(32512)); // IDC_ARROW
}

// 0x456290
MousePointer::~MousePointer()
{
}

// 0x4562e0
void MousePointer::GetCursorPos(POINT *point)
{
    ::GetCursorPos(point);
}

// 0x4562f0
void MousePointer::SetClassCursor(HWND window, HCURSOR cursor)
{
    SetClassLongW(window, GCL_HCURSOR, (LONG)cursor);
}

// 0x456310
void MousePointer::SetCursorPos(int x, int y)
{
    ::SetCursorPos(x, y);
}

// 0x456320
void MousePointer::centerCursor()
{
    RECT rect;
    GetWindowRect(m_drawSystem->m_window, &rect);
    int x = (rect.right - rect.left) / 2 + rect.left;
    int y = (rect.bottom - rect.top) / 2 + rect.top;
    SetCursorPos(x, y);
}

// 0x456380
void MousePointer::clipCursor()
{
    if (g_registryOptions->getNumberOption(4) != 0) {
        RECT rect;
        GetWindowRect(m_drawSystem->m_window, &rect);
        ClipCursor(&rect);
    }
}

// 0x4563d0
void MousePointer::create(TDrawSystem *drawSystem)
{
    g_mousePointer = new MousePointer(drawSystem);
}

// 0x456460
void MousePointer::refresh()
{
    if (m_type == 1) {
        if (m_cursor.pointer != NULL) {
            m_drawSystem->SetCursor(m_cursor.pointer->m_area.get(), &m_cursor.pointer->m_hotspot);
            m_drawSystem->ShowCursor(m_visible);
        }
    }
    else
        SetCursor(m_arrow);
}

// 0x4564a0
// The position of the pointer in the window is read and not used.
void MousePointer::reset()
{
    if (m_type == 1) {
        SetClassCursor(m_drawSystem->m_window, NULL);
        POINT point;
        GetCursorPos(&point);
        ScreenToClient(m_drawSystem->m_window, &point);
        m_drawSystem->ShowCursor(m_visible);
        return;
    }
    SetClassCursor(m_drawSystem->m_window, m_arrow);
}

// 0x456520
void MousePointer::setCursor(ref_ptr<Cursor> cursor)
{
    if (m_cursor.pointer != cursor.pointer) {
        m_cursor = static_cast<ref_ptr<Cursor> &&>(cursor);
        reset();
    }
}

// 0x4565e0
Result MousePointer::shutdown()
{
    delete g_mousePointer;
    g_mousePointer = NULL;
    return Result();
}

// 0x456690
void MousePointer::unclipCursor()
{
    ClipCursor(NULL);
}
