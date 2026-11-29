// listpanel.h: a list of the interface (ListPanel, by RTTI): a text panel
// whose lines are chosen with the mouse or the keys (the arrows, the pages,
// Home and End, and the first letter of a line), which tells its parent (or
// the functions it is given) when the chosen line changes, when the mouse or
// a key has chosen one, and when one is double clicked or Enter pressed; it
// scrolls itself while the mouse holds it above or below its lines. The
// drop-down lists and the main menu's list of players show one.
//
// Original path: not known; engine/ui/listpanel.h is provisional, after the
// class. Its functions lie in engine/ui/listpanel.cpp (0x4813c0 to 0x482aa0,
// where Panel's file begins; the instances of
// engine/serialize/serializers/stdserializer.h lie in front). The names are
// ours.

#pragma once

#include <stddef.h>

#include <functional>

#include <windows.h>

#include "engine/reflect/pending.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/panel.h"
#include "engine/ui/textpanel.h"

class ListPanel : public TextPanel {
public:
    // A list at a rectangle of its parent, with the hand cursor and a
    // background of the interface's colour (0xada4f0).
    ListPanel(Panel *parent, const ui::Rect &rect);                                     // 0x4813c0
    // Tells a function the list runs that the list is gone.
    ~ListPanel() override;                                                              // 0x481700 (0x481ac0 deleting)

    void draw() override;                                                               // slot 15, 0x481bd0
    int handle_update() override;                                                       // slot 17, 0x481db0
    int mouseWheelAction(const MouseWheel &wheel) override;                             // slot 32, 0x482690
    int mouse_move_action(int x, int y, int control, int shift) override;               // slot 35, 0x4825f0
    int mouse_left_down_action(int x, int y, int control, int shift) override;          // slot 36, 0x4824b0
    int mouse_left_move_action(int x, int y, int control, int shift) override;          // slot 38, 0x482500
    int mouse_left_up_action(int x, int y, int control, int shift) override;            // slot 39, 0x4825c0
    int mouse_left_dbl_click_action(int x, int y, int control, int shift) override;     // slot 40, 0x482450
    int key_down_action(int key, short count, int alt, int control, int shift) override; // slot 46, 0x482290
    int char_action(int key, short count) override;                                     // slot 47, 0x482030

    // Runs a function the list may not survive with a line; true when the
    // list is gone.
    bool Notify(std::function<void(int)> function, int line);                          // 0x481af0
    // Draws the border of the list's state around the chosen line, when it
    // is shown.
    void draw_selection(ui::DrawContext *context);                                      // 0x481d40
    bool get_scroll_while_held();                                                       // 0x481da0
    // Chooses the line under a point of the window (select_line).
    void select_line_at(const ui::Position &point);                                     // 0x481e80
    // The chosen line is told (the function, or else the parent's action
    // with the line): that the choice changed (select_line: m_onDoubleClick,
    // or action 1), that the mouse (value 1) or a key (2) chose it
    // (m_onSelect, or action 2 with the value), that it was double clicked or
    // Enter pressed (m_onRelease, or action 3). notify_double_click,
    // notify_release and their functions were named before their callers
    // were written: the names do not fit what calls them.
    void notify_double_click();                                                         // 0x481eb0
    void notify_select(int value);                                                      // 0x481f70
    // Chooses a line and scrolls to it. `how` is a TextPanel::Scroll: to
    // `line` (SCROLL_TO), or a line or a page down or up from the chosen one,
    // or the first or the last line; going down (up) from a choice off the
    // lines shown starts from the last (first) line shown. Nothing for a
    // line -1. A new choice is told (notify_double_click) to a list with a
    // parent.
    void select_line(int how, int line, bool redraw);                                   // 0x4826e0
    void notify_release();                                                              // 0x482970
    void set_select_on_move(bool select);                                               // 0x482a30
    void set_scroll_while_held(bool scroll);                                            // 0x482a40
    // Whether an empty line is drawn as a line across, and in which colour
    // of the palette.
    void set_separators(bool separators, int color);                                    // 0x482a50
    // The help of the chosen line becomes the list's rollover help.
    void set_help_from_selection();                                                     // 0x482a70

    std::function<void(int)> m_onSelect;            // +0x210
    std::function<void(int)> m_onRelease;           // +0x238, a line double clicked, or Enter
    std::function<void(int)> m_onDoubleClick;       // +0x260, the choice changed
    // +0x288: while a function the list runs runs, the flag the destructor
    // sets.
    bool *m_destroyed;
    bool m_selectOnMove;                            // +0x28c, the line under the mouse is chosen as it moves
    DWORD m_lastScroll;                             // +0x290, when the list last scrolled while held
    int m_scrollInterval;                           // +0x294, 50 ms
    // +0x298, +0x299: the mouse holds the list above, or below, its lines,
    // and every m_scrollInterval it scrolls a line up, or down
    // (handle_update).
    bool m_scrollingUp;
    bool m_scrollingDown;
    bool m_scrollWhileHeld;                         // +0x29a, true
    bool m_separators;                              // +0x29b, empty lines drawn as a line across
    int m_separatorColor;                           // +0x29c, a palette index
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ListPanel, m_onSelect) == 0x210, "");
static_assert(offsetof(ListPanel, m_onRelease) == 0x238, "");
static_assert(offsetof(ListPanel, m_onDoubleClick) == 0x260, "");
static_assert(offsetof(ListPanel, m_destroyed) == 0x288, "");
static_assert(offsetof(ListPanel, m_lastScroll) == 0x290, "");
static_assert(offsetof(ListPanel, m_scrollingUp) == 0x298, "");
static_assert(offsetof(ListPanel, m_scrollWhileHeld) == 0x29a, "");
static_assert(offsetof(ListPanel, m_separatorColor) == 0x29c, "");
static_assert(sizeof(ListPanel) == 0x2a0, "");
#endif
