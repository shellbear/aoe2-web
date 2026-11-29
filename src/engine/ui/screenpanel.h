// screenpanel.h: a screen of the interface (ScreenPanel, by RTTI): a styled
// panel without a parent, as large as the area it is designed for, which
// the screen stack shows (screenstack.h). A screen keeps the panel that has
// the mouse, the one that has the keyboard, and its modal panels (its
// dialogs), the topmost first.
//
// Original path: not known; engine/ui/screenpanel.h is provisional, after the
// class. Its functions lie in engine/ui/screenpanel.cpp (0x489b90 to
// 0x48a1d0). The names of its members and functions are ours.

#pragma once

#include <stddef.h>

#include <functional>

#include "engine/core/intrusivelist.h"
#include "engine/core/intrusivetree.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "engine/ui/panel.h"
#include "engine/ui/styledpanel.h"

class FilePath;

class ScreenPanel : public StyledPanel {
public:
    // A screen of a name, designed for an area of a size (0, 0 for the
    // area of the screen); and one designed for 1366 by 768. The screen
    // stack knows it by its name from then on.
    ScreenPanel(const ui::Position &size, const char *name);    // 0x489b90
    ScreenPanel(const char *name);                              // 0x489d50
    // Deletes the screen's children, takes it out of the screen stack, and
    // forgets its modal panels.
    ~ScreenPanel() override;                                    // 0x489dc0

    // Clears the render area with the screens' colour, then draws as a
    // panel does.
    void draw() override;                                       // slot 15, 0x489f80
    // The screen takes the whole area again, and its children find their
    // places.
    void parent_resized(const ui::Rect &area) override;         // slot 19, 0x48a020

    // The topmost modal panel, null for none.
    Panel *get_dialog();                                        // 0x489fc0
    // The panels that have the keyboard and the mouse, null for none.
    Panel *get_keyboard_panel();                                // 0x489fd0
    Panel *get_mouse_panel();                                   // 0x489fe0
    // The screen in front of this one in the stack (nearer the top), null
    // when it is not on the stack.
    ScreenPanel *get_previous_screen();                         // 0x48a000
    // Takes the topmost modal panel off, when it is `panel`, and gives the
    // next one the focus.
    void pop_modal(Panel *panel);                               // 0x48a070
    // Makes a panel the topmost modal panel, with the focus of its parent.
    void push_modal(Panel *panel);                              // 0x48a0d0
    void set_keyboard_panel(Panel *panel);                      // 0x48a130
    void set_mouse_panel(Panel *panel);                         // 0x48a140
    // Sets the screen up from a file's base name and storage point (not
    // reconstructed yet: nothing on the way to the main menu calls it), and
    // from a skin's name, resource and storage point
    // (StyledPanel::set_info_file).
    void setup(const FilePath &file);                           // 0x48a150
    void setup(const char *name, int resourceId, int storagePoint); // 0x48a1c0

    ui::Position m_designSize;                  // +0x234, 0, 0 for the area of the screen
    LocalizedString m_backText;                 // +0x23c, 9306 ("Back")
    Panel *m_mousePanel;                        // +0x250, the panel that has the mouse
    Panel *m_keyboardPanel;                     // +0x254, the panel that has the keyboard
    bool m_stacked;                             // +0x258, while in ScreenStack::m_screens
    IntrusiveList<Panel, &Panel::m_modalLink> m_dialogs;    // +0x25c, the topmost first
    IntrusiveListLink<ScreenPanel> m_stackLink; // +0x264, in ScreenStack::m_screens
    IntrusiveTreeLink m_nameLink;               // +0x26c, in ScreenStack::m_screensByName
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ScreenPanel, m_designSize) == 0x234, "");
static_assert(offsetof(ScreenPanel, m_backText) == 0x23c, "");
static_assert(offsetof(ScreenPanel, m_mousePanel) == 0x250, "");
static_assert(offsetof(ScreenPanel, m_keyboardPanel) == 0x254, "");
static_assert(offsetof(ScreenPanel, m_stacked) == 0x258, "");
static_assert(offsetof(ScreenPanel, m_dialogs) == 0x25c, "");
static_assert(offsetof(ScreenPanel, m_stackLink) == 0x264, "");
static_assert(offsetof(ScreenPanel, m_nameLink) == 0x26c, "");
static_assert(sizeof(ScreenPanel) == 0x27c, "");
#endif
