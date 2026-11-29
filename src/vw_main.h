// vw_main.h: the game's main view (RGE_Main_View, by RTTI): a view of the
// world (view.h) that takes the mouse: selecting, ordering, scrolling. It
// keeps the last ten objects of a kind it was told to follow.
//
// Original path: vw_main.cpp (0x8843c0's source anchor). The class name is
// from RTTI; every other name is ours. Partly reconstructed: the constructor,
// the destructor, the objects it follows and the mouse's buttons; most of
// its own slots are not.

#pragma once

#include <stddef.h>

#include "view.h"

struct SpriteParticle;

// What the main view's pick (0x887660) found (0x14 bytes; class name not
// known): the place in the map (in tiles), the screen place, and the object
// or, for a tile ('3'), the tile.
struct PickResult {
    float x;                            // +0x0
    float y;                            // +0x4
    short screenX;                      // +0x8
    short screenY;                      // +0xa
    class RGE_Static_Object *object;    // +0xc
    struct RGE_Tile *tile;              // +0x10
};

class RGE_Main_View : public RGE_View {
public:
    // 0x884090
    RGE_Main_View(Panel *parent, const ui::Rect &rect, bool unk);
    // 0x884230; slot 0 (0x884290).
    ~RGE_Main_View() override;

    bool get_help_info(PanelHelp &help, int x, int y) override;            // slot 9, 0x8857c0
    void draw() override;                                                   // slot 15, 0x885660
    int handle_update() override;                                           // slot 17, 0x885ec0
    int handle_mouse_up(unsigned char button, int x, int y, int control, int shift) override; // slot 29, 0x885e50
    int mouse_move_action(int x, int y, int control, int shift) override;   // slot 35, 0x887570
    int mouse_left_down_action(int x, int y, int control, int shift) override; // slot 36, 0x886320
    int mouse_left_move_action(int x, int y, int control, int shift) override; // slot 38, 0x8868b0
    int mouse_left_up_action(int x, int y, int control, int shift) override; // slot 39, 0x886970
    int mouse_right_down_action(int x, int y, int control, int shift) override; // slot 41, 0x885f00
    int mouse_right_move_action(int x, int y, int control, int shift) override; // slot 43, 0x8875a0
    int mouse_right_up_action(int x, int y, int control, int shift) override; // slot 44, 0x886030
    int beginDrag(int mode, int x, int y, int control, int shift) override; // slot 54, 0x888340
    int dragTo(int x, int y) override;                                      // slot 55, 0x885ea0
    void endDrag() override;                                               // slot 56, 0x885720
    void place_view() override;                                             // slot 59, 0x888350

    // 0x8842c0: a marker (a particle of a sprite of the world's: 0xb91 the
    // destination's flag, 0xb92 the gather point's) put at a place and
    // followed, with flags added to its own, for a number of passes (-1:
    // its animation's); `release` lets the followed ones go first.
    void addMarker(int spriteId, float x, float y, unsigned char flags, int passes, int release);
    // 0x888200: the flashing objects of a kind brought to their end.
    void endFlashes(int kind);
    // 0x887660: what lies under the point (x, y) of the window at a level
    // (0x29 the objects; 0x2a an object, else the tile; others through
    // 0x87cbd0): the best object of at least `selectLevel`'s master level
    // that the player sees (all with `seeAll`), or the one after
    // `previous`; '4' for an object, '2' for none.
    char pickUnderPoint(char level, unsigned char selectLevel, int x, int y, PickResult *found,
                      class RGE_Static_Object *previous, int seeAll);

    // The main view's own slots.
    // Slot 62, 0x884d30: the object of the master the game places (its
    // +0xcc) put at the tile under the panel's point: the scenario editor's
    // modes (TRIBE_Main_View's takes the game mode 7, a building placed);
    // `single` ends the mode after it: in the editor's mode 8 a new object
    // (or the objects picked up, sub-mode 1) put there, its frame drawn
    // for the next, or one put into the object its place is taken by (9);
    // mode 1 through the player's slot 47. 0 when nothing was placed.
    virtual char placeObject(int x, int y, int single);
    // Slot 63, 0x8843c0: the selection ordered to the panel's point (on
    // the object there, else with `toPlace` to the tile); nonzero when it
    // was ordered on an object, moved, or given a gather point.
    virtual int orderSelection(int x, int y, int toPlace, short actionType, int mode);
    // Slot 64, 0x884a10: the game mode 4's click, the selection sent to
    // the point (the player's slot 42); 1 when it went.
    virtual int moveSelectionTo(int x, int y);
    // Slot 65, 0x884b30: the game mode 5's click, the selection ordered
    // on the object or the tile at the point (the player's slot 43).
    virtual int sendSelectionToWork(int x, int y, int mode);
    // Slot 66, 0x884d10: a line of the master the game places dragged from
    // one tile to another (the game mode 0x15, a wall; `single` ends the
    // mode): here only the views' frame of tiles forgotten, and 0.
    virtual int placeWall(int x1, int y1, int x2, int y2, int single);
    // Slot 67, 0x887c20: the object under the point (x, y) of the panel the
    // selection would act on (0x87e9b0 asks it while the player has a
    // selection), null for none: the one whose picks score best (pickScore,
    // summed over the selection's units) among those a unit's master (or
    // `master`, for the unit `actor` when given) has a task for, of action
    // `actionType` (-1 for any), or one of its task swap group's has; all
    // of them with `scoreOnly`. *taskFlag (when given) tells whether the
    // best one's task is of action 7 (the task list's slot 2).
    virtual class RGE_Static_Object *findSelectionTarget(int x, int y, int *taskFlag, short actionType, int scoreOnly,
                                              class RGE_Master_Static_Object *master, class RGE_Static_Object *actor,
                                              int mode);
    // Slot 68 (0x885920): the view scrolled by the arrow keys while the
    // game's screen allows it, a game of the main modes is on and the window
    // and the view have the focus; 1 when it moved.
    virtual int keyScroll();

    // 0x8881a0: lets the world's object list take back the objects it
    // followed that are still of their kind, and forgets them all.
    void releaseFollowedObjects();
    // 0x888250: follows every object of the kind 0xb92 in the world's list,
    // the last ten.
    void followObjects();

    // 0x885730: a place in tiles (a pick's x, y) kept half a tile inside
    // the map.
    void clampToMap(PickResult *place);

    // 0x885220: the view scrolled while the pointer is at the window's
    // edge (or the scroll keys are held).
    int scrollAtEdge();
    // 0x8882e0, 0x888300, 0x888320, 0x888330: m_keyScrolling,
    // m_scrolling, m_scrollX and m_scrollY set.
    void setKeyScrolling(int scrolling);
    void setScrolling(int scrolling);
    void setScrollX(int way);
    void setScrollY(int way);

    class RGE_Diamond_Map *m_diamondMap;   // +0x3b8, the scenario editor's map (its constructor sets it)
    unsigned int m_lastScrollTime;      // +0x3bc, when the edge last scrolled the view
    int m_scrolling;                    // +0x3c0, the edge scrolls the view
    // +0x3c4, +0x3c8: where the left button last selected an object (-1
    // for none); a click there again picks the object after the selected
    // one (0x886970).
    int m_lastPickX;
    int m_lastPickY;
    // The way the pointer at the window's edge scrolls the view: -1, 0 or 1
    // across and down.
    int m_scrollX;                      // +0x3cc
    int m_scrollY;                      // +0x3d0
    unsigned int m_lastKeyScrollTime;   // +0x3d4, when the keys last scrolled the view
    int m_keyScrolling;                 // +0x3d8, the keys scroll the view
    // +0x3dc: the player seen before mode 0xf picked an object of
    // another's up (0x886320); seen again when it is put down.
    class WorldPlayer *m_playerBeforeMove;
    SpriteParticle *m_followed[10];     // +0x3e0, the world's sprite particles followed (markers)
    int m_followedKind[10];             // +0x408, -1 for none
    int m_nextFollowed;                 // +0x430, the next of the ten
    bool m_randomPlacedFacing;                     // +0x434, true
    short m_lastPlacedMasterId;                    // +0x436
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_Main_View, m_diamondMap) == 0x3b8, "");
static_assert(offsetof(RGE_Main_View, m_followed) == 0x3e0, "");
static_assert(offsetof(RGE_Main_View, m_nextFollowed) == 0x430, "");
static_assert(sizeof(RGE_Main_View) == 0x438, "");
#endif
