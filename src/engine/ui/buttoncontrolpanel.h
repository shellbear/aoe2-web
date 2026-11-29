// buttoncontrolpanel.h: a button of the interface (ButtonControlPanel, by
// RTTI): a control that runs a function and plays a sound when the left
// button is let go over it. It is drawn in one of three states, up, down or
// with the mouse over it, by its subclass (ButtonDrawableControlPanel draws a
// picture for each). A button of type 1 or 2 can be checked, which shows it
// down while the mouse is not over it.
//
// Original path: not known; engine/ui/buttoncontrolpanel.h is provisional,
// after the class. Its functions lie in engine/ui/buttoncontrolpanel.cpp, the
// first file of the interface's panels (from 0x476f70). The names of the
// functions and members are ours, chosen to sort where the executable has
// them.

#pragma once

#include <stddef.h>

#include <functional>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/sound/staticsoundtrigger.h"
#include "engine/ui/controlpanel.h"

class ButtonControlPanel : public ControlPanel {
public:
    // The states a button is drawn in (draw_state).
    enum State {
        UP = 0,
        DOWN = 1,
        OVER = 2,
    };

    // A button of a type (1 and 2 can be checked) at a rectangle in its
    // parent, running `action` with the sound when it is clicked.
    ButtonControlPanel(Panel *parent, int type, ui::Rect rect, std::function<void()> action,
                       const ref_ptr<SoundTrigger> &sound);                     // 0x476f70
    // Tells a click that is running the action that the button is gone.
    ~ButtonControlPanel() override;                                             // 0x477080

    // Draws the button in the state the mouse and the check give it.
    void draw() override;                                                       // slot 15, 0x4772f0
    // Letting the left button go over the button clicks it.
    int mouse_left_up_action(int x, int y, int control, int shift) override;    // slot 39, 0x4773e0
    // Draws the button in a State.
    virtual void draw_state(int state) = 0;                                     // slot 52

    // Runs the action, if there is one; true when the action destroyed the
    // button.
    bool click();                                                               // 0x477220
    void set_checked(bool checked);                                             // 0x477450

    std::function<void()> m_action;         // +0x140
    int m_type;                             // +0x168
    bool m_checked;                         // +0x16c
    // +0x170: while click runs the action, the flag the destructor sets.
    bool *m_destroyed;
    ref_ptr<SoundTrigger> m_sound;          // +0x174, played on a click
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ButtonControlPanel, m_action) == 0x140, "");
static_assert(offsetof(ButtonControlPanel, m_type) == 0x168, "");
static_assert(offsetof(ButtonControlPanel, m_checked) == 0x16c, "");
static_assert(offsetof(ButtonControlPanel, m_destroyed) == 0x170, "");
static_assert(offsetof(ButtonControlPanel, m_sound) == 0x174, "");
static_assert(sizeof(ButtonControlPanel) == 0x178, "");
#endif
