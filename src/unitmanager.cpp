// unitmanager.cpp: the unit manager (UnitManager, map.h), which the map
// makes for the players: for each player and object class the objects the
// player sees, and the shapes of sight. Partly reconstructed: its
// constructor, its destructor and the table of radii they make (0x881160),
// the shapes' tables, and the player's own lists' constructor, destructor
// and the taking of an object off one of them (0x881810), and the search
// of the objects a player sees about a tile (0x881290).
//
// Original path: not known; unitmanager.cpp is provisional, after the data
// file's name for the map's member ("unit_manager"). The code runs from
// 0x8806b0, after the view's last function (0x87e9b0, view.cpp), to the
// visible map's constructor (0x881e90, vismap.cpp). It starts with the
// player's table of the objects it sees (VisibleResourceLists,
// game/world/worldplayerbase.h: its load from a stream 0x8806b0, its
// constructor 0x880da0 and its destructor 0x880f00), then the manager's
// constructor and destructor. Its data runs from 0xab4e18 (the
// shapes of sight, which the visible map and the diamond map's view read
// too) and from 0xde1160 in the zeroed data.
//
// Written too: the player's lists' save (at 0x881a70), an object entered
// in a resource group's list (0x881070)
// and the player's turn of the lists (0x881730), the nearest entry of a
// resource group to a tile (0x8815e0) and the manager's 0x8818a0:
// the whole span from 0x8806b0 to 0x881e90 is written.

#include "map.h"

#include "fpscontrol.h"
#include "game/baseworld.h"
#include "comb_obj.h"
#include <algorithm>

#include "Decomp/Placeholders.h"
#include "m_s_obj.h"
#include "stat_obj.h"
#include "game/world/worldplayerbase.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "engine/serialize/stream.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0xde1164
UnitManager *g_unitManager;
// 0xde1168
UnitManagerEntry *g_foundObjects[5];
// 0xde117c
int g_foundObjectCounts[5];

// The shapes of sight (0xab4e18 to 0xab78c0): for each radius, the lines of
// tiles from the top row to the bottom one, first around a tile, then
// around a tile's corner.
static TileSpan s_circleSpans0[] = {  // 0xab4e18
    {0, 0, 0}, {999, 0, 0},
};
static TileSpan s_circleSpans1[] = {  // 0xab4e30
    {-1, -1, 1}, {0, -1, 1}, {1, -1, 1}, {999, 0, 0},
};
static TileSpan s_circleSpans2[] = {  // 0xab4e60
    {-2, -1, 1}, {-1, -2, 2}, {0, -2, 2}, {1, -2, 2}, {2, -1, 1}, {999, 0, 0},
};
static TileSpan s_circleSpans3[] = {  // 0xab4ea8
    {-3, -1, 1}, {-2, -2, 2}, {-1, -3, 3}, {0, -3, 3}, {1, -3, 3}, {2, -2, 2}, {3, -1, 1}, {999, 0, 0},
};
static TileSpan s_circleSpans4[] = {  // 0xab4f08
    {-4, -1, 1}, {-3, -3, 3}, {-2, -3, 3}, {-1, -4, 4}, {0, -4, 4}, {1, -4, 4}, {2, -3, 3}, {3, -3, 3},
    {4, -1, 1}, {999, 0, 0},
};
static TileSpan s_circleSpans5[] = {  // 0xab4f80
    {-5, -2, 2}, {-4, -3, 3}, {-3, -4, 4}, {-2, -5, 5}, {-1, -5, 5}, {0, -5, 5}, {1, -5, 5}, {2, -5, 5},
    {3, -4, 4}, {4, -3, 3}, {5, -2, 2}, {999, 0, 0},
};
static TileSpan s_circleSpans6[] = {  // 0xab5010
    {-6, -2, 2}, {-5, -4, 4}, {-4, -5, 5}, {-3, -5, 5}, {-2, -6, 6}, {-1, -6, 6}, {0, -6, 6}, {1, -6, 6},
    {2, -6, 6}, {3, -5, 5}, {4, -5, 5}, {5, -4, 4}, {6, -2, 2}, {999, 0, 0},
};
static TileSpan s_circleSpans7[] = {  // 0xab50b8
    {-7, -2, 2}, {-6, -4, 4}, {-5, -5, 5}, {-4, -6, 6}, {-3, -6, 6}, {-2, -7, 7}, {-1, -7, 7}, {0, -7, 7},
    {1, -7, 7}, {2, -7, 7}, {3, -6, 6}, {4, -6, 6}, {5, -5, 5}, {6, -4, 4}, {7, -2, 2}, {999, 0, 0},
};
static TileSpan s_circleSpans8[] = {  // 0xab5178
    {-8, -2, 2}, {-7, -4, 4}, {-6, -5, 5}, {-5, -6, 6}, {-4, -7, 7}, {-3, -7, 7}, {-2, -8, 8}, {-1, -8, 8},
    {0, -8, 8}, {1, -8, 8}, {2, -8, 8}, {3, -7, 7}, {4, -7, 7}, {5, -6, 6}, {6, -5, 5}, {7, -4, 4},
    {8, -2, 2}, {999, 0, 0},
};
static TileSpan s_circleSpans9[] = {  // 0xab5250
    {-9, -2, 2}, {-8, -5, 5}, {-7, -6, 6}, {-6, -7, 7}, {-5, -8, 8}, {-4, -8, 8}, {-3, -8, 8}, {-2, -9, 9},
    {-1, -9, 9}, {0, -9, 9}, {1, -9, 9}, {2, -9, 9}, {3, -8, 8}, {4, -8, 8}, {5, -8, 8}, {6, -7, 7},
    {7, -6, 6}, {8, -5, 5}, {9, -2, 2}, {999, 0, 0},
};
static TileSpan s_circleSpans10[] = {  // 0xab5340
    {-10, -3, 3}, {-9, -5, 5}, {-8, -6, 6}, {-7, -7, 7}, {-6, -8, 8}, {-5, -9, 9}, {-4, -9, 9}, {-3, -10, 10},
    {-2, -10, 10}, {-1, -10, 10}, {0, -10, 10}, {1, -10, 10}, {2, -10, 10}, {3, -10, 10}, {4, -9, 9},
    {5, -9, 9}, {6, -8, 8}, {7, -7, 7}, {8, -6, 6}, {9, -5, 5}, {10, -3, 3}, {999, 0, 0},
};
static TileSpan s_circleSpans11[] = {  // 0xab5448
    {-11, -3, 3}, {-10, -5, 5}, {-9, -7, 7}, {-8, -8, 8}, {-7, -9, 9}, {-6, -9, 9}, {-5, -10, 10},
    {-4, -10, 10}, {-3, -11, 11}, {-2, -11, 11}, {-1, -11, 11}, {0, -11, 11}, {1, -11, 11}, {2, -11, 11},
    {3, -11, 11}, {4, -10, 10}, {5, -10, 10}, {6, -9, 9}, {7, -9, 9}, {8, -8, 8}, {9, -7, 7}, {10, -5, 5},
    {11, -3, 3}, {999, 0, 0},
};
static TileSpan s_circleSpans12[] = {  // 0xab5568
    {-12, -3, 3}, {-11, -5, 5}, {-10, -7, 7}, {-9, -8, 8}, {-8, -9, 9}, {-7, -10, 10}, {-6, -10, 10},
    {-5, -11, 11}, {-4, -11, 11}, {-3, -12, 12}, {-2, -12, 12}, {-1, -12, 12}, {0, -12, 12}, {1, -12, 12},
    {2, -12, 12}, {3, -12, 12}, {4, -11, 11}, {5, -11, 11}, {6, -10, 10}, {7, -10, 10}, {8, -9, 9},
    {9, -8, 8}, {10, -7, 7}, {11, -5, 5}, {12, -3, 3}, {999, 0, 0},
};
static TileSpan s_circleSpans13[] = {  // 0xab56a0
    {-13, -3, 3}, {-12, -6, 6}, {-11, -7, 7}, {-10, -8, 8}, {-9, -9, 9}, {-8, -10, 10}, {-7, -11, 11},
    {-6, -12, 12}, {-5, -12, 12}, {-4, -12, 12}, {-3, -13, 13}, {-2, -13, 13}, {-1, -13, 13}, {0, -13, 13},
    {1, -13, 13}, {2, -13, 13}, {3, -13, 13}, {4, -12, 12}, {5, -12, 12}, {6, -12, 12}, {7, -11, 11},
    {8, -10, 10}, {9, -9, 9}, {10, -8, 8}, {11, -7, 7}, {12, -6, 6}, {13, -3, 3}, {999, 0, 0},
};
static TileSpan s_circleSpans14[] = {  // 0xab57f0
    {-14, -3, 3}, {-13, -6, 6}, {-12, -8, 8}, {-11, -9, 9}, {-10, -10, 10}, {-9, -11, 11}, {-8, -12, 12},
    {-7, -12, 12}, {-6, -13, 13}, {-5, -13, 13}, {-4, -13, 13}, {-3, -14, 14}, {-2, -14, 14}, {-1, -14, 14},
    {0, -14, 14}, {1, -14, 14}, {2, -14, 14}, {3, -14, 14}, {4, -13, 13}, {5, -13, 13}, {6, -13, 13},
    {7, -12, 12}, {8, -12, 12}, {9, -11, 11}, {10, -10, 10}, {11, -9, 9}, {12, -8, 8}, {13, -6, 6},
    {14, -3, 3}, {999, 0, 0},
};
static TileSpan s_circleSpans15[] = {  // 0xab5958
    {-15, -3, 3}, {-14, -6, 6}, {-13, -8, 8}, {-12, -9, 9}, {-11, -10, 10}, {-10, -11, 11}, {-9, -12, 12},
    {-8, -13, 13}, {-7, -13, 13}, {-6, -14, 14}, {-5, -14, 14}, {-4, -14, 14}, {-3, -15, 15}, {-2, -15, 15},
    {-1, -15, 15}, {0, -15, 15}, {1, -15, 15}, {2, -15, 15}, {3, -15, 15}, {4, -14, 14}, {5, -14, 14},
    {6, -14, 14}, {7, -13, 13}, {8, -13, 13}, {9, -12, 12}, {10, -11, 11}, {11, -10, 10}, {12, -9, 9},
    {13, -8, 8}, {14, -6, 6}, {15, -3, 3}, {999, 0, 0},
};
static TileSpan s_circleSpans16[] = {  // 0xab5ad8
    {-16, -3, 3}, {-15, -6, 6}, {-14, -8, 8}, {-13, -10, 10}, {-12, -11, 11}, {-11, -12, 12}, {-10, -13, 13},
    {-9, -13, 13}, {-8, -14, 14}, {-7, -14, 14}, {-6, -15, 15}, {-5, -15, 15}, {-4, -15, 15}, {-3, -16, 16},
    {-2, -16, 16}, {-1, -16, 16}, {0, -16, 16}, {1, -16, 16}, {2, -16, 16}, {3, -16, 16}, {4, -15, 15},
    {5, -15, 15}, {6, -15, 15}, {7, -14, 14}, {8, -14, 14}, {9, -13, 13}, {10, -13, 13}, {11, -12, 12},
    {12, -11, 11}, {13, -10, 10}, {14, -8, 8}, {15, -6, 6}, {16, -3, 3}, {999, 0, 0},
};
static TileSpan s_circleSpans17[] = {  // 0xab5c70
    {-17, -3, 3}, {-16, -6, 6}, {-15, -8, 8}, {-14, -10, 10}, {-13, -11, 11}, {-12, -12, 12}, {-11, -13, 13},
    {-10, -14, 14}, {-9, -14, 14}, {-8, -15, 15}, {-7, -15, 15}, {-6, -16, 16}, {-5, -16, 16}, {-4, -16, 16},
    {-3, -17, 17}, {-2, -17, 17}, {-1, -17, 17}, {0, -17, 17}, {1, -17, 17}, {2, -17, 17}, {3, -17, 17},
    {4, -16, 16}, {5, -16, 16}, {6, -16, 16}, {7, -15, 15}, {8, -15, 15}, {9, -14, 14}, {10, -14, 14},
    {11, -13, 13}, {12, -12, 12}, {13, -11, 11}, {14, -10, 10}, {15, -8, 8}, {16, -6, 6}, {17, -3, 3},
    {999, 0, 0},
};
static TileSpan s_circleSpans18[] = {  // 0xab5e20
    {-18, -4, 4}, {-17, -7, 7}, {-16, -9, 9}, {-15, -10, 10}, {-14, -12, 12}, {-13, -13, 13}, {-12, -14, 14},
    {-11, -14, 14}, {-10, -15, 15}, {-9, -16, 16}, {-8, -16, 16}, {-7, -17, 17}, {-6, -17, 17}, {-5, -17, 17},
    {-4, -18, 18}, {-3, -18, 18}, {-2, -18, 18}, {-1, -18, 18}, {0, -18, 18}, {1, -18, 18}, {2, -18, 18},
    {3, -18, 18}, {4, -18, 18}, {5, -17, 17}, {6, -17, 17}, {7, -17, 17}, {8, -16, 16}, {9, -16, 16},
    {10, -15, 15}, {11, -14, 14}, {12, -14, 14}, {13, -13, 13}, {14, -12, 12}, {15, -10, 10}, {16, -9, 9},
    {17, -7, 7}, {18, -4, 4}, {999, 0, 0},
};
static TileSpan s_circleSpans19[] = {  // 0xab5fe8
    {-19, -4, 4}, {-18, -7, 7}, {-17, -9, 9}, {-16, -11, 11}, {-15, -12, 12}, {-14, -13, 13}, {-13, -14, 14},
    {-12, -15, 15}, {-11, -16, 16}, {-10, -16, 16}, {-9, -17, 17}, {-8, -17, 17}, {-7, -18, 18},
    {-6, -18, 18}, {-5, -18, 18}, {-4, -19, 19}, {-3, -19, 19}, {-2, -19, 19}, {-1, -19, 19}, {0, -19, 19},
    {1, -19, 19}, {2, -19, 19}, {3, -19, 19}, {4, -19, 19}, {5, -18, 18}, {6, -18, 18}, {7, -18, 18},
    {8, -17, 17}, {9, -17, 17}, {10, -16, 16}, {11, -16, 16}, {12, -15, 15}, {13, -14, 14}, {14, -13, 13},
    {15, -12, 12}, {16, -11, 11}, {17, -9, 9}, {18, -7, 7}, {19, -4, 4}, {999, 0, 0},
};
static TileSpan s_circleSpans20[] = {  // 0xab61c8
    {-20, -4, 4}, {-19, -7, 7}, {-18, -9, 9}, {-17, -11, 11}, {-16, -12, 12}, {-15, -13, 13}, {-14, -14, 14},
    {-13, -15, 15}, {-12, -16, 16}, {-11, -17, 17}, {-10, -17, 17}, {-9, -18, 18}, {-8, -18, 18},
    {-7, -19, 19}, {-6, -19, 19}, {-5, -19, 19}, {-4, -20, 20}, {-3, -20, 20}, {-2, -20, 20}, {-1, -20, 20},
    {0, -20, 20}, {1, -20, 20}, {2, -20, 20}, {3, -20, 20}, {4, -20, 20}, {5, -19, 19}, {6, -19, 19},
    {7, -19, 19}, {8, -18, 18}, {9, -18, 18}, {10, -17, 17}, {11, -17, 17}, {12, -16, 16}, {13, -15, 15},
    {14, -14, 14}, {15, -13, 13}, {16, -12, 12}, {17, -11, 11}, {18, -9, 9}, {19, -7, 7}, {20, -4, 4},
    {999, 0, 0},
};
static TileSpan s_squareSpans0[] = {  // 0xab63c0
    {0, 0, 0}, {999, 0, 0},
};
static TileSpan s_squareSpans1[] = {  // 0xab63d8
    {-1, -1, 0}, {0, -1, 0}, {999, 0, 0},
};
static TileSpan s_squareSpans2[] = {  // 0xab63fc
    {-2, -2, 1}, {-1, -2, 1}, {0, -2, 1}, {1, -2, 1}, {999, 0, 0},
};
static TileSpan s_squareSpans3[] = {  // 0xab6438
    {-3, -2, 1}, {-2, -3, 2}, {-1, -3, 2}, {0, -3, 2}, {1, -3, 2}, {2, -2, 1}, {999, 0, 0},
};
static TileSpan s_squareSpans4[] = {  // 0xab6490
    {-4, -2, 1}, {-3, -3, 2}, {-2, -4, 3}, {-1, -4, 3}, {0, -4, 3}, {1, -4, 3}, {2, -3, 2}, {3, -2, 1},
    {999, 0, 0},
};
static TileSpan s_squareSpans5[] = {  // 0xab6500
    {-5, -2, 1}, {-4, -4, 3}, {-3, -4, 3}, {-2, -5, 4}, {-1, -5, 4}, {0, -5, 4}, {1, -5, 4}, {2, -4, 3},
    {3, -4, 3}, {4, -2, 1}, {999, 0, 0},
};
static TileSpan s_squareSpans6[] = {  // 0xab6588
    {-6, -2, 1}, {-5, -4, 3}, {-4, -5, 4}, {-3, -5, 4}, {-2, -6, 5}, {-1, -6, 5}, {0, -6, 5}, {1, -6, 5},
    {2, -5, 4}, {3, -5, 4}, {4, -4, 3}, {5, -2, 1}, {999, 0, 0},
};
static TileSpan s_squareSpans7[] = {  // 0xab6628
    {-7, -2, 1}, {-6, -4, 3}, {-5, -5, 4}, {-4, -6, 5}, {-3, -6, 5}, {-2, -7, 6}, {-1, -7, 6}, {0, -7, 6},
    {1, -7, 6}, {2, -6, 5}, {3, -6, 5}, {4, -5, 4}, {5, -4, 3}, {6, -2, 1}, {999, 0, 0},
};
static TileSpan s_squareSpans8[] = {  // 0xab66e0
    {-8, -3, 2}, {-7, -5, 4}, {-6, -6, 5}, {-5, -7, 6}, {-4, -7, 6}, {-3, -8, 7}, {-2, -8, 7}, {-1, -8, 7},
    {0, -8, 7}, {1, -8, 7}, {2, -8, 7}, {3, -7, 6}, {4, -7, 6}, {5, -6, 5}, {6, -5, 4}, {7, -3, 2},
    {999, 0, 0},
};
static TileSpan s_squareSpans9[] = {  // 0xab67b0
    {-9, -3, 2}, {-8, -5, 4}, {-7, -6, 5}, {-6, -7, 6}, {-5, -8, 7}, {-4, -8, 7}, {-3, -9, 8}, {-2, -9, 8},
    {-1, -9, 8}, {0, -9, 8}, {1, -9, 8}, {2, -9, 8}, {3, -8, 7}, {4, -8, 7}, {5, -7, 6}, {6, -6, 5},
    {7, -5, 4}, {8, -3, 2}, {999, 0, 0},
};
static TileSpan s_squareSpans10[] = {  // 0xab6898
    {-10, -3, 2}, {-9, -5, 4}, {-8, -7, 6}, {-7, -8, 7}, {-6, -8, 7}, {-5, -9, 8}, {-4, -9, 8}, {-3, -10, 9},
    {-2, -10, 9}, {-1, -10, 9}, {0, -10, 9}, {1, -10, 9}, {2, -10, 9}, {3, -9, 8}, {4, -9, 8}, {5, -8, 7},
    {6, -8, 7}, {7, -7, 6}, {8, -5, 4}, {9, -3, 2}, {999, 0, 0},
};
static TileSpan s_squareSpans11[] = {  // 0xab6998
    {-11, -3, 2}, {-10, -5, 4}, {-9, -7, 6}, {-8, -8, 7}, {-7, -9, 8}, {-6, -9, 8}, {-5, -10, 9},
    {-4, -10, 9}, {-3, -11, 10}, {-2, -11, 10}, {-1, -11, 10}, {0, -11, 10}, {1, -11, 10}, {2, -11, 10},
    {3, -10, 9}, {4, -10, 9}, {5, -9, 8}, {6, -9, 8}, {7, -8, 7}, {8, -7, 6}, {9, -5, 4}, {10, -3, 2},
    {999, 0, 0},
};
static TileSpan s_squareSpans12[] = {  // 0xab6ab0
    {-12, -3, 2}, {-11, -6, 5}, {-10, -7, 6}, {-9, -8, 7}, {-8, -9, 8}, {-7, -10, 9}, {-6, -11, 10},
    {-5, -11, 10}, {-4, -11, 10}, {-3, -12, 11}, {-2, -12, 11}, {-1, -12, 11}, {0, -12, 11}, {1, -12, 11},
    {2, -12, 11}, {3, -11, 10}, {4, -11, 10}, {5, -11, 10}, {6, -10, 9}, {7, -9, 8}, {8, -8, 7}, {9, -7, 6},
    {10, -6, 5}, {11, -3, 2}, {999, 0, 0},
};
static TileSpan s_squareSpans13[] = {  // 0xab6be0
    {-13, -3, 2}, {-12, -6, 5}, {-11, -8, 7}, {-10, -9, 8}, {-9, -10, 9}, {-8, -11, 10}, {-7, -11, 10},
    {-6, -12, 11}, {-5, -12, 11}, {-4, -12, 11}, {-3, -13, 12}, {-2, -13, 12}, {-1, -13, 12}, {0, -13, 12},
    {1, -13, 12}, {2, -13, 12}, {3, -12, 11}, {4, -12, 11}, {5, -12, 11}, {6, -11, 10}, {7, -11, 10},
    {8, -10, 9}, {9, -9, 8}, {10, -8, 7}, {11, -6, 5}, {12, -3, 2}, {999, 0, 0},
};
static TileSpan s_squareSpans14[] = {  // 0xab6d28
    {-14, -4, 3}, {-13, -6, 5}, {-12, -8, 7}, {-11, -9, 8}, {-10, -10, 9}, {-9, -11, 10}, {-8, -12, 11},
    {-7, -12, 11}, {-6, -13, 12}, {-5, -13, 12}, {-4, -14, 13}, {-3, -14, 13}, {-2, -14, 13}, {-1, -14, 13},
    {0, -14, 13}, {1, -14, 13}, {2, -14, 13}, {3, -14, 13}, {4, -13, 12}, {5, -13, 12}, {6, -12, 11},
    {7, -12, 11}, {8, -11, 10}, {9, -10, 9}, {10, -9, 8}, {11, -8, 7}, {12, -6, 5}, {13, -4, 3}, {999, 0, 0},
};
static TileSpan s_squareSpans15[] = {  // 0xab6e88
    {-15, -4, 3}, {-14, -6, 5}, {-13, -8, 7}, {-12, -10, 9}, {-11, -11, 10}, {-10, -12, 11}, {-9, -12, 11},
    {-8, -13, 12}, {-7, -13, 12}, {-6, -14, 13}, {-5, -14, 13}, {-4, -15, 14}, {-3, -15, 14}, {-2, -15, 14},
    {-1, -15, 14}, {0, -15, 14}, {1, -15, 14}, {2, -15, 14}, {3, -15, 14}, {4, -14, 13}, {5, -14, 13},
    {6, -13, 12}, {7, -13, 12}, {8, -12, 11}, {9, -12, 11}, {10, -11, 10}, {11, -10, 9}, {12, -8, 7},
    {13, -6, 5}, {14, -4, 3}, {999, 0, 0},
};
static TileSpan s_squareSpans16[] = {  // 0xab7000
    {-16, -4, 3}, {-15, -7, 6}, {-14, -8, 7}, {-13, -10, 9}, {-12, -11, 10}, {-11, -12, 11}, {-10, -13, 12},
    {-9, -13, 12}, {-8, -14, 13}, {-7, -15, 14}, {-6, -15, 14}, {-5, -15, 14}, {-4, -16, 15}, {-3, -16, 15},
    {-2, -16, 15}, {-1, -16, 15}, {0, -16, 15}, {1, -16, 15}, {2, -16, 15}, {3, -16, 15}, {4, -15, 14},
    {5, -15, 14}, {6, -15, 14}, {7, -14, 13}, {8, -13, 12}, {9, -13, 12}, {10, -12, 11}, {11, -11, 10},
    {12, -10, 9}, {13, -8, 7}, {14, -7, 6}, {15, -4, 3}, {999, 0, 0},
};
static TileSpan s_squareSpans17[] = {  // 0xab7190
    {-17, -4, 3}, {-16, -7, 6}, {-15, -9, 8}, {-14, -10, 9}, {-13, -11, 10}, {-12, -12, 11}, {-11, -13, 12},
    {-10, -14, 13}, {-9, -15, 14}, {-8, -15, 14}, {-7, -16, 15}, {-6, -16, 15}, {-5, -16, 15}, {-4, -17, 16},
    {-3, -17, 16}, {-2, -17, 16}, {-1, -17, 16}, {0, -17, 16}, {1, -17, 16}, {2, -17, 16}, {3, -17, 16},
    {4, -16, 15}, {5, -16, 15}, {6, -16, 15}, {7, -15, 14}, {8, -15, 14}, {9, -14, 13}, {10, -13, 12},
    {11, -12, 11}, {12, -11, 10}, {13, -10, 9}, {14, -9, 8}, {15, -7, 6}, {16, -4, 3}, {999, 0, 0},
};
static TileSpan s_squareSpans18[] = {  // 0xab7338
    {-18, -4, 3}, {-17, -7, 6}, {-16, -9, 8}, {-15, -11, 10}, {-14, -12, 11}, {-13, -13, 12}, {-12, -14, 13},
    {-11, -15, 14}, {-10, -15, 14}, {-9, -16, 15}, {-8, -16, 15}, {-7, -17, 16}, {-6, -17, 16}, {-5, -17, 16},
    {-4, -18, 17}, {-3, -18, 17}, {-2, -18, 17}, {-1, -18, 17}, {0, -18, 17}, {1, -18, 17}, {2, -18, 17},
    {3, -18, 17}, {4, -17, 16}, {5, -17, 16}, {6, -17, 16}, {7, -16, 15}, {8, -16, 15}, {9, -15, 14},
    {10, -15, 14}, {11, -14, 13}, {12, -13, 12}, {13, -12, 11}, {14, -11, 10}, {15, -9, 8}, {16, -7, 6},
    {17, -4, 3}, {999, 0, 0},
};
static TileSpan s_squareSpans19[] = {  // 0xab74f8
    {-19, -4, 3}, {-18, -7, 6}, {-17, -9, 8}, {-16, -11, 10}, {-15, -12, 11}, {-14, -13, 12}, {-13, -14, 13},
    {-12, -15, 14}, {-11, -16, 15}, {-10, -16, 15}, {-9, -17, 16}, {-8, -17, 16}, {-7, -18, 17},
    {-6, -18, 17}, {-5, -18, 17}, {-4, -19, 18}, {-3, -19, 18}, {-2, -19, 18}, {-1, -19, 18}, {0, -19, 18},
    {1, -19, 18}, {2, -19, 18}, {3, -19, 18}, {4, -18, 17}, {5, -18, 17}, {6, -18, 17}, {7, -17, 16},
    {8, -17, 16}, {9, -16, 15}, {10, -16, 15}, {11, -15, 14}, {12, -14, 13}, {13, -13, 12}, {14, -12, 11},
    {15, -11, 10}, {16, -9, 8}, {17, -7, 6}, {18, -4, 3}, {999, 0, 0},
};
static TileSpan s_squareSpans20[] = {  // 0xab76d0
    {-20, -4, 3}, {-19, -7, 6}, {-18, -10, 9}, {-17, -11, 10}, {-16, -13, 12}, {-15, -14, 13}, {-14, -15, 14},
    {-13, -16, 15}, {-12, -16, 15}, {-11, -17, 16}, {-10, -18, 17}, {-9, -18, 17}, {-8, -18, 17},
    {-7, -19, 18}, {-6, -19, 18}, {-5, -19, 18}, {-4, -20, 19}, {-3, -20, 19}, {-2, -20, 19}, {-1, -20, 19},
    {0, -20, 19}, {1, -20, 19}, {2, -20, 19}, {3, -20, 19}, {4, -19, 18}, {5, -19, 18}, {6, -19, 18},
    {7, -18, 17}, {8, -18, 17}, {9, -18, 17}, {10, -17, 16}, {11, -16, 15}, {12, -16, 15}, {13, -15, 14},
    {14, -14, 13}, {15, -13, 12}, {16, -11, 10}, {17, -10, 9}, {18, -7, 6}, {19, -4, 3}, {999, 0, 0},
};

// 0xab78c0
TileSpan *g_sightCircles[21] = {
    s_circleSpans0,  s_circleSpans1,  s_circleSpans2,  s_circleSpans3,  s_circleSpans4,  s_circleSpans5,
    s_circleSpans6,  s_circleSpans7,  s_circleSpans8,  s_circleSpans9,  s_circleSpans10, s_circleSpans11,
    s_circleSpans12, s_circleSpans13, s_circleSpans14, s_circleSpans15, s_circleSpans16, s_circleSpans17,
    s_circleSpans18, s_circleSpans19, s_circleSpans20,
};
// 0xab7918 (the word between the two arrays, 0xab7914, is zero)
TileSpan *g_evenSightCircles[21] = {
    s_squareSpans0,  s_squareSpans1,  s_squareSpans2,  s_squareSpans3,  s_squareSpans4,  s_squareSpans5,
    s_squareSpans6,  s_squareSpans7,  s_squareSpans8,  s_squareSpans9,  s_squareSpans10, s_squareSpans11,
    s_squareSpans12, s_squareSpans13, s_squareSpans14, s_squareSpans15, s_squareSpans16, s_squareSpans17,
    s_squareSpans18, s_squareSpans19, s_squareSpans20,
};

// 0x8806b0
// The lists read back from a saved game (the players' loads, 0x742160 and
// 0x74f540, make them so): what save wrote, the count 5 before 7.11 (and
// nothing read then but the lists), each list's room as large as its
// capacity. Before 11.93 each entry is read field by field: the id, then a
// byte each into +0x4, +0x5, +0x6 and +0x8.
// TODO(decomp): the old entries' x and y (shorts) take one byte each, as
// in the executable; the player is set only when every read succeeds.
// The 11.93 test in the executable's sense (`jb` to the old
// reads: a NaN version reads them; cmpscan, lever db).
VisibleResourceLists::VisibleResourceLists(Result *result, Stream *stream, WorldPlayerBase *player)
{
    if (g_readVersion >= 7.11f) {
        *result = stream->Read(&m_listCount, 4);
        if (result->failure)
            return;
        if (m_listCount < 1) {
            m_lists = NULL;
            m_capacities = NULL;
            m_counts = NULL;
            m_player = player;
            return;
        }
    } else {
        m_listCount = 5;
    }
    m_lists = (UnitManagerEntry **)calloc(m_listCount, sizeof(UnitManagerEntry *));
    m_capacities = (int *)calloc(m_listCount, sizeof(int));
    m_counts = (int *)calloc(m_listCount, sizeof(int));
    for (int i = 0; i < m_listCount; i++) {
        *result = stream->Read(&m_capacities[i], 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_counts[i], 4);
        if (result->failure)
            return;
        m_lists[i] = (UnitManagerEntry *)malloc(m_capacities[i] * sizeof(UnitManagerEntry));
    }
    for (int i = 0; i < m_listCount; i++) {
        if (m_counts[i] > 0) {
            if (g_readVersion >= 11.93f) {
                *result = stream->Read(m_lists[i], m_counts[i] * sizeof(UnitManagerEntry));
                if (result->failure)
                    return;
            } else {
                for (int j = 0; j < m_counts[i]; j++) {
                    UnitManagerEntry *entry = &m_lists[i][j];
                    *result = stream->Read(&entry->m_id, 4);
                    if (result->failure)
                        return;
                    *result = stream->Read(&entry->m_size, 1);
                    if (result->failure)
                        return;
                    *result = stream->Read(&entry->m_player, 1);
                    if (result->failure)
                        return;
                    *result = stream->Read(&entry->m_x, 1);
                    if (result->failure)
                        return;
                    *result = stream->Read(&entry->m_y, 1);
                    if (result->failure)
                        return;
                }
            }
        }
    }
    m_player = player;
}

// 0x880da0
VisibleResourceLists::VisibleResourceLists(WorldPlayerBase *player, int count)
{
    m_listCount = count;
    if (count > 0) {
        m_lists = (UnitManagerEntry **)calloc(count, sizeof(UnitManagerEntry *));
        m_capacities = (int *)calloc(m_listCount, sizeof(int));
        m_counts = (int *)calloc(m_listCount, sizeof(int));
        for (int i = 0; i < m_listCount; i++) {
            m_lists[i] = (UnitManagerEntry *)malloc(0x20 * sizeof(UnitManagerEntry));
            m_capacities[i] = 0x20;
            m_counts[i] = 0;
        }
        m_player = player;
        return;
    }
    m_player = player;
    m_lists = NULL;
    m_capacities = NULL;
    m_counts = NULL;
}

// 0x880e40
UnitManager::UnitManager(int players, int classes)
{
    m_playerCount = players;
    m_listCount = classes + 1;
    m_sightRadii = NULL;
    m_lists = (UnitManagerList **)calloc(players, sizeof(UnitManagerList *));
    for (int player = 0; player < m_playerCount; player++) {
        UnitManagerList *lists = (UnitManagerList *)calloc(m_listCount, sizeof(UnitManagerList));
        m_lists[player] = lists;
        for (int i = 0; i < m_listCount; i++) {
            lists[i].m_capacity = 0x20;
            lists[i].m_count = 0;
            lists[i].m_entries = (UnitManagerEntry *)calloc(0x20, sizeof(UnitManagerEntry));
        }
    }
    for (int i = 0; i < 5; i++) {
        m_buffers[i] = static_cast<UnitManagerEntry *>(malloc(0xc00));
        g_foundObjects[i] = m_buffers[i];
        g_foundObjectCounts[i] = 0;
    }
    setUpSightRadii();
    g_unitManager = this;
}

// 0x880f00
VisibleResourceLists::~VisibleResourceLists()
{
    for (int i = 0; i < m_listCount; i++) {
        if (m_lists[i] != NULL)
            free(m_lists[i]);
    }
    if (m_lists != NULL)
        free(m_lists);
    if (m_capacities != NULL)
        free(m_capacities);
    if (m_counts != NULL)
        free(m_counts);
}

// 0x880f90
UnitManager::~UnitManager()
{
    if (m_lists != NULL) {
        for (int player = 0; player < m_playerCount; player++) {
            UnitManagerList *lists = m_lists[player];
            if (lists != NULL) {
                for (int i = 0; i < m_listCount; i++) {
                    if (lists[i].m_entries != NULL)
                        free(lists[i].m_entries);
                }
                free(lists);
            }
        }
        free(m_lists);
    }
    for (int i = 0; i < 5; i++) {
        if (m_buffers[i] != NULL)
            free(m_buffers[i]);
        g_foundObjects[i] = NULL;
        g_foundObjectCounts[i] = 0;
    }
    if (m_sightRadii != NULL)
        free(m_sightRadii);
    g_unitManager = NULL;
}

// 0x881070
// The list doubled when full: the entries copied byte by byte into the new
// one, the old freed.
void VisibleResourceLists::addObject(int id, int group)
{
    if (m_listCount == 0)
        return;
    RGE_Static_Object *object = (RGE_Static_Object *)DAT_00de1160[id];
    if (object == NULL)
        return;
    if (m_counts[group] == m_capacities[group]) {
        int capacity = m_capacities[group] * 2;
        UnitManagerEntry *entries = (UnitManagerEntry *)malloc(capacity * sizeof(UnitManagerEntry));
        unsigned int size = m_capacities[group] * sizeof(UnitManagerEntry);
        char *from = (char *)m_lists[group];
        for (unsigned int i = 0; i < size; i++)
            ((char *)entries)[i] = from[i];
        free(m_lists[group]);
        m_lists[group] = entries;
        m_capacities[group] = capacity;
    }
    UnitManagerEntry *entry = &m_lists[group][m_counts[group]];
    entry->m_id = id;
    *(short *)&entry->m_size = 0;
    entry->m_x = (short)object->m_x;
    entry->m_y = (short)object->m_y;
    m_counts[group]++;
}

// 0x881160
// 0.919 (std::max/std::min clamps, lever o): the
// reads, tests and stores match; the executable reads a line's
// columns before its row's test and counts the columns down, where this
// build keeps the column (two attempts).
void UnitManager::setUpSightRadii()
{
    if (m_sightRadii != NULL)
        free(m_sightRadii);
    m_sightRadii = (unsigned char *)malloc(0x400);
    int *fill = (int *)m_sightRadii;
    for (int i = 0; i < 0x100; i++)
        fill[i] = -1;
    for (int radius = 0; radius <= 20; radius++) {
        for (TileSpan *span = g_sightCircles[radius]; span->m_row != 999; span++) {
            if (span->m_row >= 0 && span->m_row < 0x20) {
                int first = (std::max)(span->m_first, 0);
                int last = (std::min)(span->m_last, 0x1f);
                for (int x = first; x <= last; x++) {
                    if (m_sightRadii[span->m_row * 0x20 + x] == 0xff)
                        m_sightRadii[span->m_row * 0x20 + x] = (unsigned char)radius;
                }
            }
        }
    }
    for (int y = 0; y < 0x20; y++) {
        for (int x = 0; x < 0x20; x++) {
            if (m_sightRadii[y * 0x20 + x] == 0xff)
                m_sightRadii[y * 0x20 + x] = (unsigned char)(int)(sqrt((double)(x * x + y * y)) + 0.5);
        }
    }
}

// 0x881290
// Two ways to the same search, chosen by the frame rate control's +0xf7
// (which no code sets: the second way is the one that runs). The first, in
// C, takes the objects whose sight radius from the tile (the radius table,
// by the distances in x and y) is below the radius. The second is an __asm
// block in the executable (it saves ebx, esi and edi itself, inside the
// compiler's own saving of them, and counts the classes down in the
// argument); the browser cannot compile it, so it is written here as the C
// it does: an object whose radius from the tile (by the distances' low five
// bits) passes the radius is taken when it does not once its size is taken
// off (1 at least); its relation is read whole (the first way reads its low
// byte), and its copy keeps the first ten bytes (the first way all twelve).
// TODO(decomp): the second way's C makes other instructions than the block
// (layout of a block no source compiles to).
// 0.665 with the distances' branches with the far side
// first and the size's floor tested `> 0` (ifflip; integers, the same
// results); 0.676 with `found` declared at its first use
// (declup.py).
int UnitManager::findObjects(int x, int y, int radius, int player, int *classes, int classCount, int *relations)
{
    if (classCount <= 0 || player >= m_playerCount)
        return 0;
    g_foundObjectCounts[4] = 0;
    if (radius > 15)
        radius = 15;
    int left = x - radius - 7;
    int right = radius + (x + 7);
    int top = y - radius - 7;
    int bottom = y + (radius + 7);
    g_foundObjectCounts[0] = 0;
    g_foundObjectCounts[1] = 0;
    g_foundObjectCounts[2] = 0;
    g_foundObjectCounts[3] = 0;
    UnitManagerList *lists = m_lists[player];
    int found = 0;
    if (g_fpsControl->unk_0xf7) {
        for (int c = 0; c < classCount; c++) {
            UnitManagerList *list = &lists[classes[c]];
            UnitManagerEntry *entry = list->m_entries;
            for (int i = 0; i < list->m_count; i++, entry++) {
                int entryX = (unsigned short)entry->m_x;
                if (entryX > right || entryX < left)
                    continue;
                int entryY = (unsigned short)entry->m_y;
                if (entryY > bottom || entryY < top)
                    continue;
                unsigned short dx = entryX >= x ? entryX - x : x - entryX;
                unsigned short dy = entryY >= y ? entryY - y : y - entryY;
                unsigned char distance = m_sightRadii[dy * 32 + dx];
                if (distance >= radius)
                    continue;
                unsigned char relation = (unsigned char)relations[entry->m_player];
                int count = g_foundObjectCounts[relation];
                if (count >= 0x100)
                    continue;
                UnitManagerEntry *copy = g_foundObjects[relation] + count;
                *copy = *entry;
                copy->m_size = distance;
                found++;
                g_foundObjectCounts[relation] = count + 1;
            }
        }
        return found;
    }
    unsigned char *radii = m_sightRadii;
    do {
        UnitManagerList *list = &lists[*classes++];
        UnitManagerEntry *entry = list->m_entries;
        for (unsigned int remaining = (unsigned short)list->m_count; remaining != 0; remaining--, entry++) {
            int entryX = (unsigned short)entry->m_x;
            if (entryX > right)
                continue;
            int dx;
            if (entryX >= x)
                dx = entryX - x;
            else {
                if (entryX < left)
                    continue;
                dx = x - entryX;
            }
            dx &= 0x1f;
            int entryY = (unsigned short)entry->m_y;
            if (entryY > bottom)
                continue;
            int dy;
            if (entryY < y) {
                if (entryY < top)
                    continue;
                dy = y - entryY;
            } else
                dy = entryY - y;
            dy &= 0x1f;
            int distance = radii[dy * 32 + dx];
            if (distance > radius) {
                distance -= entry->m_size;
                if (distance > 0) {
                    if (distance > radius)
                        continue;
                } else
                    distance = 1;
            }
            int relation = relations[entry->m_player];
            int count = g_foundObjectCounts[relation];
            if (count >= 0x100)
                continue;
            UnitManagerEntry *copy = g_foundObjects[relation] + count;
            g_foundObjectCounts[relation] = count + 1;
            copy->m_id = entry->m_id;
            copy->m_size = (unsigned char)distance;
            copy->m_player = entry->m_player;
            copy->m_x = entry->m_x;
            copy->m_y = entry->m_y;
            found++;
        }
    } while (--classCount != 0);
    return found;
}

// 0x8815e0
// The nearest entry of a resource group's list to a tile, in steps with
// the diagonal 1.4 (the shorter side's steps as diagonals, rounded up from
// 0.39), leaving out the ids given; its distance (255 at most) written
// into its +0x4. The zone is passed but not read.
UnitManagerEntry *VisibleResourceLists::findNearest(int x, int y, int zone, int group, int *exclude, int excludeCount)
{
    if (group < 0 || m_listCount == 0 || group >= m_listCount)
        return NULL;
    int count = m_counts[group];
    if (count == 0)
        return NULL;
    int best = 9999;
    UnitManagerEntry *nearest = NULL;
    UnitManagerEntry *entry = m_lists[group];
    if (count > 0) {
        do {
            int entryX = (unsigned short)entry->m_x;
            int dx = entryX > x ? entryX - x : x - entryX;
            int entryY = (unsigned short)entry->m_y;
            int dy = entryY > y ? entryY - y : y - entryY;
            int distance;
            if (dx > dy)
                distance = (int)((float)dy * 1.4f + 0.61f) - dy + dx;
            else
                distance = (int)((float)dx * 1.4f + 0.61f) - dx + dy;
            if (distance < best) {
                int excluded = 0;
                if (excludeCount != 0 && exclude != NULL) {
                    for (int i = 0; i < excludeCount; i++) {
                        if (entry->m_id == exclude[i]) {
                            excluded = 1;
                            break;
                        }
                    }
                }
                if (!excluded) {
                    nearest = entry;
                    best = distance;
                }
            }
            entry++;
        } while (--count != 0);
    }
    if (best > 0xff)
        best = 0xff;
    if (nearest != NULL)
        nearest->m_size = (unsigned char)best;
    return nearest;
}

// 0x881730
// The player's turn: each object tracked as a resource on the tiles of the
// list (those whose terrain changed) entered again in its resource group's
// list.
void VisibleResourceLists::addObjectsOnTiles(TileList *changes)
{
    TileListEntry *pairs;
    int count;
    changes->getPairs(&pairs, &count);
    if (count > 0 && m_listCount != 0) {
        RGE_Tile **rows = m_player->m_world->m_map->m_tileRows;
        for (int i = 0; i < count; i++, pairs++) {
            RGE_Tile *tile = &rows[pairs->m_y][pairs->m_x];
            for (int j = 0; j < tile->m_objectCount; j++) {
                RGE_Static_Object *object = tile->m_objectArray[j];
                if (object != NULL && object->m_master->m_trackAsResource)
                    addObject(object->m_id, object->m_master->m_resourceGroup);
            }
        }
    }
}

// 0x881810
int VisibleResourceLists::removeObject(int id, int group)
{
    if (m_listCount != 0) {
        if (m_counts[group] == 0)
            return 0;
        int last = m_counts[group] - 1;
        UnitManagerEntry *entries = m_lists[group];
        for (int i = 0; i <= last; i++) {
            if (entries[i].m_id == id) {
                if (i < last)
                    entries[i] = entries[last];
                m_counts[group]--;
                return i;
            }
        }
    }
    return -1;
}

// 0x8818a0
// 0.885: the calls, their arguments, the tests and the stores match in
// order; the frame and registers differ (layout only).
// 0.901 with the doubled count handed to calloc written
// `capacity + capacity`: calloc's count is guarded against overflow, and
// the guard of a sum is the executable's add and setb, where `* 2u` gives a
// mul and seto (the same value: a short doubled).
// For each player whose bit changed: listed (with its place and size) when
// it now sees the object, the list doubled when full and its objects told
// their entries' new places; else taken off, the list's last entry moved
// into its place.
void UnitManager::updateObjectVisibility(int id, int player, int x, int y, int size, int objectClass, unsigned int before,
                               unsigned int now, UnitManagerEntry **entries)
{
    unsigned int changed = (unsigned short)(before ^ now);
    if (objectClass >= m_listCount)
        return;
    for (int i = 0; i < m_playerCount; i++) {
        if (changed == 0)
            return;
        if (changed & 1) {
            UnitManagerList *list = &m_lists[i][objectClass];
            if (now & 1) {
                short count = list->m_count;
                short capacity = list->m_capacity;
                if (count == capacity) {
                    UnitManagerEntry *grown = (UnitManagerEntry *)calloc(capacity + capacity, sizeof(UnitManagerEntry));
                    unsigned int bytes = capacity * sizeof(UnitManagerEntry);
                    char *from = (char *)list->m_entries;
                    for (unsigned int k = 0; k < bytes; k++)
                        ((char *)grown)[k] = from[k];
                    free(list->m_entries);
                    list->m_entries = grown;
                    list->m_capacity = capacity * 2;
                    for (int k = 0; k < list->m_count; k++, grown++) {
                        RGE_Combat_Object *object = (RGE_Combat_Object *)DAT_00de1160[grown->m_id];
                        if (object != NULL)
                            object->m_seenEntries[i] = grown;
                    }
                    count = list->m_count;
                }
                UnitManagerEntry *entry = &list->m_entries[count];
                entry->m_id = id;
                entry->m_player = (unsigned char)player;
                entry->m_x = (short)x;
                entry->m_y = (short)y;
                entry->m_size = (unsigned char)size;
                list->m_count++;
                *entries = entry;
            } else {
                UnitManagerEntry *entry = *entries;
                UnitManagerEntry *last = &list->m_entries[list->m_count] - 1;
                if (last != entry) {
                    *entry = *last;
                    RGE_Combat_Object *object = (RGE_Combat_Object *)DAT_00de1160[entry->m_id];
                    if (object != NULL)
                        object->m_seenEntries[i] = entry;
                }
                *entries = NULL;
                list->m_count--;
            }
        }
        changed >>= 1;
        now >>= 1;
        entries++;
    }
}

// 0x881a70
Result VisibleResourceLists::save(Stream *stream)
{
    RESULT_CHECK(stream->Write(&m_listCount, 4));
    for (int i = 0; i < m_listCount; i++) {
        RESULT_CHECK(stream->Write(&m_capacities[i], 4));
        RESULT_CHECK(stream->Write(&m_counts[i], 4));
    }
    for (int i = 0; i < m_listCount; i++) {
        if (m_counts[i] > 0)
            RESULT_CHECK(stream->Write(m_lists[i], m_counts[i] * sizeof(UnitManagerEntry)));
    }
    return Result();
}
