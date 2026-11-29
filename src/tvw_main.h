// tvw_main.h: the game's own main view (TRIBE_Main_View, by RTTI): the main
// view (vw_main.h) with the game's orders, its outlines of the selection and
// its flashes. GameScreen makes it (+0xb04).
//
// Original path: tvw_main.cpp (0x86c9d0's source anchor). The class name is
// from RTTI; every other name is ours. Partly reconstructed: the constructor
// and the reset of its two tables; its slots are not.

#pragma once

#include <stddef.h>

#include "vw_main.h"

class TRIBE_Main_View : public RGE_Main_View {
public:
    // The destructor is the compiler's own (implicit, see the .cpp).
    // 0x86c480
    TRIBE_Main_View(Panel *parent, const ui::Rect &rect, bool unk);
    // The destructor is the compiler's (slot 0, 0x86c500, calls
    // RGE_Main_View's).

    void draw() override;                                                   // slot 15, 0x86d150
    int mouse_left_down_action(int x, int y, int control, int shift) override; // slot 36, 0x86f5b0
    int mouse_left_up_action(int x, int y, int control, int shift) override; // slot 39, 0x86f640
    int mouse_left_dbl_click_action(int x, int y, int control, int shift) override; // slot 40, 0x86f3f0
    int mouse_right_up_action(int x, int y, int control, int shift) override; // slot 44, 0x86dfd0
    // Slot 52, 0x86f8f0: every object while the map's fog flag (+0x5aca) is
    // clear; while it is set, only those of the masters 0x2d and 0x54.
    int alwaysSeen(class RGE_Static_Object *object) override;
    // Slot 53, 0x86f930: RGE_View's by the selection level, with the game's
    // farms always 2, the masters 0x4f, 0xea to 0xec taken as level 3, a
    // level-2 object's score by its state and a level-4 one's by trait 1.
    int pickScore(class RGE_Static_Object *object, int pickClass) override;
    // Slot 57, 0x86ce10: RGE_View's drag, and the eraser (game mode 0x7c).
    int applyEditorBrush(int x1, int y1, int x2, int y2, int apply) override;
    void drawWallPreview() override;                                               // slot 58, 0x86d180
    void drawBuildingPreview() override;                                               // slot 60, 0x86d720
    // Slot 61, 0x86f880: RGE_View's, and a farm next to the tile under the
    // point (0x86f6b0) added last, of class 4 and order 10, when there is
    // room.
    int findObjectsNearPoint(int x, int y, int first, int last, int margin, int maxClass, int needId) override;
    char placeObject(int x, int y, int single) override;                    // slot 62, 0x86c9d0
    int orderSelection(int x, int y, int toPlace, short actionType, int mode) override; // slot 63, 0x86c830
    int placeWall(int x1, int y1, int x2, int y2, int single) override;     // slot 66, 0x86c840
    // Slot 67, 0x86f6a0: RGE_Main_View's.
    class RGE_Static_Object *findSelectionTarget(int x, int y, int *taskFlag, short actionType, int scoreOnly,
                                      class RGE_Master_Static_Object *master, class RGE_Static_Object *actor,
                                      int mode) override;
    int keyScroll() override;                                               // slot 68, 0x86dc20

    // 0x86f6b0: a farm (masters 0x32, 0x165, 0x4a3, 0x4a4) next to the
    // tile under the panel's point (x, y) when that tile's terrain is a
    // farm's: one standing on the tiles two around it whose own tile lies
    // from two before to one after it; null for none.
    class RGE_Static_Object *farmUnderPoint(int x, int y);
    // 0x86e330: the point (x, y) of a button let go on the view taken by
    // the game mode a command button set (0x64 to 0x89; 7 with 0x65): the
    // selection ordered there, a gather point, a flare...; nonzero when a
    // mode took it. The first argument is not read (the callers pass 1, or
    // 0 for a gather point).
    int commandMode(int unused, int x, int y, int control, int shift);
    // 0x86cc00: the game modes 7 (sub-mode 0x65) and 0x70 at a point of
    // the panel: where the game's placed master (+0xcc) may stand at the
    // tile there, the destination's flag goes there, and the player's units
    // of class 0x33 (else of master 0x6d) are given a unit order (kind 2)
    // to it; the game mode ends either way. 1 when the place was taken.
    int FUN_0086cc00(int x, int y);
    // 0x86c6d0: whether two masters count as one (the castle's huskarl and
    // tarkan and the barracks' or stable's, and their elite).
    bool isTwinMaster(short id, short copyId, short otherId, short otherCopyId);
    // 0x86e030: the view scrolled one step in a direction (0 to 3, as the
    // scroll keys of the hotkeys' group 2), while the game is shown and its
    // window has the focus; 1 when it moved.
    int scrollOneStep(int direction);
    // 0x86da80: one piece of a wall being placed, at a tile, of a facet
    // (0 to 4; drawn as facet + 1).
    void drawWallPiece(int x, int y, class RGE_Master_Static_Object *master, int facet);
    // 0x86c670: the game modes 0x89 and 0x6d with shift: a place added to
    // the tables while fewer than nine are kept, marked with 0xb92.
    void addWaypoint(float x, float y);
    // 0x86fc90 (mode 0x89), 0x86fe00 (mode 0x6d): the place added to the
    // tables last, and the player's units sent along them (its slots 56 and
    // 58), the destination's flag at the place, or the sound 3; the game
    // mode ends.
    void orderAttackMove(float x, float y);
    void orderPatrol(float x, float y);
    // 0x86fd50: the mode 0x89 on an enemy's object: the units sent along
    // the tables to it (slot 57); the flag at it or the sound 3; the game
    // mode ends and the object flashes.
    void orderAttackMoveOnObject(class RGE_Static_Object *object);
    // 0x86c7a0: the modes 0x89 and 0x6d finding no tile: the followed
    // objects let go, the game mode ends.
    void cancelWaypointMode();
    // 0x86fa90: the scenario editor's line of a player's master from one
    // tile to another (one straight piece, or a diagonal): an object made
    // at every tile's centre where it may stand. `this` is not read.
    void placeObjectLine(class WorldPlayer *player, class RGE_Master_Static_Object *master, int x1, int y1, int x2,
                      int y2);
    // 0x86fb90: empties its two tables of ten and their count.
    void clearTables();
    // 0x86c7c0: whether hot key `index` of `group` is held in a keyboard
    // state (always, while a scroll is forced: 0xddfba0).
    bool isHotKeyHeld(int group, int index, const BYTE *keys);
    // 0x86c560: a scroll speed of one way brought toward a target by a
    // rate: up to it (from its start, kept), or with no target down to 0
    // by the start's share; whether it changed.
    bool rampScrollSpeed(double target, double rate, double *speed, double *start);
    // 0x86cf00: the view scrolled by a way across and down (RGE_Main_View's
    // edge scrolling calls it while the frame control's +0x100 is set), at
    // the option 0xc's speed for the frame (the program's +0x398 at most):
    // at once without the option 0x12's smoothing, else through the two
    // ramped speeds (which `reset` lets start again). True while there is a
    // speed.
    bool scrollBy(float x, float y, bool reset);
    // 0x86fc70: the smooth scroll stopped (the speeds, their starts and
    // reached flags cleared); a player's view's move tells the main view
    // when it is visible (WorldPlayerBase::setViewPosition).
    void stopSmoothScroll();

    float m_waypointX[10];                // +0x438, the places' x (game modes 0x89, 0x6d)
    float m_waypointY[10];                // +0x460, their y
    int m_waypointCount;                      // +0x488, the count of the tables
    int unk_0x48c;                      // +0x48c
    double m_scrollSpeed[2];            // +0x490, across and down
    double m_scrollStart[2];            // +0x4a0, the speeds a slowing starts from
    bool m_scrollReached[2];            // +0x4b0, the speeds at their targets
    char unk_0x4b2[6];                  // +0x4b2
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TRIBE_Main_View, m_waypointX) == 0x438, "");
static_assert(offsetof(TRIBE_Main_View, m_scrollSpeed) == 0x490, "");
static_assert(offsetof(TRIBE_Main_View, m_scrollReached) == 0x4b0, "");
static_assert(sizeof(TRIBE_Main_View) == 0x4b8, "");
#endif
