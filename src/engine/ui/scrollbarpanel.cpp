// scrollbarpanel.cpp: a scroll bar of the interface and the options' vertical
// slider (scrollbarpanel.h).
//
// Original path: not known (provisional, after the class). The unit runs from
// 0x48ab60 to 0x48c2f0: the screen stack's file ends in front of it
// (0x48aad0), StandardCursors' constructor (0x48c2f0) starts the next. Up to
// 0x48c1c0 its functions lie in the order of their decorated names: the
// constructors (an out-of-line copy of ui::Rect's from a RECT, then
// ScrollBarPanel's), the destructors (out-of-line copies of DrawStateSaver's
// and DrawState's around ScrollBarPanel's), the deleting destructor, an
// out-of-line copy of ui::Rect's point test, SetVisualStyle, then the
// members in lower case; the names here are chosen to sort there. Rect's
// point test must then sort in front of SetVisualStyle, and the state's
// destructor (0x48af30) behind ScrollBarPanel's: the names drawcontext.h
// gives DrawStateSaver and DrawState do not. VerticalSliderPanel's three
// functions (0x48c1c0 to 0x48c2f0) start that order again (its constructor,
// its deleting destructor, its setup): they are probably a file of their
// own (verticalsliderpanel.cpp), written here with the class they extend.
//
// In the unit but not written here, as the compiler writes them: 0x48ab60
// (ui::Rect's constructor from a RECT) and 0x48afb0 (its test of a point),
// inline members of the rectangle's class (engine/reflect/pending.h) kept
// out of line, which the compiler calls in handle_update,
// mouse_left_move_action and the last test of mouse_left_down_action and
// expands everywhere else; 0x48ae00 and 0x48af30 (the destructors of
// ui::DrawStateSaver and ui::DrawState, kept out of line for draw_button's
// unwinding). The deleting destructors 0x48af80 and 0x48c230 are
// claimed.

#include "engine/ui/scrollbarpanel.h"

#include <stddef.h>

#include <functional>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/core/timesystem.h"
#include "engine/reflect/pending.h"
#include "engine/ui/border.h"
#include "engine/ui/drawable.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/looks.h"
#include "engine/ui/panel.h"
#include "engine/ui/panelposition.h"
#include "keptoutofline.h"

// Defined here.

// 0x48ab60
// ui::Rect's constructor from a RECT (inline in engine/reflect/pending.h):
// the copy this file calls.
KEPT_OUT_OF_LINE_CALLED(ui::Rect::Rect);

// 0x48ab90
ScrollBarPanel::ScrollBarPanel(Panel *parent, const ui::Rect &rect)
    : Panel(parent, PanelPosition(rect)),
      m_onChange(),
      m_onRelease(),
      m_list(NULL),
      m_count(0),
      m_position(0),
      m_lineStep(0),
      m_pageStep(0),
      m_look(),
      unk_0x208(0),
      unk_0x20c(0),
      m_thumbY(0),
      m_thumbMinY(0),
      m_thumbMaxY(0),
      m_grabY(0),
      m_thumbX(0),
      m_thumbMinX(0),
      m_thumbMaxX(0),
      m_grabX(0),
      m_held(NONE),
      m_pressed(0),
      m_mouseX(0),
      m_mouseY(0),
      m_repeat(0),
      m_repeatTime(0),
      m_repeatInterval(100),
      m_repeatDelay(250),
      m_barType(VERTICAL)
{
    SetRect(&m_upRect, 0, 0, 0, 0);
    SetRect(&m_downRect, 0, 0, 0, 0);
    SetRect(&m_thumbRect, 0, 0, 0, 0);
    SetRect(&m_pageUpRect, 0, 0, 0, 0);
    SetRect(&m_pageDownRect, 0, 0, 0, 0);
}

// 0x48ae70, 0x48af80 (deleting)
ScrollBarPanel::~ScrollBarPanel()
{
}

// 0x48afb0
// ui::Rect::Contains (inline in engine/reflect/pending.h), likewise.
KEPT_OUT_OF_LINE(ui::Rect::Contains);

// 0x48aff0
void ScrollBarPanel::SetVisualStyle(const ScrollBarLook &look)
{
    m_look = look;
}

// 0x48b070
// The thumb is as long as the bar is wide, less 5.
void ScrollBarPanel::calc_thumb_rects()
{
    if (m_barType == HORIZONTAL) {
        m_thumbRect.left = m_thumbX;
        m_thumbRect.right = m_thumbX + m_rect.height - 5;
        m_pageUpRect.left = m_upRect.right + 1;
        m_pageUpRect.right = m_thumbX - 1;
        m_pageDownRect.left = m_thumbRect.right + 1;
        m_pageDownRect.right = m_downRect.left - 1;
    }
    else {
        m_thumbRect.top = m_thumbY;
        m_thumbRect.bottom = m_thumbY + m_rect.width - 5;
        m_pageUpRect.top = m_upRect.bottom + 1;
        m_pageUpRect.bottom = m_thumbY - 1;
        m_pageDownRect.top = m_thumbRect.bottom + 1;
        m_pageDownRect.bottom = m_downRect.top - 1;
    }
}

// 0x48b120
void ScrollBarPanel::draw()
{
    ui::DrawContext context(m_renderArea);
    context.SetClip(get_rect());
    m_look.m_background.pointer->Draw(&context, get_rect());
    m_look.m_border.pointer->Draw(&context, get_rect());
    draw_button(&context, m_look.m_upArrowLook, m_held == UP_ARROW && m_pressed != 0,
                ui::Rect(m_upRect));
    draw_button(&context, m_look.m_downArrowLook, m_held == DOWN_ARROW && m_pressed != 0,
                ui::Rect(m_downRect));
    draw_button(&context, m_look.m_thumbLook, false,
                ui::Rect(m_thumbRect));
}

// 0x48b330
// The context's state is put back after. Same 0.93 (with an
// if/else in place of a ternary): the executable copies the chosen
// rectangle into a temporary in each arm, then into the area, where this
// build's optimizer joins the arms (0.997 with /d2SSAOptimizer-).
void ScrollBarPanel::draw_button(ui::DrawContext *context, const ButtonLook &look, bool down, const ui::Rect &rect)
{
    ui::Rect area;
    if (down)
        area = ui::Rect(rect.x + 1, rect.y - 1, rect.width, rect.height);
    else
        area = rect;
    ButtonLook::ButtonStateLook face = look.m_stateLooks[down];
    ui::DrawStateSaver saved(context);
    context->SetClip(area);
    face.m_background.pointer->Draw(context, area);
    face.m_border.pointer->Draw(context, area);
}

// 0x48b540
// A page repeats until the thumb reaches the mouse.
int ScrollBarPanel::handle_update()
{
    if (m_repeat == 1) {
        DWORD now = TimeSystem::GetMilliseconds();
        if (now - m_repeatTime >= m_repeatDelay) {
            m_repeat = 2;
            m_repeatTime = now - m_repeatInterval;
        }
    }
    else if (m_repeat == 2 && m_pressed != 0) {
        DWORD now = TimeSystem::GetMilliseconds();
        if (now - m_repeatTime >= m_repeatInterval) {
            m_repeatTime = now;
            switch (m_held) {
            case UP_ARROW:
                scroll(LINE_UP, 0);
                break;
            case DOWN_ARROW:
                scroll(LINE_DOWN, 0);
                break;
            case PAGE_UP_AREA:
                if (ui::Rect(m_pageUpRect).Contains(ui::Position(m_mouseX, m_mouseY)))
                    scroll(PAGE_UP, 0);
                else {
                    m_pressed = 0;
                    m_repeat = 0;
                }
                break;
            case PAGE_DOWN_AREA:
                if (ui::Rect(m_pageDownRect).Contains(ui::Position(m_mouseX, m_mouseY)))
                    scroll(PAGE_DOWN, 0);
                else {
                    m_pressed = 0;
                    m_repeat = 0;
                }
                break;
            }
        }
    }
    return 0;
}

// 0x48b6b0
void ScrollBarPanel::inform(int notification)
{
    m_parent->action(this, notification, m_position, 0);
    // TODO(decomp): two empty functions the executable makes here and keeps
    // in its exception states to the end, never used: the source had them,
    // for a reason not known. Same 0.80 (ehstates.py): the
    // executable destroys both at the end (each one's _Impl tested, its
    // slot 4 called) as if it could not tell they stay empty; this build
    // drops both destructors and the state 1 between them. The
    // executable picks the handler's _Impl by the notification (+0x154 or
    // +0x17c) and calls its slot 2 once, as a reference to one of the two
    // chosen by a ternary would; written so (0.730, the locals' destructors
    // still dropped), reverted. The locals' states are 1 and 3 with 2
    // unbuilt between them: a conditional temporary the executable kept.
    std::function<void(int)> unused1;
    std::function<void(int)> unused2;
    if (notification == CHANGED) {
        if (m_onChange)
            m_onChange(m_position);
    }
    else if (m_onRelease)
        m_onRelease(m_position);
}

// 0x48b790
int ScrollBarPanel::mouse_left_down_action(int x, int y, int control, int shift)
{
    capture_mouse();
    if (ui::Rect(m_upRect).Contains(ui::Position(x, y))) {
        m_held = UP_ARROW;
        m_pressed = 1;
        scroll(LINE_UP, 0);
    }
    else if (ui::Rect(m_downRect).Contains(ui::Position(x, y))) {
        m_held = DOWN_ARROW;
        m_pressed = 1;
        scroll(LINE_DOWN, 0);
    }
    else if (ui::Rect(m_thumbRect).Contains(ui::Position(x, y))) {
        if (m_barType == HORIZONTAL) {
            m_grabX = x - m_thumbX;
            m_held = THUMB;
        }
        else {
            m_grabY = y - m_thumbY;
            m_held = THUMB;
        }
    }
    else if (ui::Rect(m_pageUpRect).Contains(ui::Position(x, y))) {
        m_held = PAGE_UP_AREA;
        m_pressed = 1;
        scroll(PAGE_UP, 0);
    }
    else if (ui::Rect(m_pageDownRect).Contains(ui::Position(x, y))) {
        m_held = PAGE_DOWN_AREA;
        m_pressed = 1;
        scroll(PAGE_DOWN, 0);
    }
    else
        m_held = NONE;
    if (m_held != NONE) {
        if (m_list != NULL && m_list->m_tabStop != 0 && m_list->m_parent != NULL)
            m_list->m_parent->set_focus_child(m_list);
        m_mouseX = x;
        m_mouseY = y;
        m_repeat = 1;
        m_repeatTime = TimeSystem::GetMilliseconds();
    }
    return 1;
}

// 0x48b990
// An arrow or an area pressed again repeats at once. The thumb does not
// move while the mouse is beyond the place it holds it at an end; the
// position is the thumb's along its track, and the mouse's place moves with
// what scroll does to the thumb.
int ScrollBarPanel::mouse_left_move_action(int x, int y, int control, int shift)
{
    ui::Position point(x, y);
    switch (m_held) {
    case UP_ARROW: {
        if (ui::Rect(m_upRect).Contains(point)) {
            if (m_pressed == 0) {
                m_pressed = 1;
                m_repeat = 2;
                m_repeatTime = TimeSystem::GetMilliseconds();
                scroll(LINE_UP, 0);
            }
        }
        else if (m_pressed != 0) {
            m_pressed = 0;
            m_repeat = 0;
        }
        break;
    }
    case DOWN_ARROW: {
        if (ui::Rect(m_downRect).Contains(point)) {
            if (m_pressed == 0) {
                m_pressed = 1;
                m_repeat = 2;
                m_repeatTime = TimeSystem::GetMilliseconds();
                scroll(LINE_DOWN, 0);
            }
        }
        else if (m_pressed != 0) {
            m_pressed = 0;
            m_repeat = 0;
        }
        break;
    }
    case THUMB:
        if (m_barType == HORIZONTAL) {
            int moved = x - m_mouseX;
            if (!(m_thumbX == m_thumbMinX && moved > 0 && x < m_thumbX + m_grabX) &&
                !(m_thumbX == m_thumbMaxX && moved < 0 && x >= m_thumbX + m_grabX) && moved != 0) {
                m_thumbX += moved;
                if (m_thumbX < m_thumbMinX)
                    m_thumbX = m_thumbMinX;
                else if (m_thumbX > m_thumbMaxX)
                    m_thumbX = m_thumbMaxX;
                calc_thumb_rects();
                int thumb = m_thumbX;
                int position;
                if (m_thumbMinX == m_thumbMaxX)
                    position = 0;
                else {
                    position = (thumb - m_thumbMinX) * m_count / (m_thumbMaxX - m_thumbMinX);
                    if (position < 0)
                        position = 0;
                    else if (position > m_count - 1)
                        position = m_count - 1;
                }
                scroll(SCROLL_TO, position);
                x += m_thumbX - thumb;
            }
        }
        else {
            int moved = y - m_mouseY;
            if (!(m_thumbY == m_thumbMinY && moved > 0 && y < m_thumbY + m_grabY) &&
                !(m_thumbY == m_thumbMaxY && moved < 0 && y >= m_thumbY + m_grabY) && moved != 0) {
                m_thumbY += moved;
                if (m_thumbY < m_thumbMinY)
                    m_thumbY = m_thumbMinY;
                else if (m_thumbY > m_thumbMaxY)
                    m_thumbY = m_thumbMaxY;
                calc_thumb_rects();
                int thumb = m_thumbY;
                int position;
                if (m_thumbMinY == m_thumbMaxY)
                    position = 0;
                else {
                    position = (thumb - m_thumbMinY) * m_count / (m_thumbMaxY - m_thumbMinY);
                    if (position < 0)
                        position = 0;
                    else if (position > m_count - 1)
                        position = m_count - 1;
                }
                scroll(SCROLL_TO, position);
                y += m_thumbY - thumb;
            }
        }
        break;
    case PAGE_UP_AREA: {
        if (ui::Rect(m_pageUpRect).Contains(point)) {
            if (m_pressed == 0) {
                m_pressed = 1;
                m_repeat = 2;
                m_repeatTime = TimeSystem::GetMilliseconds();
                scroll(PAGE_UP, 0);
            }
        }
        else if (m_pressed != 0) {
            m_pressed = 0;
            m_repeat = 0;
        }
        break;
    }
    case PAGE_DOWN_AREA: {
        if (ui::Rect(m_pageDownRect).Contains(point)) {
            if (m_pressed == 0) {
                m_pressed = 1;
                m_repeat = 2;
                m_repeatTime = TimeSystem::GetMilliseconds();
                scroll(PAGE_DOWN, 0);
            }
        }
        else if (m_pressed != 0) {
            m_pressed = 0;
            m_repeat = 0;
        }
        break;
    }
    }
    if (m_held != NONE) {
        m_mouseX = x;
        m_mouseY = y;
    }
    return 1;
}

// 0x48bdc0
int ScrollBarPanel::mouse_left_up_action(int x, int y, int control, int shift)
{
    if (m_parent != NULL)
        inform(RELEASED);
    release_mouse();
    m_held = NONE;
    m_repeat = 0;
    m_pressed = 0;
    return 1;
}

// 0x48be00
// Each arrow is a square as wide as the bar less 4, 2 in from the bar's
// edges; the thumb's track runs between them. (As the executable has it, a
// horizontal bar's parts end 4 above its bottom, and its thumb starts 2
// right of the left arrow.)
void ScrollBarPanel::place_parts()
{
    ui::Rect rect = get_rect();
    m_upRect.left = rect.x + 2;
    m_upRect.top = rect.y + 2;
    if (m_barType == HORIZONTAL) {
        int right = m_upRect.left + rect.height - 4;
        int bottom = rect.y + rect.height - 4;
        m_downRect.left = rect.x - rect.height + rect.width + 2;
        m_downRect.top = rect.y + 2;
        m_downRect.right = m_downRect.left + rect.height - 4;
        m_downRect.bottom = bottom;
        m_thumbRect.top = rect.y + 2;
        m_thumbRect.bottom = bottom;
        m_pageUpRect.top = rect.y + 2;
        m_pageUpRect.bottom = bottom;
        m_pageDownRect.top = rect.y + 2;
        m_pageDownRect.bottom = bottom;
        m_thumbMinX = right + 2;
        m_thumbMaxX = m_downRect.left - rect.height + 5;
        m_thumbX = right + 2;
        m_upRect.bottom = bottom;
        m_upRect.right = right;
    }
    else {
        int right = m_upRect.left + rect.width - 4;
        int bottom = m_upRect.top + rect.width - 4;
        m_downRect.left = m_upRect.left;
        m_downRect.top = rect.y - rect.width + 2 + rect.height;
        m_downRect.right = right;
        m_downRect.bottom = m_downRect.top + rect.width - 4;
        m_thumbRect.left = m_upRect.left;
        m_thumbRect.right = right;
        m_pageUpRect.left = m_upRect.left;
        m_pageUpRect.right = right;
        m_pageDownRect.left = m_upRect.left;
        m_pageDownRect.right = right;
        m_thumbMinY = bottom;
        m_thumbMaxY = m_downRect.top - rect.width + 5;
        m_thumbY = bottom;
        m_upRect.bottom = bottom;
        m_upRect.right = right;
    }
    calc_thumb_rects();
}

// 0x48bf60
void ScrollBarPanel::scroll(int how, int position)
{
    if (m_list != NULL) {
        m_list->action(this, how, position, 0);
        return;
    }
    int current = m_position;
    switch (how) {
    case LINE_UP:
        position = current - m_lineStep;
        break;
    case LINE_DOWN:
        position = current + m_lineStep;
        break;
    case PAGE_UP:
        position = current - m_pageStep;
        break;
    case PAGE_DOWN:
        position = current + m_pageStep;
        break;
    case SCROLL_TO:
        break;
    default:
        return;
    }
    if (position < 0)
        position = 0;
    else if (position > m_count - 1)
        position = m_count - 1;
    if (position != current) {
        set_position(position);
        inform(CHANGED);
    }
}

// 0x48c010
// The thumb goes to the same fraction of its track as the position of the
// positions; a vertical thumb's last position is the bottom of its track.
void ScrollBarPanel::set_position(int position)
{
    int count = m_count;
    m_position = position;
    if (m_barType == HORIZONTAL) {
        if (count > 0)
            m_thumbX = (unk_0x20c / 2 + m_thumbMaxX - m_thumbMinX) * position / count + m_thumbMinX;
        if (m_thumbX < m_thumbMinX)
            m_thumbX = m_thumbMinX;
        else if (m_thumbX > m_thumbMaxX)
            m_thumbX = m_thumbMaxX;
    }
    else {
        if (count > 0) {
            if (position == count - 1)
                m_thumbY = m_thumbMaxY;
            else
                m_thumbY = (unk_0x20c / 2 - m_thumbMinY + m_thumbMaxY) * position / count + m_thumbMinY;
        }
        if (m_thumbY < m_thumbMinY)
            m_thumbY = m_thumbMinY;
        else if (m_thumbY > m_thumbMaxY)
            m_thumbY = m_thumbMaxY;
    }
    calc_thumb_rects();
}

// 0x48c100
void ScrollBarPanel::set_range(int count, int position)
{
    m_count = count;
    set_position(position);
}

// 0x48c120
void ScrollBarPanel::set_rect(const ui::Rect &rect)
{
    Panel::set_rect(rect);
    place_parts();
}

// 0x48c140
int ScrollBarPanel::setup(const char *unk1, const char *unk2, const char *unk3, const char *unk4, int unk5,
                          int unk6, Panel *list, int count, int barType)
{
    m_barType = barType;
    unk_0x208 = unk5;
    unk_0x20c = unk6;
    m_list = list;
    m_count = count;
    set_rect(get_rect());
    place_parts();
    return 1;
}

// 0x48c1c0
VerticalSliderPanel::VerticalSliderPanel(Panel *parent, const ui::Rect &rect)
    : ScrollBarPanel(parent, rect), unk_0x2a8(1), unk_0x2ac(0)
{
}

// 0x48c230 (deleting)
// The compiler's destructor (implicit), expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(VerticalSliderPanel::~VerticalSliderPanel);

// 0x48c290
int VerticalSliderPanel::setup(const char *unk1, const char *unk2, int unk3, int count, int lineStep, int pageStep,
                               int unk7, int unk8)
{
    unk_0x2a8 = unk7;
    unk_0x2ac = unk8;
    if (!ScrollBarPanel::setup(unk1, NULL, NULL, unk2, 0, unk3, NULL, count, VERTICAL))
        return 0;
    m_lineStep = lineStep;
    m_pageStep = pageStep;
    return 1;
}
