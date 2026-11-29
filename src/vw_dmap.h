// vw_dmap.h: the diamond map that moves a view (RGE_Diamond_Map_View, by
// RTTI): the map seen from above (dmap.h) taking the mouse, to move the view
// it is given (+0x18c) and to order the selection.
//
// Original path: vw_dmap.cpp is provisional (no function passes a source
// path); its code runs from 0x8837d0 to 0x884090, in front of vw_main.cpp's.
// The class name is from RTTI; every other name is ours. Whole:
// the constructor; it adds no member, and its destructor is
// the compiler's (slot 0, 0x883830, calls RGE_Diamond_Map's). Its drawing,
// its mouse and its own slots are written.

#pragma once

#include "dmap.h"

class RGE_Diamond_Map_View : public RGE_Diamond_Map {
public:
    // No destructor declared: the executable's is the compiler's own (only
    // its deleting copy exists, 0x883830, claimed in the .cpp, with no
    // virtual table store), and the TRIBE view's expands it (0x869e90 calls
    // RGE_Diamond_Map's straight away). The key function is draw, the first
    // virtual written out of line.
    // 0x8837d0
    RGE_Diamond_Map_View(Panel *parent);

    void draw() override;                                                   // slot 15, 0x883af0
    int handle_mouse_down(unsigned char button, int x, int y, int control, int shift) override; // slot 27, 0x883b00
    int mouse_left_down_action(int x, int y, int control, int shift) override; // slot 36, 0x883dd0
    int mouse_left_move_action(int x, int y, int control, int shift) override; // slot 38, 0x883ec0
    int mouse_left_up_action(int x, int y, int control, int shift) override; // slot 39, 0x883f40
    int mouse_right_down_action(int x, int y, int control, int shift) override; // slot 41, 0x883b70
    int mouse_right_move_action(int x, int y, int control, int shift) override; // slot 43, 0x883ec0 (the left's)
    int mouse_right_up_action(int x, int y, int control, int shift) override; // slot 44, 0x883c10

    // The view's own slots: the units of the player's selection sent to
    // the middle of the tile under a point (when there is one), by the
    // player's slots 44 (an order), 42 (a move) and 43 (work); nothing
    // while the game is watched. Whether the player sent any.
    virtual int order_units_at(int x, int y);                               // slot 58, 0x883890
    virtual int move_units_at(int x, int y);                                // slot 59, 0x883950
    virtual int work_units_at(int x, int y);                                // slot 60, 0x883a20
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RGE_Diamond_Map_View) == 0x1ac, "");
#endif
