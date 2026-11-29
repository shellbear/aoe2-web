// pointerhider.cpp: a request that the mouse pointer be hidden
// (pointerhider.h).
//
// Original path: not known (provisional). The unit runs from 0x4561b0 to
// 0x456210, between the draw system's file (engine/render/drawsystem.cpp,
// whose last function, 0x456130, runs to 0x4561b0) and the mouse pointer's
// (engine/render/mousepointer.cpp, from its constructor at 0x456210); its one
// global is the count (0xad20bc). Its functions follow the order of their
// decorated names: the constructor, the destructor, Hide and Show. Everything
// in the unit is written here.

#include "engine/render/pointerhider.h"

int PointerHider::s_count;          // 0xad20bc

// 0x4561b0
PointerHider::PointerHider(bool hide)
{
    m_hidden = false;
    if (hide)
        Hide();
}

// 0x4561d0
PointerHider::~PointerHider()
{
    Show();
}

// 0x4561e0
void PointerHider::Hide()
{
    if (!m_hidden) {
        m_hidden = true;
        s_count++;
    }
}

// 0x456200
void PointerHider::Show()
{
    if (m_hidden)
        s_count--;
}
