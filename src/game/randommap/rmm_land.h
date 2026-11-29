// rmm_land.h: the module of the random map's making that makes the lands (the players' and the others', and the terrain they are of)
// (RGE_RMM_Land_Generator, by RTTI): what a script's commands for it set (RMM_Land_Info),
// copied from the script's controller when it makes the module.
//
// Original path: game/randommap/rmm_land.cpp, the path its checks pass. The
// header's name is assumed. The class name is from RTTI (vtable 0x9cb2fc); the
// settings' names are the labels the script's controller dumps them under
// (0x5fdd59: "base_elevation=%d, land_size=%d, terrain_type=%d, x=%d, y=%d,
// base_size=%d, area=%d, zone=%d, clumpiness_factor=%d,
// wall_avoidance_line={%d,%d,%d,%d}, wall_fade=%d"); every other name is ours.
// 0x5f5c30 in the file is an instance of std::copy over ints, from the
// template.

#pragma once

#include <stddef.h>

#include "engine/result.h"
#include "game/randommap/rmm_base.h"

class RGE_Map;
class String;

// One `create_land` (or a player's land) of the script, 0x34 bytes: a land
// of `terrain_type` and `base_elevation` that starts as the square of
// `base_size` around (x, y) and grows to about `land_size` tiles, kept
// `area` tiles from the other lands, marked `zone` in the module's bytes.
// Near the wall avoidance line (a rectangle) it is less likely to grow, by
// `wall_fade` for each tile of nearness.
struct RMM_Land_Info_Line {
    int land_size;                      // +0x0
    int terrain_type;                   // +0x4, read as a byte
    int x;                              // +0x8
    int y;                              // +0xc
    int base_size;                      // +0x10
    int area;                           // +0x14
    unsigned char zone;                 // +0x18
    int clumpiness_factor;              // +0x1c
    int wall_avoidance_line[4];         // +0x20, the left, top, right and bottom
    unsigned char wall_fade;            // +0x30
    unsigned char base_elevation;       // +0x31
};

// What the script sets for the module, 0x1438 bytes.
struct RMM_Land_Info {
    RMM_Land_Info_Line land[99];        // +0x0
    int land_count;                     // +0x141c
    unsigned char base_terrain;         // +0x1420, the map's before the lands grow
    int wall_avoidance_line[4];         // +0x1424
    unsigned char wall_fade;            // +0x1434
    unsigned char base_elevation;       // +0x1435
};

// 0x1470 bytes. Slot 0 is the deleting destructor (0x5f4e00); the
// destructor is the compiler's.
class RGE_RMM_Land_Generator : public RGE_Random_Map_Module {
public:
    // 0x5f4d60: the module of a map, run by `owner`, with its settings.
    RGE_RMM_Land_Generator(RGE_Map *map, RGE_Random_Map_Module *owner, const RMM_Land_Info *info);
    // The destructor is the compiler's, left undeclared (lever ec): an
    // empty declared one stores the vtable, which the executable's does not.
    // Slot 1, 0x5f5ab0: the lands: the map all of the base terrain, every
    // tile not yet a land's (0xfe), the lands grown, then the map's 0x838570
    // over the whole map with the base terrain.
    Result generate() override;
    String getName() override;      // slot 2, 0x5f5bc0

    // 0x5f4e60: grows the lands. Each starts as its square (of its terrain,
    // its elevation, its zone), its edge's tiles in its list; then, turn by
    // turn, each takes its list's first tile while it is smaller than its
    // size: a tile near the wall avoidance line is given up (0xff) when a
    // draw falls under its chance, else, when it is free and far enough from
    // the other lands, it becomes the land's and its free neighbours go in
    // the list, behind a key of a draw less its clumpiness. At the end the
    // tiles left in the lists take the land's elevation, and its terrain
    // when the land is on both sides of them.
    void growLands();
    // 0x5f57c0: the chance (a percentage, at most 101) that land `land` gives
    // up the tile (x, y): its wall fade times how near the tile is to the
    // wall avoidance line.
    unsigned char getWallChance(int x, int y, int land);
    // 0x5f58c0: 0 when the tile is not free or another land is within the
    // land's area; else how many of the land's own tiles are within 2 (and
    // the map's edges near it, counted as such). `unused` is not read.
    char countOwnTilesAround(char unused, unsigned char land, int x, int y);

    RMM_Land_Info m_info;      // +0x38
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RMM_Land_Info_Line, zone) == 0x18, "");
static_assert(offsetof(RMM_Land_Info_Line, wall_fade) == 0x30, "");
static_assert(sizeof(RMM_Land_Info_Line) == 0x34, "");
static_assert(offsetof(RMM_Land_Info, land_count) == 0x141c, "");
static_assert(offsetof(RMM_Land_Info, wall_fade) == 0x1434, "");
static_assert(sizeof(RMM_Land_Info) == 0x1438, "");
static_assert(offsetof(RGE_RMM_Land_Generator, m_info) == 0x38, "");
static_assert(sizeof(RGE_RMM_Land_Generator) == 0x1470, "");
#endif
