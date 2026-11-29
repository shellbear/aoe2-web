// textpanel.h: a panel that shows a text (TextPanel, by RTTI): lines of
// text in columns, in one of three styles (normal, under the mouse or with
// the focus, and a third), in the fonts of four states, with an optional
// scroll bar. The labels and the text buttons of the screens are text panels,
// which a styled panel makes (StyledPanel::create_text, styledpanel.h).
//
// Original path: not known; engine/ui/textpanel.h is provisional, after the
// class. Its functions lie in engine/ui/textpanel.cpp, from 0x491db0 to about
// 0x497960 (engine/ui/system.cpp). The member and function names are ours.
// The set of four fonts (FontSet) has no name in the executable either.
// Reconstructed: textpanel.cpp has every function of the panel; it lists the
// template instances the compiler writes for it.

#pragma once

#include <stddef.h>

#include <algorithm>
#include <array>
#include <functional>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "engine/ui/border.h"
#include "engine/ui/drawable.h"
#include "engine/ui/font.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/looks.h"
#include "engine/ui/panel.h"
#include "engine/ui/textstyle.h"

// The fonts of a text in its four states, by the index of each in the font
// manager's table (fontmanager.h). 16 bytes. All its constructors are
// inline: 0x48c940 is the copy of the default one the compiler kept out of
// line (engine/ui/styledpanel.cpp), 0x472500 that of FontSet(int) (the
// forms' file, engine/ui, the first that calls it more than once).
// The executable fills the four fonts in a loop counting down over a
// pointer everywhere: std::array::fill (the constructors' callers
// in the dialogs 0.92 and up). FontSet(ui::Font *) and
// TextPanel::set_font keep an index loop (the compiler inlines the fill
// that way in textpanel.cpp, where std::array::fill stayed out of line;
// layout of the inliner, not of the source).
class FontSet {
public:
    // Every state in the font 9.
    FontSet() { fill(g_fontManager->GetFont(9)); }
    // The index of a font, for FontSetOf's expanded constructor.
    struct Expanded {
        int index;
    };
    // Every state in the font of an index the caller holds, fetched once
    // for each state (StyledPanel::create_text's, whose index comes by
    // reference; out of line in engine/ui/styledpanel.cpp, 0x48c840). The
    // tag's name is ours.
    struct EachState {
        const int &index;
    };
    FontSet(EachState each);
    // Every state in a font.
    FontSet(ui::Font *font)
    {
        ref_ptr<const ui::Font> held = font;
        for (int i = 0; i < 4; i++)
            m_fonts[i] = held;
    }

    // Every state in a font, filled as the executable does outside
    // textpanel.cpp (the timeline's create_text).
    struct Filled {
        ui::Font *font;
    };
    FontSet(Filled filled)
    {
        ref_ptr<const ui::Font> held = filled.font;
        fill(held);
    }

    void fill(const ref_ptr<const ui::Font> &font) { m_fonts.fill(font); }

    // The font of the four with the tallest line, the first of equals.
    const ui::Font *GetTallest() const;                                 // 0x494ba0

    std::array<ref_ptr<const ui::Font>, 4> m_fonts;     // +0x0
};

// Every state in the font of an index: a class of its own, derived from
// FontSet. Its constructor is 0x472500, out of line in engine/ui/
// formfield.cpp: the default's fonts as the base, then the index's (the
// base's completion is exception state 3 there); its destructor, the
// compiler's, unwinds three levels (this class, FontSet, the array: 0x472640,
// kept out of line in formfield.cpp), where a FontSet's unwinds two
// (0x4726a0). The executable calls the constructor at 110 sites;
// where it expands it (in loops, the inliner's choice) the callers write
// FontSetOf(FontSet::Expanded{index}). The name is ours.
struct FontSetOf : FontSet {
    FontSetOf(int index);
    // The same, expanded.
    FontSetOf(Expanded expanded) : FontSet() { fill(g_fontManager->GetFont(expanded.index)); }
};

// The fonts of a help text: 10 normal, 17 bold, 18 italic, 19 both (the
// tech tree's civilization name; the game screen's rollover help and the
// tech tree's pop-up help set the same four by hand). The name is ours;
// the executable's one copy lies first in textpanel.cpp's unit.
struct HelpFonts : FontSet {
    HelpFonts();                                                        // 0x491db0
};

// A column of the lines of a text panel: its title, its alignment and its
// width. 0x14 bytes.
struct TextColumn {
    TextColumn() : alignment(1), width(-1) {}
    TextColumn(String title, int alignment, int width) : title(title), alignment(alignment), width(width) {}

    // The flags DrawText places the column's text with: centred (0), on the
    // left (1, and any other) or on the right (2), centred vertically.
    unsigned int GetDrawFlags() const;                                  // 0x494be0

    String title;           // +0x0
    int alignment;          // +0xc, 0 centred, 1 left (at first), 2 right
    int width;              // +0x10, -1 for the rest of the line
};

// Where the font of a text changes, the "colours of its parts" the text
// panels take with a text: from a byte of the text on (a character, once
// TextPanel::color_positions has counted them), the font of the four of a
// FontSet, 0 normal, 1 bold, 2 italic, 3 both (what the help texts' <b> and
// <i> make, game/ui/helptext.cpp; TextPanel::Line::draw_colored takes the
// font of the panel's FontSet by it). 8 bytes. The name is ours.
struct TextFontChange {
    TextFontChange(unsigned int position, int font) : position(position), font(font) {}

    unsigned int position;  // +0x0
    int font;               // +0x4
};

// A text and the changes of its font (what the help texts make,
// game/ui/helptext.h). 0x18 bytes.
struct FormattedText {
    String text;                            // +0x0
    std::vector<TextFontChange> colors;     // +0xc
};

class TextPanel : public Panel {
public:
    // A piece of a line, in a column (TextPanel::LineColumn, by RTTI; 0x70
    // bytes): its text, the colours of its parts, a background, and the
    // styles it has of its own. Made by the line's constructor; its deleting
    // destructor (0x493440) is the compiler's.
    class LineColumn : public RefCounted {
    public:
        LineColumn() : m_hasStyles(false), m_styles({{ui::TextStyle(), ui::TextStyle(), ui::TextStyle()}}) {}

        void set_text(const String &value) { text = value; }
        // By value: the caller's copy is let go when the call returns (the
        // drop-down list's 0x47b480 shows it).
        void set_background(ref_ptr<ui::Drawable> value) { m_background = value; }

        String text;                                    // +0x8
        std::vector<TextFontChange> colors;             // +0x14, the changes of the text's font
        ref_ptr<ui::Drawable> m_background;             // +0x20
        bool m_hasStyles;                               // +0x24
        std::array<ui::TextStyle, 3> m_styles;          // +0x28
    };

    // A line of the text (TextPanel::Line, by RTTI; 0xa8 bytes): a piece in
    // each column, and what the line has of its own (its help, a value, a
    // background, styles, a function). Its deleting destructor (0x493370) is
    // the compiler's.
    class Line : public RefCounted {
    public:
        // A line of a number of columns.
        Line(int columnCount);                          // 0x4929b0

        // Draws the line's columns in a rectangle: the background first when
        // the line is selected, then each column's text in the line's style
        // (selected, disabled or normal), in the panel's columns.
        void draw(ui::DrawContext *context, const FontSet &fonts, const std::vector<TextColumn> &columns, bool selected,
                  ui::Drawable *background, int disabled, const std::array<ui::TextStyle, 3> &styles,
                  const ui::Rect &rect);                // 0x493820
        // Draws a column's text with the colours of its parts.
        void draw_colored(unsigned int column, ui::DrawContext *context, const FontSet &fonts,
                          const std::vector<TextColumn> &columns, const ui::TextStyle *style,
                          const ui::Rect &rect);        // 0x493a20

        // By value, as LineColumn::set_background (the drop-down list's
        // 0x47b5a0).
        void set_data(ref_ptr<RefCounted> value) { m_data = value; }
        // The data as a counted pointer of its own type. A function
        // template: the instance lies in the file of its first user (for
        // GameFileInfo, 0x63dcd0, among the campaign screen's code).
        template <class T>
        ref_ptr<T> get_data();

        bool m_enabled;                                 // +0x8, true
        PanelHelp m_help;                               // +0xc
        int m_value;                                    // +0x1c, -1
        // +0x20, what the line stands for (a drop-down list's choice, a
        // file's description), which the list's owner reads back.
        ref_ptr<RefCounted> m_data;
        bool m_hasStyles;                               // +0x24
        std::array<ui::TextStyle, 3> m_styles;          // +0x28
        std::function<void()> m_action;                 // +0x70
        std::vector<ref_ptr<LineColumn> > m_columns;    // +0x98
        int unk_0xa4;                                   // +0xa4
    };

    // A text panel at a rectangle of its parent.
    TextPanel(Panel *parent, const ui::Rect &rect);                     // 0x492c80
    // The destructor is the compiler's (not declared): the deleting
    // destructor (0x4934d0) expands it without a virtual table store, which
    // an empty one declared here adds.

    void set_rect(const ui::Rect &rect) override;                       // slot 1, 0x496e20
    void set_visible(int visible) override;                             // slot 4, 0x496ec0
    void draw() override;                                               // slot 15, 0x496260
    int mouseWheelAction(const MouseWheel &wheel) override;            // slot 32, 0x496c10
    int mouse_left_down_action(int x, int y, int control, int shift) override; // slot 36, 0x496bc0
    int key_down_action(int key, short count, int alt, int control, int shift) override; // slot 46, 0x496af0
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x495c10

    // The text: lines (slot 52), a text of the string tables by its number
    // (53), a text with the colours of its parts (54), a text of the string
    // tables by its key (55). Each replaces what the panel showed.
    virtual void set_text(const char *key);                             // slot 55, 0x4971f0
    virtual void set_text(const char *text, std::vector<TextFontChange> colors); // slot 54, 0x497040
    virtual void set_text(int id);                                      // slot 53, 0x496fc0
    virtual void set_text(const char **lines, short count);             // slot 52, 0x4970c0
    // Draws a line of the text, selected or not.
    virtual void draw_line(ui::DrawContext *context, int line, bool selected); // slot 56, 0x4964b0
    // Adds a text after what the panel shows, wrapped to its width.
    virtual void append_text(const char *text, std::vector<TextFontChange> colors); // slot 57, 0x495f40
    // Puts a line in at an index (in order of its first column's text, when
    // the lines are sorted): two columns' texts, a value, and the colours of
    // the first's parts.
    virtual void insert_line(int index, const char *text, const char *text2, int value,
                             std::vector<TextFontChange> colors);           // slot 58, 0x496960
    // Takes every line away.
    virtual void clear();                                               // slot 59, 0x4936b0
    // Empties the text through the virtual clear: the non-virtual call the
    // screens and the drop-down lists make, kept out of line (the name is
    // ours).
    void remove_all_lines();                                            // 0x495110

    // The area the lines are drawn in: the rectangle less the padding, the
    // border and the scroll bar.
    ui::Rect get_text_rect();                                           // 0x493e70
    // The height of a line: the tallest font's, the line's margins and the
    // spacing.
    // Inline; 0x4949d0 is the copy the compiler kept out of line.
    int line_height()
    {
        const ui::Font *font = m_fonts.GetTallest();
        return m_lineBottom + m_lineTop + m_lineSpacing + m_extraLineHeight + (font != NULL ? font->m_height : 1);
    }
    // Works out how many lines are shown and which first, and gives the
    // scroll bar its range (when `redraw`) and its visibility.
    void layout(bool redraw);                                           // 0x494fb0
    // Adds a line of a text of the string tables and a value at the end, and
    // one of two columns' texts and a value.
    void add_line(int id, int value);                                   // 0x495da0
    void add_line(const char *text, const char *text2, int value);      // 0x495e20
    // Adds a line at the end.
    void add_line(const char *text, int unk, std::vector<TextFontChange> colors); // 0x495eb0
    void insert_line(int index, const char *text, int unk, std::vector<TextFontChange> colors); // 0x4968b0
    // Adds a line whose first column's text is a text of the string tables,
    // with a value.
    void insert_line(int index, int id, int value, std::vector<TextFontChange> colors); // 0x4967f0
    // The rectangle of a line, and that of its text (less the line's
    // margins).
    ui::Rect get_line_rect(int line);                                   // 0x493f70
    ui::Rect get_line_text_rect(int line);                              // 0x494ab0
    // Puts a line in at an index, or in order when the lines are sorted.
    void insert_line_at(const ref_ptr<Line> &line, int index);          // 0x494d00
    // How scroll moves the first line shown.
    enum Scroll {
        SCROLL_BY = 0,          // by an amount
        SCROLL_TO = 1,          // to a line
        SCROLL_LINE_DOWN = 2,
        SCROLL_LINE_UP = 3,
        SCROLL_PAGE_DOWN = 4,
        SCROLL_PAGE_UP = 5,
        SCROLL_HOME = 6,
        SCROLL_END = 7,
    };
    // Moves the first line shown, and lays the lines out again.
    void scroll(int how, int amount, bool redraw);                      // 0x496d00
    // Places the scroll bar the panel owns at its right side.
    void place_scroll_bar();                                            // 0x494f20
    // The colours of a text with the byte at which each starts made the
    // character at which it does (the panel is not read).
    void color_positions(const char *text, std::vector<TextFontChange> *positions,
                         std::vector<TextFontChange> *colors);                // 0x4936e0
    // The room for a line's text and the height of a line.
    ui::Position get_line_size();                                       // 0x494a10
    // The colours of a part of a text, `count` characters from `first`, at
    // their place in the part (the panel is not read).
    void split_colors(const std::vector<TextFontChange> &colors, std::vector<TextFontChange> *part, int count,
                      int first);                                       // 0x4972d0
    // Adds the text as lines cut to the width of the text's area (at the
    // end, or inserted from the top).
    void wrap_text(const char *text, std::vector<TextFontChange> *colors, int insert); // 0x4973a0
    // Sets the alignment of a column, and whether the lines start at the top
    // or are centred vertically.
    void set_alignment(int alignment, int alignTop, unsigned int column); // 0x4951d0
    // The fonts of the four states.
    // One font for the four states, the lines laid out again.
    void set_font(const ui::Font *font);                                // 0x4954b0
    void set_fonts(const FontSet &fonts);                               // 0x495560
    // A text and the colours of its parts.
    void set_formatted_text(const FormattedText &text);                 // 0x4955c0
    // The alignment of a column.
    void set_column_alignment(int alignment, unsigned int column);      // 0x495630
    // A column's width and its title.
    void set_column(int column, int width, const char *title);          // 0x495250
    // How many columns the lines are made of.
    void set_column_count(int count);                                   // 0x4956e0
    // The background of both states.
    void set_background(ui::Drawable *drawable);                        // 0x495240
    void set_scroll_bar(Panel *scrollBar, bool owned);                  // 0x495700
    // The space added to the height of each line (the menu's texts: -3),
    // and the lines laid out again.
    void set_line_spacing(int spacing);                                 // 0x495770
    // Whether the text is wrapped to the panel's width.
    void set_word_wrap(bool wrap);                                      // 0x495790
    // Shows the lines from a line on, and counts the lines shown.
    void set_first_line(int first);                                     // 0x4957a0
    // Shows the lines up to a line, and counts the lines shown.
    void set_last_line(int last);                                       // 0x496ee0
    // The styles of a line (all three), which it then has of its own; and
    // the colours of its first two styles.
    void set_line_styles(int line, const std::array<ui::TextStyle, 3> &styles); // 0x495690
    void set_line_colors(int line, const ui::Color &foreground, const ui::Color &background,
                         const ui::Color &unk_0x14, const ui::Color &unk_0x18); // 0x496f50
    // Whether a line is disabled: the mouse does not choose it.
    void set_line_disabled(int line, bool disabled);                    // 0x496f30
    // The help (a text and an id) of a line.
    void set_line_help(int line, const PanelHelp &help);                // 0x496df0
    // A text of a String, without colours of parts.
    void set_text(const String &text);                                  // 0x496e50
    // Whether a text without a line keeps one empty line.
    void set_keep_empty_line(int keep);                                 // 0x4954a0
    // The colours of the normal style: the text and its background.
    void set_colors(const ui::Color &foreground, const ui::Color &background); // 0x4971c0

    // The selection (m_selectedLine), the lines, for ListPanel and DropDownPanel
    // (fork BUTTONS' request, not reconstructed yet):
    // The chosen line, -1 for none.
    int get_selection();                                                // 0x494950
    // The line of an index.
    Line *get_line(int index);                                          // 0x494960
    // The chosen line, null for none.
    ref_ptr<Line> get_selected_line();                                  // 0x494b20
    // The data of a line, and of the chosen line (null for none). Function
    // templates: the instances lie in the files that use them (the game
    // setup screen's: 0x647110 and 0x647260, for RefCounted).
    template <class T>
    ref_ptr<T> get_line_data(int index);
    template <class T>
    ref_ptr<T> get_selected_line_data();
    // Chooses a line (an index past the last does nothing) and lays the
    // lines out again.
    void set_selection(int line);                                       // 0x495350
    // Chooses the first line of a value, or of a column's text, and returns
    // the line chosen (-1 for none).
    int set_selection_by_value(int value);                              // 0x4952f0
    int set_selection_by_text(const char *text, int column);            // 0x495390
    // The characters of the chosen line that come after the caret (how the
    // input panels count it).
    void set_caret_position(unsigned int positionFromEnd);              // 0x495430
    // Shows one line, the given one (null for none).
    void set_single_line(Line *line);                                   // 0x495440
    // The number of columns, and the number of lines shown.
    int get_column_count();                                             // 0x494a80
    int get_shown_lines();                                              // 0x494aa0
    // The last line shown, -1 for none. Inline: ListPanel's handle_update,
    // char_action and mouse_move_action expand it; 0x481bb0 is the copy the
    // compiler kept out of line (engine/ui/listpanel.cpp) for ListPanel's
    // draw and select_line and TInputPanel's functions (inputpanel.cpp).
    int get_last_shown_line()
    {
        if (m_firstLine != -1)
            return m_shownLines - 1 + m_firstLine;
        return -1;
    }
    // The height of the whole lines that fit in a height, as many as there
    // are, with the padding and the border.
    int get_fitting_height(int height);                                 // 0x4945a0
    // The height of the whole lines that fit in a height, at least one, with
    // the padding and the border, not limited to the number of lines.
    int get_snapped_height(int height);                                 // 0x495120
    // The height of every line, with the padding and the border.
    int get_total_height();                                             // 0x494510
    // A line's value, and the chosen line's value (-1 for none).
    int get_line_value(int index);                                      // 0x4944d0
    int get_selected_value();                                           // 0x4944f0
    // The index of a line, of the first line of a value, of the first line
    // of a column's text, and of the first line a predicate chooses; -1 for
    // none.
    int get_line_index(Line *line);                                     // 0x494670
    int get_line_index_by_value(int value);                             // 0x4947c0
    int get_line_index_by_text(const char *text, int column);           // 0x4948d0
    // The predicate takes a line's address: the executable's instance of
    // std::find_if (0x492840) hands it each line's pointer (its counted
    // pointer converts to one), which this build's ref_ptr cannot do, so
    // textpanel.cpp writes that instance out for the lines (findLineIf).
    int find_line(const std::function<bool(const Line *)> &predicate);    // 0x494810
    // The same search, for the panels that hand the predicate over instead
    // of pointing at it: the executable keeps both, the same predicate type
    // in both (each calls the find_if instance 0x492840).
    int find_line_if(const std::function<bool(const Line *)> &predicate); // 0x4965f0
    // The index of the first line whose data is an object (-1 for none),
    // and that line taken away. Function templates: the instances for
    // GameFileInfo lie in the open file screen's span (0x6f5e10, 0x6f5df0).
    template <class T>
    int find_line_of_data(const ref_ptr<T> &data);
    template <class T>
    void remove_line_of_data(const ref_ptr<T> &data);
    // The rectangle of the caret of a text of one line (a TInputPanel), at
    // the chosen line.
    ui::Rect get_caret_rect();                                          // 0x4940c0
    // The lines as a text, for a message that reports them.
    String get_details();                                               // 0x4941e0
    // The title of a column, its width and its x in the lines (a gap before
    // each column, and one before the first).
    const char *get_column_title(unsigned int column);                  // 0x493cb0
    int get_column_width(unsigned int column);                          // 0x493cd0
    int get_column_x(unsigned int column);                              // 0x493cf0
    // Whether a line is disabled, or past the last: the mouse does not
    // choose it.
    int is_line_disabled(int line);                                     // 0x4967b0, an int (its caller tests eax)
    // Makes a line of the panel's columns, puts it in at an index and
    // returns it.
    ref_ptr<Line> create_line(int index);                               // 0x494c20
    // The same, at the end of the lines.
    ref_ptr<Line> create_line();                                        // 0x4935b0
    // Moves the line of an index `count` places, kept among the lines, and
    // chooses where it went.
    void move_line(int index, int count, bool select);                  // 0x494e20
    // Takes the line of an index away, keeping the chosen line among the
    // lines that are left.
    void remove_line(int index);                                        // 0x4937a0
    // The same, by the address of the line.
    void remove_line(Line *line);                                       // 0x493780
    // Replaces the line of an index: it is made in front of it and the old
    // one taken away, with the chosen line kept.
    void set_line(int index, const char *text, const char *text2, int value); // 0x496130
    // For ListPanel (not reconstructed yet):
    // The line shown under a point of the window (the first or the last
    // shown above or below them, -1 for none), -1 as well when
    // `enabledOnly` and the line is disabled.
    int get_line_at(const ui::Position &point, bool enabledOnly);      // 0x4946d0
    // The text of a column of a line, "" for no such line.
    const char *get_line_text(int line, int column);                   // 0x494980
    // The text of the chosen line in a column, "" when no line is chosen.
    // Its code lies in engine/ui/inputpanel.cpp, whose functions use it; the
    // list dialog (game/ui/listdialog.cpp) calls it on a list.
    const char *get_selected_line_text(int column);                    // 0x488800
    // Whether a line is among those shown.
    bool is_line_shown(int line);                                      // 0x494df0
    // The text of a line's first column that has one, empty for none.
    String get_line_label(int line);                                   // 0x4966b0
    // The help of a line.
    PanelHelp &get_line_help(int line);                                // 0x496790

    ref_ptr<ui::Drawable> m_background;             // +0x130, the null drawable at first
    // +0x134: the styles of the text: normal, highlighted (the mouse over
    // it, or the focus), and the third (a state of the panel).
    std::array<ui::TextStyle, 3> m_styles;
    int m_extraLineHeight;                                  // +0x17c, added to the height of a line (as m_lineSpacing is too)
    std::vector<ref_ptr<Line> > m_lines;            // +0x180
    int m_selectedLine;                                  // +0x18c, -1
    unsigned int m_caretPositionFromEnd;                         // +0x190, compared as unsigned
    int unk_0x194;                                  // +0x194, -1; insert_line keeps the lines sorted unless -1, yet DropDownPanel::SetListLimit stores a line limit here
    int m_alignTop;                                 // +0x198, 1: the lines from the top, 0 centred
    TextPanelLook m_look;                          // +0x19c, the backgrounds and borders
    bool m_wordWrap;                                // +0x1ac, the text is wrapped to the width
    int m_reservedWidth;                                  // +0x1b0
    int m_keepEmptyLine;                                  // +0x1b4
    int m_firstLine;                                // +0x1b8, the first line shown, -1 for none
    int m_shownLines;                               // +0x1bc, the lines shown
    int m_visibleLines;                             // +0x1c0, the lines the panel has room for
    Panel *m_scrollBar;                             // +0x1c4
    bool m_scrollBarOwned;                          // +0x1c8
    int m_paddingLeft;                              // +0x1cc, between the rectangle and the text
    int m_paddingRight;                             // +0x1d0
    int m_paddingTop;                               // +0x1d4
    int m_paddingBottom;                            // +0x1d8
    int m_lineSpacing;                              // +0x1dc, added to the height of a line
    int m_lineLeft;                                 // +0x1e0, 2: around the text of each line
    int m_lineRight;                                // +0x1e4, 2
    int m_lineTop;                                  // +0x1e8, 2
    int m_lineBottom;                               // +0x1ec, 2
    std::vector<TextColumn> m_columns;              // +0x1f0
    int m_columnSpacing;                                  // +0x1fc, 2
    FontSet m_fonts;                                // +0x200, font 11 at first
};

template <class T>
ref_ptr<T> TextPanel::Line::get_data()
{
    return ref_ptr<T>(static_cast<T *>(m_data.pointer));
}

template <class T>
int TextPanel::find_line_of_data(const ref_ptr<T> &data)
{
    std::vector<ref_ptr<Line> >::iterator line =
        std::find_if(m_lines.begin(), m_lines.end(),
                     [data](const ref_ptr<Line> &line) { return line.pointer->m_data.pointer == data.pointer; });
    return line == m_lines.end() ? -1 : (int)(line - m_lines.begin());
}

template <class T>
void TextPanel::remove_line_of_data(const ref_ptr<T> &data)
{
    remove_line(find_line_of_data(data));
}

template <class T>
ref_ptr<T> TextPanel::get_line_data(int index)
{
    return ref_ptr<T>(static_cast<T *>(m_lines[index].pointer->m_data.pointer));
}

template <class T>
ref_ptr<T> TextPanel::get_selected_line_data()
{
    if (m_selectedLine == -1)
        return ref_ptr<T>();
    return ref_ptr<T>(static_cast<T *>(m_lines[m_selectedLine].pointer->m_data.pointer));
}

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(FontSet) == 0x10, "");
static_assert(sizeof(TextFontChange) == 8, "");
static_assert(sizeof(TextColumn) == 0x14, "");
static_assert(sizeof(FormattedText) == 0x18, "");
static_assert(offsetof(TextPanel::LineColumn, text) == 0x8, "");
static_assert(offsetof(TextPanel::LineColumn, m_background) == 0x20, "");
static_assert(offsetof(TextPanel::LineColumn, m_styles) == 0x28, "");
static_assert(sizeof(TextPanel::LineColumn) == 0x70, "");
static_assert(offsetof(TextPanel::Line, m_help) == 0xc, "");
static_assert(offsetof(TextPanel::Line, m_value) == 0x1c, "");
static_assert(offsetof(TextPanel::Line, m_data) == 0x20, "");
static_assert(offsetof(TextPanel::Line, m_styles) == 0x28, "");
static_assert(offsetof(TextPanel::Line, m_action) == 0x70, "");
static_assert(offsetof(TextPanel::Line, m_columns) == 0x98, "");
static_assert(sizeof(TextPanel::Line) == 0xa8, "");
static_assert(offsetof(TextPanel, m_background) == 0x130, "");
static_assert(offsetof(TextPanel, m_styles) == 0x134, "");
static_assert(offsetof(TextPanel, m_extraLineHeight) == 0x17c, "");
static_assert(offsetof(TextPanel, m_alignTop) == 0x198, "");
static_assert(offsetof(TextPanel, m_wordWrap) == 0x1ac, "");
static_assert(offsetof(TextPanel, m_scrollBar) == 0x1c4, "");
static_assert(offsetof(TextPanel, m_lineSpacing) == 0x1dc, "");
static_assert(offsetof(TextPanel, m_lines) == 0x180, "");
static_assert(offsetof(TextPanel, m_look) == 0x19c, "");
static_assert(offsetof(TextPanel, m_columns) == 0x1f0, "");
static_assert(offsetof(TextPanel, m_fonts) == 0x200, "");
static_assert(sizeof(TextPanel) == 0x210, "");
#endif
