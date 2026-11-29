// textpanel.cpp: a panel that shows a text (textpanel.h).
//
// Original path: not known (provisional, after the class). The unit runs from
// 0x491db0 to 0x497960 (engine/ui/system.cpp): StyledPanel's file lies in
// front. It begins with the instances of the templates of std::vector it is
// the first to use (of the columns, the lines and the colours), the
// constructors of TextPanel, of its lines and of their columns, and their
// destructors; then the members. The names of the members have not been
// checked against the order of the decorated names.
//
// In the unit but not written here, as the compiler writes them: 0x491f30
// to 0x4928f0 and 0x4957f0 to 0x495d30 (the instances of the standard library's templates: the
// vector's push_back, resize, erase and reserve, the move and the copy of a
// ref_ptr, of a column and of its text, the fill of the columns, and 0x492840,
// std::find_if with a std::function, which find_line and find_line_if call),
// 0x493100 to 0x4932f0 (the copy and the destructor of a vector of colours,
// kept out of line, and a fill of zeros), 0x4949d0
// (line_height kept out of line), 0x4961e0 (m_lines.clear kept out of line),
// 0x496520 (m_lines.erase, which remove_line and move_line call), 0x496c50
// (m_columns.push_back) and 0x497960 (a checked vsprintf_s of the C runtime,
// the last function of the unit). All of them are template instances or the
// compiler's, not functions of the panel. Claimed: the deleting
// destructors, with the implicit destructors in them: the line's, the
// column's and the panel's (0x493370, 0x493440, 0x4934d0).
//
// Written here besides them: the lines their constructors make and their
// removal (0x4935b0, 0x493780, 0x4937a0), the line's drawing (0x493820) and
// the drawing of a text in the colours of its parts (0x493a20), a column's
// title, width and x (0x493cb0 to 0x493cf0), the text's area (0x493e70), the
// lines' rectangles (0x493f70, 0x494ab0), the caret's rectangle (0x4940c0),
// the lines as a text (0x4941e0), their values and indices (0x4944d0,
// 0x4944f0, 0x494670, 0x4947c0, 0x494810, 0x4948d0, 0x4965f0), the whole
// height (0x494510), the height that fits (0x4945a0) and the height rounded
// to lines (0x495120), the line under a point (0x4946d0), the selection, a
// line, its text, the numbers of columns and of lines shown and whether a line
// is shown (0x494950 to 0x494aa0, 0x494df0), the lines' creation, movement and
// replacement (0x494c20, 0x494e20, 0x496130), a line's text, help and disabled
// state (0x4966b0, 0x496790, 0x4967b0, 0x496df0, 0x496f30), its styles and
// colours (0x495690, 0x496f50), the insertions (0x4967f0, 0x4968b0, 0x496960,
// 0x495da0, 0x495e20), the keys and the mouse (0x496af0 to 0x496d00), the
// setters (0x4951d0 to 0x4971c0: the alignment and the columns, the
// background, the selection and the choice of a line, the caret, the empty
// line, the fonts, the scroll bar, the spacing and the word wrap), the texts
// (0x496e50, 0x496fc0 to 0x4971f0), the empty text (0x495110) and the word
// wrap (0x4972d0, 0x4973a0).
//
// Every function of the panel itself is written. The differences the
// comparison finds:
//   0x494510, 0x4945a0, 0x495120, 0x4946d0, 0x493e70, 0x496260: the
//             border's insets are read from the rectangle the call returns,
//             a temporary (verticalInsets, insetRect, outsetRect): a named
//             copy gives each a stack cookie the executable has not (with
//             it, 0.68-0.86 rather than 0.84-1.00).
//   0x495250  set_column same 1.00, order 0.98: the same instructions, with
//             the local String's construction and the two assignments
//             scheduled in a different order.
//   0x496ee0  set_last_line same 0.92: the clamp of the first line is a
//             `cmovns` with a push and a pop here where the executable makes
//             a `cmovs` from a zero register (register pressure); the result
//             is the same.
//   0x496f50  set_line_colors same 0.95: the executable loads m_lines[line]
//             three times (once before each group of stores) where this
//             source loads it five times (once per member).
//
// The word wrap (0x494a10, 0x4972d0, 0x4973a0) does what the
// executable does; its scores (same 0.69 to 0.78) come from the code the
// compiler shares or duplicates around its strings and vectors and from the
// frame's slots.

#include "engine/ui/textpanel.h"

#include <stddef.h>

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

#include <windows.h>

#include "engine/core/clamp.h"
#include "engine/core/refcounted.h"
#include "engine/localization/common/utf8.h"
#include "engine/localization/common/utf8conversion.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "engine/ui/border.h"
#include "engine/ui/drawable.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/font.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/nulldrawable.h"
#include "engine/ui/panel.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/scrollbarpanel.h"
#include "engine/ui/textdrawable.h"
#include "engine/ui/textstyle.h"
#include "keptoutofline.h"

// Defined here.

// The colour lists' destructor, 0x474a80, the library's instance the
// executable calls out of line (lever bb: wrap_text 0.742 to
// 0.781). std::string's (0x426ae0) is not declared so: wrap_text calls it
// too, but Line::draw_colored expands it (0.919 to 0.787 when declared).
extern template std::vector<TextFontChange>::~vector();

// 0x491db0
HelpFonts::HelpFonts()
{
    m_fonts[0] = g_fontManager->GetFont(10);
    m_fonts[1] = g_fontManager->GetFont(0x11);
    m_fonts[2] = g_fontManager->GetFont(0x12);
    m_fonts[3] = g_fontManager->GetFont(0x13);
}

// 0x492840
// std::find_if's instance over the lines (the library's algorithm, the one
// instance its caller find_line needs): the predicate taken by value and
// handed each line's pointer, the iterators copied first as the library
// unwraps them (0.961; left the frame's cookie slot, layout).
static std::vector<ref_ptr<TextPanel::Line> >::iterator findLineIf(
    std::vector<ref_ptr<TextPanel::Line> >::iterator first, std::vector<ref_ptr<TextPanel::Line> >::iterator last,
    std::function<bool(const TextPanel::Line *)> predicate)
{
    std::vector<ref_ptr<TextPanel::Line> >::iterator current = first;
    std::vector<ref_ptr<TextPanel::Line> >::iterator end = last;
    for (; current != end; ++current) {
        if (predicate(current->pointer))
            break;
    }
    return current;
}

// 0x4929b0
// 0.922: the executable builds each of the three default styles in a
// temporary of its own and copies it into its element (16 bytes, then 8)
// where this build copies the whole array. Tried and reverted: the
// array's elements initialised directly (0.739, built in place) and each
// copied from its temporary through a reference (0.791: one slot for the
// three temporaries, the colours read three times).
TextPanel::Line::Line(int columnCount)
    : m_enabled(true), m_value(-1), m_hasStyles(false),
      m_styles({{ui::TextStyle(), ui::TextStyle(), ui::TextStyle()}})
{
    for (int i = columnCount; i > 0; i--) {
        LineColumn *column = new LineColumn();
        m_columns.emplace_back(column);
    }
}

// 0x492c80
// FontSet's fill as std::array::fill in textpanel.h
// (its count-down loop, which the other files' callers need); the
// font's own constructor keeps an index loop for this one.
TextPanel::TextPanel(Panel *parent, const ui::Rect &rect)
    : Panel(parent, PanelPosition(rect)),
      m_background(ui::g_nullDrawable),
      m_styles({{ui::TextStyle(), ui::TextStyle(), ui::TextStyle()}}),
      m_extraLineHeight(0),
      m_selectedLine(-1),
      m_caretPositionFromEnd(0),
      unk_0x194(-1),
      m_alignTop(1),
      m_wordWrap(false),
      m_reservedWidth(0),
      m_paddingLeft(0),
      m_paddingRight(0),
      m_paddingTop(0),
      m_paddingBottom(0),
      m_lineSpacing(0),
      m_lineLeft(2),
      m_lineRight(2),
      m_lineTop(2),
      m_lineBottom(2),
      m_columnSpacing(2),
      m_fonts(g_fontManager->GetFont(11))
{
    m_firstLine = 0;
    m_shownLines = 0;
    m_visibleLines = 0;
    m_scrollBar = NULL;
    m_scrollBarOwned = false;
    m_columns.push_back(TextColumn());
    m_columns.push_back(TextColumn());
    m_keepEmptyLine = 0;
}

// 0x493370 (deleting)
// The compiler's destructor (implicit), expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(TextPanel::Line::~Line);

// 0x493440 (deleting)
// The compiler's destructor (implicit), expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(TextPanel::LineColumn::~LineColumn);

// 0x4934d0 (deleting)
// The compiler's destructor (not declared, textpanel.h), expanded in the
// deleting one. Same 0.968: for two members the executable keeps the
// member's address in the frame and stores the unwinding state again before
// destroying it, as in the copy kept out of line in ListPanel's file
// (0x4817f0); calls and order agree (frame layout only).
KEPT_OUT_OF_LINE_CALLED(TextPanel::~TextPanel);

// 0x4935b0
// A line of the panel's columns, put at the end of the lines.
ref_ptr<TextPanel::Line> TextPanel::create_line()
{
    ref_ptr<Line> line = new Line(m_columns.size());
    m_lines.push_back(line);
    layout(true);
    return line;
}

// 0x4936b0
void TextPanel::clear()
{
    m_lines.clear();
    m_selectedLine = -1;
    layout(true);
}

// 0x4936e0
// The colours of a text with the byte at which each starts made the
// character at which it does.
void TextPanel::color_positions(const char *text, std::vector<TextFontChange> *positions, std::vector<TextFontChange> *colors)
{
    *positions = *colors;
    int characters = 0;
    unsigned int bytes = 0;
    for (unsigned int i = 0; i < colors->size(); i++) {
        while (bytes < (*colors)[i].position) {
            const char *next = text;
            wchar_t character;
            Utf8Read(&next, &character);
            bytes += next - text;
            text = next;
            characters++;
        }
        (*positions)[i].position = characters;
    }
}

// 0x493780
// Takes a line away, by the address of the line.
void TextPanel::remove_line(Line *line)
{
    remove_line(get_line_index(line));
}

// 0x4937a0
// Takes the line of an index away; the chosen line is kept among the lines
// that are left.
void TextPanel::remove_line(int index)
{
    if (index < 0 || index >= (int)m_lines.size())
        return;
    m_lines.erase(m_lines.begin() + index);
    int count = (int)m_lines.size();
    if (m_selectedLine >= count) {
        if (count != 0) {
            m_selectedLine = count - 1;
            layout(true);
            return;
        }
        m_selectedLine = -1;
    }
    layout(true);
}

// 0x493820
// The x of each column is advanced by its alignment as well as its width.
// 0.886 (the empty colours' test as `size() <= 0`, which
// gives the executable's sar/test): the calls and tests in order; the rest
// is frame slots (the cell, the column's width), layout only as read.
void TextPanel::Line::draw(ui::DrawContext *context, const FontSet &fonts, const std::vector<TextColumn> &columns,
                           bool selected, ui::Drawable *background, int disabled,
                           const std::array<ui::TextStyle, 3> &styles, const ui::Rect &rect)
{
    if (selected)
        background->Draw(context, rect);
    int x = rect.x;
    for (unsigned int i = 0; i < m_columns.size(); i++) {
        const TextColumn &column = columns[i];
        int width = column.width;
        if (width == -1)
            width = rect.width - x + rect.x;
        ui::Rect cell(x, rect.y, width, rect.height);
        x += column.alignment + width;
        LineColumn *piece = m_columns[i].pointer;
        if (piece->m_background.pointer != NULL)
            piece->m_background.pointer->Draw(context, cell);
        if (piece->text.Length() != 0) {
            if (GetDebugOutlines())
                context->DrawRect(cell, ui::Color(0x5fff0000, false), 1);
            const std::array<ui::TextStyle, 3> *pieceStyles = &styles;
            if (piece->m_hasStyles)
                pieceStyles = &piece->m_styles;
            else if (m_hasStyles)
                pieceStyles = &m_styles;
            const ui::TextStyle *style;
            if (disabled == 1 || !m_enabled)
                style = &(*pieceStyles)[2];
            else if (selected)
                style = &(*pieceStyles)[1];
            else
                style = &(*pieceStyles)[0];
            if (piece->colors.size() <= 0) {
                ref_ptr<const ui::Font> font = fonts.m_fonts[0];
                context->SetFont(font);
                const_cast<ui::TextStyle *>(style)->DrawStringInRect(context, piece->text.cString(), piece->text.Length(),
                                                                 cell, column.GetDrawFlags());
            }
            else
                draw_colored(i, context, fonts, columns, style, cell);
        }
    }
}

// 0x493a20
// Draws the column's text in runs, one per change of font: each run is
// measured in its font, the text of the run is drawn in the cell of its
// width, and the next run starts where it ended. The executable sets the
// font again at the end of each run, before it takes the next change, and
// that is kept here. Same 0.92: the same 198 instructions, but this build
// takes the column's address and the wide text's start in a different order
// and so lays its frame out differently (the executable works out the
// column's address before the conversion, this build after it).
void TextPanel::Line::draw_colored(unsigned int column, ui::DrawContext *context, const FontSet &fonts,
                                   const std::vector<TextColumn> &columns, const ui::TextStyle *style,
                                   const ui::Rect &rect)
{
    const TextColumn &textColumn = columns[column];
    LineColumn *piece = m_columns[column].pointer;
    std::wstring text;
    Utf8ToWide(piece->text.cString(), piece->text.Length(), &text);
    const wchar_t *characters = text.c_str();
    std::vector<TextFontChange>::const_iterator change = piece->colors.begin();
    int x = 0;
    int start = 0;
    bool done = false;
    const ui::Font *font = fonts.m_fonts[0].pointer;
    for (;;) {
        context->SetFont(font);
        int end;
        if (change == piece->colors.end()) {
            font = NULL;
            end = (int)text.size();
            done = true;
        }
        else {
            font = fonts.m_fonts[change->font].pointer;
            end = (int)change->position;
        }
        int length = end - start;
        const wchar_t *begin = characters + start;
        ui::Position size(0, 0);
        ui::MeasureString(context, begin, length, &size);
        std::string utf8;
        WideToUtf8(begin, length, &utf8);
        ui::Rect cell(rect.x + x, rect.y, size.x, rect.height);
        const_cast<ui::TextStyle *>(style)->DrawStringInRect(context, utf8.c_str(), utf8.size(), cell,
                                                             textColumn.GetDrawFlags());
        if (done)
            break;
        x += size.x;
        start = end;
        context->SetFont(font);
        ++change;
    }
}

// 0x493cb0
const char *TextPanel::get_column_title(unsigned int column)
{
    return m_columns[column].title.cString();
}

// 0x493cd0
int TextPanel::get_column_width(unsigned int column)
{
    return m_columns[column].width;
}

// 0x493cf0
// A gap comes before each column: the x of a column is the width of those
// in front of it and their gaps, and the gap before it. Same 0.86: the sum is
// the same and vectorized the same way; this build keeps the spacing and the
// columns' table in registers for the tail of the loop where the executable
// reads them from the panel again, which costs it a different frame and its
// last few instructions.
int TextPanel::get_column_x(unsigned int column)
{
    unsigned int x = m_columnSpacing;
    for (unsigned int i = 0; i < column; i++)
        x += m_columns[i].width + m_columnSpacing;
    return x;
}

// A rectangle less the border's insets (left, right, top, bottom), read
// from the rectangle the call returns (a temporary, as verticalInsets).
static __forceinline ui::Rect insetRect(const ui::Rect &rect, const ui::Rect &insets)
{
    return ui::Rect(rect.x + insets.x, rect.y + insets.width, rect.width - insets.y - insets.x,
                    rect.height - insets.height - insets.width);
}

// The text's area with the border's insets around it again (insetRect's
// reverse), both read from the rectangles the calls return.
static __forceinline ui::Rect outsetRect(const ui::Rect &text, const ui::Rect &insets)
{
    return ui::Rect(text.x - insets.x, text.y - insets.width, insets.y + insets.x + text.width,
                    insets.height + insets.width + text.height);
}

// 0x493e70
// The border's insets are its left, right, top and bottom widths.
// Same 0.89 (the insets read from the call's
// temporary): the executable stores the panel's rectangle into the returned
// one before it reads it back, and repeats the function's end for a hidden
// scroll bar; the reads, sums and stores are the same. Layout only (two
// attempts).
ui::Rect TextPanel::get_text_rect()
{
    ui::Rect rect = get_rect();
    rect = ui::Rect(rect.x + m_paddingLeft, rect.y + m_paddingTop, rect.width - m_paddingRight - m_paddingLeft,
                    rect.height - m_paddingBottom - m_paddingTop);
    rect = insetRect(rect, m_look.GetBorder(!m_enabled)->GetInsets());
    rect.width -= m_scrollBar != NULL && m_scrollBar->m_visible ? m_scrollBar->m_rect.width : 0;
    return rect;
}

// 0x493f70
// Lines not aligned to the top are centred in the text's area.
ui::Rect TextPanel::get_line_rect(int line)
{
    ui::Rect rect = get_text_rect();
    const ui::Font *font = m_fonts.GetTallest();
    int fontHeight = font != NULL ? font->m_height : 1;
    int spacing = m_extraLineHeight + m_lineBottom + m_lineTop + m_lineSpacing;
    int y = (line - m_firstLine) * (spacing + fontHeight);
    if (m_alignTop == 0) {
        font = m_fonts.GetTallest();
        int height = rect.height;
        int lines = ((font != NULL ? font->m_height : 1) + spacing) * m_shownLines;
        int shown = Min(lines, height);
        rect.y += height / 2 - shown / 2 + y;
        rect.height = line_height();
    }
    else {
        rect.y += y;
        rect.height = line_height();
    }
    return rect;
}

// 0x4940c0
// The caret of a text of one line: its x is the width of the text less its
// last m_caretPositionFromEnd characters, on the chosen line, and it is two pixels wide.
ui::Rect TextPanel::get_caret_rect()
{
    ui::Rect rect = get_line_rect(m_selectedLine);
    std::wstring text;
    Utf8ToWide(get_line_text(0, 0), &text);
    rect.width = 2;
    if (m_caretPositionFromEnd > 0) {
        ui::DrawContext context(m_renderArea);
        ui::Position size(0, 0);
        ui::MeasureString(&context, text.c_str(), text.size() - m_caretPositionFromEnd, &size);
        rect.x = size.x;
    }
    return rect;
}

// 0x4941e0
// "Text Panel Details:": each line's index and value, and each of its
// columns' index, text and background, for the error a drop-down list logs
// when it cannot find a value.
String TextPanel::get_details()
{
    String details("Text Panel Details:\n");
    for (long i = 0; i < (long)m_lines.size(); i++) {
        Line *line = m_lines[i].pointer;
        details += String("%d. id: %d", i, (long)line->m_value);
        for (unsigned int j = 0; j < line->m_columns.size(); j++) {
            LineColumn *column = line->m_columns[j].pointer;
            details += String("[c%d:", j);
            if (column->text.Length() > 0)
                details += String(" txt: %s", column->text.cString());
            if (column->m_background.pointer != NULL)
                details += String("img: yes ");
            details += String("]");
        }
        details += "\n";
    }
    return details;
}

// 0x4944d0
int TextPanel::get_line_value(int index)
{
    return m_lines[index].pointer->m_value;
}

// 0x4944f0
// Exact: the executable tests the index once against
// -1 and branches twice (je for -1, jl for the other negatives), which
// `== -1 || < -1` gives.
int TextPanel::get_selected_value()
{
    if (m_selectedLine == -1 || m_selectedLine < -1)
        return -1;
    return m_lines[m_selectedLine].pointer->m_value;
}

// The border's top and bottom insets added, read from the rectangle the
// call returns (a temporary: a named copy would give the function a stack
// cookie the executable has not).
static __forceinline int verticalInsets(const ui::Rect &insets)
{
    return insets.height + insets.width;
}

// 0x494510
// The line's height times their number, plus the padding and the border's
// top and bottom.
int TextPanel::get_total_height()
{
    int count = (int)m_lines.size();
    const ui::Font *font = m_fonts.GetTallest();
    int fontHeight = font != NULL ? font->m_height : 1;
    int lineHeight = m_lineBottom + m_lineTop + m_lineSpacing + m_extraLineHeight + fontHeight;
    return count * lineHeight + m_paddingBottom + m_paddingTop + verticalInsets(m_look.GetBorder(!m_enabled)->GetInsets());
}

// 0x4945a0
// The height of the whole lines that fit in a height: at least one, at most
// all of them, with the padding and the border's top and bottom.
int TextPanel::get_fitting_height(int height)
{
    int lineHeight = line_height();
    int extra = m_paddingBottom + m_paddingTop + verticalInsets(m_look.GetBorder(!m_enabled)->GetInsets());
    height = (height - extra) / lineHeight;
    int lines = Max(1, +height);
    lines = Min(lines, (int)m_lines.size());
    return lines * lineHeight + extra;
}

// 0x494670
int TextPanel::get_line_index(Line *line)
{
    std::vector<ref_ptr<Line> >::iterator found =
        std::find_if(m_lines.begin(), m_lines.end(), [line](const ref_ptr<Line> &other) { return other.pointer == line; });
    if (found == m_lines.end())
        return -1;
    return (int)(found - m_lines.begin());
}

// 0x4946d0
// The line under a point, kept between the first and the last shown: the
// vertical distance to the text's top over the height of a line. The
// executable reads the point's and the panel's y before the border's call.
int TextPanel::get_line_at(const ui::Position &point, bool enabledOnly)
{
    int y = point.y;
    int panelY = m_rect.y;
    int top = m_paddingTop + m_look.GetBorder(!m_enabled)->GetInsets().width;
    int line = (y - panelY - top) / line_height() + m_firstLine;
    int last = m_firstLine != -1 ? m_firstLine + m_shownLines - 1 : -1;
    ClampTo(line, +m_firstLine, last);
    if (enabledOnly && is_line_disabled(line))
        return -1;
    return line;
}

// 0x4947c0
int TextPanel::get_line_index_by_value(int value)
{
    for (std::vector<ref_ptr<Line> >::iterator it = m_lines.begin(); it != m_lines.end(); ++it) {
        if ((*it).pointer->m_value == value)
            return (int)(it - m_lines.begin());
    }
    return -1;
}

// 0x494810
// The index of the first line a predicate chooses, -1 for none. The
// predicate takes a line's address (the drop-down list's callers make it so;
// textpanel.h says why the line goes through a lambda here). The executable
// keeps the instance of std::find_if out of line (0x492840) and calls it with
// a copy of the predicate: written above as findLineIf, the library's
// algorithm for this one instance, since this build's ref_ptr does not
// convert to its pointer (exact).
int TextPanel::find_line(const std::function<bool(const Line *)> &predicate)
{
    std::vector<ref_ptr<Line> >::iterator line = findLineIf(m_lines.begin(), m_lines.end(), predicate);
    if (line == m_lines.end())
        return -1;
    return (int)(line - m_lines.begin());
}

// 0x4948d0
// The index of the first line whose column's text is a text, -1 for none.
// The count read once (endgreedy --size: 0.944).
int TextPanel::get_line_index_by_text(const char *text, int column)
{
    for (unsigned int i = 0, iCount = m_lines.size(); i < iCount; i++) {
        if (strcmp(m_lines[i].pointer->m_columns[column].pointer->text.cString(), text) == 0)
            return (int)i;
    }
    return -1;
}

// 0x494950
int TextPanel::get_selection()
{
    return m_selectedLine;
}

// 0x494960
TextPanel::Line *TextPanel::get_line(int index)
{
    return m_lines[index].pointer;
}

// 0x494980
// The text of a column of a line, "" for no such line.
const char *TextPanel::get_line_text(int line, int column)
{
    if (line >= 0 && line < (int)m_lines.size())
        return m_lines[line].pointer->m_columns[column].pointer->text.cString();
    return "";
}

// 0x4949d0
// TextPanel::line_height (inline in textpanel.h), kept out of line here.
KEPT_OUT_OF_LINE(TextPanel::line_height);

// 0x494a10
// The room for a line's text: the text's width less the line's margins and
// the reserved width, and the line's height.
ui::Position TextPanel::get_line_size()
{
    const ui::Font *font = m_fonts.GetTallest();
    int height = (font != NULL ? font->m_height : 1) + m_extraLineHeight + m_lineSpacing + m_lineTop + m_lineBottom;
    ui::Position size;
    size.y = height;
    size.x = get_text_rect().width - m_reservedWidth - m_lineRight - m_lineLeft;
    return size;
}

// 0x494a80
int TextPanel::get_column_count()
{
    return m_columns.size();
}

// 0x494aa0
int TextPanel::get_shown_lines()
{
    return m_shownLines;
}

// 0x494ab0
// 0.77: the same call and arithmetic; the executable reads the line's
// rectangle through the pointer the call returns, keeps `this` in a frame
// slot and has no stack cookie (a reference to the result, tried, adds one).
ui::Rect TextPanel::get_line_text_rect(int line)
{
    ui::Rect rect = get_line_rect(line);
    return ui::Rect(rect.x + m_lineLeft, rect.y + m_lineTop, rect.width - m_lineRight - m_lineLeft,
                    rect.height - m_lineBottom - m_lineTop);
}

// 0x494b20
ref_ptr<TextPanel::Line> TextPanel::get_selected_line()
{
    if (m_selectedLine == -1)
        return ref_ptr<Line>();
    return m_lines[m_selectedLine];
}

// 0x494ba0
const ui::Font *FontSet::GetTallest() const
{
    const ui::Font *tallest = m_fonts[0].pointer;
    if (m_fonts[1].pointer != NULL && m_fonts[1].pointer->m_height > tallest->m_height)
        tallest = m_fonts[1].pointer;
    if (m_fonts[2].pointer != NULL && m_fonts[2].pointer->m_height > tallest->m_height)
        tallest = m_fonts[2].pointer;
    if (m_fonts[3].pointer != NULL && m_fonts[3].pointer->m_height > tallest->m_height)
        tallest = m_fonts[3].pointer;
    return tallest;
}

// 0x494be0
unsigned int TextColumn::GetDrawFlags() const
{
    unsigned int flags = 0;
    // Cases 1 and 3 are the executable's own (its jump table has all four):
    // both left-aligned, DT_LEFT being 0. 0.88: the executable sends them to
    // the default's `or` (two attempts: a store of DT_LEFT, a bare break).
    switch (alignment) {
    case 0:
        flags = DT_CENTER;
        break;
    case 1:
        flags = DT_LEFT;
        break;
    case 2:
        flags = DT_RIGHT;
        break;
    case 3:
        flags = DT_LEFT;
        break;
    }
    return flags | DT_VCENTER;
}

// 0x494c20
// A line of the panel's columns, put in at an index.
ref_ptr<TextPanel::Line> TextPanel::create_line(int index)
{
    ref_ptr<Line> line = new Line(m_columns.size());
    insert_line_at(line, index);
    return line;
}

// 0x494d00
// Sorted lines go in front of the first line whose first column's text
// comes after theirs (CompareStringA, ignoring case).
void TextPanel::insert_line_at(const ref_ptr<Line> &line, int index)
{
    if (unk_0x194 != -1) {
        std::vector<ref_ptr<Line> >::iterator it = m_lines.begin();
        for (; it != m_lines.end(); ++it) {
            if (CompareStringA(LOCALE_USER_DEFAULT, NORM_IGNORECASE, line.pointer->m_columns[0].pointer->text.cString(),
                               -1, (*it).pointer->m_columns[0].pointer->text.cString(), -1) == CSTR_LESS_THAN)
                break;
        }
        m_lines.insert(it, line);
    }
    else if (index >= (int)m_lines.size())
        m_lines.push_back(line);
    else
        m_lines.insert(m_lines.begin() + index, line);
    layout(true);
}

// 0x494df0
// A line past the last or before the first (with no line shown, -1) is not
// shown; the executable compares the first line shown and the count of them.
bool TextPanel::is_line_shown(int line)
{
    return line >= m_firstLine && line < m_firstLine + m_shownLines;
}

// 0x494e20
// The line of an index goes to where it would be `count` places on, kept
// among the lines; the line's new index is chosen when `select`.
void TextPanel::move_line(int index, int count, bool select)
{
    if (index == -1)
        return;
    if (index >= (int)m_lines.size())
        return;
    int position = Clamp(index + count, 0, (int)m_lines.size() - 1);
    ref_ptr<Line> line = m_lines[index];
    m_lines.erase(m_lines.begin() + index);
    m_lines.insert(m_lines.begin() + position, line);
    if (select)
        set_selection(position);
}

// 0x494f20
void TextPanel::place_scroll_bar()
{
    if (m_scrollBarOwned) {
        ui::Rect rect = m_scrollBar->get_rect();
        rect.x = m_rect.width - m_scrollBar->m_rect.width;
        rect.y = 0;
        rect.height = m_rect.height;
        m_scrollBar->set_fixed_position(rect);
        m_scrollBar->move_to_top();
    }
}

// 0x494fb0
// The scroll bar shows only when there are more lines than room for them.
void TextPanel::layout(bool redraw)
{
    int count = m_lines.size();
    if (count > 0 && get_text_rect().height >= 0) {
        // The line height is worked out twice (windows.h's max).
        int lineHeight = line_height() > 1 ? line_height() : 1;
        m_visibleLines = get_text_rect().height / lineHeight;
        int one = 1;
        m_visibleLines = Max(m_visibleLines, one);
        m_shownLines = Min(m_visibleLines, count);
        if (m_firstLine < 0)
            m_firstLine = 0;
        else if (m_firstLine > count - m_shownLines)
            m_firstLine = count - m_shownLines;
    }
    else {
        m_firstLine = -1;
        m_shownLines = 0;
    }
    if (m_scrollBar != NULL) {
        if (redraw)
            static_cast<ScrollBarPanel *>(m_scrollBar)->set_range(count - m_visibleLines + 1, m_firstLine);
        if (count > m_visibleLines && m_visible)
            m_scrollBar->set_visible(1);
        else
            m_scrollBar->set_visible(0);
    }
}

// 0x495110
// Empties the text through the virtual clear (0x4936b0): the non-virtual
// call the screens and the drop-down lists make, kept out of line here. The
// name is ours.
void TextPanel::remove_all_lines()
{
    clear();
}

// 0x495120
// The whole lines that fit in a height, at least one, with the padding and
// the border: get_fitting_height (0x4945a0) without the limit of the number
// of lines.
int TextPanel::get_snapped_height(int height)
{
    int lineHeight = line_height();
    int extra = m_paddingBottom + m_paddingTop + verticalInsets(m_look.GetBorder(!m_enabled)->GetInsets());
    height = (height - extra) / lineHeight;
    int lines = Max(1, height);
    return lines * lineHeight + extra;
}

// 0x4951d0
void TextPanel::set_alignment(int alignment, int alignTop, unsigned int column)
{
    if (column >= m_columns.size())
        m_columns.resize(column + 1);
    m_columns[column].alignment = alignment;
    m_alignTop = alignTop;
}

// 0x495240
void TextPanel::set_background(ui::Drawable *drawable)
{
    m_look.SetBackground(drawable);
}

// 0x495250
// A column's width and its title. The title is a temporary String assigned
// with the copy assignment, as the executable does: it copies the text into
// a temporary and then into the column (String's move assignment,
// engine/strings/strings.h, is a later addition the executable has not).
void TextPanel::set_column(int column, int width, const char *title)
{
    m_columns[column].width = width;
    m_columns[column].title = static_cast<const String &>(String(title));
}

// 0x4952f0
// Chooses the first line of a value, and returns the line chosen (-1 for
// none: the lines are not changed then).
int TextPanel::set_selection_by_value(int value)
{
    for (std::vector<ref_ptr<Line> >::iterator line = m_lines.begin(); line != m_lines.end(); ++line) {
        if ((*line).pointer->m_value == value) {
            m_selectedLine = (int)(line - m_lines.begin());
            layout(true);
            return m_selectedLine;
        }
    }
    return -1;
}

// 0x495350
// The selection is kept as a short.
void TextPanel::set_selection(int line)
{
    if (line < (int)m_lines.size()) {
        m_selectedLine = (short)line;
        layout(true);
    }
}

// 0x495390
// Chooses the first line whose column's text is a text (strcmp), and returns
// the line chosen (-1 for none: the lines are not changed then).
int TextPanel::set_selection_by_text(const char *text, int column)
{
    for (std::vector<ref_ptr<Line> >::iterator line = m_lines.begin(); line != m_lines.end(); ++line) {
        if (strcmp((*line).pointer->m_columns[column].pointer->text.cString(), text) == 0) {
            m_selectedLine = (int)(line - m_lines.begin());
            layout(true);
            return m_selectedLine;
        }
    }
    return -1;
}

// 0x495430
// The characters of the chosen line that come after the caret, which is how
// the input panels count it (get_caret_rect works the caret's x out from it).
void TextPanel::set_caret_position(unsigned int positionFromEnd)
{
    m_caretPositionFromEnd = positionFromEnd;
}

// 0x495440
void TextPanel::set_single_line(Line *line)
{
    if (line == NULL) {
        m_lines.clear();
        layout(true);
        return;
    }
    m_lines.resize(1);
    m_lines[0] = line;
    layout(true);
}

// 0x4954a0
// Whether a text without a line keeps one empty line (an input field does,
// to have a caret on it).
void TextPanel::set_keep_empty_line(int keep)
{
    m_keepEmptyLine = keep;
}

// 0x4954b0
void TextPanel::set_font(const ui::Font *font)
{
    ref_ptr<const ui::Font> held = font;
    for (int i = 0; i < 4; i++)
        m_fonts.m_fonts[i] = held;
    layout(true);
}

// 0x495560
void TextPanel::set_fonts(const FontSet &fonts)
{
    m_fonts = fonts;
    layout(true);
}

// 0x4955c0
void TextPanel::set_formatted_text(const FormattedText &text)
{
    set_text(text.text.cString(), text.colors);
}

// 0x495630
void TextPanel::set_column_alignment(int alignment, unsigned int column)
{
    if (column >= m_columns.size())
        m_columns.resize(column + 1);
    m_columns[column].alignment = alignment;
}

// 0x495690
// The styles of a line: all three of them, copied in one block (0x48 bytes)
// as the executable does, and the line remembers it has styles of its own.
void TextPanel::set_line_styles(int line, const std::array<ui::TextStyle, 3> &styles)
{
    Line *found = m_lines[line].pointer;
    found->m_styles = styles;
    found->m_hasStyles = true;
}

// 0x4956e0
// How many columns the lines are made of (the columns keep their titles).
void TextPanel::set_column_count(int count)
{
    m_columns.resize(count);
}

// 0x495700
// The panel takes the mouse while it has a scroll bar.
void TextPanel::set_scroll_bar(Panel *scrollBar, bool owned)
{
    m_scrollBar = scrollBar;
    m_scrollBarOwned = owned;
    if (scrollBar != NULL)
        set_rect(get_rect());
    m_handleMouseInput = scrollBar != NULL;
}

// 0x495770
void TextPanel::set_line_spacing(int spacing)
{
    m_lineSpacing = spacing;
    layout(true);
}

// 0x495790
void TextPanel::set_word_wrap(bool wrap)
{
    m_wordWrap = wrap;
}

// 0x4957a0
// Shows the lines from `first` on, and counts as shown those that are left
// (the executable reuses the parameter for the count).
void TextPanel::set_first_line(int first)
{
    m_firstLine = first;
    first = (int)m_lines.size() - first;
    m_shownLines = Min(first, m_visibleLines);
}

// 0x495c10
// The scroll bar's actions scroll the lines.
int TextPanel::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (m_scrollBar != NULL && from == m_scrollBar) {
        switch (action) {
        case 0:
            scroll(SCROLL_LINE_UP, 0, true);
            return 1;
        case 1:
            scroll(SCROLL_LINE_DOWN, 0, true);
            return 1;
        case 2:
            scroll(SCROLL_PAGE_UP, 0, true);
            return 1;
        case 3:
            scroll(SCROLL_PAGE_DOWN, 0, true);
            return 1;
        case 4:
            scroll(SCROLL_TO, (short)value1, false);
            return 1;
        }
    }
    return Panel::action(from, action, value1, value2);
}

// 0x495da0
// Adds a line of a text of the string tables and a value, at the end.
void TextPanel::add_line(int id, int value)
{
    insert_line(m_lines.size(), id, value, std::vector<TextFontChange>());
}

// 0x495e20
// Adds a line of two columns' texts and a value, at the end (through the
// virtual insert, as the executable calls it).
void TextPanel::add_line(const char *text, const char *text2, int value)
{
    insert_line(m_lines.size(), text, text2, value, std::vector<TextFontChange>());
}

// 0x495eb0
void TextPanel::add_line(const char *text, int unk, std::vector<TextFontChange> colors)
{
    insert_line(m_lines.size(), text, unk, colors);
}

// 0x495f40
// Without word wrap, each line of the text is a line of the panel.
void TextPanel::append_text(const char *text, std::vector<TextFontChange> colors)
{
    if (text == NULL) {
        if (m_keepEmptyLine != 0)
            add_line("", 0, std::vector<TextFontChange>());
    }
    else if (*text == '\0')
        add_line("", 0, std::vector<TextFontChange>());
    else if (m_wordWrap)
        wrap_text(text, &colors, 0);
    else {
        std::wstring wide;
        if (Utf8ToWide(text, &wide)) {
            const wchar_t *line = wide.c_str();
            const wchar_t *end = line;
            for (;;) {
                while (*end != L'\n' && *end != L'\0')
                    end++;
                std::string utf8;
                WideToUtf8(line, end - line, &utf8);
                add_line(utf8.c_str(), 0, std::vector<TextFontChange>());
                if (*end == L'\0')
                    break;
                end++;
                line = end;
            }
        }
    }
}

// 0x496130
// Replaces the line of an index: the new line goes in in front of it (the
// lines are not sorted for it) and the old one is taken away, the chosen
// line kept as it was.
void TextPanel::set_line(int index, const char *text, const char *text2, int value)
{
    int sorted = unk_0x194;
    int selected = m_selectedLine;
    unk_0x194 = -1;
    insert_line(index, text, text2, value, std::vector<TextFontChange>());
    remove_line(index + 1);
    unk_0x194 = sorted;
    m_selectedLine = selected;
}

// 0x496260
// The background and the border are the state's (disabled or not); with
// PANELDEBUG, the rectangle and the text's area are outlined.
// Same 0.84 (the insets read from the call's temporary
// and the font's counted pointer let go right after SetFont): the calls
// and the stores in order; the executable gives each temporary rectangle a
// slot of its own (a frame 0x14 bytes larger). Layout only.
void TextPanel::draw()
{
    ui::DrawContext context(m_renderArea);
    context.SetClip(get_rect());
    m_look.DrawBackground(!m_enabled, &context, get_text_rect());
    context.SetFont(ref_ptr<const ui::Font>(m_fonts.m_fonts[0]));
    if (GetDebugOutlines()) {
        context.DrawRect(get_rect(), ui::Color(0xf0000ff, false), 1);
        context.DrawRect(get_text_rect(), ui::Color(0xf00ff00, false), 1);
    }
    for (int i = 0; i < m_shownLines; i++)
        draw_line(&context, m_firstLine + i, m_firstLine + i == m_selectedLine);
    m_look.DrawBorder(!m_enabled, &context,
                           outsetRect(get_text_rect(), m_look.GetBorder(!m_enabled)->GetInsets()));
}

// 0x4964b0
// 0.795: the executable reads the line, the enabled flag and the background
// before the rectangle's call and keeps the line in a frame slot; the line
// read in the call's place instead gives 0.767.
void TextPanel::draw_line(ui::DrawContext *context, int line, bool selected)
{
    Line *drawn = m_lines[line].pointer;
    drawn->draw(context, m_fonts, m_columns, selected, m_background.pointer, !m_enabled, m_styles,
                get_line_text_rect(line));
}

// 0x4965f0
// 0x494810's twin: the same search for the panels that hand the predicate
// over instead of pointing at it. The executable has both, and both call
// the same find_if instance (0x492840, findLineIf above): that gives
// this one find_line's predicate type, a line's pointer, and its callers'
// lambdas take the pointer (0.957; this build would expand its own
// instance over the counted pointers). The callers' lambdas take
// `const Line *const &` where that keeps their scores (the setup screen's,
// the file screens'), the pointer by value where it raises them (the
// campaign editor's 0x6a5450, 0.886 to 0.943).
int TextPanel::find_line_if(const std::function<bool(const Line *)> &predicate)
{
    std::vector<ref_ptr<Line> >::iterator line = findLineIf(m_lines.begin(), m_lines.end(), predicate);
    if (line == m_lines.end())
        return -1;
    return (int)(line - m_lines.begin());
}

// 0x4966b0
// The first column of the line that has a text.
String TextPanel::get_line_label(int line)
{
    Line *found = m_lines[line].pointer;
    for (unsigned int i = 0; i < found->m_columns.size(); i++) {
        LineColumn *column = found->m_columns[i].pointer;
        if (column->text.Length() > 0)
            return column->text;
    }
    return String();
}

// 0x496790
PanelHelp &TextPanel::get_line_help(int line)
{
    return m_lines[line].pointer->m_help;
}

// 0x4967b0
// Past the last line is disabled as well: the mouse does not choose it.
// An int, not a bool: the true is made in eax and the caller (find_line,
// 0x494810) tests eax (exact).
int TextPanel::is_line_disabled(int line)
{
    if (line < 0 || line >= (int)m_lines.size())
        return true;
    Line *found = m_lines[line].pointer;
    return found->m_enabled == false;
}

// 0x4967f0
void TextPanel::insert_line(int index, int id, int value, std::vector<TextFontChange> colors)
{
    insert_line(index, get_text(id), value, std::move(colors));
}

// 0x4968b0
void TextPanel::insert_line(int index, const char *text, int unk, std::vector<TextFontChange> colors)
{
    insert_line(index, text, NULL, unk, std::move(colors));
}

// 0x496960
void TextPanel::insert_line(int index, const char *text, const char *text2, int value,
                            std::vector<TextFontChange> colors)
{
    ref_ptr<Line> line = new Line(m_columns.size());
    line.pointer->m_columns[0].pointer->set_text(String(text));
    line.pointer->m_columns[1].pointer->set_text(String(text2));
    line.pointer->m_value = value;
    line.pointer->m_columns[0].pointer->colors = colors;
    insert_line_at(line, index);
}

// 0x496af0
// The arrows and the pages scroll the lines, and go on to the parent of a
// tab stop; Home and End do not.
// Exact with each scroll followed by its own copy of the
// parent's call and return. With the four cases breaking to one shared
// tail, the SSA optimizer sinks their four calls into one (a register for
// the constant); with a tail each, the back end cross-jumps the copies
// after the pushes, as the executable has it.
int TextPanel::key_down_action(int key, short count, int alt, int control, int shift)
{
    switch (key) {
    case VK_DOWN:
        scroll(SCROLL_LINE_DOWN, 0, true);
        if (m_parent != NULL && m_tabStop)
            m_parent->key_down_action(key, count, alt, control, shift);
        return 1;
    case VK_UP:
        scroll(SCROLL_LINE_UP, 0, true);
        if (m_parent != NULL && m_tabStop)
            m_parent->key_down_action(key, count, alt, control, shift);
        return 1;
    case VK_NEXT:
        scroll(SCROLL_PAGE_DOWN, 0, true);
        if (m_parent != NULL && m_tabStop)
            m_parent->key_down_action(key, count, alt, control, shift);
        return 1;
    case VK_PRIOR:
        scroll(SCROLL_PAGE_UP, 0, true);
        if (m_parent != NULL && m_tabStop)
            m_parent->key_down_action(key, count, alt, control, shift);
        return 1;
    case VK_HOME:
        scroll(SCROLL_HOME, 0, true);
        return 1;
    case VK_END:
        scroll(SCROLL_END, 0, true);
        return 1;
    default:
        return 0;
    }
}

// 0x496bc0
// A text with a scroll bar takes the focus, and its parents with it; the
// parent hears of the press.
int TextPanel::mouse_left_down_action(int x, int y, int control, int shift)
{
    if (m_scrollBar != NULL) {
        Panel *child = this;
        for (Panel *parent = m_parent; parent != NULL; parent = parent->m_parent) {
            parent->push_focus(child);
            child = parent;
        }
    }
    if (m_parent != NULL)
        m_parent->action(this, 1, 0, 0);
    return 0;
}

// 0x496c10
int TextPanel::mouseWheelAction(const MouseWheel &wheel)
{
    if (wheel.notches > 0) {
        scroll(SCROLL_LINE_UP, 0, true);
        return 1;
    }
    if (wheel.notches < 0) {
        scroll(SCROLL_LINE_DOWN, 0, true);
        return 1;
    }
    return 0;
}

// 0x496d00
void TextPanel::scroll(int how, int amount, bool redraw)
{
    int first = m_firstLine;
    switch (how) {
    case SCROLL_BY:
        first += amount;
        break;
    case SCROLL_TO:
        first = amount;
        break;
    case SCROLL_LINE_DOWN:
        first++;
        break;
    case SCROLL_LINE_UP:
        first--;
        break;
    case SCROLL_PAGE_DOWN:
        first += m_shownLines - 1;
        break;
    case SCROLL_PAGE_UP:
        first += 1 - m_shownLines;
        break;
    case SCROLL_HOME:
        first = 0;
        break;
    case SCROLL_END:
        first = m_lines.size() - 1;
        break;
    }
    m_firstLine = first;
    layout(redraw);
}

// 0x496df0
// The help (a text and an id) of a line.
void TextPanel::set_line_help(int line, const PanelHelp &help)
{
    Line *found = m_lines[line].pointer;
    found->m_help = help;
}

// 0x496e20
void TextPanel::set_rect(const ui::Rect &rect)
{
    Panel::set_rect(rect);
    layout(true);
    place_scroll_bar();
}

// 0x496e50
// A text of a String, without colours of parts (the executable gives the
// virtual set_text an empty vector).
void TextPanel::set_text(const String &text)
{
    set_text(text.cString(), std::vector<TextFontChange>());
}

// 0x496ec0
void TextPanel::set_visible(int visible)
{
    Panel::set_visible(visible);
    layout(true);
}

// 0x496ee0
// Shows the lines up to `last` (at least the first) and counts as shown the
// first `m_visibleLines` of the lines, less one (the executable reuses the
// parameter for the count).
void TextPanel::set_last_line(int last)
{
    int first = 0;
    if (last - m_visibleLines + 1 >= 0)
        first = last - m_visibleLines + 1;
    m_firstLine = first;
    last = (int)m_lines.size() - 1;
    m_shownLines = Min(m_visibleLines, last);
}

// 0x496f30
// Whether a line is disabled (the mouse does not choose it); the argument
// says disabled, the member says enabled.
void TextPanel::set_line_disabled(int line, bool disabled)
{
    m_lines[line].pointer->m_enabled = !disabled;
}

// 0x496f50
// The colours (foreground and background) of the first two styles of a line,
// the normal and the highlighted one. The executable takes five arguments
// and reads the first two colours only: the callers pass two more (a
// highlighted pair) that it ignores, and they are ignored here as well.
void TextPanel::set_line_colors(int line, const ui::Color &foreground, const ui::Color &background,
                                const ui::Color &unk_0x14, const ui::Color &unk_0x18)
{
    m_lines[line].pointer->m_hasStyles = true;
    m_lines[line].pointer->m_styles[0].m_forgroundColor = foreground;
    m_lines[line].pointer->m_styles[0].m_backgroundColor = background;
    m_lines[line].pointer->m_styles[1].m_forgroundColor = foreground;
    m_lines[line].pointer->m_styles[1].m_backgroundColor = background;
}

// 0x496fc0
void TextPanel::set_text(int id)
{
    set_text(get_text(id), std::vector<TextFontChange>());
}

// 0x497040
void TextPanel::set_text(const char *text, std::vector<TextFontChange> colors)
{
    clear();
    append_text(text, colors);
}

// 0x4970c0
// No line at all is one empty line, when the panel keeps one.
void TextPanel::set_text(const char **lines, short count)
{
    clear();
    if (count == 0) {
        if (m_keepEmptyLine != 0)
            add_line("", 0, std::vector<TextFontChange>());
    }
    else {
        for (short i = 0; i < count; i++)
            add_line(lines[i], 0, std::vector<TextFontChange>());
    }
}

// 0x4971c0
void TextPanel::set_colors(const ui::Color &foreground, const ui::Color &background)
{
    m_styles[0].m_forgroundColor = foreground;
    m_styles[0].m_backgroundColor = background;
}

// 0x4971f0
void TextPanel::set_text(const char *key)
{
    const char *text = g_localization->GetString(key);
    String value(text != NULL ? text : "");
    set_text(value.cString(), std::vector<TextFontChange>());
}

// 0x4972d0
// The colours of a part of a text (`count` characters from `first`): those
// that start in it, at their place in the part; and the last colour of the
// text when none does. 0.962 with each change built in
// place from two named values (emplace_back, the executable passes their
// addresses) and the last colour read by index.
void TextPanel::split_colors(const std::vector<TextFontChange> &colors, std::vector<TextFontChange> *part, int count, int first)
{
    if (colors.size() == 0)
        return;
    int end = first + count;
    for (std::vector<TextFontChange>::const_iterator color = colors.begin(); color != colors.end(); ++color) {
        if ((int)color->position > end)
            return;
        if ((int)color->position >= first) {
            unsigned int position = color->position - first;
            int font = color->font;
            part->emplace_back(position, font);
        }
    }
    if (part->empty()) {
        unsigned int position = 0;
        int font = colors[colors.size() - 1].font;
        part->emplace_back(position, font);
    }
}

// 0x4973a0
// The text's lines (ended by "\r\n", "\n" or "\r") are cut where they
// are wider than the room for a line less 10, at the last space before;
// each part becomes a line of its own, added at the end, or, with `insert`,
// inserted from the top.
// 0.742 (the cut part's text and colours in a block
// of their own, ended before the spaces after the cut are skipped, as the
// executable's single clean-up has them; the font a temporary of each
// branch, the wide text's c_str). Left: the executable calls the
// destructors of the two strings and the two colour lists out of line
// (0x426ae0, 0x474a80); this build calls the lists' (0.781,
// the instance declared extern above) and expands the strings': the
// compiler's inlining budget, not the source (layout only).
// 0.782 with the colour test `positions.size() > 0` (the executable's sar
// and test, lever de); std::string's destructor declared extern
// (LIBRARY_INSTANCE) gives 0.819 here but drops Line::draw_colored 0.919 to
// 0.787: not kept. The line-end tests with the constant first
// (lever ds; the executable loads \r and \n into registers for its 16-bit
// compares): 0.792.
// `index` declared at the top (declup.py): 0.796.
void TextPanel::wrap_text(const char *text, std::vector<TextFontChange> *colors, int insert)
{
    int index = 0;
    if (text == NULL)
        return;
    std::vector<TextFontChange> positions;
    color_positions(text, &positions, colors);
    if (m_scrollBar != NULL)
        m_scrollBar->set_visible(1);
    int width = get_line_size().x - 10;
    if (m_scrollBar != NULL)
        m_scrollBar->set_visible(0);
    std::wstring wide;
    Utf8ToWide(text, &wide);
    ui::DrawContext context(m_renderArea);
    context.SetFont(positions.size() > 0 ? ref_ptr<const ui::Font>(m_fonts.m_fonts[1])
                                          : ref_ptr<const ui::Font>(m_fonts.m_fonts[0]));
    const wchar_t *start = wide.c_str();
    const wchar_t *begin = start;
    const wchar_t *end = start;
    for (;;) {
        while (L'\r' != *end && L'\n' != *end && *end != L'\0')
            end++;
        while (begin <= end) {
            int length = end - begin;
            ui::Position size(0, 0);
            ui::MeasureString(&context, begin, length, &size);
            if (size.x < width) {
                std::string utf8;
                WideToUtf8(begin, length, &utf8);
                unsigned int count = 0;
                Utf8Count(utf8.c_str(), &count);
                std::vector<TextFontChange> part;
                split_colors(positions, &part, length, begin - start);
                if (insert != 0)
                    insert_line(index++, utf8.c_str(), 0, std::move(part));
                else
                    add_line(utf8.c_str(), 0, std::move(part));
                break;
            }
            int low = 0;
            int high = length;
            do {
                int middle = (high + low) / 2;
                ui::Position measured(0, 0);
                ui::MeasureString(&context, begin, middle, &measured);
                if (measured.x > width)
                    high = middle;
                else
                    low = middle;
            } while (high - low > 1);
            int cut = high;
            if (high > 0) {
                const wchar_t *last = begin + high - 1;
                do {
                    unsigned char c = (unsigned char)*last--;
                    cut--;
                    if (c != 0 && c <= ' ')
                        break;
                } while (cut > 0);
            }
            if (cut <= 0)
                cut = high;
            const wchar_t *next = begin + cut;
            {
                std::string utf8;
                WideToUtf8(begin, cut, &utf8);
                unsigned int count = 0;
                Utf8Count(utf8.c_str(), &count);
                std::vector<TextFontChange> part;
                split_colors(positions, &part, cut, begin - start);
                if (insert != 0)
                    insert_line(index++, utf8.c_str(), 0, std::move(part));
                else
                    add_line(utf8.c_str(), 0, std::move(part));
            }
            begin = next;
            while (begin < end && (unsigned short)(*begin - 1) <= 0x1f)
                begin++;
            if (begin > end)
                break;
        }
        if (*end == L'\0')
            break;
        const wchar_t *after = end + 1;
        if (L'\r' == *end)
            after = end + 2;
        // TODO(decomp): "\r" alone also skips the character behind it, as
        // the executable does (it steps over the "\n" of "\r\n").
        begin = after;
        end = after;
    }
}
