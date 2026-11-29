// looks.h: what the interface's panels are drawn with, by state: the look of
// a button (ButtonLook), the borders and backgrounds of a text panel
// (TextPanelLook), the look of a scroll bar (ScrollBarLook) and that of a
// drop-down list (DropDownLook).
//
// Original path and names: not known. The classes have no virtual functions,
// so RTTI does not name them, and nothing else in the executable does;
// engine/ui/looks.h is provisional, after what they hold. They keep their
// placeholder names (after their constructors), and their members and
// functions keep theirs where the panels' files use them. Their functions
// lie in four files, one for each class, from 0x470830 to 0x4717a0, each of
// which says how its bounds are found: engine/ui/buttonlook.cpp,
// textlook.cpp, dropdownlook.cpp and scrollbarlook.cpp (provisional names).
// No class declares a destructor or an assignment: theirs are the
// compiler's, kept out of line in the first file that needs them
// (dropdownlook.cpp for the first three's destructors, dropdownpanel.cpp for
// the drop-down list's and for the assignments).

#pragma once

#include <stddef.h>

#include <array>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/ui/border.h"
#include "engine/ui/drawable.h"
#include "engine/ui/nullborder.h"
#include "engine/ui/nulldrawable.h"
#include "engine/ui/textstyle.h"

class TShape;

// Defined here.

// The look of a button, 0x24 bytes: what is drawn over it while it is
// disabled, and a background and a border for each of the four ways it is
// drawn (up, down, disabled, disabled and down: ButtonPanel's draw). It
// draws nothing until it is given more.
struct ButtonLook {
public:
    // A background and a border, 8 bytes. The constructor is inline; its
    // arguments have defaults, so for the look's array the compiler makes
    // the closure that passes them (0x4709c0, `??_F`). The destructor
    // (0x470950) and the copy (0x477d50, engine/ui/buttonpanel.cpp) are the
    // compiler's.
    class ButtonStateLook {
    public:
        ButtonStateLook(ui::Drawable *background = ui::g_nullDrawable.pointer, ui::Border *border = ui::g_nullBorder.pointer)
            : m_background(background), m_border(border)
        {
        }

        ref_ptr<ui::Drawable> m_background;      // +0x0, the background
        ref_ptr<ui::Border> m_border;        // +0x4, the border
    };

    ButtonLook();                                                                      // 0x470830
    // Sets the background of the four ways.
    void SetBackground(ui::Drawable *background);                                        // 0x470cb0
    // Sets the background of one way.
    void SetStateBackground(int index, ui::Drawable *background);                             // 0x470d40
    // Sets the borders of the four ways.
    void SetBorders(const std::array<ref_ptr<ui::Border>, 4> &borders);               // 0x470dd0

    ref_ptr<ui::Drawable> m_disabledOverlay;                  // +0x0, drawn over a disabled button
    std::array<ButtonStateLook, 4> m_stateLooks;             // +0x4, by way of being drawn
};

// The borders of the four ways of a button that draw nothing (0x470a30).
std::array<ref_ptr<ui::Border>, 4> FUN_00470a30();
// The borders of the four ways of a button in six colours (0x470b00): a
// bevel out (up) and in (down), 3 pixels wide when `thick` is not 0 and 2
// otherwise; and while disabled a rectangle of the colour at `colorIndex`,
// `width` wide.
std::array<ref_ptr<ui::Border>, 4> FUN_00470b00(int thick, const std::array<ui::Color, 6> &colors, int colorIndex,
                                                int width);

// The borders and the backgrounds of a text panel in its two states,
// enabled and disabled, 16 bytes; those that draw nothing at first. The
// functions that take a state take `disabled`: 0 for enabled, any other
// value for disabled.
class TextPanelLook {
public:
    TextPanelLook();                                                                      // 0x470e10
    // Draws the background of a state in an area of a context.
    void DrawBackground(int disabled, ui::DrawContext *context, const ui::Rect &area);    // 0x470ea0
    // Draws the border of a state around an area of a context.
    void DrawBorder(int disabled, ui::DrawContext *context, const ui::Rect &area);    // 0x470ec0
    // The background of a state.
    ui::Drawable *GetBackground(int disabled);                                           // 0x470ee0
    // The border of a state.
    ui::Border *GetBorder(int disabled);                                             // 0x470f00
    // Sets the background of both states.
    void SetBackground(ui::Drawable *background);                                        // 0x470f20
    // Sets the background of a state.
    void SetStateBackground(ui::Drawable *background, int disabled);                          // 0x470f70
    // Sets the border of both states.
    void SetBorder(ui::Border *border);                                              // 0x470fd0
    // Sets the border of a state.
    void SetStateBorder(ui::Border *border, int disabled);                                // 0x471020

    ref_ptr<ui::Border> m_enabledBorder;        // +0x0, the border while enabled
    ref_ptr<ui::Border> m_disabledBorder;        // +0x4, the border while disabled
    ref_ptr<ui::Drawable> m_disabledBackground;      // +0x8, the background while disabled
    ref_ptr<ui::Drawable> m_enabledBackground;      // +0xc, the background while enabled
};

// The look of a scroll bar, 0x74 bytes: the looks of its three buttons (up
// arrow, down arrow, thumb: ScrollBarPanel::draw's order), what is drawn
// behind them, and the bar's border. It draws nothing until it is given
// more.
class ScrollBarLook {
public:
    ScrollBarLook();                                                                      // 0x4713e0
    // Sets the pictures, frames of a shape drawn at their own size: what is
    // drawn behind the buttons, in the top left corner, and the background
    // of each button (the same in its four ways), centred.
    void SetBackgrounds(ref_ptr<TShape> shape, int backgroundFrame, int frame1, int frame2, int frame3);  // 0x471470
    // Sets the borders of the buttons to a bevel in six colours (FUN_00470b00,
    // with a rectangle of the colour 1, 2 wide, while disabled), and the
    // bar's to their first (up).
    void SetBorders(int thick, const std::array<ui::Color, 6> &colors);                // 0x4716d0

    ButtonLook m_upArrowLook;                            // +0x0, a button's
    ButtonLook m_downArrowLook;                           // +0x24, a button's
    ButtonLook m_thumbLook;                           // +0x48, a button's
    ref_ptr<ui::Drawable> m_background;             // +0x6c, drawn behind the buttons
    ref_ptr<ui::Border> m_border;                   // +0x70
};

// The look of a drop-down list, 0xf4 bytes: the borders and the backgrounds
// of its text (whose enabled ones serve its list too), the look of its
// button, that of its list's scroll bar, the three styles of its texts and
// the background of its list's chosen line.
class DropDownLook {
public:
    DropDownLook();                                  // 0x471070

    TextPanelLook m_textLook;                            // +0x0, the text's
    ButtonLook m_buttonLook;                           // +0x10, the button's
    ScrollBarLook m_scrollBarLook;                           // +0x34, the scroll bar's
    std::array<ui::TextStyle, 3> m_textStyles;          // +0xa8, the texts' (TextPanel's three)
    ref_ptr<ui::Drawable> m_chosenLineBackground;                 // +0xf0, behind the list's chosen line
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(ButtonLook::ButtonStateLook) == 0x8, "");
static_assert(offsetof(ButtonLook, m_stateLooks) == 0x4, "");
static_assert(sizeof(ButtonLook) == 0x24, "");
static_assert(offsetof(TextPanelLook, m_disabledBackground) == 0x8, "");
static_assert(offsetof(TextPanelLook, m_enabledBackground) == 0xc, "");
static_assert(sizeof(TextPanelLook) == 0x10, "");
static_assert(offsetof(ScrollBarLook, m_downArrowLook) == 0x24, "");
static_assert(offsetof(ScrollBarLook, m_thumbLook) == 0x48, "");
static_assert(offsetof(ScrollBarLook, m_background) == 0x6c, "");
static_assert(offsetof(ScrollBarLook, m_border) == 0x70, "");
static_assert(sizeof(ScrollBarLook) == 0x74, "");
static_assert(offsetof(DropDownLook, m_buttonLook) == 0x10, "");
static_assert(offsetof(DropDownLook, m_scrollBarLook) == 0x34, "");
static_assert(offsetof(DropDownLook, m_textStyles) == 0xa8, "");
static_assert(offsetof(DropDownLook, m_chosenLineBackground) == 0xf0, "");
static_assert(sizeof(DropDownLook) == 0xf4, "");
#endif
