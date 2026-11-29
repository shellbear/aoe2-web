// inputpanel.h: a field the player types a text into, drawn by the game
// itself (TInputPanel, by RTTI): a text panel (textpanel.h) whose lines are
// the text, with a blinking caret. Unlike EditPanel (editpanel.h) it has no
// window of the system: the keys and characters come to it through the
// panel's slots 46 and 47. The text is kept in two buffers of twice the most
// characters it takes, written in turn: each change copies the text into the
// other buffer with the change made. The kinds of text it takes are
// EditPanel's (EditPanel::Kind): the characters a kind refuses play the
// field's error sound, or beep.
//
// Original path: not known; engine/ui/inputpanel.h is provisional, after the
// class. Its functions lie in engine/ui/inputpanel.cpp, from 0x488550 to
// 0x489b90: EditPanel's (engine/ui/editpanel.cpp) lie in front, with the
// instance of CopyText<256> (0x488530, ucs2utf8.h) last; the screen panel's
// (engine/ui/screenpanel.cpp) behind. The member and function names are ours.
//
// Its virtual table (0x9b23ac) overrides slots 0, 15, 17, 46, 47 and 48 of
// TextPanel's and adds two: 60 (empty, 0x43c7b0, folded) and 61, the
// setting of the text.

#pragma once

#include <mbstring.h>
#include <stddef.h>

#include <functional>

#include "engine/core/refcounted.h"
#include "engine/core/timesystem.h"
#include "engine/reflect/pending.h"
#include "engine/sound/staticsoundtrigger.h"
#include "engine/ui/drawable.h"
#include "engine/ui/font.h"
#include "engine/ui/panel.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/uicolor.h"

// 0x270 bytes.
class TInputPanel : public TextPanel {
public:
    // What the field takes: EditPanel::Kind's values (the characters
    // char_action lets through).
    enum Kind {
        ANY = 0,
        NUMBER = 1,             // digits, a leading minus, a decimal point
        INTEGER = 2,            // digits, a leading minus
        UNSIGNED = 3,           // digits
        FILE_NAME = 4,          // no path separators; one dot
        FILE_TITLE = 5,         // no path separators, no dot
        PATH = 6,               // a drive's colon as the second character
        MULTILINE = 7,          // several lines; Enter is a character
        PERCENT = 8,            // a number to 100
    };

    // A field in its parent at a rectangle, in a black frame of one pixel;
    // setup gives it its buffers.
    TInputPanel(Panel *parent, const ui::Rect &rect);                           // 0x488550
    // Frees the buffers. Slot 0 (0x4887d0 deleting).
    ~TInputPanel();                                                             // 0x4886e0

    // Draws the text, and the caret while the panel has the focus, the caret
    // is in its blink's shown half and its line is shown.
    void draw() override;                                                       // slot 15, 0x488cb0
    // Blinks the caret while the panel has the focus.
    int handle_update() override;                                               // slot 17, 0x488dc0
    // Backspace, Enter, Escape, the arrows, Home and End, the page keys,
    // Insert, Delete, and the pasting of Ctrl+V and Shift+Insert. 1 when the
    // key was the field's.
    int key_down_action(int key, short count, int alt, int control, int shift) override; // slot 46, 0x489130
    // Types a character `count` times, when the field's kind takes it.
    int char_action(int key, short count) override;                             // slot 47, 0x488f00
    // The caret shows at once when the field takes the focus.
    void on_focus(unsigned char focused) override;                                       // slot 48, 0x489100

    virtual void vfunc_60(int unk1, int unk2) {}                                // slot 60, 0x43c7b0 (folded)
    // Sets the text (none empties it), the caret at its end but in a text of
    // several lines, where it goes to the start.
    virtual void set_input_text(const char *text);                              // slot 61, 0x489960

    // (0x488800, the text of the chosen line in a column, is TextPanel's: its
    // code lies in this file.)
    // Backspace: deletes the character in front of the caret.
    int delete_previous_char();                                                 // 0x488830
    // Chooses the line the caret's position falls in and the caret's place
    // in it, then scrolls the line into view.
    void place_caret_line();                                                    // 0x488850
    // The caret's position from its line and its place in it (the arrows and
    // Home and End move those), then scrolls the line into view.
    void place_caret_position();                                                // 0x4889d0
    // Delete: deletes the character behind the caret (a line's end of "\r\n"
    // as one). 0 when the caret is at the end.
    int delete_char();                                                          // 0x488b20
    // Inserts a character at the caret; refuses it (error) when the text is
    // full.
    int insert_char(char character);                                            // 0x488e10
    // Inserts the text of the clipboard at the caret, at most 4095 bytes of
    // it; refuses it when the text would be full.
    void paste();                                                               // 0x489670
    // Plays the error sound, or beeps.
    void error();                                                               // 0x489870
    // The caret at the end of the chosen line. Inline: key_down_action
    // expands it.
    void caret_to_line_end()
    {
        set_caret_position(_mbslen(reinterpret_cast<const unsigned char *>(get_line_text(m_selectedLine, 0))));
        place_caret_position();
    }
    // Chooses a line, the caret at the same place in it or at its end when
    // it is shorter. Inline: key_down_action expands it.
    void select_keeping_caret(int line)
    {
        set_selection(line);
        if (m_caretPositionFromEnd > _mbslen(reinterpret_cast<const unsigned char *>(get_line_text(m_selectedLine, 0))))
            set_caret_position(_mbslen(reinterpret_cast<const unsigned char *>(get_line_text(m_selectedLine, 0))));
        place_caret_position();
    }
    // Shows the text again: its lines, the chosen line kept in them, the
    // first line shown kept.
    void refresh_text();                                                        // 0x489890
    // Makes the field: its font and background, the colour of the caret, the
    // most characters it takes (one line of them but in a text of several),
    // its error sound (when it takes any), its first text and its kind.
    void setup(ui::Font *font, ui::Drawable *background, const ui::Color *caretColor, short maxLength,
               ref_ptr<SoundTrigger> errorSound, const char *text, int kind);  // 0x4899f0

    ui::Color m_caretColor;                         // +0x210
    unsigned int m_blinkTime;                       // +0x218, the system's caret blink time
    TimeSystem::TimeMs m_lastBlink;                 // +0x21c
    int m_caretShown;                               // +0x220, 1
    ref_ptr<SoundTrigger> m_errorSound;             // +0x224, null: a beep
    int m_kind;                                     // +0x228, a Kind
    char *m_text;                                   // +0x22c, one of the two buffers
    char *m_buffer1;                                // +0x230
    char *m_buffer2;                                // +0x234
    short m_length;                                 // +0x238, in characters
    short m_maxLength;                              // +0x23a
    int m_insertMode;                               // +0x23c, 1; Insert toggles it
    short m_caret;                                  // +0x240, the caret's position in the text
    std::function<void()> m_onEnter;                // +0x248, else the parent hears of Enter (action 0)
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TInputPanel, m_caretColor) == 0x210, "");
static_assert(offsetof(TInputPanel, m_errorSound) == 0x224, "");
static_assert(offsetof(TInputPanel, m_text) == 0x22c, "");
static_assert(offsetof(TInputPanel, m_length) == 0x238, "");
static_assert(offsetof(TInputPanel, m_insertMode) == 0x23c, "");
static_assert(offsetof(TInputPanel, m_caret) == 0x240, "");
static_assert(offsetof(TInputPanel, m_onEnter) == 0x248, "");
static_assert(sizeof(TInputPanel) == 0x270, "");
#endif
