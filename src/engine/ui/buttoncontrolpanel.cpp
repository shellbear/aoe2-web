// buttoncontrolpanel.cpp: a button of the interface (buttoncontrolpanel.h).
//
// Original path: not known (provisional, after the class). The unit runs from
// 0x476f70 to 0x477460: ImageFileDrawable's file lies in front,
// ButtonDrawableControlPanel's constructor (0x477460) starts the next. Its
// functions lie in the order of their decorated names: the constructor, the
// destructors (the button's, then the copy of ControlPanel's that the
// compiler kept out of line), the deleting destructor, then the members in
// lower case; the names here are chosen to sort there. Being the first file
// to make a panel's virtual table, it also holds the copies of Panel's inline
// virtual functions the linker kept (0x4773a0 to 0x4773d0, folded by their
// bytes, and 0x477430, 0x477440). Panel::handle_user_command (0x4773c0) is
// written here out of line.
//
// In the unit but not written here, as the compiler writes them: the copies
// of Panel's inline functions. ControlPanel's destructor (0x477130), kept
// out of line here, is claimed with KEPT_OUT_OF_LINE.

#include "engine/ui/buttoncontrolpanel.h"

#include <stddef.h>

#include <functional>
#include <utility>

#include "engine/core/refcounted.h"
#include "engine/sound/staticsoundtrigger.h"
#include "engine/ui/controlpanel.h"
#include "keptoutofline.h"

// 0x476f70
ButtonControlPanel::ButtonControlPanel(Panel *parent, int type, ui::Rect rect, std::function<void()> action,
                                       const ref_ptr<SoundTrigger> &sound)
    : ControlPanel(parent, rect),
      m_action(std::move(action)),
      m_type(type),
      m_checked(false),
      m_destroyed(NULL),
      m_sound(sound)
{
}

// 0x477080, 0x4771f0 (deleting)
ButtonControlPanel::~ButtonControlPanel()
{
    if (m_destroyed != NULL)
        *m_destroyed = true;
}

// 0x477130
// ControlPanel's destructor (the compiler's, implicit), kept out of line
// here; the button's destructor calls it (it is not a library
// container's destructor).
KEPT_OUT_OF_LINE_CALLED(ControlPanel::~ControlPanel);

// 0x477220
// The action runs from a copy: it may destroy the button, and the function
// with it.
bool ButtonControlPanel::click()
{
    std::function<void()> action = m_action;
    if (action) {
        bool destroyed = false;
        m_destroyed = &destroyed;
        action();
        if (destroyed)
            return true;
        m_destroyed = NULL;
    }
    return false;
}

// 0x4772f0
void ButtonControlPanel::draw()
{
    bool down = is_down();
    bool over = is_mouse_over();
    int state;
    if (down) {
        if (over) {
            if (m_checked && m_type == 2)
                state = OVER;
            else
                state = DOWN;
        }
        else
            state = m_checked ? DOWN : UP;
    }
    else if (over) {
        if (m_type == 2 || m_type == 1)
            state = m_checked ? DOWN : OVER;
        else
            state = OVER;
    }
    else
        state = m_checked ? DOWN : UP;
    draw_state(state);
}

// 0x4773c0
// Panel's, out of line: the game's screen jumps to it. The linker folded
// every other virtual function of two arguments that returns 0 with it.
int Panel::handle_user_command(WPARAM wParam, LPARAM lParam)
{
    return 0;
}

// 0x4773e0
int ButtonControlPanel::mouse_left_up_action(int x, int y, int control, int shift)
{
    int handled = ControlPanel::mouse_left_up_action(x, y, control, shift);
    if (is_mouse_over()) {
        if (m_sound.pointer != NULL)
            m_sound.pointer->play();
        click();
    }
    return handled;
}

// 0x477440
// Panel::set_enabled (slot 7, inline in panel.h): the copy kept for the
// virtual tables.
KEPT_OUT_OF_LINE(Panel::set_enabled);

// 0x477450
void ButtonControlPanel::set_checked(bool checked)
{
    m_checked = checked;
}
