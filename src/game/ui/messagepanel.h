// messagepanel.h: a panel of lines of messages over the main view
// (TMessagePanel, by RTTI): the game screen's chat lines, its messages, its
// instructions, its scores and its text line.
//
// Original path: not known; game/ui/messagepanel.cpp is provisional, after
// the class. Its code lies from 0x663b20 to about 0x664d70, behind the game
// setup screen's units (InGameMenuDialog's at 0x662580). Its
// handle_mouse_down and
// handle_mouse_up (slots 27 and 29) are the folded "return 0" (0x4773d0):
// the panel lets the mouse through.
//
// The layout is read from the constructor and the destructor: Panel (0x130
// bytes), a text at +0x134, the font at +0x340, two colours at +0x34c and
// +0x354, three numbers of its layout at +0x35c, the list of its lines at
// +0x380 (the messages waiting, each linked to the next at +0x238) and the group's two
// links at +0x384 and +0x388. The names are ours.

#pragma once

#include <stddef.h>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/ui/panel.h"
#include "engine/ui/uicolor.h"

class Sound;
class TShape;

namespace ui {
class Font;
}

class TMessagePanel : public Panel {
public:
    // A message waiting for the group's sound to end (calloc'd by
    // show_message, shown and freed by show_next_message).
    struct Line {
        DWORD m_time;                                                   // +0x0, when it came
        int m_kind;                                                     // +0x4
        char m_text[0x200];                                             // +0x8
        char m_soundName[0x20];                                         // +0x208
        int m_soundId;                                                  // +0x228
        int m_duration;                                                 // +0x22c
        const ui::Font *m_font;                                         // +0x230, never set (stays 0)
        unsigned char m_color1;                                         // +0x234
        unsigned char m_color2;                                         // +0x235
        Line *m_next;                                                   // +0x238
    };

    // Two numbers of the message the draw reads as bytes (+0x344, +0x345).
    struct ColorPair {
        // Cleared byte by byte (lever ck): the compiler joins the two stores
        // into the executable's word store of a constant.
        ColorPair() : m_first(0), m_second(0) {}
        unsigned char m_first;                                          // +0x0
        unsigned char m_second;                                         // +0x1
    };

    // Hidden, at no place yet, in the parent's drawing area, in a font,
    // with a name (none for NULL).
    TMessagePanel(Panel *parent, const ui::Font *font, const char *name); // 0x663b20
    // Frees its lines.
    ~TMessagePanel() override;                                          // 0x663d10 (0x663df0 deleting)

    void draw() override;                                               // slot 15, 0x663e20
    int handle_update() override;                                       // slot 17, 0x664520
    int handle_mouse_down(unsigned char button, int x, int y, int control, int shift) override { return 0; } // slot 27, 0x4773d0
    // Mouse moves pass it by too (vslotscan.py: Panel's would
    // set the cursor and could take the move).
    int handle_mouse_move(int x, int y, int control, int shift) override { return 0; } // slot 28, 0x4773a0
    int handle_mouse_up(unsigned char button, int x, int y, int control, int shift) override { return 0; }   // slot 29, 0x4773d0
    // Its font (none for NULL).
    virtual void set_font(const ui::Font *font);                        // slot 52, 0x664650

    // When the first waiting message came (0 for none).
    DWORD next_message_time();                                          // 0x664510
    // Hides the message and stops its sound; then the next (0x664d00).
    void clear();                                                       // 0x664600
    // Shows a message of a kind (the game screen's help is 0) in two
    // colour numbers and a font (NULL: the one it has), for a while
    // (milliseconds; <= 0 keeps the last), with a sound file of the
    // scenario (.mp3, else .wav; NULL for none) and a sound effect (-1 for
    // none). The same message still shown is not shown again; while a
    // sound of the group plays, the message waits in the list.
    void show_message(int kind, const char *text, unsigned char color1, unsigned char color2, const ui::Font *font,
                      int duration, const char *soundName, int soundId); // 0x664840
    // A line of the scores (GameScreen's, kind 5): a text in a colour on a
    // background, in a font (NULL: the one it has), with two icons the
    // draw shows: a shape (none for NULL) and its frame each (+0x368 and
    // +0x370, +0x36c and +0x374); nothing when all are as shown.
    void show_line(int kind, const char *text, ui::Color color, ui::Color background, const ui::Font *font,
                   TShape *shape1, int frame1, TShape *shape2, int frame2); // 0x6646c0
    // Shows the first waiting message and frees it.
    void show_next_message();                                           // 0x664c90
    // Shows the waiting message of the group that came first.
    void show_next_of_group();                                          // 0x664d00

    // The three numbers of its layout (+0x35c, 2 at first).
    void setLayout(int horizontalAlign, int verticalAlign, int wordWrap);                       // 0x664690

    int m_messageKind;                                                      // +0x130
    char m_text[0x200];                                                 // +0x134
    int m_isShown;                                                      // +0x334
    int m_shownTime;                                                    // +0x338, when the message was shown (ms; 0 none)
    int m_messageDuration;                                                      // +0x33c, 10000
    ref_ptr<const ui::Font> m_font;                                     // +0x340
    ColorPair m_paletteColors;                                                // +0x344
    int m_usesPaletteColors;                                                      // +0x348
    ui::Color m_color;                                                // +0x34c
    ui::Color m_backgroundColor;                                                // +0x354
    int m_horizontalAlignment;                                                      // +0x35c, 2
    int m_verticalAlignment;                                                      // +0x360
    int m_wordWrap;                                                      // +0x364
    TShape *m_iconShape1;                                               // +0x368, show_line's
    TShape *m_iconShape2;                                               // +0x36c
    int m_iconFrame1;                                                   // +0x370
    int m_iconFrame2;                                                   // +0x374
    ref_ptr<Sound> m_sound;                                             // +0x378, the message's
    DWORD m_soundChecked;                                               // +0x37c, when it was last asked
    Line *m_lines;                                                      // +0x380
    TMessagePanel *m_groupPanel1;                                           // +0x384, the next of a group
    TMessagePanel *m_groupPanel2;                                           // +0x388, the one after
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TMessagePanel, m_text) == 0x134, "");
static_assert(offsetof(TMessagePanel, m_font) == 0x340, "");
static_assert(offsetof(TMessagePanel, m_horizontalAlignment) == 0x35c, "");
static_assert(offsetof(TMessagePanel, m_sound) == 0x378, "");
static_assert(offsetof(TMessagePanel, m_lines) == 0x380, "");
static_assert(offsetof(TMessagePanel, m_groupPanel1) == 0x384, "");
static_assert(sizeof(TMessagePanel) == 0x38c, "");
#endif
