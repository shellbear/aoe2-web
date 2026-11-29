// tribepanelbutton.cpp: a button of the game screen's interface
// (tribepanelbutton.h).
//
// Original path: not known (provisional). The file lies at 0x711e50 to
// 0x712b70; the functions are in address order.

#include "game/ui/tribepanelbutton.h"

#include <string.h>

#include "colortable.h"
#include "engine/core/strformat.h"
#include "engine/core/timesystem.h"
#include "engine/render/drawarea.h"
#include "engine/render/shape.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/looks.h"
#include "engine/ui/textdrawable.h"
#include "engine/ui/textstyle.h"
#include "game/game.h"
#include "game/ui/gamescreen.h"
#include "game/world/worldplayer.h"
#include "tvw_dmap.h"
#include "ucs2utf8.h"
#include "keptoutofline.h"

// Defined here.

// The formatting into a buffer the executable expands, with a size of 0x1000
// whatever the buffer's (as game/ui/gamescreen.cpp's).
static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, 0x1000, format, 1, arguments);
}

// 0x711e50
// 0.93: the executable stores its zeroes as constants where this build keeps
// a zero in a register; the calls and the stores match.
TRIBE_Panel_Button::TRIBE_Panel_Button(TDrawArea *area, Panel *parent, ref_ptr<SoundTrigger> sound,
                                       const ui::Font *font, TShape *shape)
    : ButtonPanel(parent, ui::Rect(0, 0, 0, 0), ButtonLook(), sound, -1), m_drawStyle(0), m_shape(shape),
      m_colorTable(0), m_face(0)
{
    m_text[0] = '\0';
    m_text2[0] = '\0';
    m_hasCommand = 0;
    m_wholeRectangle = 0;
    m_highlighted = false;
    m_numberMode = 0;
    m_number = 0;
    m_commandDisabled = 0;
    m_hotKeyCommand = 0;
    m_hasHitArea = false;
    m_animated = false;
    unk_0xb29 = false;
    unk_0xb30 = 0;
    m_animating = false;
    m_animationStep = 0;
    m_restFace = -1;
    m_lastAnimationTime = 0;
    m_animationInterval = 100;
    m_focused = 0;
    m_usesFocusFace = 0;
    m_focusFace = -1;
    SetFont(font);
}

// 0x712020 (deleting)
// The compiler's destructor, left implicit (no declaration in the class):
// the executable has only the deleting one, scored against it. An empty one
// declared, even `inline` here (lever dv), stored the virtual table once
// more (0.98); the implicit one is exact.
KEPT_OUT_OF_LINE_CALLED(TRIBE_Panel_Button::~TRIBE_Panel_Button);

// 0x712080
// ui::Rect's (engine/reflect/pending.h), whose copy lies here.
RECT ui::Rect::toRECT() const
{
    RECT rect;
    SetRect(&rect, x, y, width + x, height + y);
    return rect;
}

// 0x7120b0
// The game screen's own buttons (m_drawStyle 100) are drawn as ButtonPanel's.
// The others: the button's shape (its frame one on while it is down; a
// button of the game screen itself drawn twice, 14 pixels up and left, then
// clipped to its 37 pixels square), then the picture of its state (or of
// state 0) inside its edge, hatched while it is disabled or m_commandDisabled is
// set, in the viewed player's colours; or else, without a picture, the
// first state's text in white; then its number (m_number), outlined, while
// m_numberMode asks for it (2: only when above 0).
// TODO(decomp): the first state's text is drawn on two lines (at 3 and 19)
// when its second line is empty, and only its first line (at 12) when the
// second is not, kept.
// 0.79 (screen code, two attempts): the calls, their arguments, the tests and
// the stores match in order; the executable keeps its locals in other frame
// slots (the drawing options at -0x68, one rectangle for the clip and the
// edge) and loads the arguments of the first shape's draws in another order.
// The game screen's test `!=` first (ifflip).
void TRIBE_Panel_Button::draw()
{
    if (m_drawStyle == 100) {
        ButtonPanel::draw();
        return;
    }
    ShapeDrawOptions options;
    if (m_shape != NULL && m_face != -1 && m_renderArea->Lock("tpnl_btn::draw") != NULL) {
        if (m_parent != g_gameScreen)
            m_shape->shape_draw(m_renderArea, m_rect.x, m_rect.y, (m_down != 0) + m_face, NULL, &options);
        else {
            m_shape->shape_draw(m_renderArea, m_rect.x - 14, m_rect.y - 14, (m_down != 0) + m_face, NULL,
                                &options);
            m_renderArea->SetClipRect(m_rect.x, m_rect.y, m_rect.x + 0x25, m_rect.y + 0x25);
            m_shape->shape_draw(m_renderArea, m_rect.x, m_rect.y, (m_down != 0) + m_face, NULL, &options);
            ui::Rect area = m_rect;
            RECT whole = area.toRECT();
            m_renderArea->SetClipRect(&whole);
        }
        m_renderArea->Unlock("tpnl_btn::draw");
    }
    int state = 0;
    if (m_state > 0 && m_states[m_state].frame >= 0)
        state = m_state;
    if (m_states[0].picture.pointer != NULL && m_states[state].frame >= 0) {
        if (m_renderArea->Lock("tpnl_btn::draw3") != NULL) {
            short frame = (short)m_states[state].frame;
            RECT rect;
            SetRect(&rect, m_rect.x, m_rect.y, m_rect.width + m_rect.x, m_rect.height + m_rect.y);
            int x;
            int y;
            if (m_down == 0) {
                x = m_rect.x + 2;
                y = m_rect.y + 2;
                m_renderArea->SetClipRect(rect.left + 2, rect.top + 2, rect.right - 2, rect.bottom - 2);
            }
            else {
                x = m_rect.x + 3;
                y = m_rect.y + 3;
                m_renderArea->SetClipRect(rect.left + 3, rect.top + 3, rect.right - 2, rect.bottom - 3);
            }
            if (!m_enabled || m_commandDisabled != 0) {
                g_shapeDrawFlags = 1;
                options.m_hatch[0] = 0xff00ff;
                options.m_hatch[1] = 0xff00ff00;
                options.m_hatch[2] = 0xff00ff;
                options.m_hatch[3] = 0xff00ff00;
                options.m_hatchFill[0] = 0;
                options.m_hatchFill[1] = 0;
                options.m_hatchFill[2] = 0;
                options.m_hatchFill[3] = 0;
            }
            unsigned char *colorTable;
            if (g_game->getViewedPlayer()->m_displayColor == NULL)
                colorTable = NULL;
            else {
                options.m_playerColor = (unsigned char)g_game->getViewedPlayer()->m_displayColor->m_playerColorBase;
                colorTable = reinterpret_cast<unsigned char *>(m_colorTable);
            }
            m_states[0].picture.pointer->shape_draw(m_renderArea, x, y, frame, colorTable, &options);
            if (!m_enabled || m_commandDisabled != 0)
                g_shapeDrawFlags = 0;
            m_renderArea->Unlock("tpnl_btn::draw3");
        }
    }
    else if (m_states[0].text1.Length() > 0) {
        ui::DrawContext context(m_renderArea);
        SetBkMode(context.GetHDC(), TRANSPARENT);
        ui::Color white(0xffffff, false);
        SetTextColor(context.GetHDC(), white.ToColorRef());
        if (m_states[0].text2.Length() > 0) {
            ui::DrawString(&context, m_states[0].text1.cString(), m_states[0].text1.Length(),
                           ui::Position((m_down != 0) + 4 + m_rect.x, m_rect.y + 12 + (m_down != 0)));
        }
        else {
            ui::DrawString(&context, m_states[0].text1.cString(), m_states[0].text1.Length(),
                           ui::Position((m_down != 0) + 4 + m_rect.x, m_rect.y + 3 + (m_down != 0)));
            ui::DrawString(&context, m_states[0].text2.cString(), m_states[0].text2.Length(),
                           ui::Position((m_down != 0) + 4 + m_rect.x, m_rect.y + 19 + (m_down != 0)));
        }
        SelectClipRgn(m_renderArea->m_dc, NULL);
    }
    if (m_numberMode != 0 && (m_number > 0 || m_numberMode != 2)) {
        ui::DrawContext context(m_renderArea);
        context.SetClip(get_rect());
        char text[12];
        formatText(text, "%d", m_number);
        ui::TextStyle style(ui::Color(0xffffff, false), g_uiColors[ColorPreset::Black], ui::TextStyle::Outlined);
        style.DrawString(&context, text, strlen(text),
                         ui::Position((m_down != 0) + 3 + m_rect.x, m_rect.y + 2 + (m_down != 0)));
    }
}

// 0x712700
void TRIBE_Panel_Button::setHighlighted()
{
    m_highlighted = true;
}

// 0x712710
// An animated button (m_animated) that was hit (m_animating) steps through the
// 20 frames after its own, one each m_animationInterval milliseconds, then rests.
// The clock is TimeSystem::GetMilliseconds (0x4706d0).
int TRIBE_Panel_Button::handle_update()
{
    if (m_animated && m_animating && TimeSystem::GetMilliseconds() - m_lastAnimationTime > (unsigned int)m_animationInterval) {
        m_face = m_restFace + m_animationStep;
        if (++m_animationStep >= 20) {
            m_animationStep = 0;
            m_animating = false;
            m_face = m_restFace;
        }
        m_lastAnimationTime = TimeSystem::GetMilliseconds();
    }
    return 0;
}

// 0x712790
// Inside its area (m_hitArea when it has one, Panel's test otherwise) and
// on its picture's frame, unless it is highlighted and the game screen's
// minimap takes the point; the face follows (the frame after the rest's or
// the focus's while the pointer is in).
// `onPicture` declared at the top (declup.py).
bool TRIBE_Panel_Button::is_inside(int x, int y, bool needInput)
{
    int onPicture = 1;
    int inside;
    if (m_hasHitArea)
        inside = x >= m_hitArea.left && y >= m_hitArea.top && x < m_hitArea.right && y < m_hitArea.bottom ? 1 : 0;
    else
        inside = Panel::is_inside(x, y, needInput);
    if (m_shape != NULL) {
        if (m_restFace != -1)
            onPicture = m_shape->shape_check(x - m_rect.x, y - m_rect.y, m_restFace, false, false, true);
        else if (m_face != -1)
            onPicture = m_shape->shape_check(x - m_rect.x, y - m_rect.y, m_face, false, false, true);
    }
    if (inside && onPicture) {
        if (m_highlighted) {
            TRIBE_Diamond_Map_View *map = static_cast<GameScreen *>(m_parent)->m_mapView;
            if (map != NULL && map->is_inside(x, y, true))
                return false;
        }
        if (m_animated && !m_animating)
            setFace(m_restFace + 1);
        if (m_usesFocusFace != 0)
            setFace(m_focusFace + 1);
        return true;
    }
    if (m_animated && !m_animating)
        setFace(m_restFace);
    if (m_usesFocusFace != 0) {
        if (m_focused != 0) {
            setFace(m_focusFace);
            return false;
        }
        setFace(m_restFace);
    }
    return false;
}

// 0x712910
// The game screen's buttons (m_drawStyle 100) are ButtonPanel's; the others
// must be inside, and on their picture's frame when only the picture is the
// button: hitting it starts the animation.
int TRIBE_Panel_Button::is_inside_picture(int x, int y)
{
    if (m_drawStyle == 100)
        return ButtonPanel::is_inside_picture(x, y);
    if (!is_inside(x, y, true))
        return 0;
    if (m_wholeRectangle == 0 && m_shape != NULL) {
        int frame = m_restFace;
        if (frame != -1 || (frame = m_face) != -1) {
            if (!m_shape->shape_check(x - m_rect.x, y - m_rect.y, frame, false, false, true))
                return 0;
            m_animating = true;
        }
    }
    return 1;
}

// 0x7129b0
// Exact; the function table counts applyFocus's bytes into it.
void TRIBE_Panel_Button::on_focus(unsigned char focused)
{
    applyFocus(focused);
}

// 0x7129c0
void TRIBE_Panel_Button::applyFocus(int focused)
{
    int face = focused != 0 ? m_focusFace : m_restFace;
    m_focused = focused != 0;
    m_face = face;
}

// 0x712a10
void TRIBE_Panel_Button::setFace(int face)
{
    if (m_face != face)
        m_face = face;
}

// 0x712a30
void TRIBE_Panel_Button::setNumberMode(int value)
{
    if (m_numberMode != value)
        m_numberMode = value;
}

// 0x712a50
void TRIBE_Panel_Button::setNumbers(int value, int other)
{
    if (m_number != value)
        m_number = value;
    if (m_stockAmount != other)
        m_stockAmount = other;
}

// 0x712a80
// The copy is the game's CopyText<1024> (0x664dc0), which cuts a long text.
void TRIBE_Panel_Button::setText2(const char *text)
{
    if (text == NULL) {
        m_text2[0] = '\0';
        return;
    }
    CopyText(m_text2, text, 0x400);
    m_text2[0x3ff] = '\0';
}

// 0x712af0
void TRIBE_Panel_Button::setTextId(int textId)
{
    if (textId != 0 && textId != -1) {
        setText(get_text(textId));
        return;
    }
    setText("");
}

// 0x712b30
// The copy is the game's CopyText<256> (0x4fa090), which cuts a long text.
void TRIBE_Panel_Button::setText(const char *text)
{
    if (text == NULL) {
        m_text[0] = '\0';
        return;
    }
    CopyText(m_text, text, 0x100);
    m_text[0xff] = '\0';
}

// 0x7126f0
void TRIBE_Panel_Button::useFocusFace()
{
    m_usesFocusFace = 1;
}

// 0x7129f0
void TRIBE_Panel_Button::setFocusFace(int face)
{
    if (face < 0)
        face = m_restFace;
    m_focusFace = face;
}

// 0x712ac0
void TRIBE_Panel_Button::setRestFace(int face)
{
    if (m_restFace != face || m_face != face) {
        m_restFace = face;
        m_face = face;
    }
}
