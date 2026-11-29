// achievementsscreen.h: the end-of-game statistics screen (AchievementsScreen,
// by RTTI; "Achievements Screen", in "scr10"): six tabs (military, economy,
// technology, society... and the timeline), a line for each player, the
// timeline panel on its tab, an exit button and, in a single player game, one
// that restarts the map; the end's music while it is up.
//
// Original path: not known (provisional, after the class). The code lies at
// 0x69dae0 to 0x6a30e0, in the group "sim 0x690000" and past the decompiled
// scope (0x6a0530 on).

#pragma once

#include <stddef.h>

#include <functional>

#include "engine/core/refcounted.h"
#include "engine/render/shape.h"
#include "engine/sound/soundmanager.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/textpanel.h"
#include "game/campaign/achievementssequenceitem.h"
#include "pauserequest.h"

class ButtonPanel;
class SoundTrigger;
class Time_Line_Panel;
class WorldPlayer;

// 0x788 bytes.
class AchievementsScreen : public ScreenPanel {
public:
    // With what the step says (its title is not read; its number says the game
    // is over: the end's music plays, and leaving ends the game), and what to
    // do when it closes.
    AchievementsScreen(const AchievementsSequenceItem &item, const std::function<void()> &onClose); // 0x69dae0
    // The destructor is the compiler's own (implicit, see the .cpp).

    // The tabs' pictures, the players' colours and teams, the marks of a
    // column's best.
    void draw() override;                                               // slot 15, 0x69f800
    // The end's music, and a message left by the game for this screen.
    int handle_update() override;                                       // slot 17, 0x6a0530
    int handle_mouse_down(unsigned char button, int x, int y, int control, int shift) override; // slot 27, 0x69fcf0
    int handle_mouse_move(int x, int y, int control, int shift) override; // slot 28, 0x69fe00
    // The hot key 0x2c leaves.
    int key_down_action(int key, short count, int alt, int control, int shift) override; // slot 46, 0x6a06b0
    // The restart button; a question's answer.
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x69f750

    // The tabs' labels back to their colour, the one of a tab (1 to 6) lit
    // (the executable's switch sets the same colour for each).
    void lightTab(int tab);                                             // 0x6a0720
    // A tab: its title, the columns' titles and helps, each player's numbers
    // and which are the best of their column.
    void showTab(int tab);                                              // 0x6a08e0
    void playClick();                                                   // 0x6a0710
    // A number, a percent and a time (none: "") in a cell, by player and column.
    void setCellNumber(int row, int column, long value);                // 0x6a2aa0
    void setCellPercent(int row, int column, int value);                // 0x6a2b50
    void setCellTime(int row, int column, int milliseconds);            // 0x6a2c10
    // The end's music: the winner's or the loser's, once.
    void startMusic();                                                  // 0x6a2e00
    void stopMusic();                                                   // 0x6a3020

    int m_tab;                          // +0x27c
    int m_columnCount;                  // +0x280
    int m_tabHovered;                   // +0x284, 1 while the help shows a tab's
    Panel *m_hoveredTab;                // +0x288
    int m_decalWidth;                   // +0x28c
    int m_decalHeight;                  // +0x290
    int m_banner1Width;                 // +0x294
    int m_banner1Height;                // +0x298
    int m_banner2Width;                 // +0x29c
    int m_banner2Height;                // +0x2a0
    int m_tabsWidth;                    // +0x2a4
    int m_tabsHeight;                   // +0x2a8
    int m_charWidth;                    // +0x2ac, 7, the font 0x1d's
    int m_columnChars;                  // +0x2b0, 12: how many fit a column
    AchievementsSequenceItem m_item;    // +0x2b4, its number at +0x2c8
    Panel *m_title;                     // +0x2cc, 0x26d0
    TextPanel *m_tabTitle;              // +0x2d0
    TextPanel *m_time;                  // +0x2d4
    struct Cell {
        int m_best;
        int unk_0x4;
    } m_best[8][8];                     // +0x2d8
    struct Row {
        int m_team;
        int m_total;
        int m_topOfTeam;
    } m_rows[8];                        // +0x4d8
    int unk_0x538[8];                   // +0x538
    TextPanel *m_tabs[6];               // +0x558
    ButtonPanel *m_exitButton;          // +0x570
    ButtonPanel *m_restartButton;       // +0x574
    TextPanel *m_cells[8][8];           // +0x578, by player and column
    TextPanel *m_columnHelps[8];        // +0x678, over each column
    TextPanel *m_names[8];              // +0x698
    TextPanel *m_namesHelp;             // +0x6b8
    TextPanel *m_teams[8];              // +0x6bc
    TextPanel *m_teamsTitle;            // +0x6dc, 0x26d9
    TextPanel *m_columnTitles[8];       // +0x6e0
    TextPanel *m_panelBack;             // +0x700
    TextPanel *m_playersTitle;          // +0x704, 0x26d1
    ref_ptr<TShape> m_decal;            // +0x708, "AchDecal.slp"
    ref_ptr<TShape> m_banner1;          // +0x70c, "PNBnr1.slp"
    ref_ptr<TShape> m_banner2;          // +0x710, "PNBnr2.slp"
    ref_ptr<TShape> m_tabShapes;        // +0x714, "sat_tabs.slp"
    ref_ptr<TShape> m_teamShapes;       // +0x718
    ref_ptr<TShape> m_buttonShapes;     // +0x71c
    ref_ptr<SoundTrigger> m_clickSound; // +0x720
    int unk_0x724;                      // +0x724, -1 then 1
    SoundManager *m_soundManager;       // +0x728
    ref_ptr<Sound> m_music;             // +0x72c
    Time_Line_Panel *m_timeLine;          // +0x730
    TextPanel *m_timeLineHelp;          // +0x734
    int m_musicStarted;                 // +0x738
    int m_playerCount;                  // +0x73c, the players shown, Gaia's place included
    WorldPlayer **m_players;            // +0x740
    int unk_0x744;                      // +0x744
    std::function<void()> m_onClose;    // +0x748
    PauseRequest m_pause;                // +0x770
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(AchievementsScreen, m_item) == 0x2b4, "");
static_assert(offsetof(AchievementsScreen, m_best) == 0x2d8, "");
static_assert(offsetof(AchievementsScreen, m_cells) == 0x578, "");
static_assert(offsetof(AchievementsScreen, m_decal) == 0x708, "");
static_assert(offsetof(AchievementsScreen, m_onClose) == 0x748, "");
static_assert(offsetof(AchievementsScreen, m_pause) == 0x770, "");
static_assert(sizeof(AchievementsScreen) == 0x788, "");
#endif
