// obstructionmanager.h: RGE_Obstruction_Manager, which keeps what stands in
// the way on the map for the pathing (the map creates the one there is).
//
// Original path: not known; obstructionmanager.h, among the files directly
// under the source tree where the class's code lies (obstructionmanager.cpp),
// is provisional. The class name is the one its command-line category takes.
// Partly reconstructed (obstructionmanager.cpp).

#pragma once

#include <stddef.h>

#include "mshortpather.h"

class BaseWorld;
class CommandLine;
class RGE_Obstruction_Manager;

// What the manager keeps of an obstruction (0x40 bytes; class name not
// known), taken from its pool (ObstructionPool): an object's (its +0x5c)
// with its shape, in the list of an entry of the tree of areas.
struct ObstructionRecord {
    int m_shape;                        // +0x0, 3 a rectangle (type 2), 2 a square (3) or a circle (5)
    unsigned char m_type;               // +0x4, the master's obstruction type
    unsigned char unk_0x5;              // +0x5, 0 when made
    unsigned char m_flags;              // +0x6, 1 when made
    unsigned char unk_0x7;              // +0x7, 0xed for one the manager's +0x20 counts
    class RGE_Static_Object *m_object;  // +0x8
    ObstructionRecord *m_next;    // +0xc, in the pool's free list and the manager's +0x274
    int m_node;                         // +0x10, its entry of the tree of areas, -1 for none
    int m_nodeIndex;                    // +0x14, its place in the entry's list
    // +0x18, the object's number (for the record of +0x274's list, a tile:
    // x in the low 12 bits, y in the next 12)
    unsigned int m_id;
    // +0x1c: the indexes into m_bounds of its rectangle's left, top, right
    // and bottom (0x03020100 for types 2 and 3, 0x07060504 for 5)
    union {
        unsigned int unk_0x1c;
        unsigned char m_side[4];
    };
    // +0x20: the rectangle (left, top, right, bottom); for a circle, its
    // centre, its radius and the radius squared first, then the rectangle
    float m_bounds[8];
};

// The records' pool (0x28 bytes; class name not known): blocks of records
// added as they run out, handed out in order, and the ones given back kept
// in a list and handed out first.
class ObstructionPool {
public:
    // 0x83f8a0: room for 8 blocks, then a first block of `size` records;
    // later blocks hold `growBy`.
    ObstructionPool(int size, int growBy);
    // 0x83f950: the blocks and their arrays let go of.
    ~ObstructionPool();
    // 0x842740: a record given back.
    void release(ObstructionRecord *record);
    // 0x842760: a record handed out (a block of `growBy` added first when
    // none is left).
    ObstructionRecord *take();
    // 0x842b80: a block of `size` records added.
    void addBlock(int size);
    // 0x8434b0: room for `capacity` blocks, the ones there are kept.
    void reserveBlocks(int capacity);

    ObstructionRecord **m_blocks; // +0x0
    int *m_blockSizes;                  // +0x4
    int m_blockCount;                   // +0x8
    int m_blockCapacity;                // +0xc
    ObstructionRecord *m_free;    // +0x10, linked by m_next
    int m_block;                        // +0x14, the block handed out from, -1 when all are
    int m_index;                        // +0x18, the next record of it
    int m_total;                        // +0x1c
    int m_available;                    // +0x20
    int m_growBy;                       // +0x24
};

// A crossing of a line with an obstruction's edge, which the search for
// obstructions on a line keeps when asked to (+0x258, 0x10 bytes; class name
// not known): the record, its object's number and the place.
struct ObstructionCrossing {
    ObstructionRecord *m_record;  // +0x0
    unsigned int m_id;                  // +0x4
    float m_x;                          // +0x8
    float m_y;                          // +0xc
};

// A line the manager keeps for the debug drawing (16 bytes; class not
// known): its ends in the map's pixels (addDebugLine, 0x83f9a0; the view
// draws them, 0x87e9b0). The 16 entries at +0x244 are of the same size; the
// executable only makes, clears and frees them.
struct ObstructionDebugLine {
    int m_x1;
    int m_y1;
    int m_x2;
    int m_y2;
};
// An entry of the tree of areas at +0x8c (0xc bytes; not known): the
// records of the obstructions in its area, an array that grows by 16.
struct ObstructionNode {
    ObstructionRecord **m_records;    // +0x0
    int m_count;                            // +0x4
    int m_capacity;                         // +0x8
};
// A level of the tree of areas (0x14 bytes): its number, a number that
// falls with the level, the size of its areas in tiles, and its first entry
// (index and address); an unused level holds -1, -1, 0, -1 and none.
struct ObstructionLevel {
    int m_level;                        // +0x0
    int m_shift;                        // +0x4
    int m_areaSize;                     // +0x8
    int m_firstNode;                    // +0xc
    ObstructionNode *m_nodes;     // +0x10
};

// 0x290 bytes (the size the map allocates). The map (map.cpp) makes the one
// there is and keeps it at 0xddeecc too.
class RGE_Obstruction_Manager {
public:
    // 0x83f860: nothing made yet (reset); +0x27c at -2.
    RGE_Obstruction_Manager();
    // 0x83f910: everything let go of (shutdown).
    ~RGE_Obstruction_Manager();
    // 0x83fab0: the tiles of a rectangle (clamped to the map) marked as in
    // the way (0x4000), with the obstruction's class (0x8000 more for 5)
    // and its player's index above their low byte, and the change told.
    // Returns true.
    bool markTiles(int left, int top, int right, int bottom, unsigned int obstructionClass, int player,
                   class RGE_Static_Object *object);
    // 0x8427e0: set up for a world's map: a word for each tile, the records'
    // pool (a quarter of the tiles), the tree of areas (levels of areas
    // from the smallest power of two from 0x1000 down that is not below
    // twice the longer side, halved down to 8 tiles), its entries, the
    // pathfinder and four records. Returns true.
    bool setUp(BaseWorld *world);
    // 0x842bf0: the low byte of each tile's word set to the kind of its
    // terrain's ground (1 water, 2 shallows or beach, 4 ice, 0 else; the
    // world's new game's last call). Returns true.
    bool setGroundKinds();
    // 0x841d10: the four records given back, and everything set up let go
    // of; the blocks at +0x24 and +0x44 too. Returns true.
    bool shutdown();
    // The group's update calls them while its debug drawing (0xafba20) is
    // on: 0x841cf0, a kind's count of debug records (+0x64) cleared;
    // 0x83fa00, a line from one place to another (map coordinates) added in
    // a colour to a kind's: both ends put on the screen by the map
    // (groundToScreen), then addDebugLine (0x83f9a0: the line and its colour
    // kept in the kind's arrays at +0x24 and +0x44 while it has fewer than
    // 0x3ff).
    void clearDebugLines(int kind);
    void addDebugLine(int x1, int y1, int x2, int y2, int color, int kind);
    void addMapDebugLine(float x1, float y1, float x2, float y2, unsigned char color, int kind);
    // 0x841e40: the records of an object's list (its +0x60, linked by
    // m_next) given back, and the list emptied (an object's destructor).
    // Returns true.
    bool releaseObjectList(class RGE_Static_Object *object);
    // 0x841e80: a record taken out of its entry of the tree of areas (the
    // last of the entry's records takes its place) and given back to the
    // pool; one marked 0xed at +0x7 is counted off +0x20. Nothing for NULL.
    void releaseRecord(ObstructionRecord *record);
    // 0x841ef0: the outline of a record drawn into the view's records
    // (g_shapeRenderer, layer 11 less `raise`, in row `row`, with the
    // colour and the object's number): for a rectangle or a square its four
    // corners on the map's ground (kind 1), for a circle a polygon about its
    // centre (from the object's place of the screen): eight points (kind 6)
    // under a radius of 0.125, else two halves of seven (kind 7). `raise` is
    // added to the places' y. Returns true.
    bool drawRecord(ObstructionRecord *record, int row, int color, int id, int raise);
    // 0x842f70: the high bits of the object's record's +0x6 set to `flags`
    // (0x10 while it moves, 0 when it stands; nothing without a record).
    void setRecordFlags(class RGE_Static_Object *object, unsigned char flags);
    // 0x843000: the tiles of a rectangle (clamped to the map) no longer in
    // the way: each keeps only its low byte (its ground's kind); the change
    // told. The object is not read. Returns true.
    bool clearTiles(int left, int top, int right, int bottom, class RGE_Static_Object *object);
    // 0x8430e0: an object's obstruction taken away (placeObject undone, from
    // ~RGE_Static_Object), by its master's obstruction type: its tiles
    // cleared for types 1, 2 and 10 (a building's covered tiles first told
    // to the map), then its record given back. False for type 0, or when
    // it has no record (but type 1).
    bool removeObject(class RGE_Static_Object *object);
    // 0x843200: every member cleared (the blocks at +0x24 and +0x44 made
    // when missing), and the file's tables.
    void reset();
    // 0x843410, 0x843430, 0x843460: setters of +0x266 and +0x268, of +0x258
    // to +0x260, and of +0x24c (on only with a non-zero `a` and a positive
    // `b`; off clears both) with +0x254 and +0x250.
    void setGrowBounds(char flag, float value);
    void setCrossingBuffer(ObstructionCrossing *crossings, int *count, int capacity);
    void setIgnoredObjects(char on, const int *ids, int count);
    // 0x8427c0: the kinds of ground a terrain restriction allows (the
    // world's table; the file and line are not read).
    unsigned int getGroundKinds(short restriction, const char *file, int line);
    // 0x8433b0: the tiles of the records in +0x274's list (each a tile)
    // unmarked (their 0x80 flipped back), the records given back and the
    // list emptied.
    void unmarkTiles();
    // 0x83fbc0: a tile marked as tried (its 0x80 flipped) and a record of
    // it (a square of type 3, its number the tile: 0xf0000000, x above bit
    // 12, y below) put in the tree of areas and at the head of +0x274's list.
    void addTileRecord(int x, int y);
    // 0x83fd40, 0x8400e0: whether the line searched (the file's s_line)
    // crosses a rectangle's (types 2 and 3) or a circle's rectangle's edges
    // (+0x20 to +0x2c, +0x30 to +0x3c; grown by +0x268 when +0x266 is set)
    // or has an end inside it.
    bool lineTouchesRectangle(ObstructionRecord *record);
    bool lineTouchesCircle(ObstructionRecord *record);
    // 0x840440: the obstructions on a line (bit 0x20 of `flags`: at a place,
    // the line's first end; bit 0x40: moving ones only when listed in
    // `others`; bit 0x10: the crossings kept in +0x258 too) into `found`,
    // their count into `count`, up to `capacity`: the map's edges crossed
    // first (the four records of +0x280), then the entries of the tree of
    // areas the line's rectangle covers, from its own level up to the
    // largest areas and then down to the smallest. Objects of the player
    // given that let it through (slot 189), and those of +0x254, are
    // left out (-2: none let through). Whether `found` filled up.
    bool findObstructions(float x1, float y1, float x2, float y2, unsigned int flags, int *count,
                          ObstructionRecord **found, int capacity, int player, int *others, int otherCount);
    // 0x840830, 0x840a50: the records of an entry of the tree of areas the
    // line (at a place: its rectangle) touches, added to `found`; false when
    // it was full already.
    bool findOnLineInNode(int node, unsigned int flags, int *count, ObstructionRecord **found, int capacity,
                          int *others, int otherCount);
    bool findAtPlaceInNode(int node, unsigned int flags, int *count, ObstructionRecord **found,
                           int capacity, int *others, int otherCount);
    // 0x840c60: whether something stands in the way on a line (or, with bit
    // 0x20 of `flags`, at a place, the line's first end), with the flags
    // findObstructions takes: a line that leaves the map is; then the
    // entries of the tree of areas its rectangle covers, from its own level
    // up to the largest areas and then down to the smallest, until one
    // holds a record in the way.
    bool lineBlocked(float x1, float y1, float x2, float y2, unsigned int flags, int player, int *others,
                     int otherCount);
    // 0x841020, 0x841220: whether a record of an entry of the tree of areas
    // stands on the line (at the place: its rectangle holds it), as
    // findOnLineInNode and findAtPlaceInNode take them (the flags are not
    // read).
    bool lineBlockedInNode(int node, unsigned int flags, int *others, int otherCount);
    bool placeBlockedInNode(int node, unsigned int flags, int *others, int otherCount);
    // 0x841400: the tiles of a line's rectangle (grown by +0x268 when +0x266
    // is set, clamped to the map) whose word has neither 0x80 nor a kind of
    // ground of those given (their low 7 bits) get a tile record
    // (addTileRecord). Returns true.
    bool markTilesOnLine(float x1, float y1, float x2, float y2, unsigned int groundKinds);
    // 0x841530: whether the line searched crosses an edge of a record; when
    // it does and crossings are kept (+0x264), the crossing of the line with
    // the one through the record's +0x20 to +0x2c is added (addCrossing).
    bool crossesEdge(float x1, float y1, float x2, float y2, ObstructionRecord *record);
    // 0x841660, 0x8419c0: lineTouchesRectangle and lineTouchesCircle that
    // stop at the first edge crossed.
    bool lineBlockedByRectangle(ObstructionRecord *record);
    bool lineBlockedByCircle(ObstructionRecord *record);
    // 0x842f90: a crossing put at the end of +0x258 (its count at +0x25c, its
    // room +0x260); false when full.
    bool addCrossing(ObstructionRecord *record, const float *place);
    // 0x843a50: for each edge of the map a rectangle passes (left, top,
    // right, bottom, in that order) the record of that edge (+0x280 to
    // +0x28c, 0xed at +0x7) set to the tile where the line searched crosses
    // it and added to `found`, up to `capacity`.
    void addEdgeRecords(float left, float top, float right, float bottom, int *count,
                        ObstructionRecord **found, int capacity);
    // 0x8435b0: an object with a height (its master's radius in z) told
    // where it stands now (new_location), by its master's obstruction type
    // (0 none; 1 its tiles only, 2 a rectangle, 3 a square, 5 a circle, 10
    // a building, whose tiles the map is told the first time): its tiles
    // marked for types 1 and 2, then its record (made the first time) moved
    // to the entry of the tree of areas its rectangle fits and given its
    // shape. False for an object with no obstruction or another type.
    bool placeObject(class RGE_Static_Object *object);
    // 0x843590: the function told when an area changes, and what it is told
    // it with (the world's maps of regions).
    void setChangeCallback(void (*callback)(class TerrainRegionMaps *, int, int, int, int),
                           class TerrainRegionMaps *context);

    bool m_ready;                       // +0x0, set up
    BaseWorld *m_world;                 // +0x4
    int m_width;                        // +0x8, the map's
    int m_height;                       // +0xc
    float m_widthF;                     // +0x10
    float m_heightF;                    // +0x14
    unsigned int *m_tileFlagData;       // +0x18, a word for each tile
    unsigned int **m_tileFlags;         // +0x1c, by row, then by column; 0x4000 a tile in the way
    int unk_0x20;                       // +0x20, the records marked 0xed at their +0x7: one off as each is released (nothing adds)
    ObstructionDebugLine *m_debugLines[8];   // +0x24, 0x400 entries each
    int *m_debugLineColors[8];                   // +0x44, 0x400 words each
    int m_debugLineCounts[8];                    // +0x64
    int unk_0x84;                       // +0x84
    int m_levelCount;                   // +0x88
    ObstructionNode *m_nodes;     // +0x8c
    int m_nodeCount;                    // +0x90
    int m_levelOfSize[0x40];            // +0x94, for a size: the level of the tree it fits, -1 for none
    ObstructionLevel m_levels[8];       // +0x194
    ShortPathFinder *m_pather;              // +0x234
    int unk_0x238;                      // +0x238
    int unk_0x23c;                      // +0x23c
    ObstructionPool *m_pool;            // +0x240
    ObstructionDebugLine *unk_0x244;     // +0x244
    int unk_0x248;                      // +0x248, its count
    char m_isIgnoring;                     // +0x24c
    char unk_0x24d[0x3];
    int m_ignoredCount;                      // +0x250, the count of +0x254
    const int *m_ignoredIds;               // +0x254, the pathfinder's objects to ignore
    ObstructionCrossing *m_crossings;     // +0x258, the crossings kept
    int *m_crossingCount;                     // +0x25c, their count
    int m_crossingCapacity;                      // +0x260, their room
    char m_keepCrossings;               // +0x264, for the search under way
    char m_listedMovingOnly;            // +0x265, for the search under way
    char m_growBoundsEnabled;                     // +0x266, the rectangles grown by +0x268
    char unk_0x267;
    float m_growDistance;                    // +0x268
    void (*m_changeCallback)(class TerrainRegionMaps *, int, int, int, int);  // +0x26c
    class TerrainRegionMaps *m_changeContext;                                   // +0x270
    ObstructionRecord *m_tileRecords; // +0x274, a list linked by m_next
    int m_tileRecordCount;                      // +0x278, its count
    int m_searchPlayer;                      // +0x27c, the player of the search under way
    ObstructionRecord *m_edgeRecords[4];  // +0x280, from the pool
};

// The obstruction manager of the map (0xddeecc; map.cpp's data).
extern RGE_Obstruction_Manager *g_obstructionManager;

// What the objects' searches for obstructions share (defined in
// move_obj.cpp): the count found (0xde1998), the records found (0xde19a0,
// room for 25) and the one id left out of a search (0xde1da8; the moving
// objects' slot 78 leaves themselves out).
extern int g_foundObstructionCount;
extern ObstructionRecord *g_foundObstructions[25];
extern int g_ignoredObstructionId;

// Adds the category "RGE_Obstruction_Manager" to the command line (0x843f30).
void installObstructionManagerOptions(CommandLine *commandLine);

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_Obstruction_Manager, m_tileFlags) == 0x1c, "");
static_assert(offsetof(RGE_Obstruction_Manager, m_changeCallback) == 0x26c, "");
static_assert(sizeof(RGE_Obstruction_Manager) == 0x290, "");
static_assert(offsetof(RGE_Obstruction_Manager, m_levelOfSize) == 0x94, "");
static_assert(offsetof(RGE_Obstruction_Manager, m_levels) == 0x194, "");
static_assert(offsetof(RGE_Obstruction_Manager, m_pather) == 0x234, "");
static_assert(offsetof(RGE_Obstruction_Manager, m_isIgnoring) == 0x24c, "");
static_assert(offsetof(RGE_Obstruction_Manager, m_growBoundsEnabled) == 0x266, "");
static_assert(offsetof(RGE_Obstruction_Manager, m_edgeRecords) == 0x280, "");
static_assert(sizeof(ObstructionLevel) == 0x14, "");
static_assert(sizeof(ObstructionPool) == 0x28, "");
static_assert(sizeof(ObstructionRecord) == 0x40, "");
#endif
