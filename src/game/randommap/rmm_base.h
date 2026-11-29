// rmm_base.h: a module of the random map's making (RGE_Random_Map_Module,
// by RTTI): what the map's random map maker and its parts (the lands, the
// elevation, the cliffs, the objects...) start from: the map and its sizes.
//
// Original path: game/randommap/rmm_base.cpp, the path the module's checks
// pass (0x5f0da0, 0x5f15b0). The header's name is assumed. Every name but the
// class's is ours. Partly reconstructed in rmm_base.cpp.

#pragma once

#include <stddef.h>

#include "engine/result.h"

class RGE_Map;
struct RGE_Tile;

// A module's record of a tile, 0x18 bytes: its place (set when the tables
// are made, 0x5f03d0), two numbers a search keeps with it, and its links in
// the list of tiles it is in. A list's head is a record of its own (on the
// stack), whose place is -1, -1 and whose next link is the first tile.
struct RMM_Tile_Info {
    int x;                      // +0x0
    int y;                      // +0x4
    float m_value;              // +0x8, what the list hands out with the place
    float m_key;                // +0xc, what a sorted list is kept in order of
    RMM_Tile_Info *m_next;      // +0x10
    RMM_Tile_Info *m_prev;      // +0x14, the previous tile or the list's head
};

class RGE_Random_Map_Module;
class String;

// A node of a module's list of the modules it runs (+0x8; 8 bytes): the
// module, deleted through its virtual destructor, and the next node.
struct RMM_Module_Node {
    RGE_Random_Map_Module *m_module;    // +0x0
    RMM_Module_Node *m_next;            // +0x4
};

// 0x38 bytes. Slot 0 is the deleting destructor (0x5eff00).
class RGE_Random_Map_Module {
public:
    // 0x5efd90: a module of a map (none: no sizes), of what `unk_0x4` is,
    // and, without that, made up at once when `make` is set (0x5f03d0).
    RGE_Random_Map_Module(RGE_Map *map, void *unk, bool make);
    // 0x5efe50: deletes the parts of its list, then lets its owner (or,
    // without one, 0x5f04d0) let it go, and forgets the map.
    virtual ~RGE_Random_Map_Module();
    // Slot 1, 0x5f0da0: makes the module's part of the map; the base's runs
    // the modules of its list, in the order of their priorities (the
    // lowest first; the list is sorted so), the first failure the result.
    // The sync log's channel 13 logs each module's name and the map after
    // it, channel 2 the random number then (drawn only for the log).
    virtual Result generate();
    // Slot 2: the module's name, for the log (0x5f1480).
    virtual String getName();

    // 0x4a58f0 (the linker's copy shared with other classes' getters of a
    // float at +0x24): the module's priority.
    float getPriority();
    // 0x5eff30: puts a module at the front of the list of those it runs;
    // false for none.
    bool addModule(RGE_Random_Map_Module *module);
    // 0x5f16d0: takes a module out of that list; false when it is not there.
    bool removeModule(RGE_Random_Map_Module *module);
    // 0x5f03d0: makes the tables of the tiles for the map's sizes: a byte
    // for each tile and the rows, a record for each tile (its place set) and
    // the rows.
    void makeTileTables();
    // 0x5f1770: hands out the tables of the tiles (to a module it runs).
    void getTileTables(unsigned char **tileFlags, unsigned char ***tileFlagRows, RMM_Tile_Info **tileInfo,
                       RMM_Tile_Info ***tileInfoRows);
    // 0x5f17b0: gives each module of the list the module's map.
    void setModulesMap();
    // 0x5f17e0: takes a map (none: no sizes), its rows and its sizes, and
    // gives it to the modules it runs.
    void setMap(RGE_Map *map);
    // 0x5eff70: takes a tile out of the list it is in and puts it at the
    // front of `list`.
    void pushTile(RMM_Tile_Info *list, RMM_Tile_Info *tile);
    // 0x5f0380: takes every tile out of its list (clears its links).
    void clearTileInfo();
    // 0x5f04b0: lets a list's tiles go (the first forgets the head).
    void detachTiles(RMM_Tile_Info *list);
    // 0x5f1440: makes a record an empty list's head.
    void initTileList(RMM_Tile_Info *list);
    // 0x5f14f0: takes the first tile off a list and hands out its place and
    // value; NULL for an empty list.
    RMM_Tile_Info *popTile(RMM_Tile_Info *list, int *x, int *y, float *value);
    // 0x5f1530: takes the tile (x, y) out of its list, gives it a value and
    // a key and puts it in `list` behind the tiles whose key is smaller.
    void insertTileSorted(RMM_Tile_Info *list, int x, int y, float value, float key);
    // 0x5f15b0: shuffles a list's tiles: twice, deals each to one of a
    // hundred lists at random (the game's random numbers), then gathers those
    // back in order.
    void shuffleTiles(RMM_Tile_Info *list);
    // 0x5f1730: takes a tile out of the list it is in.
    void removeTile(RMM_Tile_Info *tile);
    // 0x5f04d0: frees the tables of the tiles (a module without an owner).
    void freeTileTables();
    // 0x5f8880: takes the tiles of the square `radius` around (x, y) out of
    // their lists. A base module's method (the terrains' module calls it
    // too); its code lies among the objects' generator's
    // (game/randommap/rmm_obj.cpp), where it is written.
    void removeTilesAround(int x, int y, int radius);
    // 0x5effb0: marks the land tiles that border water as coast (their
    // terrain becomes 2): the shallows' last step.
    void markCoasts();
    // 0x5f0540: the cheapest way from (fromX, fromY) towards (*toX, *toY)
    // over the terrains' costs, searched with `open` as the list of the
    // tiles to visit; the tiles' bytes (m_tileFlagRows) keep the step that
    // reached each. Whether it got there; (*toX, *toY) is where it stopped.
    char searchPath(RMM_Tile_Info *open, int fromX, int fromY, int *toX, int *toY, float *costs);
    // 0x5f0d40: searchPath with a list of its own.
    char findPath(int fromX, int fromY, int *toX, int *toY, float *costs);

    RGE_Random_Map_Module *m_owner;     // +0x4, the module that runs it, if any
    RMM_Module_Node *m_modules;         // +0x8, the modules it runs; the destructor deletes them
    RGE_Map *m_map;         // +0xc
    RGE_Tile **m_tileRows;  // +0x10, the map's rows of tiles (getTileRows)
    int m_width;            // +0x14, the map's
    int m_height;           // +0x18
    int m_maxX;             // +0x1c, the width less 1
    int m_maxY;             // +0x20, the height less 1
    float m_priority;       // +0x24: 1.0 the lands, 1.5 the elevation, 1.75 the cliffs, 2.0 the
                            // terrains, 2.1 the shallows, 3.0 the objects
    // +0x28 to +0x34: a byte for each tile (the objects' generator sets them
    // all to 1) and its rows, and a record for each tile and its rows; a
    // module without an owner makes them (0x5f03d0), one with an owner
    // shares its owner's (0x5f1770).
    unsigned char *m_tileFlags;         // +0x28
    unsigned char **m_tileFlagRows;     // +0x2c
    RMM_Tile_Info *m_tileInfo;          // +0x30
    RMM_Tile_Info **m_tileInfoRows;     // +0x34
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_Random_Map_Module, m_map) == 0xc, "");
static_assert(offsetof(RGE_Random_Map_Module, m_tileFlags) == 0x28, "");
static_assert(sizeof(RMM_Tile_Info) == 0x18, "");
static_assert(sizeof(RGE_Random_Map_Module) == 0x38, "");
#endif
