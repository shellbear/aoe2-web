// buttonpanel.cpp: a button of the interface (buttonpanel.h).
//
// Original path: not known (provisional, after the class). The unit runs
// from 0x477930 to 0x47a0f0: ButtonDrawableControlPanel's file lies in front,
// ControlPanel's constructor (0x47a0f0) starts the next. Its functions lie in
// the order of their decorated names: the constructors (the button's, then
// ButtonState's and the copy of the look's pair, which the compiler keeps
// out of line for the arrays), the destructors (the array of states, the
// button, ButtonState, PanelPosition and ui::ShapeImageDrawable, the last
// three out-of-line copies of inline ones), the deleting destructor, the
// members with a capital initial, the four lambdas' std::function
// implementations, then the members in lower case; the names here are chosen
// to sort there. The virtual functions that override Panel's keep Panel's
// names, which do not all sort where they lie (mouse_right_down_action and
// mouse_right_up_action lie in front of key_down_action).
//
// In the unit but not written here, as the compiler writes them: 0x477dc0
// (std::array<ButtonState, 9>'s destructor), 0x4780d0 (ui::ShapeImageDrawable's
// destructor), 0x478130 (the deleting destructor), 0x4789c0 to 0x478b40 (the
// lambdas' std::function implementations, whose _Delete_this is folded into
// 0x478a40), 0x479f30 (std::vector<ControlPanel *>::_Emplace_reallocate,
// which controlpanel.cpp's add_linked_control calls).

#include "engine/ui/buttonpanel.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <array>
#include <functional>
#include <string>
#include <utility>

#include <windows.h>

#include "Decomp/Placeholders.h"
#include "engine/core/refcounted.h"
#include "engine/core/timesystem.h"
#include "engine/localization/common/utf8conversion.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/pending.h"
#include "engine/render/shape.h"
#include "engine/strings/strings.h"
#include "engine/ui/border.h"
#include "engine/ui/drawable.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/font.h"
#include "engine/ui/panel.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/shapeimagedrawable.h"
#include "engine/ui/standardcursors.h"
#include "engine/ui/textdrawable.h"
#include "engine/ui/textstyle.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "keptoutofline.h"

// Defined here.

// 0x477930
// Over a button the mouse is the hand (cursor 3).
ButtonPanel::ButtonPanel(Panel *parent, const ui::Rect &rect, const ButtonLook &style, ref_ptr<SoundTrigger> sound,
                         int notifyId)
    : Panel(parent, PanelPosition(rect)),
      m_alternateNotifyId(0),
      m_alternateNotifyValue(0),
      m_type(NORMAL),
      m_sound(),
      m_wholeRectangle(1),
      m_inverted(0),
      m_textCenterX(-1),
      m_textCenterY(-1),
      m_font(),
      m_stateCount(1),
      m_state(0),
      m_down(0),
      m_radioButtons(NULL),
      m_radioCount(0),
      m_downTime(0),
      m_hotKey(0),
      m_hotKeyShift(0),
      m_hotKeyControl(0),
      m_hotKeyAlt(0),
      m_visualStyle(style),
      m_downKey(0),
      unk_0x594(-1),
      m_rightButtonEnabled(false),
      m_pressedOffset(true),
      m_onToggle(),
      m_onClick(),
      m_destroyed(NULL),
      m_drawable()
{
    m_cursor = StandardCursors::Get()->GetCursor(3).pointer;
    m_drawType = 0;
    set_sound(std::move(sound));
    for (int state = 0; state < 9; state++)
        set_notify_info(state, notifyId, 0);
}

// 0x477c20
ButtonState::ButtonState() : picture(), frame(-1), text1(), text2(), notifyId(0), notifyValue(0)
{
}

// 0x477d50
// The copy of ButtonLook's pair (the compiler's, looks.h), kept out of
// line here.
KEPT_OUT_OF_LINE_CALLED(ButtonLook::ButtonStateLook::ButtonStateLook);

// 0x477e10, 0x478130 (deleting)
ButtonPanel::~ButtonPanel()
{
    if (m_destroyed != NULL)
        *m_destroyed = true;
    if (m_radioButtons != NULL) {
        free(m_radioButtons);
        m_radioButtons = NULL;
    }
}

// 0x477fa0
// ButtonState's destructor (the compiler's), kept out of line here.
KEPT_OUT_OF_LINE_CALLED(ButtonState::~ButtonState);

// 0x478010
// PanelPosition's destructor (inline in panelposition.h), likewise.
KEPT_OUT_OF_LINE_CALLED(PanelPosition::~PanelPosition);

// 0x478160
// The parent hears UP, then CLICKED, unless the button is gone.
bool ButtonPanel::Activate(int alternate)
{
    int id;
    int value;
    if (alternate && (m_alternateNotifyId != 0 || m_alternateNotifyValue != 0)) {
        id = m_alternateNotifyId;
        value = m_alternateNotifyValue;
    }
    else if (m_type == RADIO) {
        id = m_states[0].notifyId;
        value = m_states[0].notifyValue;
    }
    else {
        id = m_states[m_state].notifyId;
        value = m_states[m_state].notifyValue;
    }
    if (m_type == MULTI_STATE) {
        if (m_state == m_stateCount - 1)
            set_state(0);
        else
            set_state(m_state + 1);
        if (OnToggle(m_state != 0))
            return true;
    }
    else if (m_type == RADIO) {
        set_radio_button();
        if (OnClick())
            return true;
    }
    else if (m_type == NORMAL) {
        if (OnClick())
            return true;
    }
    if (m_parent == NULL)
        return false;
    if (Notify([this, id, value] { m_parent->action(this, UP, id, value); }))
        return true;
    return Notify([this, id, value] { m_parent->action(this, CLICKED, id, value); });
}

// 0x478330
// A step back: the parent hears RIGHT_UP, then RIGHT_CLICKED.
bool ButtonPanel::ActivateBack(int alternate)
{
    int id;
    int value;
    if (alternate && (m_alternateNotifyId != 0 || m_alternateNotifyValue != 0)) {
        id = m_alternateNotifyId;
        value = m_alternateNotifyValue;
    }
    else {
        id = m_states[m_state].notifyId;
        value = m_states[m_state].notifyValue;
    }
    if (m_type == MULTI_STATE) {
        if (m_state < 1)
            set_state(m_stateCount - 1);
        else
            set_state(m_state - 1);
        if (OnToggle(m_state != 0))
            return true;
    }
    else if (m_type == RADIO)
        set_radio_button();
    if (m_parent == NULL)
        return false;
    if (Notify([this, id, value] { m_parent->action(this, RIGHT_UP, id, value); }))
        return true;
    return Notify([this, id, value] { m_parent->action(this, RIGHT_CLICKED, id, value); });
}

// 0x4784c0
bool ButtonPanel::Notify(std::function<void()> function)
{
    if (function) {
        bool destroyed = false;
        m_destroyed = &destroyed;
        function();
        if (destroyed)
            return true;
        m_destroyed = NULL;
    }
    return false;
}

// 0x478570
bool ButtonPanel::OnClick()
{
    std::function<void()> onClick = m_onClick;
    if (onClick) {
        bool destroyed = false;
        m_destroyed = &destroyed;
        onClick();
        if (destroyed)
            return true;
        m_destroyed = NULL;
    }
    return false;
}

// 0x478640
bool ButtonPanel::OnToggle(bool on)
{
    std::function<void()> onClick = m_onClick;
    std::function<void(bool)> onToggle = m_onToggle;
    bool destroyed;
    if (onToggle) {
        destroyed = false;
        m_destroyed = &destroyed;
        onToggle(on);
    }
    else if (onClick) {
        destroyed = false;
        m_destroyed = &destroyed;
        onClick();
    }
    else
        return false;
    if (destroyed)
        return true;
    m_destroyed = NULL;
    return false;
}

// 0x478790
void ButtonPanel::SetDrawable(ui::Drawable *drawable)
{
    m_drawable = drawable;
}

// 0x4787d0
void ButtonPanel::SetFont(const ui::Font *font)
{
    m_font = font;
}

// 0x478810
void ButtonPanel::SetHighlightColors(int state, const ui::Color &foreground, const ui::Color &background)
{
    m_states[state].textStyles[ButtonState::FOCUSED].m_forgroundColor = foreground;
    m_states[state].textStyles[ButtonState::FOCUSED].m_backgroundColor = background;
}

// 0x478850
void ButtonPanel::SetPressedOffset(bool offset)
{
    m_pressedOffset = offset;
}

// 0x478860
void ButtonPanel::SetStateBorders(const std::array<ref_ptr<ui::Border>, 4> &borders)
{
    m_visualStyle.SetBorders(borders);
}

// 0x478870
void ButtonPanel::SetTextColors(int state, const ui::Color &foreground, const ui::Color &background)
{
    m_states[state].textStyles[ButtonState::NORMAL].m_forgroundColor = foreground;
    m_states[state].textStyles[ButtonState::NORMAL].m_backgroundColor = background;
}

// 0x4788b0
void ButtonPanel::SetTextInfo(const char *text, const ui::Font *font, int x, int y)
{
    set_text_center(x, y);
    set_text(0, text);
    SetFont(font);
}

// 0x4788e0
// 0.90: the executable reads the state as 32 bits, as for the colours'
// setters above (an int there, both exact), but loads it apart from
// its multiplication; an int or unsigned int state gives 0.842.
void ButtonPanel::SetTextStyle(short state, ui::TextStyle style)
{
    m_states[state].textStyles[ButtonState::NORMAL] = style;
}

// 0x478910
// 0.803: the executable copies the four ways counting an index
// up where this build's implicit copy counts down; an index loop over the
// members gave 0.756 (not kept).
void ButtonPanel::SetVisualStyle(const ButtonLook &style)
{
    m_visualStyle = style;
}

// 0x478b50
// The background and the border of the way the button is drawn (up, down,
// disabled, disabled in a state other than 0), the picture of the state (or
// the button's drawable), its two lines of text centred on the text centre,
// and over a disabled button the look's cover.
// 0.845: the text's style picked as a pointer in each
// branch (the executable selects the style's offset, not an index). Left: the
// executable expands the wide string's destructor at the end where this
// build calls it (the compiler's inlining), and the frame's slots.
void ButtonPanel::draw()
{
    ui::DrawContext context(m_renderArea);
    context.SetClip(get_rect());
    int look = 0;
    if (!m_enabled)
        look = (m_state != 0) + 2;
    else if (is_shown_down())
        look = 1;
    m_visualStyle.m_stateLooks[look].m_background.pointer->Draw(&context, get_rect());
    int drawType = m_drawType;
    ButtonState *state = &m_states[m_state];
    ui::Rect area = get_rect();
    if (drawType != 2 && is_shown_down() && m_pressedOffset)
        area = ui::Rect(m_rect.x + 1, m_rect.y - 1, m_rect.width, m_rect.height);
    int frame = state->frame;
    if (is_shown_down() && drawType != 6 && drawType != 7)
        frame++;
    if (state->picture.pointer != NULL) {
        ui::ImagePlacement placement = {0, 1, 1};
        ui::ShapeImageDrawable picture(state->picture, frame, placement);
        picture.Draw(&context, area);
    }
    else if (m_drawable.pointer != NULL)
        m_drawable.pointer->Draw(&context, area);

    int centerX = m_textCenterX;
    if (centerX == -1)
        centerX = m_rect.width / 2;
    int centerY = m_textCenterY;
    if (centerY == -1)
        centerY = m_rect.height / 2;
    ButtonState *textState = &m_states[m_state];
    if (textState->text1.Length() <= 0)
        textState = &m_states[0];
    if (textState->text1.Length() > 0 && m_font.pointer != NULL) {
        std::wstring text;
        Utf8ToWide(textState->text1.cString(), &text);
        const wchar_t *chars = text.c_str();
        unsigned int length = text.length();
        ButtonState &styleState = m_states[m_state];
        ui::TextStyle *style = !m_enabled  ? &styleState.textStyles[ButtonState::DISABLED]
                               : get_focus() ? &styleState.textStyles[ButtonState::FOCUSED]
                                             : &styleState.textStyles[ButtonState::NORMAL];
        context.SetFont(m_font);
        ui::Position size;
        size.x = 0;
        size.y = 0;
        ui::MeasureString(&context, chars, length, &size);
        ui::Position position;
        position.x = m_rect.x - size.x / 2 + centerX;
        if (m_states[m_state].text2.Length() > 0)
            position.y = m_rect.y - m_font.pointer->m_height + centerY;
        else
            position.y = m_rect.y - m_font.pointer->m_height / 2 + centerY;
        if (is_shown_down()) {
            position.x++;
            position.y--;
        }
        style->DrawString(&context, chars, length, position);
        if (textState->text1.Length() > 0) {
            ButtonState *lineState = &m_states[m_state];
            if (lineState->text2.Length() <= 0)
                lineState = &m_states[0];
            Utf8ToWide(lineState->text2.cString(), &text);
            const wchar_t *chars2 = text.c_str();
            unsigned int length2 = text.length();
            ui::Position size2;
            size2.x = 0;
            size2.y = 0;
            ui::MeasureString(&context, chars2, length2, &size2);
            // TODO(decomp): the second line is drawn where the first is.
            ui::Position position2 = position;
            style->DrawString(&context, chars2, length2, position2);
        }
    }

    m_visualStyle.m_stateLooks[look].m_border.pointer->Draw(&context, get_rect());
    if (!m_enabled)
        m_visualStyle.m_disabledOverlay.pointer->Draw(&context, get_rect());
}

// 0x479160
// The hot key presses the button (with Shift, its alternate ids when it has
// some), and takes the focus to it when it is a tab stop.
int ButtonPanel::handle_key_down(int key, short count, int alt, int control, int shift)
{
    if (m_visible && m_enabled && alt == m_hotKeyAlt && control == m_hotKeyControl && m_hotKey != 0 &&
        key == m_hotKey && m_downKey == 0 &&
        (shift == m_hotKeyShift || (shift != 0 && (m_alternateNotifyId != 0 || m_alternateNotifyValue != 0)))) {
        if (m_tabStop && m_parent != NULL && !get_focus())
            m_parent->set_focus_child(this);
        play_sound();
        m_downKey = key;
        m_down = 1;
        m_downTime = TimeSystem::GetMilliseconds();
        if (m_parent != NULL)
            m_parent->action(this, DOWN, m_states[m_state].notifyId, m_states[m_state].notifyValue);
        if (count < 2)
            Activate(GetKeyState(VK_SHIFT) < 0);
        return 1;
    }
    return Panel::handle_key_down(key, count, alt, control, shift);
}

// 0x4792a0
int ButtonPanel::handle_mouse_down(unsigned char button, int x, int y, int control, int shift)
{
    if (m_visible && !is_mouse_captured() && is_inside_picture(x, y))
        return Panel::handle_mouse_down(button, x, y, control, shift);
    return 0;
}

// 0x4792f0
int ButtonPanel::is_inside_picture(int x, int y)
{
    if (!is_inside(x, y, true))
        return 0;
    if (m_wholeRectangle == 0) {
        ButtonState &state = m_states[m_state];
        if (state.picture.pointer != NULL &&
            !state.picture.pointer->shape_check(x - m_rect.x, y - m_rect.y, state.frame, false, false, true))
            return 0;
    }
    return 1;
}

// 0x479370
int ButtonPanel::mouse_right_down_action(int x, int y, int control, int shift)
{
    if (m_enabled && m_rightButtonEnabled) {
        play_sound();
        capture_mouse();
        m_down = 1;
        m_downTime = TimeSystem::GetMilliseconds();
        if (m_parent != NULL)
            m_parent->action(this, RIGHT_DOWN, m_states[m_state].notifyId, m_states[m_state].notifyValue);
        return 1;
    }
    return 0;
}

// 0x4793e0
// A radio button let go of while up and in state 1 stays down.
int ButtonPanel::mouse_right_up_action(int x, int y, int control, int shift)
{
    release_mouse();
    if (m_down != 0) {
        if (m_type != RADIO)
            m_down = 0;
        ActivateBack(shift);
    }
    else if (m_type == RADIO && m_state == 1)
        m_down = 1;
    return 1;
}

// 0x479440
// Enter and Space press the button (it is clicked when the key is let go,
// wnd_proc); the up and down arrows move the focus along the tab order.
int ButtonPanel::key_down_action(int key, short count, int alt, int control, int shift)
{
    if (m_downKey != 0)
        return 0;
    switch (key) {
    case VK_DOWN:
        if (alt == 0 && control == 0 && m_tabStop && m_parent != NULL && m_tabNext != NULL) {
            m_parent->set_focus_child(m_tabNext);
            return 1;
        }
        break;
    case VK_UP:
        if (alt == 0 && control == 0 && m_tabStop && m_parent != NULL && m_tabPrevious != NULL) {
            m_parent->set_focus_child(m_tabPrevious);
            return 1;
        }
        break;
    case VK_RETURN:
    case VK_SPACE:
        if (m_enabled && alt == 0 && control == 0) {
            play_sound();
            m_downKey = key;
            m_down = 1;
            m_downTime = TimeSystem::GetMilliseconds();
            if (m_parent != NULL)
                m_parent->action(this, DOWN, m_states[m_state].notifyId, m_states[m_state].notifyValue);
            return 1;
        }
    default:
        return 0;
    }
    return 1;
}

// 0x479590
int ButtonPanel::mouse_left_dbl_click_action(int x, int y, int control, int shift)
{
    if (m_parent != NULL)
        return m_parent->action(this, DOUBLE_CLICKED, m_states[m_state].notifyId, m_states[m_state].notifyValue);
    return 0;
}

// 0x4795d0
int ButtonPanel::mouse_left_down_action(int x, int y, int control, int shift)
{
    if (!m_enabled)
        return 0;
    if (m_sound.pointer != NULL)
        m_sound.pointer->play();
    capture_mouse();
    m_down = 1;
    m_downTime = TimeSystem::GetMilliseconds();
    if (m_parent != NULL)
        m_parent->action(this, DOWN, m_states[m_state].notifyId, m_states[m_state].notifyValue);
    return 1;
}

// 0x479640
// The button is down while the mouse holding it is over it.
// 0.898: the calls, tests and stores match; the executable reads the state
// (+0x54c) back into a register right after the clock's call and tests the
// register, where this build tests the member again (0.925 with
// /d2SSAOptimizer-; a return of its own after the DOWN call
// changes nothing).
int ButtonPanel::mouse_left_move_action(int x, int y, int control, int shift)
{
    int inside = is_inside(x, y, true) ? 1 : 0;
    if (m_down != inside) {
        m_down = inside;
        if (m_down)
            m_downTime = TimeSystem::GetMilliseconds();
        if (m_parent != NULL) {
            if (m_down)
                m_parent->action(this, DOWN, m_states[m_state].notifyId, m_states[m_state].notifyValue);
            else
                m_parent->action(this, UP, m_states[m_state].notifyId, m_states[m_state].notifyValue);
        }
    }
    return 1;
}

// 0x4796d0
// A press of the hot key that is still held is not clicked again.
int ButtonPanel::mouse_left_up_action(int x, int y, int control, int shift)
{
    release_mouse();
    if (m_down != 0) {
        if (m_type != RADIO)
            m_down = 0;
        if (m_downKey == 0 || m_downKey != m_hotKey)
            Activate(shift);
    }
    else if (m_type == RADIO && m_state == 1)
        m_down = 1;
    return 1;
}

// 0x479740
// As mouse_left_move_action, the same 0.898.
int ButtonPanel::mouse_right_move_action(int x, int y, int control, int shift)
{
    int inside = is_inside(x, y, true) ? 1 : 0;
    if (m_down != inside) {
        m_down = inside;
        if (m_down)
            m_downTime = TimeSystem::GetMilliseconds();
        if (m_parent != NULL) {
            if (m_down)
                m_parent->action(this, RIGHT_DOWN, m_states[m_state].notifyId, m_states[m_state].notifyValue);
            else
                m_parent->action(this, RIGHT_UP, m_states[m_state].notifyId, m_states[m_state].notifyValue);
        }
    }
    return 1;
}

// 0x4797d0
void ButtonPanel::play_sound()
{
    if (m_sound.pointer != NULL)
        m_sound.pointer->play();
}

// 0x4797e0
void ButtonPanel::release_button()
{
    release_mouse();
    m_downKey = 0;
    if (m_down != 0 && m_type != RADIO)
        m_down = 0;
}

// 0x479810
void ButtonPanel::reset_button()
{
    release_mouse();
    m_downKey = 0;
    if (m_down != 0)
        m_down = 0;
}

// 0x479840
// A disabled button takes no mouse input.
void ButtonPanel::set_enabled(bool enabled)
{
    m_enabled = enabled;
    if (!enabled)
        release_button();
    m_handleMouseInput = enabled;
}

// 0x479870
void ButtonPanel::set_face_count(short count)
{
    m_type = MULTI_STATE;
    m_stateCount = count;
}

// 0x479890
void ButtonPanel::set_game_sound(int index)
{
    if (index == -1) {
        m_sound = NULL;
        return;
    }
    m_sound = g_gameSoundEffectsManager->GetSound(index);
}

// 0x479990
void ButtonPanel::set_notify_info(short state, int id, int value)
{
    m_states[state].notifyId = id;
    m_states[state].notifyValue = value;
}

// 0x4799c0
void ButtonPanel::set_picture(int state, ref_ptr<TShape> picture, int frame)
{
    m_states[state].picture = picture;
    m_states[state].frame = frame;
}

// 0x479a50
void ButtonPanel::set_picture(TShape *picture, short frame, int wholeRectangle)
{
    m_wholeRectangle = wholeRectangle;
    set_picture(0, picture, frame);
}

// 0x479ac0
void ButtonPanel::set_radio_button()
{
    for (int i = 0; i < m_radioCount; i++) {
        m_radioButtons[i]->m_down = 0;
        m_radioButtons[i]->set_state(0);
    }
    m_down = 1;
    set_state(1);
}

// 0x479b20
void ButtonPanel::set_radio_info(ButtonPanel **buttons, short count)
{
    m_type = RADIO;
    m_down = 0;
    set_state(0);
    if (m_radioButtons != NULL) {
        free(m_radioButtons);
        m_radioButtons = NULL;
    }
    if (count != 0) {
        m_radioCount = count;
        m_radioButtons = (ButtonPanel **)calloc(count, sizeof(ButtonPanel *));
        for (int i = 0; i < count; i++)
            m_radioButtons[i] = buttons[i];
    }
}

// 0x479bb0
void ButtonPanel::set_sound(ref_ptr<SoundTrigger> sound)
{
    m_sound = std::move(sound);
}

// 0x479c60
void ButtonPanel::set_state(short state)
{
    if (state < 9)
        m_state = state;
}

// 0x479c80
void ButtonPanel::set_text(short state, int stringId)
{
    if (stringId == -2) {
        set_text(state, "");
        return;
    }
    _itoa_s(stringId, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    set_text(state, text != NULL ? text : "");
}

// 0x479ce0
// The text up to a line break is meant to be the first line: it is made as a
// formatted text of the whole text with its length as the argument, which
// keeps the whole text (the line break and the second line too) unless the
// text holds a format. The rest after the line break is the second line, or
// none.
void ButtonPanel::set_text(short state, const char *text)
{
    if (text != NULL && *text != '\0') {
        const char *lineBreak = strchr(text, '\n');
        int length = lineBreak != NULL ? lineBreak - text : strlen(text);
        m_states[state].text1 = String(text, length);
        if (lineBreak != NULL)
            m_states[state].text2 = String(lineBreak + 1);
        else
            m_states[state].text2 = String();
    }
}

// 0x479e70
void ButtonPanel::set_text_center(int x, int y)
{
    m_textCenterX = x;
    m_textCenterY = y;
}

// 0x479e90
// Letting go of the key that holds the button down clicks it, unless it is
// the hot key, which clicked it when it went down.
LRESULT ButtonPanel::wnd_proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_KEYUP || message == WM_SYSKEYUP) {
        int downKey = m_downKey;
        if (downKey != 0 && (int)wParam == downKey) {
            int hotKey = m_hotKey;
            if (downKey == hotKey || hotKey == 0 || downKey == VK_RETURN || downKey == VK_SPACE) {
                m_downKey = 0;
                if (m_type != RADIO)
                    m_down = 0;
                SHORT shiftState = GetKeyState(VK_SHIFT);
                if (downKey != hotKey)
                    Activate(shiftState < 0);
                return 1;
            }
        }
    }
    return Panel::wnd_proc(window, message, wParam, lParam);
}
