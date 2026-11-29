// controlpanel.h: a control of the interface (ControlPanel, by RTTI): a
// panel the left button presses, which holds the mouse while the button is
// down. A control can be linked to others: it is down while any of them is
// down, and the mouse is over it while the mouse is over any of them (a
// button and the label next to it act as one).
//
// Original path: not known; engine/ui/controlpanel.h is provisional, after the
// class. Its functions lie in their own file, engine/ui/controlpanel.cpp,
// between ButtonPanel's file and DialogPanel's. The names of the functions
// and members are ours, chosen to sort where the executable has them
// (controlpanel.cpp says how). The buttons (buttoncontrolpanel.h) and the
// labels (LabelPanel) are controls.

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/reflect/pending.h"
#include "engine/ui/panel.h"

class ControlPanel : public Panel {
public:
    // A control at a fixed rectangle in its parent. The destructor is the
    // compiler's.
    ControlPanel(Panel *parent, const ui::Rect &rect);                          // 0x47a0f0

    // Takes the panel out of the linked controls when it is one of them.
    void child_destroyed(Panel *child) override;                                // slot 50, 0x47a2b0
    // The left button presses the control and takes the mouse; letting it go
    // lets go of both.
    int mouse_left_down_action(int x, int y, int control, int shift) override;  // slot 36, 0x47a3a0
    int mouse_left_up_action(int x, int y, int control, int shift) override;    // slot 39, 0x47a3c0

    // Links another control to this one.
    void add_linked_control(ControlPanel *control);                             // 0x47a280
    // Whether the control or one linked to it is pressed.
    bool is_down();                                                             // 0x47a320
    // Whether the mouse is over the control or over one linked to it.
    bool is_mouse_over();                                                       // 0x47a360

    bool m_down;                                    // +0x130, while the left button holds it
    std::vector<ControlPanel *> m_linkedControls;   // +0x134
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ControlPanel, m_down) == 0x130, "");
static_assert(offsetof(ControlPanel, m_linkedControls) == 0x134, "");
static_assert(sizeof(ControlPanel) == 0x140, "");
#endif
