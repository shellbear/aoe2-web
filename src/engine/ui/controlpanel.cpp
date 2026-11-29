// controlpanel.cpp: a control of the interface (controlpanel.h).
//
// Original path: not known (provisional, after the class). The unit runs from
// 0x47a0f0 to 0x47a3e0: ButtonPanel's file lies in front (its last function
// is the vector's _Emplace_reallocate, 0x479f30, which add_linked_control
// calls), DialogPanel's constructor (0x47a3e0) starts the next. Its
// functions lie in the order of their decorated names: the constructor, the
// deleting destructor, then the members in lower case; the names here are
// chosen to sort there.
//
// The destructor is the compiler's, which the deleting destructor (0x47a200)
// expands and which is kept out of line in ButtonControlPanel's file
// (0x477130).

#include "engine/ui/controlpanel.h"

#include <stddef.h>

#include <algorithm>
#include <vector>

#include "engine/ui/panel.h"
#include "engine/ui/panelposition.h"
#include "keptoutofline.h"

// 0x47a0f0
ControlPanel::ControlPanel(Panel *parent, const ui::Rect &rect)
    : Panel(parent, PanelPosition(rect)), m_down(false), m_linkedControls()
{
}

// 0x47a200 (deleting)
// The compiler's destructor (implicit), expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(ControlPanel::~ControlPanel);

// 0x47a280
void ControlPanel::add_linked_control(ControlPanel *control)
{
    m_linkedControls.push_back(control);
}

// 0x47a2b0
// Unlike Panel's, the parent is not told.
void ControlPanel::child_destroyed(Panel *child)
{
    std::vector<ControlPanel *>::iterator it = std::find(m_linkedControls.begin(), m_linkedControls.end(), child);
    if (it != m_linkedControls.end())
        m_linkedControls.erase(it);
}

// 0x47a320
bool ControlPanel::is_down()
{
    if (m_down)
        return true;
    for (ControlPanel *control : m_linkedControls) {
        if (control->m_down)
            return true;
    }
    return false;
}

// 0x47a360
bool ControlPanel::is_mouse_over()
{
    Panel *under = get_child_under_mouse();
    if (under == this)
        return true;
    for (ControlPanel *control : m_linkedControls) {
        if (control == under)
            return true;
    }
    return false;
}

// 0x47a3a0
int ControlPanel::mouse_left_down_action(int x, int y, int control, int shift)
{
    m_down = true;
    capture_mouse();
    return 1;
}

// 0x47a3c0
int ControlPanel::mouse_left_up_action(int x, int y, int control, int shift)
{
    release_mouse();
    m_down = false;
    return 0;
}
