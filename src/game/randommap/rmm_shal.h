// rmm_shal.h: the module of the random map's making that makes the shallows
// (the connections across water) (RGE_RMM_Shallows_Generator, by RTTI): what
// a script's commands for it set (RMM_Shallows_Info), copied from the
// script's controller when it makes the module.
//
// A connection joins each pair of its places with the cheapest way across
// the map (the terrains' costs); every tile of the way becomes a square of
// random size around it, and the square's tiles take the connection's
// replacement for their terrain.
//
// Original path: game/randommap/rmm_shal.cpp, the path its checks pass. The
// header's name is assumed. The class name is from RTTI (vtable 0x9cc194); the
// settings' names are the script controller's dump labels (shallows_info:);
// every other name is ours.

#pragma once

#include <stddef.h>

#include "engine/result.h"
#include "game/randommap/rmm_base.h"

class RGE_Map;
class String;

// A place a connection joins (the dump's "shallows: [%02d]: x=%d, y=%d").
struct RMM_Connection_Place {
    int x;                      // +0x0
    int y;                      // +0x4
};

// One connection of the script (a `create_connect_*`), 0x94c bytes: the
// places it joins, and for each of the 99 terrains how it is crossed (the
// script's controller sets them: 0x5fbed0).
struct RMM_Connection_Info_Line {
    RMM_Connection_Place shallows[99];  // +0x0
    int shallows_count;         // +0x318
    int terrain_size[99];       // +0x31c, terrain_size's first number, 1
    int terrain_variance[99];   // +0x4a8, its second
    int replace_terrain[99];    // +0x634, what a terrain is replaced with, -1 for none
    float terrain_cost[99];     // +0x7c0, 1.0
};

// What the script sets for the module (the connections between the lands;
// the module is RGE_RMM_Shallows_Generator by RTTI), 0x39868 bytes.
struct RMM_Shallows_Info {
    RMM_Connection_Info_Line connection[99];    // +0x0
    int connection_count;                       // +0x39864
};

// 0x398a0 bytes. Slot 0 is the deleting destructor (0x5ffed0); the
// destructor is the compiler's.
class RGE_RMM_Shallows_Generator : public RGE_Random_Map_Module {
public:
    // 0x5ffe50: the module of a map, run by `owner`, with its settings.
    RGE_RMM_Shallows_Generator(RGE_Map *map, RGE_Random_Map_Module *owner, const RMM_Shallows_Info *info);
    // The destructor is the compiler's, left undeclared (lever ec): an
    // empty declared one stores the vtable, which the executable's does not.
    // Slot 1, 0x5fff30: each connection joins each pair of its places;
    // then the map is remade and the coasts marked (0x5effb0).
    Result generate() override;
    String getName() override;      // slot 2, 0x6003c0

    // 0x600040: joins two places of a connection (the game's random
    // numbers size the squares along the way).
    void connect(int connection, int from, int to);

    RMM_Shallows_Info m_info;      // +0x38
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RMM_Connection_Info_Line, terrain_size) == 0x31c, "");
static_assert(sizeof(RMM_Connection_Info_Line) == 0x94c, "");
static_assert(sizeof(RMM_Shallows_Info) == 0x39868, "");
static_assert(offsetof(RGE_RMM_Shallows_Generator, m_info) == 0x38, "");
static_assert(sizeof(RGE_RMM_Shallows_Generator) == 0x398a0, "");
#endif
