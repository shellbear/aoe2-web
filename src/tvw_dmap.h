// tvw_dmap.h: the game's map in the corner (TRIBE_Diamond_Map_View, by
// RTTI): the diamond map that moves a view (vw_dmap.h), drawing the game's
// own marks (the signals, the lines of sight). GameScreen makes it (+0xb08).
//
// Original path: tvw_dmap.cpp is provisional (no function passes a source
// path); its code runs from 0x869c40 to 0x86c480, in front of tvw_main.cpp's.
// The class name is from RTTI; every other name is ours. Partly
// reconstructed: the constructor; its destructor is the compiler's (slot 0,
// 0x869e90, calls RGE_Diamond_Map's) and its slots are written; the
// flares' start and the hotkeys (0x86c340) are not yet.

#pragma once

#include <stddef.h>

#include "vw_dmap.h"

class RGE_Static_Object;

class RGE_Static_Object;

class TRIBE_Diamond_Map_View : public RGE_Diamond_Map_View {
public:
    // 0x869ef0: an object marked on the map (a flare, a relic taken, the
    // game's notices, a research done...): the recorded view follows it if `follow`;
    // the one already marked for it (the last one, +0x1f4) moved to its
    // place, else the next of the five entries (round, +0x1c9).
    void markFlare(RGE_Static_Object *flare, int follow);
    // 0x86c470: sets +0x1ac (GameScreen's 0x6bf250 passes its +0x11ec, 0
    // to 2).
    void setMode(int value);
    // 0x86bb40: +0x1ac (GameScreen's 0x6c63e0 picks its work by it).
    int getMode();
    // 0x86bbb0: a release of a button on the diamond in a command mode
    // (the game mode), for the tile under it: with the right button in
    // mode 0, the viewed player's selected objects of class 3 and 0x34
    // given a gather point there (the sound 0x1a; whether any was); the
    // gather point (0x6f) likewise, of any selected building; the main
    // view's waypoint modes (0x89, 0x6d: a place added to its tables with
    // shift while it holds fewer than 9, the units sent along them
    // without); the selection's orders to a place (0x82, 0x83) and the
    // selected object's (0x84 to 0x87), a flare to the allies (0x88). A failed order plays the sound 3; the modes but 0,
    // 0x6d and 0x89 end (the game mode 0). 1 when a mode took the release.
    int commandMode(int leftButton, int x, int y, int control, int shift);
    // Not reconstructed yet (0x86c340): the hotkeys 0x19 and 0x1a of the
    // game screen.
    void goToLastFlare();

    // No destructor declared: the executable's is the compiler's own (only
    // its deleting copy exists, 0x869e90, claimed in the .cpp, with no
    // virtual table store). The key function is mouse_left_up_action.
    // 0x869c40
    TRIBE_Diamond_Map_View(Panel *parent);

    int mouse_left_up_action(int x, int y, int control, int shift) override; // slot 39, 0x86c410
    int mouse_right_up_action(int x, int y, int control, int shift) override; // slot 44, 0x86bb50
    void draw_tile(short x, short y, int selected, char color) override;    // slot 52, 0x86b310
    void draw_objects() override;                                           // slot 54, 0x86a6f0
    void plot_object(short x, short y, unsigned char color, short size,
                     RGE_Static_Object *object) override;                   // slot 56, 0x86a5d0

    // What draw_objects calls.
    // 0x86a0b0: an object counted (0xddeec8) when it was plotted and its
    // tile is not explored by the bits draw gives (a combat object that is
    // not hidden aside).
    void countUnexplored(RGE_Static_Object *object);
    // 0x86a110: an object in `color`, or in `blinkColor` while the blink is
    // on when its unit AI's order is 700 or its group's kind is 9 (another
    // kind of group: not drawn). `unused` is not read.
    void drawBlinking(RGE_Static_Object *object, unsigned char color, unsigned char unused,
                      unsigned char blinkColor);
    // 0x86a1b0: the flares (+0x1f8 to +0x25c), each a square shrinking
    // over 2.4 seconds from its start.
    void drawFlares();
    // 0x86a420: a cross of `size` at a tile, in `color` over a black
    // shadow.
    void drawCross(short x, short y, unsigned char color, short size);
    // 0x86b800: an object as the player sees it: nothing unless explored
    // (seen, or explored and its master shows in the fog); a copy of an
    // object left in the fog by its own colour and level when its player
    // shares sight; by its master's map level (0 a resource or such, by the
    // map's mode; 1 a dot; 2 and 3 a mark; 3 in its owner's colour unless
    // `ownColor`). `unused` is not read.
    void drawObject(RGE_Static_Object *object, unsigned char color, unsigned char unused, int ownColor);

    // 0x869c40, 0x86c470: what the map shows (0 all, 1 the players' units
    // marked, 2 the economy, 3 one master's objects; 4 and on, the terrain
    // without its slopes).
    unsigned int m_mode;                // +0x1ac
    bool unk_0x1b0;                     // +0x1b0
    unsigned long m_blinkTime;          // +0x1b4, when the blink last changed
    int m_blinkOn;                      // +0x1b8, the blink changed this time
    unsigned int m_flareStep;           // +0x1bc, 0 to 2 (the flares' colour)
    int unk_0x1c0;                      // +0x1c0
    int unk_0x1c4;                      // +0x1c4
    bool unk_0x1c8;                     // +0x1c8
    // +0x1c9: the next flare's entry and the last one marked (cleared as
    // one word).
    unsigned char unk_0x1c9[2];
    bool m_flaresWrapped;                     // +0x1cb, the entries went round once
    char unk_0x1cc[4];                  // +0x1cc
    float m_lastFlareX;                 // +0x1d0, the last flare's place
    float m_lastFlareY;                 // +0x1d4
    float m_lastFlareZ;                 // +0x1d8
    char unk_0x1dc[0x1e8 - 0x1dc];
    unsigned int *m_visibleTiles;       // +0x1e8, the map's unified visible map's words
    int m_visibleWidth;                 // +0x1ec
    int m_plotted;                      // +0x1f0, the current object was plotted (slot 56)
    int m_lastFlareEntry;                      // +0x1f4, the last flare's entry, -1
    // Six tables of five (the flares), which the constructor clears
    // together.
    int m_flareActive[5];               // +0x1f8
    int m_flareObjectId[5];                   // +0x20c, the flare object's number
    unsigned long m_flareTime[5];       // +0x220, when it started
    float m_flareX[5];                  // +0x234
    float m_flareY[5];                  // +0x248
    float m_flareZ[5];                 // +0x25c, z
    int unk_0x270;                      // +0x270
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TRIBE_Diamond_Map_View, m_mode) == 0x1ac, "");
static_assert(offsetof(TRIBE_Diamond_Map_View, m_lastFlareEntry) == 0x1f4, "");
static_assert(offsetof(TRIBE_Diamond_Map_View, m_flareZ) == 0x25c, "");
static_assert(sizeof(TRIBE_Diamond_Map_View) == 0x274, "");
#endif
