// scrollbarpanel.h: a scroll bar of the interface (ScrollBarPanel, by RTTI),
// the TScrollBarPanel of the original Age of Empires reworked: two arrows at
// its ends, a thumb between them and the two areas on either side of the
// thumb, drawn in a look (ScrollBarLook, looks.h). A press on an arrow moves a
// line, on an area a page, and repeats while it is held; the thumb is
// dragged. A scroll bar of a list (a TextPanel) asks the list to scroll
// (Panel::action, with the request and the position) and the list gives it
// its range and position back; one without a list keeps its own position,
// tells its parent and runs its functions. The vertical slider of the
// options (VerticalSliderPanel, by RTTI) is a scroll bar without a list.
//
// Original path: not known; engine/ui/scrollbarpanel.h is provisional, after
// the class. The functions of both classes lie in
// engine/ui/scrollbarpanel.cpp (0x48ab60 to 0x48c2f0), between the screen
// stack's file and StandardCursors'. The names of the functions and the
// members are ours; the functions' names are chosen to sort where the
// executable has them (scrollbarpanel.cpp says how).

#pragma once

#include <stddef.h>

#include <functional>

#include <windows.h>

#include "engine/reflect/pending.h"
#include "engine/ui/looks.h"
#include "engine/ui/panel.h"

namespace ui {
class DrawContext;
}

// Defined here.

class ScrollBarPanel : public Panel {
public:
    // What scroll does (and what the list is asked to do, as its action):
    // move a line or a page up (left) or down (right), or to a position.
    enum Scroll {
        LINE_UP = 0,
        LINE_DOWN = 1,
        PAGE_UP = 2,
        PAGE_DOWN = 3,
        SCROLL_TO = 4,
    };
    // What the parent is told (Panel::action's second argument), with the
    // position: the position changed, the mouse let go of the bar.
    enum Notification {
        CHANGED = 4,
        RELEASED = 5,
    };
    // The part of the bar the mouse holds (m_held).
    enum Part {
        NONE = 0,
        UP_ARROW = 1,
        DOWN_ARROW = 2,
        THUMB = 3,
        PAGE_UP_AREA = 4,
        PAGE_DOWN_AREA = 5,
    };
    // The way the bar lies (m_barType).
    enum BarType {
        VERTICAL = 0,
        HORIZONTAL = 1,
    };

    // A scroll bar of no list at a fixed rectangle in its parent, with no
    // positions and a look that draws nothing; setup gives it the rest.
    ScrollBarPanel(Panel *parent, const ui::Rect &rect);                                // 0x48ab90
    ~ScrollBarPanel() override;                                                         // 0x48ae70 (0x48af80 deleting)

    // Stores the rectangle and places the parts in it.
    void set_rect(const ui::Rect &rect) override;                                       // slot 1, 0x48c120
    // The background and the border of the look over the whole bar, then
    // the two arrows (down while the mouse holds them) and the thumb.
    void draw() override;                                                               // slot 15, 0x48b120
    // While an arrow or an area is held: the first repeat after a delay,
    // then one every interval.
    int handle_update() override;                                                       // slot 17, 0x48b540
    // A press on a part: an arrow or an area moves at once, the thumb is
    // taken where it is held; the list gets the focus.
    int mouse_left_down_action(int x, int y, int control, int shift) override;          // slot 36, 0x48b790
    // The part held follows the mouse: an arrow or an area stops while the
    // mouse is off it, the thumb is dragged.
    int mouse_left_move_action(int x, int y, int control, int shift) override;          // slot 38, 0x48b990
    // Tells the parent, and lets go.
    int mouse_left_up_action(int x, int y, int control, int shift) override;            // slot 39, 0x48bdc0

    // The look the bar is drawn in (the drop-down list's, the styled
    // panels').
    void SetVisualStyle(const ScrollBarLook &look);                                       // 0x48aff0
    // Places the thumb at its coordinate along the bar, and the two areas
    // on either side of it.
    void calc_thumb_rects();                                                            // 0x48b070
    // Draws an arrow or the thumb in a rectangle: the background and the
    // border of the look's first or second way (moved by one pixel when
    // down).
    void draw_button(ui::DrawContext *context, const ButtonLook &look, bool down, const ui::Rect &rect); // 0x48b330
    // Tells the parent (CHANGED or RELEASED, with the position), then runs
    // m_onChange or m_onRelease with the position.
    void inform(int notification);                                                      // 0x48b6b0
    // Places the arrows, the thumb's track and the areas in the rectangle.
    void place_parts();                                                                 // 0x48be00
    // A Scroll: a list is asked to do it; otherwise the position moves,
    // kept in the range, and when it changed the parent is told.
    void scroll(int how, int position);                                                 // 0x48bf60
    // The position, and the thumb placed for it.
    void set_position(int position);                                                    // 0x48c010
    // The number of positions, and the position.
    void set_range(int count, int position);                                            // 0x48c100
    // The list the bar scrolls (null for none), its number of positions and
    // the way it lies, and the parts placed in the rectangle. The four texts
    // are not read (the drop-down list passes "", the others null). Returns 1.
    int setup(const char *unk1, const char *unk2, const char *unk3, const char *unk4, int unk5, int unk6,
              Panel *list, int count, int barType);                                    // 0x48c140

    // With the position, when it changes (CHANGED) and when the mouse lets
    // go of the bar (RELEASED); the options' sliders set them.
    std::function<void(int)> m_onChange;            // +0x130
    std::function<void(int)> m_onRelease;           // +0x158
    Panel *m_list;                                  // +0x180, the list scrolled, null for none
    int m_count;                                    // +0x184, the number of positions
    int m_position;                                 // +0x188, 0 to m_count - 1
    int m_lineStep;                                 // +0x18c, what an arrow moves
    int m_pageStep;                                 // +0x190, what an area moves
    // +0x194: its first button's look is the up (left) arrow's, the second's
    // the down (right) arrow's, the third's the thumb's.
    ScrollBarLook m_look;
    // +0x208 and +0x20c: setup's fifth and sixth arguments
    // (StyledPanel::create_scrollbar passes the bar's width and height, the
    // drop-down list two values of its own, the slider 0). The first is not
    // read here; set_position adds half the second to the length the thumb
    // moves along.
    int unk_0x208;
    int unk_0x20c;
    // A vertical bar's thumb: its top, between its least and its most, and
    // where the mouse holds it, from its top.
    int m_thumbY;                                   // +0x210
    int m_thumbMinY;                                // +0x214
    int m_thumbMaxY;                                // +0x218
    int m_grabY;                                    // +0x21c
    // The same along a horizontal bar.
    int m_thumbX;                                   // +0x220
    int m_thumbMinX;                                // +0x224
    int m_thumbMaxX;                                // +0x228
    int m_grabX;                                    // +0x22c
    int m_held;                                     // +0x230, a Part
    // +0x234: while the arrow or the area held is pressed (the mouse on
    // it).
    int m_pressed;
    // +0x238: where the mouse was, in the window (moved with the thumb when
    // the position moves it).
    int m_mouseX;
    int m_mouseY;                                   // +0x23c
    // +0x240: 0, then 1 while the first repeat waits, 2 while the press
    // repeats.
    int m_repeat;
    DWORD m_repeatTime;                             // +0x244, when the press last moved
    DWORD m_repeatInterval;                         // +0x248, 100 ms
    DWORD m_repeatDelay;                            // +0x24c, 250 ms before the first repeat
    // The parts, in the window: the arrows, the thumb, and the areas above
    // (left of) and below (right of) the thumb.
    RECT m_upRect;                                  // +0x250
    RECT m_downRect;                                // +0x260
    RECT m_thumbRect;                               // +0x270
    RECT m_pageUpRect;                              // +0x280
    RECT m_pageDownRect;                            // +0x290
    int m_barType;                                  // +0x2a0, a BarType
};

// The options' vertical sliders (StyledPanel::create_vert_slider), a scroll
// bar without a list. The destructor is the compiler's (0x48c230 deleting).
class VerticalSliderPanel : public ScrollBarPanel {
public:
    VerticalSliderPanel(Panel *parent, const ui::Rect &rect);                           // 0x48c1c0

    // A vertical bar of `count` positions, moved by the steps; the two last
    // values are stored. Returns 1 (0 when ScrollBarPanel's setup fails,
    // which it does not).
    int setup(const char *unk1, const char *unk2, int unk3, int count, int lineStep, int pageStep, int unk7,
              int unk8);                                                                // 0x48c290

    // +0x2a8 and +0x2ac: setup's last two arguments (1 and 0 at first, and
    // from StyledPanel::create_vert_slider); not read here.
    int unk_0x2a8;
    int unk_0x2ac;
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ScrollBarPanel, m_onChange) == 0x130, "");
static_assert(offsetof(ScrollBarPanel, m_onRelease) == 0x158, "");
static_assert(offsetof(ScrollBarPanel, m_list) == 0x180, "");
static_assert(offsetof(ScrollBarPanel, m_position) == 0x188, "");
static_assert(offsetof(ScrollBarPanel, m_look) == 0x194, "");
static_assert(offsetof(ScrollBarPanel, unk_0x208) == 0x208, "");
static_assert(offsetof(ScrollBarPanel, m_thumbY) == 0x210, "");
static_assert(offsetof(ScrollBarPanel, m_thumbX) == 0x220, "");
static_assert(offsetof(ScrollBarPanel, m_held) == 0x230, "");
static_assert(offsetof(ScrollBarPanel, m_repeat) == 0x240, "");
static_assert(offsetof(ScrollBarPanel, m_repeatDelay) == 0x24c, "");
static_assert(offsetof(ScrollBarPanel, m_upRect) == 0x250, "");
static_assert(offsetof(ScrollBarPanel, m_pageDownRect) == 0x290, "");
static_assert(offsetof(ScrollBarPanel, m_barType) == 0x2a0, "");
static_assert(sizeof(ScrollBarPanel) == 0x2a8, "");
static_assert(offsetof(VerticalSliderPanel, unk_0x2a8) == 0x2a8, "");
static_assert(sizeof(VerticalSliderPanel) == 0x2b0, "");
#endif
