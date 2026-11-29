// buttonpanel.h: a button of the interface (ButtonPanel, by RTTI), the
// TButtonPanel of the original Age of Empires reworked: up to nine states,
// each with a picture (a frame of a shape) or a text of two lines, its text
// styles and the action and value it tells its parent; a button can be a
// plain button (type 1), one of a group of radio buttons (type 2) or a
// button that steps through its states (type 3). It is pressed by the left
// button, by the right one when allowed, or by its hot key, plays its sound,
// and draws itself over a background and a border of its style.
//
// Original path: not known; engine/ui/buttonpanel.h is provisional, after the
// class. Its functions lie in engine/ui/buttonpanel.cpp (0x477930 to
// 0x47a0f0). The names of the functions and members are ours, chosen to sort
// where the executable has them (buttonpanel.cpp says how).

#pragma once

#include <stddef.h>

#include <array>
#include <functional>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/sound/staticsoundtrigger.h"
#include "engine/strings/strings.h"
#include "engine/ui/border.h"
#include "engine/ui/drawable.h"
#include "engine/ui/font.h"
#include "engine/ui/looks.h"
#include "engine/ui/panel.h"
#include "engine/ui/textstyle.h"

class TShape;

// Defined here.

// The look and the message of one state of a button. 0x70 bytes. Its
// destructor is the compiler's (kept out of line in buttonpanel.cpp for the
// button's array, 0x477fa0); its constructor is not inline here, so that
// the files that include this header need not know TShape.
struct ButtonState {
    // The styles of the text (TextStyles).
    enum {
        NORMAL = 0,
        FOCUSED = 1,
        DISABLED = 2,
    };

    ButtonState();                      // 0x477c20

    ref_ptr<TShape> picture;            // +0x0, null for none
    int frame;                          // +0x4, of the picture
    String text1;                       // +0x8, the first line
    String text2;                       // +0x14, the second line
    ui::TextStyle textStyles[3];        // +0x20, normal, while the button has the focus, disabled
    // +0x68: what the button tells its parent in this state (Panel::action's
    // two values).
    int notifyId;
    int notifyValue;                    // +0x6c
};

class ButtonPanel : public Panel {
public:
    // The types of button (m_type).
    enum Type {
        NORMAL = 1,
        RADIO = 2,
        MULTI_STATE = 3,
    };
    // What a button tells its parent (Panel::action's second argument),
    // with the id and the value of its state.
    enum Notification {
        CLICKED = 1,
        DOWN = 2,
        UP = 3,                         // also when the mouse leaves it while held
        RIGHT_CLICKED = 4,
        RIGHT_DOWN = 5,
        RIGHT_UP = 6,
        DOUBLE_CLICKED = 7,
    };

    // A button of type NORMAL at a fixed rectangle in its parent, of a
    // style, with a sound, telling its parent `notifyId` in every state.
    ButtonPanel(Panel *parent, const ui::Rect &rect, const ButtonLook &style, ref_ptr<SoundTrigger> sound,
                int notifyId);                                                          // 0x477930
    // Tells a click that is running an action that the button is gone.
    ~ButtonPanel() override;                                                            // 0x477e10

    void set_enabled(bool enabled) override;                                            // slot 7, 0x479840
    void draw() override;                                                               // slot 15, 0x478b50
    LRESULT wnd_proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) override;  // slot 18, 0x479e90
    int handle_key_down(int key, short count, int alt, int control, int shift) override; // slot 21, 0x479160
    int handle_mouse_down(unsigned char button, int x, int y, int control, int shift) override; // slot 27, 0x4792a0
    int mouse_left_down_action(int x, int y, int control, int shift) override;          // slot 36, 0x4795d0
    int mouse_left_move_action(int x, int y, int control, int shift) override;          // slot 38, 0x479640
    int mouse_left_up_action(int x, int y, int control, int shift) override;            // slot 39, 0x4796d0
    int mouse_left_dbl_click_action(int x, int y, int control, int shift) override;     // slot 40, 0x479590
    int mouse_right_down_action(int x, int y, int control, int shift) override;         // slot 41, 0x479370
    int mouse_right_move_action(int x, int y, int control, int shift) override;         // slot 43, 0x479740
    int mouse_right_up_action(int x, int y, int control, int shift) override;           // slot 44, 0x4793e0
    int key_down_action(int key, short count, int alt, int control, int shift) override; // slot 46, 0x479440
    // Shows a state (0 to 8).
    virtual void set_state(short state);                                                // slot 52, 0x479c60
    // Whether a point of the window is on the button: in its rectangle, and
    // on its picture unless the whole rectangle counts.
    virtual int is_inside_picture(int x, int y);                                        // slot 53, 0x4792f0

    // A click: a step of a MULTI_STATE button (forward, or back for
    // ActivateBack), the press of a radio button, the actions, then the
    // parent is told (the alternate ids with Shift, when there are some).
    // True when the button is gone.
    bool Activate(int alternate);                                                       // 0x478160
    bool ActivateBack(int alternate);                                                   // 0x478330
    // Runs a function the button may not survive; true when the button is
    // gone (and so for OnClick and OnToggle).
    bool Notify(std::function<void()> function);                                        // 0x4784c0
    // Runs m_onClick; and m_onToggle with the state, or m_onClick without one.
    bool OnClick();                                                                     // 0x478570
    bool OnToggle(bool on);                                                             // 0x478640
    void SetDrawable(ui::Drawable *drawable);                                           // 0x478790
    void SetFont(const ui::Font *font);                                                       // 0x4787d0
    void SetHighlightColors(int state, const ui::Color &foreground, const ui::Color &background); // 0x478810
    void SetPressedOffset(bool offset);                                                 // 0x478850
    void SetStateBorders(const std::array<ref_ptr<ui::Border>, 4> &borders);            // 0x478860
    void SetTextColors(int state, const ui::Color &foreground, const ui::Color &background); // 0x478870
    // The text of state 0, its font, and where its centre is (-1 for the
    // middle of the button).
    void SetTextInfo(const char *text, const ui::Font *font, int x, int y);                   // 0x4788b0
    void SetTextStyle(short state, ui::TextStyle style);                                // 0x4788e0
    void SetVisualStyle(const ButtonLook &style);                                      // 0x478910
    void play_sound();                                                                  // 0x4797d0
    // Lets go of the mouse and of the button (a radio button stays down).
    void release_button();                                                              // 0x4797e0
    void reset_button();                                                                // 0x479810
    // Makes the button MULTI_STATE, with `count` states.
    void set_face_count(short count);                                                   // 0x479870
    // The sound of the game's sounds (GameSoundEffectsManager), -1 for none.
    void set_game_sound(int index);                                                     // 0x479890
    void set_notify_info(short state, int id, int value);                               // 0x479990
    // A frame of a shape for a state; the second makes it the button's
    // shape for state 0, and says whether the whole rectangle is the button.
    void set_picture(int state, ref_ptr<TShape> picture, int frame);                    // 0x4799c0
    void set_picture(TShape *picture, short frame, int wholeRectangle);                 // 0x479a50
    // Presses this radio button and lets go of the others of its group.
    void set_radio_button();                                                            // 0x479ac0
    // Makes the button RADIO, in a group of `count` buttons.
    void set_radio_info(ButtonPanel **buttons, short count);                            // 0x479b20
    void set_sound(ref_ptr<SoundTrigger> sound);                                        // 0x479bb0
    // A text of the game's string tables (-2 for none), and a text; a line
    // break splits it into the two lines.
    void set_text(short state, int stringId);                                           // 0x479c80
    void set_text(short state, const char *text);                                       // 0x479ce0
    void set_text_center(int x, int y);                                                 // 0x479e70

    // The function a click runs (inline: the drop-down list's constructor
    // expands it, the copy assignment of std::function it calls being
    // 0x4667c0).
    void set_on_click(const std::function<void()> &onClick) { m_onClick = onClick; }

    // Whether the button is drawn down (m_down, the other way round when
    // inverted).
    bool is_shown_down() const { return (m_inverted == 0 && m_down != 0) || (m_inverted != 0 && m_down == 0); }

    int m_alternateNotifyId;                    // +0x130, told instead with Shift when not 0
    int m_alternateNotifyValue;                 // +0x134
    int m_type;                                 // +0x138, a Type
    ref_ptr<SoundTrigger> m_sound;              // +0x13c
    std::array<ButtonState, 9> m_states;        // +0x140
    int unk_0x530;                              // +0x530
    // +0x534: whether the whole rectangle is the button (otherwise only the
    // picture is).
    int m_wholeRectangle;
    int m_inverted;                             // +0x538, drawn down while up and the reverse
    int m_textCenterX;                          // +0x53c, -1 for the middle
    int m_textCenterY;                          // +0x540
    ref_ptr<const ui::Font> m_font;             // +0x544
    short m_stateCount;                         // +0x548
    short m_state;                              // +0x54a
    int m_down;                                 // +0x54c
    ButtonPanel **m_radioButtons;               // +0x550, malloc'd
    short m_radioCount;                         // +0x554
    DWORD m_downTime;                           // +0x558
    int m_hotKey;                               // +0x55c, 0 for none
    int m_hotKeyShift;                          // +0x560
    int m_hotKeyControl;                        // +0x564
    int m_hotKeyAlt;                            // +0x568
    ButtonLook m_visualStyle;                  // +0x56c
    int m_downKey;                              // +0x590, the key holding the button down
    int unk_0x594;                              // +0x594, -1
    bool m_rightButtonEnabled;                  // +0x598
    int m_drawType;                             // +0x59c
    bool m_pressedOffset;                       // +0x5a0, the text moves while the button is down
    std::function<void(bool)> m_onToggle;       // +0x5a8
    std::function<void()> m_onClick;            // +0x5d0
    // +0x5f8: while a function the button runs runs, the flag the
    // destructor sets.
    bool *m_destroyed;
    ref_ptr<ui::Drawable> m_drawable;           // +0x5fc, drawn when the state has no picture
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ButtonState, text1) == 0x8, "");
static_assert(offsetof(ButtonState, textStyles) == 0x20, "");
static_assert(offsetof(ButtonState, notifyId) == 0x68, "");
static_assert(sizeof(ButtonState) == 0x70, "");
static_assert(offsetof(ButtonPanel, m_type) == 0x138, "");
static_assert(offsetof(ButtonPanel, m_states) == 0x140, "");
static_assert(offsetof(ButtonPanel, m_wholeRectangle) == 0x534, "");
static_assert(offsetof(ButtonPanel, m_font) == 0x544, "");
static_assert(offsetof(ButtonPanel, m_stateCount) == 0x548, "");
static_assert(offsetof(ButtonPanel, m_down) == 0x54c, "");
static_assert(offsetof(ButtonPanel, m_downTime) == 0x558, "");
static_assert(offsetof(ButtonPanel, m_visualStyle) == 0x56c, "");
static_assert(offsetof(ButtonPanel, m_downKey) == 0x590, "");
static_assert(offsetof(ButtonPanel, m_pressedOffset) == 0x5a0, "");
static_assert(offsetof(ButtonPanel, m_onToggle) == 0x5a8, "");
static_assert(offsetof(ButtonPanel, m_onClick) == 0x5d0, "");
static_assert(offsetof(ButtonPanel, m_destroyed) == 0x5f8, "");
static_assert(sizeof(ButtonPanel) == 0x600, "");
#endif
