// listpanel.cpp: a list of the interface (listpanel.h).
//
// Original path: not known (provisional, after the class). The unit runs from
// 0x4813c0 to 0x482aa0: the instances of
// engine/serialize/serializers/stdserializer.h lie in front (to 0x4813c0),
// Panel's file follows. In the order of their decorated names: the
// constructor, the destructors (two instances of std::vector's, the list's,
// and copies of the inline ones of TextPanel and of its backgrounds and
// borders), the deleting destructor, then the members (whose names here do
// not keep that order).
//
// In the unit but not written here, as the compiler writes them: 0x481550,
// 0x481620 (std::vector instances), 0x481ac0 (the deleting destructor).
// TextPanel's inline destructor (0x4817f0), TextPanelLook's (0x481a20) and
// TextPanel::get_last_shown_line (0x481bb0, inline in textpanel.h), kept out
// of line here, are claimed with KEPT_OUT_OF_LINE. Everything
// else is written.

#include "engine/ui/listpanel.h"

#include <ctype.h>
#include <stddef.h>

#include <functional>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/core/timesystem.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "engine/ui/border.h"
#include "engine/ui/drawable.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/looks.h"
#include "engine/ui/panel.h"
#include "engine/ui/solidcolordrawable.h"
#include "engine/ui/standardcursors.h"
#include "engine/ui/textpanel.h"
#include "keptoutofline.h"

// Defined here.

// 0x4813c0
// Over a list the mouse is the hand (cursor 3).
ListPanel::ListPanel(Panel *parent, const ui::Rect &rect)
    : TextPanel(parent, rect),
      m_onSelect(),
      m_onRelease(),
      m_onDoubleClick(),
      m_destroyed(NULL),
      m_scrollWhileHeld(true)
{
    m_cursor = StandardCursors::Get()->GetCursor(3).pointer;
    m_handleMouseInput = 1;
    m_look.SetBackground(new ui::SolidColorDrawable(ui::Color(g_uiColors[ColorPreset::Black50])));
    m_lastScroll = 0;
    m_scrollInterval = 50;
    m_scrollingUp = false;
    m_scrollingDown = false;
    m_selectOnMove = false;
    m_separators = false;
    m_separatorColor = 0;
}

// 0x481700, 0x481ac0 (deleting)
ListPanel::~ListPanel()
{
    if (m_destroyed != NULL)
        *m_destroyed = true;
}

// 0x4817f0
// TextPanel's destructor (inline), kept out of line here.
KEPT_OUT_OF_LINE_CALLED(TextPanel::~TextPanel);

// 0x481a20
// TextPanelLook's destructor, likewise.
KEPT_OUT_OF_LINE_CALLED(TextPanelLook::~TextPanelLook);

// 0x481af0
bool ListPanel::Notify(std::function<void(int)> function, int line)
{
    if (function) {
        bool destroyed = false;
        m_destroyed = &destroyed;
        function(line);
        if (destroyed)
            return true;
        m_destroyed = NULL;
    }
    return false;
}

// 0x481bb0
// TextPanel::get_last_shown_line (inline in textpanel.h), kept out of line
// here.
KEPT_OUT_OF_LINE(TextPanel::get_last_shown_line);

// 0x481bd0
// Over the text panel's drawing: each empty line shown (no text, or one
// space) a line across its middle, when the list has separators; the border
// of the state around the whole rectangle; and around the chosen line.
void ListPanel::draw()
{
    TextPanel::draw();
    ui::DrawContext context(m_renderArea);
    if (m_separators) {
        for (int line = m_firstLine; line <= get_last_shown_line(); line++) {
            const char *text = get_line_text(line, 0);
            if (*text == '\0' || (*text == ' ' && text[1] == '\0')) {
                const ui::Rect &rect = get_line_rect(line);
                int y = rect.y + rect.height / 2;
                context.DrawLine(ui::Position(rect.x, y), ui::Position(rect.x + rect.width, y),
                                 ui::Color(m_separatorColor, true), 2);
            }
        }
    }
    m_look.GetBorder(!m_enabled)->Draw(&context, get_rect());
    draw_selection(&context);
}

// 0x481d40
void ListPanel::draw_selection(ui::DrawContext *context)
{
    int line = m_selectedLine;
    if (is_line_shown(line))
        m_look.GetBorder(!m_enabled)->Draw(context, get_line_rect(line));
}

// 0x481da0
bool ListPanel::get_scroll_while_held()
{
    return m_scrollWhileHeld;
}

// 0x481db0
// While the mouse holds the list above or below its lines, every
// m_scrollInterval the choice goes to the first (or last) line shown, then a
// line further up (or down).
int ListPanel::handle_update()
{
    Panel::handle_update();
    if (m_scrollingUp || m_scrollingDown) {
        DWORD now = TimeSystem::GetMilliseconds();
        if (now - m_lastScroll >= (DWORD)m_scrollInterval) {
            m_lastScroll = now;
            int chosen = m_selectedLine;
            int how;
            if (m_scrollingUp) {
                if (chosen != m_firstLine)
                    select_line(SCROLL_TO, m_firstLine, true);
                how = SCROLL_LINE_UP;
            }
            else {
                if (chosen != get_last_shown_line())
                    select_line(SCROLL_TO, get_last_shown_line(), true);
                how = SCROLL_LINE_DOWN;
            }
            select_line(how, 0, true);
        }
    }
    return 0;
}

// 0x481e80
void ListPanel::select_line_at(const ui::Position &point)
{
    int line = get_line_at(point, false);
    if (line != -1)
        select_line(SCROLL_TO, line, true);
}

// 0x481eb0
void ListPanel::notify_double_click()
{
    int line = get_selection();
    if (line == -1)
        return;
    if (m_onDoubleClick)
        Notify(m_onDoubleClick, line);
    else
        m_parent->action(this, 1, line, 0);
}

// 0x481f70
void ListPanel::notify_select(int value)
{
    int line = get_selection();
    if (line == -1)
        return;
    if (m_onSelect)
        Notify(m_onSelect, line);
    else
        m_parent->action(this, 2, line, value);
}

// 0x482030
// A character chooses the next line whose text starts with it (ignoring
// case), after the chosen one and then from the top. A line off the lines
// shown is scrolled to the top first, unless the chosen line starts with the
// same character. The first search passes the line to scroll as a short,
// and tells the choice to a list without a parent as well.
int ListPanel::char_action(int key, short count)
{
    int character = toupper(key);
    for (int line = m_selectedLine + 1; line < (int)m_lines.size(); line++) {
        String text = get_line_label(line);
        if (text.Length() != 0 && toupper(text[0]) == character) {
            if (line < m_firstLine || line > get_last_shown_line()) {
                const char *chosen = m_selectedLine != -1 ? get_line_text(m_selectedLine, 0) : "";
                if (chosen == NULL || toupper(*chosen) != character)
                    scroll(SCROLL_TO, (short)line, true);
            }
            select_line(SCROLL_TO, line, true);
            notify_select(2);
            return 1;
        }
    }
    for (int line = 0; line < m_selectedLine; line++) {
        String text = get_line_label(line);
        if (text.Length() != 0 && toupper(text[0]) == character) {
            if (line < m_firstLine || line > get_last_shown_line()) {
                const char *chosen = m_selectedLine != -1 ? get_line_text(m_selectedLine, 0) : "";
                if (chosen == NULL || toupper(*chosen) != character)
                    scroll(SCROLL_TO, line, true);
            }
            select_line(SCROLL_TO, line, true);
            if (m_parent != NULL)
                notify_select(2);
            return 1;
        }
    }
    return 0;
}

// 0x482290
// The arrows, the pages, Home and End move the choice, and tell it when it
// changed; Enter tells the chosen line to a list with a parent. The old
// choice is compared as a short. The compiler here merges the six cases'
// calls into one block, which the original keeps apart (a forced-
// inline helper for each move, and returns in place of the breaks, changed
// nothing; layout only). Compiled with /d2SSAOptimizer- (the
// compiler's SSA optimizer off) it is exact, the six calls kept apart: the
// sinking of the calls into one is that optimizer's, which the original's
// compiler did not do here though it did in most functions (off, 322 of the
// engine's and widgets' 2,057 functions drop); no source form found that keeps it off.
int ListPanel::key_down_action(int key, short count, int alt, int control, int shift)
{
    short chosen = (short)m_selectedLine;
    switch (key) {
    case VK_DOWN:
        select_line(SCROLL_LINE_DOWN, 0, true);
        if (m_selectedLine != chosen) {
            notify_select(2);
            return 1;
        }
        break;
    case VK_UP:
        select_line(SCROLL_LINE_UP, 0, true);
        if (m_selectedLine != chosen) {
            notify_select(2);
            return 1;
        }
        break;
    case VK_NEXT:
        select_line(SCROLL_PAGE_DOWN, 0, true);
        if (m_selectedLine != chosen) {
            notify_select(2);
            return 1;
        }
        break;
    case VK_PRIOR:
        select_line(SCROLL_PAGE_UP, 0, true);
        if (m_selectedLine != chosen) {
            notify_select(2);
            return 1;
        }
        break;
    case VK_HOME:
        select_line(SCROLL_HOME, 0, true);
        if (m_selectedLine != chosen) {
            notify_select(2);
            return 1;
        }
        break;
    case VK_END:
        select_line(SCROLL_END, 0, true);
        if (m_selectedLine != chosen) {
            notify_select(2);
            return 1;
        }
        break;
    case VK_RETURN:
        if (m_parent != NULL && m_selectedLine > -1 && m_selectedLine < (int)m_lines.size())
            notify_release();
        break;
    default:
        return 0;
    }
    return 1;
}

// 0x482450
int ListPanel::mouse_left_dbl_click_action(int x, int y, int control, int shift)
{
    if (get_line_at(ui::Position(x, y), false) == -1)
        return 0;
    select_line_at(ui::Position(x, y));
    notify_release();
    return 1;
}

// 0x4824b0
// The list takes the focus, and its parents with it, and the mouse.
int ListPanel::mouse_left_down_action(int x, int y, int control, int shift)
{
    Panel *child = this;
    for (Panel *parent = m_parent; parent != NULL; parent = parent->m_parent) {
        parent->push_focus(child);
        child = parent;
    }
    capture_mouse();
    select_line_at(ui::Position(x, y));
    return 1;
}

// 0x482500
// Held over the list the mouse chooses the line under it; above or below
// the list it starts the scrolling of handle_update, at once (the last
// scroll is put an interval back).
int ListPanel::mouse_left_move_action(int x, int y, int control, int shift)
{
    int chosen = m_selectedLine;
    if (y >= m_rect.y && y < m_rect.y + m_rect.height) {
        m_scrollingUp = false;
        m_scrollingDown = false;
        select_line_at(ui::Position(x, y));
    }
    else if (y < m_rect.y) {
        m_scrollingDown = false;
        if (!m_scrollingUp) {
            m_scrollingUp = true;
            m_lastScroll = TimeSystem::GetMilliseconds() - m_scrollInterval;
        }
    }
    else {
        m_scrollingUp = false;
        if (y > m_rect.y + m_rect.height - 1) {
            if (!m_scrollingDown) {
                m_scrollingDown = true;
                m_lastScroll = TimeSystem::GetMilliseconds() - m_scrollInterval;
            }
        }
        else
            m_scrollingDown = false;
    }
    if (chosen != m_selectedLine)
        set_help_from_selection();
    return 1;
}

// 0x4825c0
int ListPanel::mouse_left_up_action(int x, int y, int control, int shift)
{
    release_mouse();
    m_scrollingUp = false;
    m_scrollingDown = false;
    notify_select(1);
    return 1;
}

// 0x4825f0
// With m_selectOnMove, the line under the mouse is chosen as it moves over
// the list.
int ListPanel::mouse_move_action(int x, int y, int control, int shift)
{
    if (m_selectOnMove && is_inside(x, y, true)) {
        int chosen = m_selectedLine;
        int line = get_line_at(ui::Position(x, y), false);
        if (line >= m_firstLine && line <= get_last_shown_line() && line != chosen) {
            select_line_at(ui::Position(x, y));
            set_help_from_selection();
        }
        return 1;
    }
    return 0;
}

// 0x482690
// A line down or up, whatever the turn (scroll does not read the amount it
// is given for a line).
int ListPanel::mouseWheelAction(const MouseWheel &wheel)
{
    short notches = wheel.notches;
    if (notches < 0) {
        scroll(SCROLL_LINE_DOWN, -notches, true);
        return 1;
    }
    if (notches > 0) {
        scroll(SCROLL_LINE_UP, notches, true);
        return 1;
    }
    return 0;
}

// 0x4826e0
// A line or a page down (up) from a choice off the lines shown starts from
// the last (first) line shown; the lines scroll when the choice is already
// there.
void ListPanel::select_line(int how, int line, bool redraw)
{
    if (line == -1)
        return;
    int chosen = m_selectedLine;
    switch (how) {
    case SCROLL_TO:
        set_selection(line);
        if (m_selectedLine >= 0 && m_selectedLine > (int)m_lines.size() - 1)
            set_selection(m_lines.size() - 1);
        if (m_selectedLine < m_firstLine)
            scroll(SCROLL_TO, m_selectedLine, redraw);
        else if (m_selectedLine > get_last_shown_line())
            scroll(SCROLL_BY, m_selectedLine - get_last_shown_line(), redraw);
        else if (redraw)
            layout(true);
        break;
    case SCROLL_LINE_DOWN:
        if (m_selectedLine < m_firstLine || m_selectedLine > get_last_shown_line())
            set_selection(get_last_shown_line());
        if (m_selectedLine < get_last_shown_line())
            set_selection(m_selectedLine + 1);
        else if (m_selectedLine < (int)m_lines.size() - 1) {
            set_selection(m_selectedLine + 1);
            scroll(SCROLL_LINE_DOWN, 0, redraw);
        }
        break;
    case SCROLL_LINE_UP:
        if (m_selectedLine < m_firstLine || m_selectedLine > get_last_shown_line())
            set_selection(m_firstLine);
        if (m_selectedLine > m_firstLine)
            set_selection(m_selectedLine - 1);
        else if (m_selectedLine > 0) {
            set_selection(m_selectedLine - 1);
            scroll(SCROLL_LINE_UP, 0, redraw);
        }
        break;
    case SCROLL_PAGE_DOWN:
        if (m_selectedLine < m_firstLine || m_selectedLine > get_last_shown_line())
            set_selection(get_last_shown_line());
        if (m_selectedLine == get_last_shown_line())
            scroll(SCROLL_PAGE_DOWN, 0, redraw);
        set_selection(get_last_shown_line());
        break;
    case SCROLL_PAGE_UP:
        if (m_selectedLine < m_firstLine || m_selectedLine > get_last_shown_line())
            set_selection(m_firstLine);
        if (m_selectedLine == m_firstLine)
            scroll(SCROLL_PAGE_UP, 0, redraw);
        set_selection(m_firstLine);
        break;
    case SCROLL_HOME:
        scroll(SCROLL_HOME, 0, redraw);
        set_selection(m_firstLine);
        break;
    case SCROLL_END:
        scroll(SCROLL_END, 0, redraw);
        set_selection(get_last_shown_line());
        break;
    }
    if (m_selectedLine != chosen && m_parent != NULL && m_selectedLine != -1)
        notify_double_click();
}

// 0x482970
void ListPanel::notify_release()
{
    int line = get_selection();
    if (line == -1)
        return;
    if (m_onRelease)
        Notify(m_onRelease, line);
    else
        m_parent->action(this, 3, line, 0);
}

// 0x482a30
void ListPanel::set_select_on_move(bool select)
{
    m_selectOnMove = select;
}

// 0x482a40
void ListPanel::set_scroll_while_held(bool scroll)
{
    m_scrollWhileHeld = scroll;
}

// 0x482a50
void ListPanel::set_separators(bool separators, int color)
{
    m_separators = separators;
    m_separatorColor = color;
}

// 0x482a70
void ListPanel::set_help_from_selection()
{
    m_rolloverHelp = get_line_help(m_selectedLine);
}
