// multimediascreen.h: the screen that plays an old campaign's show
// (MultiMediaScreen, by RTTI; 0x308 bytes): a script, the show's ".mm", of
// lines each naming a text, a picture, a sound, the show's length or another
// show, each with its place, its start and its length.
//
// Original path: not known (provisional). Its code lies from 0x6f2380 to
// 0x6f43a4; virtual slots 0, 15, 17, 20, 27 and 46 are its own (0x6f2a70,
// 0x6f3180, 0x6f3820, 0x6f3810, 0x6f3800, 0x6f3af0). The names are ours.

#pragma once

#include <stddef.h>

#include <functional>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/render/pointerhider.h"
#include "engine/strings/strings.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/uicolor.h"

class MultiMediaShow;
class Sound;
class StringList;
class TDrawArea;
class TShape;

// What a line of a show's script is (its second word).
enum MultiMediaItemKind {
    MULTIMEDIA_NONE = 0,
    MULTIMEDIA_TEXT = 1,
    MULTIMEDIA_PICTURE = 2,
    MULTIMEDIA_SOUND = 3,
    MULTIMEDIA_WINDOW = 4,      // "WND": the show's length, its duration
    MULTIMEDIA_SHOW = 5         // "MULT": another show, played first
};

// How far a line has come.
enum MultiMediaItemState {
    MULTIMEDIA_WAITING = 0,
    MULTIMEDIA_APPEARING = 1,
    MULTIMEDIA_SHOWN = 2,
    MULTIMEDIA_VANISHING = 3,
    MULTIMEDIA_DONE = 4,
    MULTIMEDIA_PAUSED = 5
};

// A line of a script. 0x48 bytes.
struct MultiMediaItem {
    MultiMediaItem();                                       // 0x6f2380
    // Everything back to nothing but the colour's kind.
    void reset();                                           // 0x6f2ac0

    int m_id;                   // +0x0, its first word
    int m_kind;                 // +0x4
    int m_state;                // +0x8
    int m_x;                    // +0xc
    int m_y;                    // +0x10
    int m_width;                // +0x14
    int m_height;               // +0x18
    unsigned int m_start;       // +0x1c, in milliseconds of the show
    unsigned int m_duration;    // +0x20
    int m_style;                // +0x24, a text's font, a picture's frame
    String m_text;              // +0x28, the text or its number, a sound's or a show's name
    ui::Color m_color;          // +0x34
    int m_percent;              // +0x3c, of its fade
    unsigned int m_time;        // +0x40, when a sound was last looked at
    ref_ptr<Sound> m_sound;     // +0x44
};

// The list of a script's lines: doubly linked, in order. 12 bytes.
struct MultiMediaItemNode {
    MultiMediaItem *m_item;     // +0x0
    MultiMediaItemNode *m_next; // +0x4
    MultiMediaItemNode *m_previous; // +0x8
};

class MultiMediaScreen : public ScreenPanel {
public:
    MultiMediaScreen(const ref_ptr<MultiMediaShow> &show, const std::function<void()> &onDone); // 0x6f2400
    ~MultiMediaScreen() override;                           // 0x6f2900; slot 0 (0x6f2a70)

    void draw() override;                                   // slot 15, 0x6f3180
    int handle_update() override;                           // slot 17, 0x6f3820
    int handle_paint() override;                            // slot 20, 0x6f3810
    // A click of any button ends the show.
    int handle_mouse_down(unsigned char button, int x, int y, int control, int shift) override; // slot 27, 0x6f3800
    // Escape or space ends the show; another key without alt pauses it.
    int key_down_action(int key, short count, int alt, int control, int shift) override; // slot 46, 0x6f3af0

    // A line added to the list: the text a number stands for, the show's
    // length for a WND.
    void addItem(const MultiMediaItem &item);               // 0x6f2b60
    // Lets go of the screen, then calls what was to be called at its end.
    void finish();                                          // 0x6f2f60
    void clearItems();                                      // 0x6f3020
    // The lines of a script made into items; what does not read is passed over.
    int parseScript(const StringList &lines);               // 0x6f3190
    void resetMembers();                                    // 0x6f38b0
    // Reads the show's script; 0 without one.
    int readScript();                                       // 0x6f3950
    // The other shows the script names are played on top of this one.
    void playInnerShows();                                  // 0x6f3b30
    // Draws the pictures, then the texts.
    void drawItems();                                       // 0x6f3d10
    // The clock of the show starts.
    void startClock();                                      // 0x6f3f80
    // Each line starts, plays and ends when its time comes.
    void updateItems();                                     // 0x6f3f90
    // The clock moves on, or the show's length is over and the screen is gone
    // (false).
    bool advanceClock();                                    // 0x6f4350

    String m_unused;                        // +0x27c
    unsigned int m_clockStart;              // +0x288
    unsigned int m_elapsed;                 // +0x28c
    bool m_paused;                          // +0x290
    bool m_firstUpdate;                     // +0x291
    int m_mode;                             // +0x294, 1 until the script has a WND, then 0: ends by the clock
    unsigned int m_length;                  // +0x298, the show's, in milliseconds
    ref_ptr<Sound> m_sound;                 // +0x29c, nothing sets it
    TShape *m_pictures;                     // +0x2a0
    MultiMediaItemNode *m_items;            // +0x2a4
    int unk_0x2a8[4];                       // +0x2a8, -1
    int m_fadeTime;                         // +0x2b8, 500
    int unk_0x2bc;                          // +0x2bc, 2
    TDrawArea *m_backgroundArea;            // +0x2c0, the background, copied to the two below
    TDrawArea *m_fadeArea1;                 // +0x2c4
    TDrawArea *m_fadeArea2;                 // +0x2c8
    MultiMediaScreen *m_innerScreen;        // +0x2cc
    bool m_innerPlayed;                     // +0x2d0
    ref_ptr<MultiMediaShow> m_show;         // +0x2d4
    std::function<void()> m_onDone;         // +0x2d8
    PointerHider m_pointerHider;            // +0x300
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(MultiMediaItem, m_text) == 0x28, "");
static_assert(offsetof(MultiMediaItem, m_color) == 0x34, "");
static_assert(offsetof(MultiMediaItem, m_sound) == 0x44, "");
static_assert(sizeof(MultiMediaItem) == 0x48, "");
static_assert(offsetof(MultiMediaScreen, m_unused) == 0x27c, "");
static_assert(offsetof(MultiMediaScreen, m_sound) == 0x29c, "");
static_assert(offsetof(MultiMediaScreen, m_items) == 0x2a4, "");
static_assert(offsetof(MultiMediaScreen, m_fadeTime) == 0x2b8, "");
static_assert(offsetof(MultiMediaScreen, m_show) == 0x2d4, "");
static_assert(offsetof(MultiMediaScreen, m_onDone) == 0x2d8, "");
static_assert(offsetof(MultiMediaScreen, m_pointerHider) == 0x300, "");
static_assert(sizeof(MultiMediaScreen) == 0x308, "");
#endif
