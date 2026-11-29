// inputpanel.cpp: a field the player types a text into, drawn by the game
// (inputpanel.h).
//
// Original path: not known (provisional, after the class). The unit runs from
// 0x488550 to 0x489b90, behind EditPanel's file (engine/ui/editpanel.cpp,
// whose last function is the instance of CopyText<256> at 0x488530) and in
// front of the screen panel's (engine/ui/screenpanel.cpp). Every function of
// it is written here: 0x4886a0 is the destructor of the guard of the draw
// area's device context (ScopedDC below), inline, kept out of line for the
// unwinding of draw.

// _mbsncpy and strcpy, as the original calls them (the secure C runtime would
// warn).
#define _CRT_SECURE_NO_WARNINGS

#include "engine/ui/inputpanel.h"

#include <mbstring.h>
#include <stdlib.h>
#include <string.h>

#include <functional>
#include <vector>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/core/timesystem.h"
#include "engine/reflect/pending.h"
#include "engine/render/drawarea.h"
#include "engine/sound/staticsoundtrigger.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/panel.h"
#include "engine/ui/rectborder.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/uicolor.h"

namespace {

// The device context of a draw area, released when it goes (class name not
// known). Inline; 0x4886a0 is its destructor kept out of line.
class ScopedDC {
public:
    ScopedDC(TDrawArea *area) : m_area(NULL), m_dc(NULL)
    {
        m_area = area;
        m_dc = area->AcquireDC(NULL);
    }
    ~ScopedDC()
    {
        if (m_dc != NULL)
            m_area->ReleaseDC(NULL);
    }

    TDrawArea *m_area;      // +0x0
    HDC m_dc;               // +0x4
};

} // namespace

// 0x488550
TInputPanel::TInputPanel(Panel *parent, const ui::Rect &rect)
    : TextPanel(parent, rect), m_blinkTime(GetCaretBlinkTime()), m_lastBlink(0), m_caretShown(1), m_text(NULL),
      m_buffer1(NULL), m_buffer2(NULL), m_length(0), m_maxLength(0), m_insertMode(1), m_caret(0)
{
    set_column_alignment(3, 0);
    m_handleMouseInput = 1;
    m_look.SetBorder(new ui::RectBorder(ColorPreset::Get(ColorPreset::Black), 1));
}

// 0x4886e0, 0x4887d0 (deleting)
TInputPanel::~TInputPanel()
{
    if (m_buffer1 != NULL) {
        free(m_buffer1);
        m_buffer1 = NULL;
    }
    if (m_buffer2 != NULL) {
        free(m_buffer2);
        m_buffer2 = NULL;
    }
    m_text = NULL;
    m_handleMouseInput = 1;
}

// 0x488800
const char *TextPanel::get_selected_line_text(int column)
{
    if (m_selectedLine != -1)
        return get_line_text(m_selectedLine, column);
    return "";
}

// 0x488830
int TInputPanel::delete_previous_char()
{
    if (m_caret > 0) {
        m_caret--;
        return delete_char();
    }
    return 0;
}

// 0x488850
void TInputPanel::place_caret_line()
{
    set_selection(0);
    set_caret_position(0);
    short start = 0;
    for (int line = 0; line < (int)m_lines.size() - 1; line++) {
        if (m_selectedLine == (int)m_lines.size() - 1)
            break;
        short length = (short)_mbslen(reinterpret_cast<const unsigned char *>(get_line_text(line, 0)));
        if (m_caret < length + start)
            break;
        start += length;
        set_selection(m_selectedLine + 1);
    }
    set_caret_position(m_caret - start);
    if (m_caretPositionFromEnd != 0 && m_caret > 0 && m_text[m_caret - 1] == '\n') {
        m_caret--;
        set_caret_position(m_caretPositionFromEnd - 1);
    }
    if (m_caretPositionFromEnd != 0 && m_caret > 0 && m_text[m_caret - 1] == '\r') {
        m_caret--;
        set_caret_position(m_caretPositionFromEnd - 1);
    }
    while (m_selectedLine < m_firstLine)
        scroll(SCROLL_LINE_UP, 1, true);
    while (get_last_shown_line() < m_selectedLine)
        scroll(SCROLL_LINE_DOWN, 1, true);
}

// 0x4889d0
void TInputPanel::place_caret_position()
{
    m_caret = 0;
    for (int line = 0; line < (int)m_lines.size(); line++) {
        if (line >= m_selectedLine)
            break;
        m_caret += (short)_mbslen(reinterpret_cast<const unsigned char *>(get_line_text(line, 0)));
    }
    m_caret += (short)m_caretPositionFromEnd;
    if (m_caretPositionFromEnd != 0 && m_caret > 0 && m_text[m_caret - 1] == '\n') {
        m_caret--;
        set_caret_position(m_caretPositionFromEnd - 1);
    }
    if (m_caretPositionFromEnd != 0 && m_caret > 0 && m_text[m_caret - 1] == '\r') {
        m_caret--;
        set_caret_position(m_caretPositionFromEnd - 1);
    }
    while (m_selectedLine < m_firstLine)
        scroll(SCROLL_LINE_UP, 1, true);
    while (get_last_shown_line() < m_selectedLine)
        scroll(SCROLL_LINE_DOWN, 1, true);
}

// 0x488b20
// `lineEnd` is declared at the top of its block
// (declup.py): 0.973.
int TInputPanel::delete_char()
{
    if (m_caret < m_length) {
        int lineEnd = 0;
        unsigned char *source;
        unsigned char *target;
        if (m_text == m_buffer1) {
            source = reinterpret_cast<unsigned char *>(m_buffer1);
            target = reinterpret_cast<unsigned char *>(m_buffer2);
        }
        else {
            source = reinterpret_cast<unsigned char *>(m_buffer2);
            target = reinterpret_cast<unsigned char *>(m_buffer1);
        }
        m_text = reinterpret_cast<char *>(target);
        *target = '\0';
        unsigned char *from = source;
        unsigned char *to = target;
        if (m_caret > 0) {
            _mbsncpy(target, source, m_caret);
            from = _mbsninc(source, m_caret);
            to = _mbsninc(target, m_caret);
        }
        unsigned char *rest;
        short removed;
        if (*from == '\r') {
            rest = _mbsinc(from);
            unsigned char next = *rest;
            if (next == '\n')
                rest = _mbsinc(rest);
            removed = (next == '\n') + 1;
        }
        else if (*from == '\n' && from > source) {
            unsigned char *previous = _mbsdec(source, from);
            unsigned char before = *previous;
            if (before == '\r') {
                to = _mbsdec(target, to);
                lineEnd = 1;
            }
            rest = _mbsninc(previous, 2);
            removed = (before == '\r') + 1;
        }
        else {
            rest = _mbsinc(from);
            removed = 1;
        }
        _mbsncpy(to, rest, m_length - m_caret + 1);
        if (lineEnd != 0)
            m_caret--;
        m_length -= removed;
        refresh_text();
        place_caret_line();
        m_caretShown = 1;
        m_lastBlink = TimeSystem::GetMilliseconds();
        return 1;
    }
    return 0;
}

// 0x488cb0
void TInputPanel::draw()
{
    TextPanel::draw();
    if (get_focus() && m_caretShown != 0 && m_selectedLine >= m_firstLine && m_selectedLine <= get_last_shown_line()) {
        ScopedDC dc(m_renderArea);
        ui::DrawContext context(dc.m_dc);
        context.DrawFilledRect(get_caret_rect(), m_caretColor);
    }
}

// 0x488dc0
int TInputPanel::handle_update()
{
    if (get_focus() && TimeSystem::GetMilliseconds() - m_lastBlink >= m_blinkTime) {
        m_caretShown = m_caretShown == 0;
        m_lastBlink = TimeSystem::GetMilliseconds();
    }
    return Panel::handle_update();
}

// 0x488e10
int TInputPanel::insert_char(char character)
{
    if (m_length < m_maxLength) {
        unsigned char *source;
        unsigned char *target;
        if (m_text == m_buffer1) {
            source = reinterpret_cast<unsigned char *>(m_buffer1);
            target = reinterpret_cast<unsigned char *>(m_buffer2);
        }
        else {
            source = reinterpret_cast<unsigned char *>(m_buffer2);
            target = reinterpret_cast<unsigned char *>(m_buffer1);
        }
        m_text = reinterpret_cast<char *>(target);
        *target = '\0';
        if (m_caret > 0) {
            _mbsncpy(target, source, m_caret);
            source = _mbsninc(source, m_caret);
            target = _mbsninc(target, m_caret);
        }
        _mbsncpy(target, reinterpret_cast<unsigned char *>(&character), 1);
        target = _mbsinc(target);
        _mbsncpy(target, source, m_length - m_caret + 1);
        m_length++;
        m_caret++;
        refresh_text();
        place_caret_line();
        m_caretShown = 1;
        m_lastBlink = TimeSystem::GetMilliseconds();
        return 1;
    }
    error();
    return 0;
}

// 0x488f00
// 0.993 (the kinds' cases in the order of the
// executable's bodies, the bounds as its constants); left, one branch of the
// number's test laid out the other way round.
int TInputPanel::char_action(int key, short count)
{
    if (key == '\b' || key == '\t' || key == '\n' || key == '\r' || key == 0x1b || key < 0x1b)
        return 1;
    short times = count == 0 ? 1 : count;
    for (short i = 0; i < times; i++) {
        switch (m_kind) {
        case PERCENT:
            if (_mbslen(reinterpret_cast<const unsigned char *>(get_selected_line_text(0))) >= 2 || key < '0' ||
                key > '9') {
                if (_mbslen(reinterpret_cast<const unsigned char *>(get_selected_line_text(0))) != 2 ||
                    key != '0' ||
                    _mbscmp(reinterpret_cast<const unsigned char *>("10"),
                            reinterpret_cast<const unsigned char *>(get_selected_line_text(0))) != 0) {
                    error();
                    return 1;
                }
            }
            break;
        case NUMBER:
        case INTEGER:
        case UNSIGNED:
            if (key < '0' || key > '9') {
                if (key == '-') {
                    if (*m_text != '\0' || m_kind == UNSIGNED) {
                        error();
                        return 1;
                    }
                }
                else if (key != '.' || _mbschr(reinterpret_cast<unsigned char *>(m_text), '.') != NULL ||
                         m_kind != NUMBER) {
                    error();
                    return 1;
                }
            }
            break;
        case FILE_NAME:
        case FILE_TITLE:
            if (key == '.') {
                if (m_kind != FILE_NAME || _mbschr(reinterpret_cast<unsigned char *>(m_text), '.') != NULL) {
                    error();
                    return 1;
                }
            }
            else if (key == '\\' || key == ':' || key == '/' || key == '"' || key == '*' || key == '?' ||
                     key == '>' || key == '<' || key == '|') {
                error();
                return 1;
            }
            break;
        case PATH:
            if (key == ':') {
                if (m_length != 1) {
                    error();
                    return 1;
                }
            }
            else if (key == '/' || key == '"' || key == '*' || key == '?' || key == '>' || key == '<' ||
                     key == '|') {
                error();
                return 1;
            }
            break;
        }
        if (!insert_char(static_cast<char>(key)))
            return 1;
    }
    return 1;
}

// 0x489100
void TInputPanel::on_focus(unsigned char focused)
{
    if (focused) {
        m_caretShown = 1;
        m_lastBlink = TimeSystem::GetMilliseconds();
    }
}

// 0x489130
// (tools/compare.py: same 0.90; the executable calls paste and
// place_caret_position once per case and shares the returns, this build the
// reverse.)
int TInputPanel::key_down_action(int key, short count, int alt, int control, int shift)
{
    switch (key) {
    case VK_BACK:
        delete_previous_char();
        return 1;
    case VK_RETURN:
        if (m_kind == MULTILINE) {
            insert_char('\n');
            return 1;
        }
        if (m_onEnter) {
            m_onEnter();
            return 1;
        }
        if (m_parent != NULL) {
            m_parent->action(this, 0, 0, 0);
            return 1;
        }
        break;
    case VK_ESCAPE:
        if (m_parent != NULL)
            m_parent->action(this, 1, 0, 0);
        break;
    case VK_PRIOR:
        if (m_lines.size() < 1)
            return 1;
        if (m_selectedLine < 1)
            return 1;
        if (m_selectedLine < m_firstLine || get_last_shown_line() < m_selectedLine)
            set_selection(m_firstLine);
        if (m_selectedLine == m_firstLine)
            scroll(SCROLL_PAGE_UP, 0, true);
        select_keeping_caret(m_firstLine);
        return 1;
    case VK_NEXT:
        if (m_lines.size() < 1)
            return 1;
        if (m_selectedLine >= (int)m_lines.size() - 1)
            return 1;
        if (m_selectedLine < m_firstLine || get_last_shown_line() < m_selectedLine)
            set_selection(get_last_shown_line());
        if (m_selectedLine == get_last_shown_line())
            scroll(SCROLL_PAGE_DOWN, 0, true);
        select_keeping_caret(get_last_shown_line());
        return 1;
    case VK_END:
        if (m_lines.size() < 1)
            return 1;
        if (control == 0) {
            if (m_caretPositionFromEnd == _mbslen(reinterpret_cast<const unsigned char *>(get_line_text(m_selectedLine, 0))))
                return 1;
        }
        else {
            if (m_selectedLine == (int)m_lines.size() - 1 &&
                m_caretPositionFromEnd == _mbslen(reinterpret_cast<const unsigned char *>(get_line_text(m_selectedLine, 0))))
                return 1;
            set_selection((int)m_lines.size() - 1);
        }
        caret_to_line_end();
        return 1;
    case VK_HOME:
        if (m_lines.size() >= 1) {
            if (control == 0) {
                if (m_caretPositionFromEnd != 0) {
                    set_caret_position(0);
                    place_caret_position();
                    return 1;
                }
            }
            else if (m_caretPositionFromEnd != 0 || m_selectedLine != 0) {
                set_caret_position(0);
                set_selection(0);
                place_caret_position();
                return 1;
            }
        }
        break;
    case VK_LEFT:
        if (m_lines.size() < 1)
            return 1;
        if (m_caretPositionFromEnd != 0) {
            set_caret_position(m_caretPositionFromEnd - 1);
            place_caret_position();
            return 1;
        }
        if (m_selectedLine < 1)
            return 1;
        set_selection(m_selectedLine - 1);
        caret_to_line_end();
        return 1;
    case VK_UP:
        if (m_lines.size() < 1)
            return 1;
        if (m_selectedLine < 1)
            return 1;
        select_keeping_caret(m_selectedLine - 1);
        return 1;
    case VK_RIGHT:
        if (m_lines.size() >= 1) {
            if (m_caretPositionFromEnd < _mbslen(reinterpret_cast<const unsigned char *>(get_line_text(m_selectedLine, 0)))) {
                set_caret_position(m_caretPositionFromEnd + 1);
                place_caret_position();
                return 1;
            }
            if (m_selectedLine < (int)m_lines.size() - 1) {
                set_selection(m_selectedLine + 1);
                set_caret_position(0);
                place_caret_position();
                return 1;
            }
        }
        break;
    case VK_DOWN:
        if (m_lines.size() < 1)
            return 1;
        if ((int)m_lines.size() - 1 <= m_selectedLine)
            return 1;
        select_keeping_caret(m_selectedLine + 1);
        return 1;
    case VK_INSERT:
        if (shift != 0) {
            paste();
            return 1;
        }
        if (control == 0) {
            m_insertMode = m_insertMode == 0;
            return 1;
        }
        break;
    case VK_DELETE:
        delete_char();
        return 1;
    case 'V':
        if (control == 0)
            return 0;
        paste();
        return 1;
    default:
        return 0;
    }
    return 1;
}

// 0x489670
void TInputPanel::paste()
{
    unsigned char clipboard[4096];
    clipboard[0] = '\0';
    size_t count = 0;
    if (!IsClipboardFormatAvailable(CF_TEXT) || !OpenClipboard(m_renderArea->m_window))
        return;
    HANDLE data = GetClipboardData(CF_TEXT);
    if (data != NULL) {
        char *text = static_cast<char *>(GlobalLock(data));
        if (text != NULL) {
            count = strlen(text);
            if ((int)count > 4095)
                count = 4095;
            unsigned char *byte = clipboard;
            for (unsigned int i = 0; i < sizeof(clipboard); i++)
                byte[i] = 0;
            for (int i = 0; i < (int)count; i++)
                clipboard[i] = text[i];
            GlobalUnlock(data);
        }
    }
    CloseClipboard();
    if (m_length + (int)count < m_maxLength) {
        unsigned char *source;
        unsigned char *target;
        if (m_text == m_buffer1) {
            source = reinterpret_cast<unsigned char *>(m_buffer1);
            target = reinterpret_cast<unsigned char *>(m_buffer2);
        }
        else {
            source = reinterpret_cast<unsigned char *>(m_buffer2);
            target = reinterpret_cast<unsigned char *>(m_buffer1);
        }
        m_text = reinterpret_cast<char *>(target);
        *target = '\0';
        _mbsncpy(target, source, m_caret);
        source = _mbsninc(source, m_caret);
        target = _mbsninc(target, m_caret);
        _mbsncpy(target, clipboard, count);
        target = _mbsninc(target, count);
        _mbsncpy(target, source, m_length - m_caret + 1);
        m_length += (short)count;
        m_caret += (short)count;
        refresh_text();
        place_caret_line();
        m_caretShown = 1;
        m_lastBlink = TimeSystem::GetMilliseconds();
        return;
    }
    error();
}

// 0x489870
void TInputPanel::error()
{
    if (m_errorSound.pointer != NULL)
        m_errorSound.pointer->play();
    else
        MessageBeep(0xffffffff);
}

// 0x489890
void TInputPanel::refresh_text()
{
    int first = m_firstLine;
    int selection = m_selectedLine;
    TextPanel::set_text(m_text, std::vector<TextFontChange>());
    set_selection(selection < (int)m_lines.size() ? selection : (int)m_lines.size() - 1);
    if (first >= (int)m_lines.size())
        set_first_line((int)m_lines.size() - 1);
    scroll(SCROLL_TO, first, true);
}

// The executable's only call of strcpy out of line is here: everywhere else
// the compiler expands it. The pragma gives the call (exact with it, same
// 0.89 without).
#pragma function(strcpy)

// 0x489960
void TInputPanel::set_input_text(const char *text)
{
    if (m_text != NULL) {
        if (text == NULL)
            *m_text = '\0';
        else
            strcpy(m_text, text);
        m_length = (short)_mbslen(reinterpret_cast<unsigned char *>(m_text));
        m_caret = 0;
        set_selection(0);
        set_caret_position(0);
        if (m_kind != MULTILINE && m_length > 0) {
            m_caret = m_length;
            set_caret_position(m_length);
        }
        refresh_text();
    }
}

// 0x4899f0
void TInputPanel::setup(ui::Font *font, ui::Drawable *background, const ui::Color *caretColor, short maxLength,
                        ref_ptr<SoundTrigger> errorSound, const char *text, int kind)
{
    set_font(font);
    m_look.SetBackground(background);
    set_keep_empty_line(kind != MULTILINE ? maxLength : 0);
    m_caretColor = *caretColor;
    m_kind = kind;
    if (get_focus()) {
        m_caretShown = 1;
        m_lastBlink = TimeSystem::GetMilliseconds();
    }
    if (maxLength != 0)
        m_errorSound = errorSound;
    if (m_kind == MULTILINE) {
        set_alignment(1, 1, 0);
        set_word_wrap(true);
    }
    else
        set_alignment(3, 0, 0);
    m_buffer1 = static_cast<char *>(calloc(maxLength * 2 + 1, 1));
    m_buffer2 = static_cast<char *>(calloc(maxLength * 2 + 1, 1));
    m_text = m_buffer1;
    set_input_text(text);
    m_maxLength = maxLength;
    refresh_text();
}
