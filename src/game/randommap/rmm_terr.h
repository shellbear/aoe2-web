// rmm_terr.h: the module of the random map's making that lays the terrains
// (RGE_RMM_Terrain_Generator, by RTTI): what a script's commands for it set
// (RMM_Terrain_Info), copied from the script's controller when it makes the
// module.
//
// Each `create_terrain` starts its clumps on random tiles of its base
// terrain, then grows them a tile at a time, the tiles next to more of the
// terrain first (the clumpiness), until it covers its size; the hot spots
// (the players' starting places) weigh against it near them.
//
// Original path: game/randommap/rmm_terr.cpp, the path its checks pass. The
// header's name is assumed. The class name is from RTTI (vtable 0x9cc400); the
// settings' names are the script controller's dump labels (terrain_info:);
// every other name is ours.

#pragma once

#include <stddef.h>

#include "engine/result.h"
#include "game/randommap/rmm_base.h"

class RGE_Map;
class RGE_Zone_Map;
class String;

// One `create_terrain` of the script, 0x2c bytes (the names are the labels
// the script's controller dumps them under, 0x5fc410): `terrain_type` laid
// over about `terrain_size` tiles (a percent of the land when negative), in
// `clumps` clumps kept `spacing` tiles from other terrains, on
// `base_terrain_type`, between the heights.
struct RMM_Terrain_Info_Line {
    int terrain_size;           // +0x0, the map's width until set
    int terrain_generated;      // +0x4
    int terrain_type;           // +0x8
    int clumps;                 // +0xc, 1
    int spacing;                // +0x10
    int base_terrain_type;      // +0x14
    int clumpiness_factor;      // +0x18, 20
    int avoid_hot_spots;        // +0x1c, set_avoid_player_start_areas
    int min_height;             // +0x20
    int max_height;             // +0x24, 255
    int flat_only;              // +0x28
};

// A place a terrain stays away from, 0x10 bytes ("x=%d, y=%d, radius=%d,
// fade=%d" in the dump).
struct RMM_Terrain_Hot_Spot {
    int x;                      // +0x0
    int y;                      // +0x4
    int radius;                 // +0x8
    int fade;                   // +0xc
};

// What the script sets for the module, 0x173c bytes.
struct RMM_Terrain_Info {
    RMM_Terrain_Info_Line terrain[99];      // +0x0
    int terrain_count;                      // +0x1104
    RMM_Terrain_Hot_Spot hot_spots[99];     // +0x1108
    int hot_spot_count;                     // +0x1738
};

// 0x1778 bytes. Slot 0 is the deleting destructor (0x601870); the
// destructor is the compiler's.
class RGE_RMM_Terrain_Generator : public RGE_Random_Map_Module {
public:
    // 0x6017f0: the module of a map, run by `owner`, with its settings.
    RGE_RMM_Terrain_Generator(RGE_Map *map, RGE_Random_Map_Module *owner, const RMM_Terrain_Info *info);
    // The destructor is the compiler's, left undeclared (lever ec): an
    // empty declared one stores the vtable, which the executable's does not.
    // Slot 1, 0x602570: the hot spots' weights, the zones of the land (all
    // terrains passable), each terrain line laid in turn; then terrain 16
    // becomes 0, the map is remade and the coasts marked.
    Result generate() override;
    String getName() override;      // slot 2, 0x6029f0

    // 0x601910: lays one terrain line (the game's random numbers).
    void placeTerrain(RMM_Terrain_Info_Line line);
    // 0x602380: whether the line's terrain may go on (x, y): its height is
    // the line's, no tile within `spacing` is of another terrain than the
    // line's two (nor sloped, for flat_only); then 1 plus the tiles of the
    // terrain within 2, or 0.
    char canPlace(int x, int y, RMM_Terrain_Info_Line line);
    // 0x602540: a grown tile's key: 250 less `count` times the clumpiness.
    float getGrowthKey(int count, int x, int y, int clumpiness);
    // 0x6027d0: each tile's byte (m_tileFlagRows): the hot spots' weight
    // on it, at most 101.
    void makeHotSpotWeights();
    // 0x6028f0: puts every tile in `list`, in order, then moves an eighth of
    // the map's count of them, picked at random, to its front. The terrain
    // is not used.
    void listTiles(RMM_Tile_Info *list, int terrain);

    RMM_Terrain_Info m_info;      // +0x38
    RGE_Zone_Map *m_zoneMap;      // +0x1774, the land's zones (generate)
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RMM_Terrain_Info_Line) == 0x2c, "");
static_assert(offsetof(RMM_Terrain_Info, hot_spot_count) == 0x1738, "");
static_assert(sizeof(RMM_Terrain_Info) == 0x173c, "");
static_assert(offsetof(RGE_RMM_Terrain_Generator, m_zoneMap) == 0x1774, "");
static_assert(offsetof(RGE_RMM_Terrain_Generator, m_info) == 0x38, "");
static_assert(sizeof(RGE_RMM_Terrain_Generator) == 0x1778, "");
#endif
