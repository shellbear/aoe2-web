// rmm_clif.h: the module of the random map's making that makes the cliffs
// (RGE_RMM_Cliffs_Generator, by RTTI): what a script's commands for it set
// (RMM_Cliffs_Info), copied from the script's controller when it makes the
// module.
//
// The module works on cells of 3 by 3 tiles: a cell can carry a cliff when
// its nine tiles are of one elevation and none is water, shallows or ice; a
// cliff is a walk from cell to cell, turning at random, and each of its steps
// is drawn on the map between the cells' middle tiles.
//
// Original path: game/randommap/rmm_clif.cpp, the path its checks pass. The
// header's name is assumed. The class name is from RTTI (vtable 0x9caf34); the
// settings' names are the script controller's dump labels (cliff_info:);
// every other name is ours.

#pragma once

#include <stddef.h>

#include "engine/result.h"
#include "game/randommap/rmm_base.h"

class RGE_Map;
class String;

// A place the cliffs keep away from: a player's land, its middle and how far
// (the script controller gives each player's land a radius of 15). 0xc
// bytes.
struct RMM_Cliffs_Land {
    int x;                      // +0x0
    int y;                      // +0x4
    int radius;                 // +0x8
};

// What the script sets for the module, 0x4c4 bytes. The script
// controller's slot 13 gives the first seven their defaults (3, 9, 5, 9, 36,
// 2, 2); its reading of the script fills the lands. The dump's labels name
// the first seven min_number_of_cliffs, max_number_of_cliffs, min_cliff_size,
// max_cliff_size, curliness, cliff_terrain_spacing and
// cliff_to_cliff_spacing; the members keep the names the controller already
// uses.
struct RMM_Cliffs_Info {
    int min_number_of_cliffs;   // +0x0
    int max_number_of_cliffs;   // +0x4
    int min_length_of_cliff;    // +0x8, min_cliff_size
    int max_length_of_cliff;    // +0xc, max_cliff_size
    int cliff_curliness;        // +0x10, curliness: the percent of steps that turn
    int min_terrain_distance;   // +0x14, cliff_terrain_spacing, in cells
    int min_distance_cliffs;    // +0x18, cliff_to_cliff_spacing, in cells
    RMM_Cliffs_Land lands[99];  // +0x1c
    int land_count;             // +0x4c0
};

// 0x514 bytes. Slot 0 is the deleting destructor (0x5f18c0); the
// destructor is the compiler's.
class RGE_RMM_Cliffs_Generator : public RGE_Random_Map_Module {
public:
    // 0x5f1840: the module of a map, run by `owner`, with its settings.
    RGE_RMM_Cliffs_Generator(RGE_Map *map, RGE_Random_Map_Module *owner, RMM_Cliffs_Info info);
    // The destructor is the compiler's, left undeclared (lever ec): an
    // empty declared one stores the vtable, which the executable's does not.
    // Slot 1, 0x5f1a00: finds the cells a cliff can start in, then makes
    // between the settings' least and most cliffs (the game's random numbers).
    Result generate() override;
    String getName() override;      // slot 2, 0x5f1ec0

    // 0x5f1920: a step from the cell (*x, *y) in a direction (0 up, 1
    // right, 2 down, 3 left), when the cell there is still free and of the
    // cliff's elevation (`cell`); moves (*x, *y) there.
    bool stepCell(int direction, int *x, int *y, unsigned int cell);
    // 0x5f1ae0: one cliff: its length at random, a free cell to start in,
    // then a walk that turns at random (the curliness), drawn on the map.
    void makeCliff();
    // 0x5f1df0: the cells within `radius` cells of (x, y) can no longer
    // carry a cliff.
    void clearCellsAround(int x, int y, int radius);
    // 0x5f1f30: marks each cell that can carry a cliff with its elevation
    // plus 1 and lists it, keeps the cells away from water and the players'
    // lands, drops the cells with no free neighbour, and shuffles the list.
    void findCells();

    RMM_Cliffs_Info m_info;      // +0x38
    RMM_Tile_Info m_cells;      // +0x4fc, the head of the list of the cells a cliff can start in
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RMM_Cliffs_Info, land_count) == 0x4c0, "");
static_assert(sizeof(RMM_Cliffs_Info) == 0x4c4, "");
static_assert(offsetof(RGE_RMM_Cliffs_Generator, m_cells) == 0x4fc, "");
static_assert(offsetof(RGE_RMM_Cliffs_Generator, m_info) == 0x38, "");
static_assert(sizeof(RGE_RMM_Cliffs_Generator) == 0x514, "");
#endif
