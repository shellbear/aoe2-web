// timelinepanel.h: the achievements screen's timeline (Time_Line_Panel, by
// RTTI; "tpnl_tml" in its locks' names): for each player a band of the world's
// total in the scores of its history, sampled across the panel's width, with
// the events of the histories on it (the ages, a fight, a wonder...).
//
// Original path: not known (provisional). The code lies at 0x71bbf0 to
// 0x7205f0 (group "play-ui 0x710000").

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/ui/border.h"
#include "engine/ui/panel.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/uicolor.h"

class Stream;
class TShape;

// An event of a player's history on the timeline (0x1c bytes). The copy's
// constructor (0x71c0c0) leaves +0x8 at -1: kept.
struct TimeLineEvent {
    TimeLineEvent();                     // 0x71c120
    TimeLineEvent(const TimeLineEvent &other); // 0x71c0c0
    unsigned char m_type;                // +0x0
    int m_point;                         // +0x4
    int m_column;                        // +0x8
    int m_time;                          // +0xc
    float m_first;                       // +0x10
    float m_value;                       // +0x14
    float unk_0x18;                      // +0x18
};

// Where a player's band is drawn in a column (0x14 bytes, 0x71c090).
struct TimeLineBand {
    TimeLineBand();
    int m_x;                             // +0x0
    int m_y;                             // +0x4
    int m_height;                        // +0x8
    int m_firstHeight;                   // +0xc
    int m_secondHeight;                  // +0x10
};

// A player's column (0x30 bytes). A class, not a struct: /sdl zeroes a
// `class` with pointer members after `new`, as the executable does (0x71d9d0),
// and leaves a `struct` alone.
class TimeLineColumn {
public:
    TimeLineColumn();                    // 0x71bbf0
    ~TimeLineColumn();                   // 0x71c1e0
    // 0x71c510: an event added (a copy; the list grows by 10); false for none.
    int addEvent(const TimeLineEvent *event);
    int m_point;                         // +0x0
    int m_column;                        // +0x4
    int m_total;                         // +0x8, of all the players there
    int unk_0xc;                         // +0xc
    int m_player;                        // +0x10
    int m_amount;                        // +0x14
    int m_firstAmount;                        // +0x18
    int m_secondAmount;                        // +0x1c
    TimeLineBand *m_band;                // +0x20
    int m_capacity;                      // +0x24
    int m_eventCount;                    // +0x28
    TimeLineEvent **m_events;            // +0x2c
};

// An event as it is drawn (0xb0 bytes).
class TimeLineMark { // a class for /sdl's zeroing after `new` (0x71f380), as TimeLineColumn
public:
    TimeLineMark();                      // 0x71c150
    ~TimeLineMark();                     // 0x71c480
    TimeLineEvent *m_event;              // +0x0
    int m_column;                        // +0x4
    int m_x;                             // +0x8
    int m_y;                             // +0xc
    int m_height;                        // +0x10
    unsigned char m_civilization;        // +0x14
    unsigned char m_player;              // +0x15
    int m_total;                         // +0x18
    int unk_0x1c;                        // +0x1c
    int unk_0x20;                        // +0x20
    int m_iconX;                         // +0x24
    int m_iconY;                         // +0x28
    int m_textX;                         // +0x2c
    int m_textY;                         // +0x30
    int unk_0x34;                        // +0x34
    int unk_0x38;                        // +0x38
    int m_textLength;                    // +0x3c
    char m_text[0x34];                   // +0x40
    int m_text2Length;                   // +0x74
    char m_text2[0x34];                  // +0x78
    int m_shown;                         // +0xac
};

// 0x2a8 bytes.
class Time_Line_Panel : public Panel {
public:
    Time_Line_Panel(Panel *parent);                                 // 0x71bcb0
    ~Time_Line_Panel() override;                                    // 0x71c250 (0x71c4a0 deleting)

    void draw() override;                                           // slot 15, 0x71c8d0
    // The creator of its text panels.
    virtual void create_text(Panel *parent, TextPanel **out, const char *text, int x, int y, int width, int height,
                             int font, int alignment, int alignTop, int wordWrap); // slot 52, 0x71c6c0

    // The panel at a rectangle with its fonts, and its pictures by name; its
    // legend's labels.
    void setup(int x, int y, int width, int height, ui::Font *font1, ui::Font *font2, ui::Font *font3,
               ui::Font *font4, const char *background, const char *legend, int unused, int fill, int fillColor,
               int border, int borderColor);                         // 0x71f6c0
    void setBevel(ui::Border *bevel);                             // 0x71c4d0
    // The stripes behind the panel, and the legend's and marks' icons, from a
    // file (".shp" added when it has no extension; "none" for a resource).
    int setStripes(const char *name, int resourceId);               // 0x71e080
    int setLegendIcons(const char *name, int resourceId);           // 0x71eb50
    int setStripesFile(const char *name);                           // 0x71dfc0
    int setLegendIconsFile(const char *name);                       // 0x71ea60
    // The columns and the marks made from the players' histories.
    void build();                                                   // 0x71d9d0

    void setFont1(ui::Font *font);                                  // 0x71df60
    void setFont2(ui::Font *font);                                  // 0x71e1e0
    void setFont3(ui::Font *font);                                  // 0x71e4b0
    void setFont4(ui::Font *font);                                  // 0x71ea00
    void setColor1(ui::Color color);                         // 0x71dfa0
    void setColor2(ui::Color color);                         // 0x71e9e0
    void setColor3(ui::Color color);                         // 0x71e220
    void setColor4(ui::Color color);                         // 0x71ea40

    // A band's height at a step between two columns (a member that does not
    // read the panel: its caller passes this in ecx).
    float interpolate(int from, int to, int steps, int step);      // 0x71c610
    // A child deleted and its pointer cleared (a member that does not read
    // the panel, folded in the executable with TribePopUpHelp::deleteChild).
    void deletePanel(TextPanel **panel);
    void drawAxis();                                                // 0x71c9e0
    void drawBackground();                                          // 0x71cd80
    void drawLegend();                                              // 0x71cf70
    // A palette index for a player's colour: 1 its dark timeline colour,
    // any other its timeline colour, as near as the palette has it (white
    // for no player). The third argument (0 at both calls) is not read.
    unsigned char playerPaletteIndex(int player, int which, int unused);    // 0x71d0e0
    void drawMarks();                                               // 0x71d1e0
    void drawBands();                                               // 0x71d640
    void buildColumn(int point, int column, int withTime);          // 0x71dcf0
    void placeNames();                                              // 0x71e240
    int placeMark(TimeLineMark *mark);                              // 0x71e4f0
    int setMarkText(TimeLineMark *mark);                            // 0x71ece0
    void buildColumns();                                            // 0x71ef00
    int placeColumn(int column, int x);                             // 0x71f170
    bool buildMarks();                                              // 0x71f380

    int unk_0x130;                       // +0x130
    int unk_0x134;                       // +0x134
    ref_ptr<ui::Font> m_font1;           // +0x138
    ref_ptr<ui::Font> m_font2;           // +0x13c
    ref_ptr<ui::Font> m_font3;           // +0x140
    ref_ptr<ui::Font> m_font4;           // +0x144
    int unk_0x148;                       // +0x148, 2
    ui::Color m_textColor;               // +0x14c
    ui::Color m_textBackground;          // +0x154
    ui::Color m_textFocus;               // +0x15c
    unsigned char m_black;               // +0x164
    unsigned char m_white;               // +0x165
    ui::Color m_color1;                  // +0x168
    ui::Color m_color2;                  // +0x170
    ui::Color m_color3;                  // +0x178
    ui::Color m_color4;                  // +0x180
    TShape *m_stripes;                   // +0x188
    short m_stripesWidth;                // +0x18c
    short m_stripesHeight;               // +0x18e
    TShape *m_icons;                     // +0x190
    short m_iconWidth;                   // +0x194
    short m_iconHeight;                  // +0x196
    TShape *unk_0x198;                   // +0x198
    int unk_0x19c;                       // +0x19c
    int m_fill;                          // +0x1a0
    unsigned char m_fillColor;           // +0x1a4
    int m_border;                        // +0x1a8
    unsigned char m_borderColor;         // +0x1ac
    int unk_0x1b0;                       // +0x1b0
    ref_ptr<ui::Border> m_bevel;         // +0x1b4
    int m_graphX;                        // +0x1b8
    int m_graphY;                        // +0x1bc
    int m_graphWidth;                    // +0x1c0
    int m_graphHeight;                   // +0x1c4
    int m_axisWidth;                     // +0x1c8
    int m_axisHeight;                    // +0x1cc
    float m_columnWidth;                 // +0x1d0
    int m_tickStep;                      // +0x1d4, 12 at first
    int m_columnsToFit;                  // +0x1d8
    int m_pointCount;                    // +0x1dc
    int m_bestTotal;                     // +0x1e0
    int m_bestPoint;                     // +0x1e4
    char unk_0x1e8;                      // +0x1e8
    int m_drawn;                         // +0x1ec, 1, 0 for a game without points
    int m_twoColors;                     // +0x1f0, 1
    int m_playerCount;                   // +0x1f4
    int m_columnsMax;                    // +0x1f8
    int m_pointsToSkip;                  // +0x1fc
    float m_skipStep;                    // +0x200
    int m_columnCount;                   // +0x204
    int m_cellCount;                     // +0x208
    TimeLineColumn **m_cells;            // +0x20c, by player then column
    int m_markCount;                     // +0x210
    TimeLineMark **m_marks;              // +0x214
    TextPanel *m_legendTexts[10];        // +0x218
    TextPanel *m_legendTexts2[10];       // +0x240
    TextPanel *m_playerCivs[8];          // +0x268
    TextPanel *m_playerNames[8];         // +0x288
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(TimeLineEvent) == 0x1c, "");
static_assert(sizeof(TimeLineBand) == 0x14, "");
static_assert(sizeof(TimeLineColumn) == 0x30, "");
static_assert(sizeof(TimeLineMark) == 0xb0, "");
static_assert(offsetof(Time_Line_Panel, m_font1) == 0x138, "");
static_assert(offsetof(Time_Line_Panel, m_stripes) == 0x188, "");
static_assert(offsetof(Time_Line_Panel, m_bevel) == 0x1b4, "");
static_assert(offsetof(Time_Line_Panel, m_cells) == 0x20c, "");
static_assert(offsetof(Time_Line_Panel, m_legendTexts) == 0x218, "");
static_assert(sizeof(Time_Line_Panel) == 0x2a8, "");
#endif
