// creditsscreen.h: the credits screen (CreditsScreen, by RTTI; "Credits
// Screen", in "xcredits"), which the about dialog's credits button opens:
// "credits.txt" scrolling up in a text panel of its own (TScrollTextPanel,
// by RTTI) over the screen's pictures, which change every ten seconds, with
// "xcredits.mp3" playing. A click, Enter or Escape closes it, and so does
// the end of the text.
//
// Original path: not known; game/ui/creditsscreen.cpp is provisional, after
// the class. The names are ours.

#pragma once

#include <stddef.h>

#include <array>

#include "engine/core/refcounted.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/textpanel.h"

class Sound;
class TDrawArea;

namespace ui {
class Font;
class TextStyle;
}

// A text panel whose lines scroll up from under its bottom, a step at a
// time, until twelve seconds after its last line came into view; then it
// tells its parent (action 1). 0x22c bytes; /sdl zeroes it before its
// constructor runs.
class TScrollTextPanel : public TextPanel {
public:
    // In a rectangle of a parent, scrolling `step` pixels every `interval`
    // milliseconds, in a font, centred and wrapped. The render area is not
    // used.
    TScrollTextPanel(Panel *parent, TDrawArea *area, const ui::Rect &rect, int interval, int step,
                     const ui::Font *font, const char *text);           // 0x6a7e10
    // The compiler's (0x6a7ed0; 0x6a7fa0 the deleting one).
    ~TScrollTextPanel() override;

    // Each line where the scroll puts it.
    void draw() override;                                               // slot 15, 0x6a8080
    // A step every interval; once done, the parent told.
    int handle_update() override;                                       // slot 17, 0x6a8500

    // A line drawn where the scroll puts it, when it is wholly inside the
    // panel; the last one starts the twelve seconds. `unused`, `styles` and
    // `unused2` are not read (the panel's styles are).
    void drawLine(ui::DrawContext *context, int unused, short line, const std::array<ui::TextStyle, 3> *styles,
                  int *unused2);                                        // 0x6a8250
    // A new text, scrolled from the start.
    void setText(const char *text);                                     // 0x6a85a0

    int m_done;                         // +0x210
    int m_scroll;                       // +0x214, how far the text went up
    unsigned int m_lastStep;            // +0x218, the time of the last step (0 none)
    unsigned int m_interval;            // +0x21c
    int m_step;                         // +0x220
    int m_lastLineShown;                // +0x224
    unsigned int m_lastLineTime;        // +0x228
};

// 0x2a4 bytes; /sdl zeroes it before its constructor runs.
class CreditsScreen : public ScreenPanel {
public:
    CreditsScreen();                                                    // 0x6a7a40
    // The destructor is the compiler's, left implicit: the music let go,
    // then the screen's (0x6a7f20, the deleting one).

    // In the states between two pictures, with the draw system's screen
    // mode 2 or kind 3, the area cleared; else the screen's.
    void draw() override;                                               // slot 15, 0x6a8010
    // The picture of the current frame.
    void draw_background(ui::DrawContext &context) override;            // slot 16, 0x6a81b0
    // The pictures' states, the music played again when it stopped, and
    // the screen closed once the text is done.
    int handle_update() override;                                       // slot 17, 0x6a8380
    // Any press closes the screen.
    int handle_mouse_down(unsigned char button, int x, int y, int control, int shift) override; // slot 27, 0x6a8370
    // Enter or Escape closes it.
    int key_down_action(int key, short count, int alt, int control, int shift) override; // slot 46, 0x6a8570
    // The text's action 1: done.
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x6a7fd0

    // `delete this` (folded with another file's, 0x5c79a0).
    void close();

    TScrollTextPanel *m_text;           // +0x27c
    int unk_0x280;                      // +0x280, 1
    int m_frame;                        // +0x284, of the background picture
    unsigned int m_stateTime;           // +0x288, when the state 1 started (0 not yet)
    unsigned int m_changeTime;          // +0x28c, when the state 4 started (0 not yet)
    // +0x290: 1 a picture shown (ten seconds), 2 and 5 waiting (0x43eb40,
    // always done), 4 the picture changed.
    int m_state;
    short unk_0x294;                    // +0x294, cleared on the state 2
    char unk_0x296;                     // +0x296
    char unk_0x297;                     // +0x297
    int unk_0x298;                      // +0x298, 1
    int m_done;                         // +0x29c
    ref_ptr<Sound> m_music;             // +0x2a0, "xcredits.mp3"
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TScrollTextPanel, m_done) == 0x210, "");
static_assert(offsetof(TScrollTextPanel, m_lastLineTime) == 0x228, "");
static_assert(sizeof(TScrollTextPanel) == 0x22c, "");
static_assert(offsetof(CreditsScreen, m_text) == 0x27c, "");
static_assert(offsetof(CreditsScreen, m_state) == 0x290, "");
static_assert(offsetof(CreditsScreen, m_music) == 0x2a0, "");
static_assert(sizeof(CreditsScreen) == 0x2a4, "");
#endif
