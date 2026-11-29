// historyscreen.h: the history screen (HistoryScreen, by RTTI; "History
// Screen", in "scr_hist"), which the main menu's history button opens: a
// list of the chapters on the left; a chapter's title, pictures, text (a file
// of "history\") and its civilization's music on the right.
//
// Original path: not known; game/ui/historyscreen.cpp is provisional, after
// the class. The names are ours.

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/ui/screenpanel.h"

class ButtonPanel;
class ListPanel;
class PicturePanel;
class ScrollBarPanel;
class Sound;
class TextPanel;

// 0x2ac bytes; /sdl zeroes it before its constructor runs.
class HistoryScreen : public ScreenPanel {
public:
    HistoryScreen();                                                    // 0x6cc830
    // The compiler's: the music let go, then the screen's (0x6cd300, the
    // deleting one).
    // The destructor is the compiler's own (implicit, see the .cpp).

    // A press on the list shows its chapter, when it is another one.
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x6cd3b0

    // Shows a chapter (-1 or an empty line: none).
    void showChapter(int chapter);                                      // 0x6cd400

    ListPanel *m_chapters;                  // +0x27c
    ScrollBarPanel *m_chaptersScrollBar;    // +0x280
    TextPanel *m_title;                     // +0x284
    TextPanel *m_text;                      // +0x288
    ScrollBarPanel *m_textScrollBar;        // +0x28c
    // Frames of "hist_pic_32" or of "hist_picx_32": a large and a small
    // picture of the one a chapter names, the others hidden.
    PicturePanel *m_smallPicture;           // +0x290, of "hist_pic_32"
    PicturePanel *m_largePicture;           // +0x294, of "hist_pic_32"
    PicturePanel *m_smallPictureX;          // +0x298, of "hist_picx_32"
    PicturePanel *m_largePictureX;          // +0x29c, of "hist_picx_32"
    ButtonPanel *m_backButton;              // +0x2a0
    int m_chapter;                          // +0x2a4, shown; -1 for none
    ref_ptr<Sound> m_music;                 // +0x2a8
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(HistoryScreen, m_chapters) == 0x27c, "");
static_assert(offsetof(HistoryScreen, m_backButton) == 0x2a0, "");
static_assert(offsetof(HistoryScreen, m_music) == 0x2a8, "");
static_assert(sizeof(HistoryScreen) == 0x2ac, "");
#endif
