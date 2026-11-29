// rmm_elev.h: the module of the random map's making that makes the elevation (the hills)
// (RGE_RMM_Elevation_Generator, by RTTI): what a script's commands for it set (RMM_Elevation_Info),
// copied from the script's controller when it makes the module.
//
// Original path: game/randommap/rmm_elev.cpp, the path its checks pass. The
// header's name is assumed. The class name is from RTTI (vtable 0x9cb23c); the
// settings' names are the labels the script's controller dumps them under
// (0x5fc6a1: "elevation_size=%d, elevation=%d, clumps=%d, spacing=%d,
// base_elevation=%d, base_terrain_type=%d", "hot_spots"); every other name is
// ours.

#pragma once

#include <stddef.h>

#include "engine/result.h"
#include "game/randommap/rmm_base.h"

class RGE_Map;
class String;

// One `create_elevation` of the script, 0x18 bytes: hills of `elevation`
// over about `elevation_size` tiles, in `clumps` clumps kept `spacing` tiles
// from the edge of the ground they rise on (that terrain and at least that
// elevation).
struct RMM_Elevation_Info_Line {
    int elevation_size;         // +0x0
    int elevation;              // +0x4
    int clumps;                 // +0x8
    int spacing;                // +0xc
    int base_elevation;         // +0x10, read as a byte
    int base_terrain_type;      // +0x14, read as a byte
};

// A place that raises the chance of hills around it, 0x10 bytes: within
// `radius` tiles, `fade` for each tile nearer than that.
struct RMM_Hot_Spot {
    int x;                      // +0x0
    int y;                      // +0x4
    int radius;                 // +0x8
    int fade;                   // +0xc
};

// What the script sets for the module, 0xf80 bytes.
struct RMM_Elevation_Info {
    RMM_Elevation_Info_Line elevation[99];  // +0x0
    int elevation_count;                    // +0x948
    RMM_Hot_Spot hot_spots[99];             // +0x94c
    int hot_spot_count;                     // +0xf7c
};

// 0xfb8 bytes. Slot 0 is the deleting destructor (0x5f40d0); the
// destructor is the compiler's.
class RGE_RMM_Elevation_Generator : public RGE_Random_Map_Module {
public:
    // 0x5f4050: the module of a map, run by `owner`, with its settings.
    RGE_RMM_Elevation_Generator(RGE_Map *map, RGE_Random_Map_Module *owner, const RMM_Elevation_Info *info);
    // The destructor is the compiler's, left undeclared (lever ec): an
    // empty declared one stores the vtable, which the executable's does not.
    // Slot 1, 0x5f49a0: the hills: the hot spots' weights, then each line's
    // hills, the map's tiles made again after each (and once with none).
    Result generate() override;
    String getName() override;      // slot 2, 0x5f4c70

    // 0x5f4130: raises one line's hills (the line by value). The clumps
    // (at most 999) start on tiles of the ground in a random order,
    // `spacing` from its edge and not too near each other; then each grows
    // over the neighbours of that ground in the order of their keys (random,
    // lower near other hills), a tile given up when a draw falls under its
    // hot-spot weight, until the line's size is reached or nothing can grow.
    void raiseHills(RMM_Elevation_Info_Line line);
    // 0x5f4720: 0 when a tile of the square of `radius` around (x, y) is not
    // of that ground (or the terrain is 0xff, none); else how many tiles of
    // the 5 by 5 square around it already have `elevation`.
    unsigned char countElevationAround(char elevation, int x, int y, int radius, unsigned char terrain,
                             unsigned char baseElevation);
    // 0x5f48b0: whether every tile of the square of `radius` around (x, y) is
    // of that ground.
    bool isGroundAround(int x, int y, unsigned char terrain, unsigned char baseElevation,
                        unsigned char radius);
    // 0x5f4970: a hill tile's key for the next tiles, from the count of its
    // neighbours at that elevation: 250 less 15 for each. The place is not
    // read.
    float getGrowthKey(int neighbours, int x, int y);
    // 0x5f4ab0: each tile's weight from the hot spots (the module's byte
    // for the tile): for each spot nearer than its radius, the fade times
    // how much nearer; at most 101.
    void makeHotSpotWeights();
    // 0x5f4bd0: puts each tile of that ground whose weight is 0 in a list,
    // then shuffles it.
    void listGround(RMM_Tile_Info *list, unsigned char terrain, unsigned char baseElevation);
    // 0x5f4ce0: takes the tiles of the square of `radius` around (x, y) out
    // of their lists.
    void removeTilesAround(int x, int y, int radius);

    RMM_Elevation_Info m_info;      // +0x38
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RMM_Elevation_Info_Line) == 0x18, "");
static_assert(sizeof(RMM_Hot_Spot) == 0x10, "");
static_assert(offsetof(RMM_Elevation_Info, elevation_count) == 0x948, "");
static_assert(offsetof(RMM_Elevation_Info, hot_spot_count) == 0xf7c, "");
static_assert(sizeof(RMM_Elevation_Info) == 0xf80, "");
static_assert(offsetof(RGE_RMM_Elevation_Generator, m_info) == 0x38, "");
static_assert(sizeof(RGE_RMM_Elevation_Generator) == 0xfb8, "");
#endif
