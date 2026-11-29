// zonemap.h: the zones of the map's tiles (RGE_Zone_Map, by RTTI of
// std::_Ref_count_obj<RGE_Zone_Map>): for one terrain restriction, a number
// for each tile, the same for the tiles a unit of that restriction can walk
// between; and the map's list of them (+0x5ae8), one for each restriction
// asked for.
//
// Original path: not known; zonemap.cpp is provisional. The code lies at
// 0x888aa0 to 0x88a5f0, between the main view's (vw_main.cpp) and the
// animated objects' (ani_obj.cpp). Every name but RGE_Zone_Map is ours.
// Reconstructed in zonemap.cpp: the zone map's constructor, its making of the
// zones (each filled from a tile through a queue) and of which zones touch,
// a tile's zone and its setter, whether a map is for a restriction, and the
// list's constructor and lookup, and whether a zone lies within a range of
// a tile, its save and its load. make_shared's 0x888aa0 is the standard
// library's.

#pragma once

#include <stddef.h>

#include <memory>
#include <vector>

#include "game/baseworld.h"

class RGE_Map;

// A pool of fixed-size elements kept in blocks (class name not known; 0x1c
// bytes, a class /sdl zeroes). The zone map makes one while it makes its
// zones: 12-byte elements, 0x201 to a block. Its code lies among the
// standard library's instances at the start of TOSServices' file (0x82a990
// on); only what the zone map reaches is declared, its setup written in
// zonemap.cpp.
class FixedSizeAllocator {
public:
    // One block (8 bytes): its elements and the next block. Its destructor
    // lets the following blocks go too (0x82a990 is the scalar deleting
    // destructor, which the compiler writes).
    struct Block {
        Block() : m_elements(NULL), m_next(NULL) {}
        ~Block()
        {
            delete[] m_elements;
            delete m_next;
        }
        // 0x82ab20: room for a block's elements (four times what they take,
        // as the executable has it); always true.
        bool allocate(unsigned int elementSize, unsigned int count);
        // 0x82ab90: a block put at the end of the chain.
        void append(Block *block);

        int *m_elements;            // +0x0
        Block *m_next;              // +0x4
    };

    FixedSizeAllocator()
        : m_firstBlock(NULL), m_elementSize(0), m_blockLength(0), m_freeCount(0), m_freeCapacity(0), m_free(NULL),
          m_ready(false)
    {
    }
    ~FixedSizeAllocator()
    {
        delete[] m_free;
        delete m_firstBlock;
    }
    // 0x82a9d0: an element, a free one or one of a new block (zeroed when
    // the pool was set up so).
    void *allocate();
    // 0x82ab50: the size of an element and of a block; always true.
    bool setup(int elementSize, int blockLength, bool ready);
    // 0x82ab70: an element given back, onto the list of free ones.
    void release(void *element);

    Block *m_firstBlock;            // +0x0
    unsigned int m_elementSize;     // +0x4
    unsigned int m_blockLength;     // +0x8
    unsigned int m_freeCount;       // +0xc
    unsigned int m_freeCapacity;    // +0x10
    void **m_free;                  // +0x14, the free elements
    bool m_ready;                   // +0x18
};

// A tile waiting in a zone's filling (12 bytes, the pool's elements).
struct ZoneMapTile {
    int m_x;                        // +0x0
    int m_y;                        // +0x4
    ZoneMapTile *m_next;            // +0x8
};

// 0x830 bytes (make_shared allocates 0x83c with its count).
class RGE_Zone_Map {
public:
    // 0x888b60: the zones of a map for a restriction (a copy of it), all 0
    // until they are made.
    RGE_Zone_Map(RGE_Map *map, const std::vector<TerrainAccessibility> &restriction);
    // 0x888d90: a zone map read from a stream (a saved game's), its failure
    // in `result`.
    RGE_Zone_Map(Result *result, Stream *stream, RGE_Map *map);
    // 0x88a6f0: its part of a saved game.
    Result save(Stream *outfile);
    // 0x889a00: lets go of its tables (the shared pointer's _Destroy,
    // 0x889ac0, calls it).
    ~RGE_Zone_Map();
    // 0x88a420: the zone of a tile.
    short getZone(int x, int y);
    // 0x88ae80: whether a tile of the zone of a tile lies within a range of
    // another tile (that tile into `found` when given).
    int zoneReaches(int fromX, int fromY, int toX, int toY, float range, int *found);
    // 0x88ad70: whether a tile of a zone lies within a range (a distance, in
    // a square clipped to the map) of a tile: the first found, by columns,
    // into `found` when given.
    int zoneWithin(unsigned short zone, int x, int y, float range, int *found);
    // 0x88a310: the tile nearest a tile, within a radius (a square, clipped
    // to the map), whose terrain (its map's terrainAt, not its zone) is one
    // of two; into the point (x, y), the first of the nearest. 0 for none.
    int findTerrainNear(int x, int y, int *point, unsigned int terrain, unsigned int otherTerrain, int radius);
    // 0x88a440: whether the map is for a restriction: the restriction has
    // at least its terrains, and each of them is passable (above 0) in both
    // or in neither.
    bool matches(const std::vector<TerrainAccessibility> &restriction);
    // 0x889f40: makes the zones again: every tile's zone is made 0x200 (none)
    // and each tile still without one starts a zone of its own, numbered
    // from 0 (0 again past 0x1ff, and the count is then 0x200).
    void makeZones();
    // 0x889ad0: which zones touch (a tile of one among the eight around a
    // tile of the other, or the same zone), and for two that do not, a zone
    // that touches both.
    void makeAdjacency();
    inline void markAdjacent(unsigned short zone, int x, int y);
    // 0x88a0a0: fills a zone from a tile over the tiles still without one
    // that are passable as it is (or not, as it is not), then counts its
    // tiles.
    void fill(int x, int y, bool passable, unsigned short zone);
    // 0x88a670: the number of a zone's tiles, counted once.
    int getTileCount(unsigned short zone);
    // 0x88a5f0: the first zone that touches both of two, kept as their
    // bridge (none kept when no zone does).
    void findBridge(unsigned short a, unsigned short b);
    // 0x88ad50: sets a tile's zone.
    void setZone(int x, int y, unsigned short zone);
    // 0x88b030: whether two zones touch.
    bool isAdjacent(unsigned short a, unsigned short b);
    // 0x88afa0: the first waiting tile taken off the queue; false when none
    // waits.
    bool popTile(ZoneMapTile **head, ZoneMapTile **tail, int *x, int *y);
    // 0x88aff0: a tile put at the end of the queue.
    void pushTile(ZoneMapTile **head, ZoneMapTile **tail, int x, int y);

    int m_tileCounts[0x200];                            // +0x0, each zone's, 0 until counted
    int unk_0x800[2];                                   // +0x800
    short *m_zones;                                     // +0x808, a zone for each tile
    short **m_zoneRows;                                 // +0x80c, the rows of m_zones
    std::vector<TerrainAccessibility> m_restriction;    // +0x810
    RGE_Map *m_map;                                     // +0x81c
    int m_zoneCount;                                    // +0x820
    bool *m_adjacent;                                   // +0x824, a zone by a zone
    unsigned short *m_bridges;                          // +0x828, a zone by a zone
    FixedSizeAllocator *m_queue;                               // +0x82c, only while the constructor makes the zones
};

// The map's zone maps (0x10 bytes; class not known), made by the map
// (0x889710); 0x835190 is its deleting destructor.
class RGE_Zone_Map_List {
public:
    RGE_Zone_Map_List(RGE_Map *map);          // 0x889710
    // 0x889780: the zone maps read from a stream (a saved game's map): their
    // count, then each, until one fails; the failure goes to `result`.
    RGE_Zone_Map_List(Result *result, Stream *stream, RGE_Map *map);
    // Its destructor is the compiler's (implicit): the map calls its
    // deleting destructor (0x835190), whose code it is, with the list's
    // shared pointers let go of.
    // 0x88a4b0: the zone map for a restriction, made and kept when there is
    // none yet; with `refresh` an existing one makes its zones again. Its
    // index in the list goes to `index` (the list's size for a new one).
    RGE_Zone_Map *getZoneMap(const std::vector<TerrainAccessibility> &restriction, bool refresh,
                             unsigned int *index);
    // 0x88ab00: the zone maps' part of a saved game (the map's save).
    Result save(Stream *outfile);

    std::vector<std::shared_ptr<RGE_Zone_Map>> m_zoneMaps;     // +0x0
    RGE_Map *m_map;                                             // +0xc
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_Zone_Map, m_zoneRows) == 0x80c, "");
static_assert(offsetof(RGE_Zone_Map, m_restriction) == 0x810, "");
static_assert(offsetof(RGE_Zone_Map, m_map) == 0x81c, "");
static_assert(offsetof(RGE_Zone_Map, m_zoneCount) == 0x820, "");
static_assert(offsetof(RGE_Zone_Map, m_adjacent) == 0x824, "");
static_assert(offsetof(RGE_Zone_Map, m_queue) == 0x82c, "");
static_assert(sizeof(RGE_Zone_Map) == 0x830, "");
static_assert(sizeof(FixedSizeAllocator) == 0x1c, "");
static_assert(sizeof(FixedSizeAllocator::Block) == 0x8, "");
static_assert(sizeof(RGE_Zone_Map_List) == 0x10, "");
#endif
