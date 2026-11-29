// baseworld.h: the world of a game (BaseWorld, by RTTI; the old
// RGE_Game_World), the base of World (game/world.h). Partly reconstructed:
// the class, its constructor and destructor, the reset of a game's data
// (slot 9), the world's time and the two lists the constructor and the
// destructor empty, and the function that adds its command-line options.
// Not reconstructed yet: the other slots, among them init (slot 1,
// 0x72d1a0), new_game (slot 2, 0x732ba0) and slot 15 (0x739e90), and the
// units' check 0x72bb00.
//
// Original path: game/baseworld.cpp is the path the file's checks pass; that
// it has this header is assumed.
//
// The layout is the constructor's (0x729360) and the destructor's (0x729d90):
// 500 bytes, the size BaseWorld's deleting destructor (0x72a540) frees. The
// unwinding of the constructor names each member's destructor, which tells
// the kinds of the members (a std::vector of counted pointers, 0x43dd00; of
// plain values, 0x43c4c0; of 12-byte elements, 0x729c30 and 0x729ce0; a
// std::set of counted pointers, 0x729bb0; a std::shared_ptr, 0x42b880).
// Element types it does not show are placeholders. The Definitive Edition's
// BaseWorld (Game/World/BaseWorld.h) has 41 slots against this build's 37 and
// another layout: only the meanings it confirms are taken from it.

#pragma once

#include <stddef.h>
#include <math.h>
#include <stdio.h>

#include <memory>
#include <set>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "x87.h"
#include "colortable.h"
#include "game/campaign/tribescenario.h"
#include "command.h"
#include "map.h"
#include "obj_list.h"
#include "task.h"

class CommandLine;
class CommHandler;
class DlcOptions;
class DlcPackageUnit;
class GameOptions;
class ScenarioServer;
class RgeFile;
class RGE_Sprite;
class Stream;
class SaveGameFileInfo;
class DlcCampaignScenario;
class RGE_Master_Static_Object;
class WorldPlayer;
class WorldPlayerIndexPhantomType;
typedef TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff> WorldPlayerIndexIncludingGaia;

// Not reconstructed yet.

// The list at +0xc (0x34 bytes; class not known, its code lies at the start
// of path.cpp, src/path.cpp): a head whose first two words point to itself,
// and the entries, 0x34 bytes each, which 0x7358c0 frees. Its constructor,
// at 0x7fd4b0, takes a number (+0x8) and its destructor (0x7fd580, a jump
// to clear 0x7fd940) frees its two buffers (+0x24, +0x30).
struct Vector3;

class UnitPath {
public:
    UnitPath(int unk = -1);          // 0x7fd4b0 (the pathfinder makes arrays of them: -1)
    ~UnitPath() noexcept(false);     // 0x7fd580: clear

    UnitPath *m_next;               // +0x0
    UnitPath *m_previous;            // +0x4
    int m_number;                        // +0x8, the constructor's number
    float m_length;                     // +0xc, of the lines between its points
    int m_creationTime;                       // +0x10
    int m_flags;                       // +0x14, 6 from the constructor
    int m_growStep;                       // +0x18, 4 from the constructor
    int m_referenceCount;                       // +0x1c
    int m_wordCount;                       // +0x20
    void *m_words;                     // +0x24, a buffer the destructor frees
    int m_pointCount;                       // +0x28
    int m_pointCapacity;                       // +0x2c
    void *m_points;                     // +0x30, a buffer the destructor frees

    // Its number, creation time and count of points (inline: the path
    // search logs them).
    int number() const { return m_number; }
    int creationTime() const { return m_creationTime; }
    int numPoints() const { return m_pointCount; }

    // A path (path.cpp): its points (+0x30, +0x28 of them in room for
    // +0x2c; x, the height, y), grown by at least +0x18 at a time, and its
    // length (+0xc).
    //
    // 0x7fd5d0: room made for `more` points (doubled, at least by +0x18);
    // false when none could be made.
    bool reserve(int more);
    // 0x7fd750: a point put in at an index, unless it is the point before
    // or the one there already, or no room can be made; whether it was.
    bool insertPoint(int index, const Vector3 &point);
    // 0x7fd880: a point put in front of the others (insertPoint at 0).
    int prependPoint(const Vector3 &point);
    // 0x7fd860: a point put in after the others (insertPoint at the end).
    int appendPoint(const Vector3 &point);
    // 0x7fd8a0: +0xc set to the sum of the distances between its points.
    void computeLength();
    // 0x7fd940: both buffers (+0x30, +0x24) freed and their counts zeroed;
    // the destructor's whole body.
    void clear();
    // 0x7fda20: its points, length (computed when not above 1e-7), +0x10,
    // +0x14 and words (+0x24, +0x20 of them) copied into another.
    void copyTo(UnitPath *other);
    // 0x7fdee0: the shortest distance from a place to the lines between its
    // points (+0x30, +0x28 of them; a unit's patrol path), the largest float
    // for fewer than two.
    float distanceToPath(Vector3 position);
    // 0x7ffae0: the point of an index (x, the height, y), a static point
    // (0xafd190, path.cpp) out of range.
    Vector3 *getPoint(int index);
    // 0x8aa060 (its code lies in move_obj.cpp's): its last point, a static
    // point (0, 0, 0) for fewer than two.
    Vector3 *lastPoint();
    // 0x7feb80: the point of an index taken out (the ones after it moved
    // up); 0 out of range, else 1.
    int removePoint(int index);
    // 0x7fec90 (path.cpp; the world's save calls it): the
    // path's part of a saved game.
    Result save(Stream *outfile);
    // 0x7fe040 (path.cpp; the unit AI's and the tactical AI's loads
    // call it): read back what save
    // wrote.
    Result load(Stream *infile);
    // 0x7fe010: whether a word is among its words (+0x24, +0x20 of them).
    int hasWord(int word);
    // 0x7feb00: the waypoint after an index on a patrol (bit 0 of +0x14;
    // -1 when not one): round again to 0, or with bit 1 back and forth, bit
    // 2 the way forward, which turns at either end when `turn` is 1.
    int nextWaypoint(int index, int turn);
    // 0x7febe0: its points cut to a count (below the count it has) and its
    // length measured again; whether they were.
    int truncate(int count);
    // 0x7ff6a0: its words (+0x24, +0x20 of them) replaced by a copy of
    // others; 0 for none given (or no room).
    int setWords(const int *words, int count);
};

// The world's groups of units (BUnitGroup, group.h).
class BUnitGroup;
class CommPlayer;

// The object at +0x54 (one byte, an empty class): its constructor and
// destructor are the linker's one copy of empty functions (0x436a60 returns
// the object; 0x44a090 does nothing).
class GroupAttackPlanner {
public:
    GroupAttackPlanner();                      // 0x436a60
    ~GroupAttackPlanner();                     // 0x44a090
    // 0x7d6cb0 (group.cpp, among the grouping's code at 0x7d4a80 to
    // 0x7d6fa0): the strength of two sides of objects (by
    // their ids) against each other, each into its float (the largest
    // float when a side is empty); the tactical AI's defendVillager asks.
    void computeStrengths(int *ours, int ourCount, int *theirs, int theirCount, float *ourValue, float *theirValue);
    // 0x7d5620 (group.cpp): places for units of a group (their ids) about
    // an object they attack, into a list of places (a group's +0x340);
    // the group's path (NULL for none) tells where the group comes from.
    void placeAttackers(class BUnitGroup *group, int *ids, int count, class RGE_Static_Object *target,
                        class BAttackPlan *places, UnitPath *path, float range);
    // 0x7d4f30 (context.cpp's code, written in group.cpp): the same for a
    // group's units about another group in formation (its box turned and
    // put at its place).
    void placeAttackersAroundGroup(class BUnitGroup *group, class BUnitGroup *target, class BAttackPlan *places,
                                   UnitPath *path, float range);
};

// The object at +0xac (0x14 bytes; class not known): what kinds of player
// the game has. The world's new game makes it for its players; slot 9
// deletes it. Its code (src/worldplayerkinds.cpp) lies between mapsize.cpp's
// and scrollspeedscale.cpp's.
class WorldPlayerKinds {
public:
    // 0x7d4780: the players, -1 and three zeros.
    WorldPlayerKinds(std::vector<std::shared_ptr<WorldPlayer>> *players);
    // 0x452310 (the code of identical destructors of other classes, folded):
    // forgets the players.
    ~WorldPlayerKinds();
    // 0x7d4890: whether every player is a computer (type 3) or of the type
    // 0, and how many are computers.
    void countPlayers();
    // 0x7d47b0: a new array of the players playing (Gaia's place first), the
    // rest null, and how many.
    void getPlayers(WorldPlayer ***players, int *count);

    std::vector<std::shared_ptr<WorldPlayer>> *m_players;  // +0x0, the world's
    int unk_0x4;                        // +0x4, -1
    int m_allComputers;                 // +0x8
    int m_counted;                      // +0xc, 1 once counted
    int m_computerCount;                // +0x10
};

// The world's vector at +0xb0 is m_masterPlayers (RGE_Master_Player). The effects at +0xbc are RGE_Effects
// (effects.h); the commands at +0xc0 are RGE_Command (command.h; World's
// slot 28 makes a TRIBE_Command, and slot 9 clears 0x80e6c0 and 0x80e6b0).
class RGE_Effects;

class RGE_Master_Player;

// How accessible a terrain is to a restriction (its "accessible" value: above
// 0 where the restriction may go). 4 bytes. It reads itself from the data
// file (0x733fb0, called through its address: its code lies in this file's).
// The class's name is ours.
class TerrainAccessibility {
public:
    Result read(Stream *stream);
    // 0x88aec0 (its code lies in zonemap.cpp's): its value written (the
    // zone maps' save).
    Result write(Stream *stream);

    float m_value;              // +0x0
};

// The graphics of passing a terrain under a restriction: 16 bytes the data
// file holds as they are (the Definitive Edition's TerrainPassGraphic: exit
// tile sprite, enter tile sprite, walk tile sprite, replication amount).
struct TerrainPassGraphic {
    int m_exitSprite;           // +0x0
    int m_enterSprite;          // +0x4
    int m_walkSprite;           // +0x8
    int m_replicationAmount;    // +0xc
};

// A sprite particle of the world (class name not known; 0x48 bytes, in
// blocks of a hundred): a sprite shown at a place of the map for a time and
// then dropped (a track, a terrain's passing graphic), the Definitive
// Edition's TYPE_1035eae5c.
struct SpriteParticle {
    int m_offsetX;                          // +0x0, on the screen, from its tile's place
    int m_offsetY;                          // +0x4
    int m_startTime;                        // +0x8
    int m_facet;                            // +0xc
    int m_passes;                           // +0x10, the update passes until it goes
    int m_frameTime;                        // +0x14, the sprite's frame duration, in milliseconds
    int m_bucket;                           // +0x18, the bucket's index, -1 for none
    float m_x;                              // +0x1c
    float m_y;                              // +0x20
    float m_z;                              // +0x24
    RGE_Sprite *m_sprite;                   // +0x28
    RGE_Tile *m_owner;                      // +0x2c, the tile it stands on
    SpriteParticle *m_next;              // +0x30, in the used or the free list
    SpriteParticle *m_previous;          // +0x34
    SpriteParticle *m_bucketNext;        // +0x38
    SpriteParticle *m_ownerNext;         // +0x3c, on its tile
    SpriteParticle *m_ownerPrevious;     // +0x40
    // +0x44: 4 while it is used, 8 with its sprite's sound, 0x20 timed by
    // the clock rather than the world
    unsigned char m_flags;
};

// A block of a hundred particles (0x1c24 bytes) and the next block.
struct SpriteParticleBlock {
    SpriteParticle m_entries[100];       // +0x0
    SpriteParticleBlock *m_next;              // +0x1c20
};

// The object at +0xc4 (0x10c bytes, made by 0x844f00 with the world; class
// not known): the world's sprite particles (the Definitive Edition's
// TYPE_1035ead90), kept in a used list, in 60 buckets by the second they
// run out at and on their tiles, and the free ones for the next. Its
// destructor 0x844f50 frees the chain of blocks; slot 9 resets it
// (0x846060).
class ParticleSystem {
public:
    ParticleSystem(class BaseWorld *world);  // 0x844f00 (src/worldevents.cpp)
    ~ParticleSystem();                       // 0x844f50
    // 0x844f80: a block of a hundred particles added, its particles put in
    // the free list.
    void addBlock();
    // 0x845090: a particle of a sprite left at a place clipped to the map
    // (the moving objects' tracks and the terrains' passing graphics),
    // with its facet, flags (0 or 8), its passes (-1: the length of the
    // sprite's animation) and the most particles its tile may already hold
    // (-1, or 8 for a walking track); none (0) for no sprite or a full
    // tile.
    SpriteParticle *addParticle(RGE_Sprite *sprite, float x, float y, float z, int facet, unsigned char flags,
                                   int passes, int level);
    // 0x845010: the same for a sprite of the world's by its number (none
    // without a world, for a number out of the table or no sprite there).
    SpriteParticle *addSpriteParticle(int spriteId, float x, float y, float z, int facet, unsigned char flags,
                                         int passes, int level);
    // 0x8460a0: the particles' part of a saved game (the Definitive
    // Edition's particle_system->save).
    Result save(Stream *outfile);
    // 0x8456d0: the particles read back, what save wrote, each one added
    // again (addParticle) and given its start and passes.
    Result load(Stream *infile);
    // 0x845690: the next used particle of a sprite (by its number) after
    // one (the first for NULL), NULL for none.
    SpriteParticle *findParticle(SpriteParticle *after, int spriteId);
    // 0x845330: a particle moved to the list of the tile under it, raised
    // to the ground of the tile's slope, and its place on the screen set.
    void placeParticle(SpriteParticle *entry);
    // 0x8455c0: the particles of a tile's list (from `entry`, by
    // m_ownerNext) drawn at a place of the screen into an area (the view's
    // terrain buffer): the ones not hidden (flag 0x10) on a tile the player
    // sees (15) or flagged 2, each at the frame of its time since it started
    // (the clock's with flag 0x20, else the world's), wrapped with flag 1,
    // while within its sprite's frames.
    void drawParticles(SpriteParticle *entry, int x, int y, class TDrawArea *area, unsigned char visibility);
    // 0x845e40: a particle moved to a place (then placeParticle; nothing
    // for none).
    void moveParticle(SpriteParticle *entry, float x, float y, float z);
    // 0x845e80: the sound of a particle's sprite played (flag 8), panned
    // and faded by its place from the world's listener.
    void playParticleSound(SpriteParticle *entry);
    // 0x845f90: a used entry taken out of its owner, its bucket and the used
    // list, and kept for the next.
    void removeEntry(SpriteParticle *entry);
    // 0x846060: every used entry taken out and the buckets emptied, at the
    // world's time.
    void reset();
    // 0x8467e0: a particle shown or hidden (its flag 0x10 cleared or set;
    // none for null). `this` is not read.
    void setParticleShown(SpriteParticle *entry, int shown);
    // 0x846810: the world's turn: each second passed, the particles whose
    // second it is lose a pass or go.
    void update();

    SpriteParticleBlock *m_blocks;        // +0x0
    SpriteParticle *m_free;          // +0x4
    SpriteParticle *m_first;         // +0x8, the first used entry
    SpriteParticle *m_buckets[60];   // +0xc
    int m_bucketNow;                    // +0xfc, the bucket of the current second
    class BaseWorld *m_world;           // +0x100
    int m_time;                         // +0x104, the world's time when made or reset
    int m_randomStart;                  // +0x108, counts 0 to 100 as particles with a random start are made
};

// One cell of a map of regions (class name not known; 2 bytes): the sides
// its passable ground can be left by (1 up, 2 left, 4 right, 8 down: a tile's
// own neighbours, a larger cell's the union of its quarters'), and its flags:
// the low four are its quarters (1 top left, 2 top right, 4 bottom left, 8
// bottom right) that lie off the map, 0x40 a cell whose quarters do not form
// one region, 0x20 a cell that is one region under a split one (or at the
// top).
struct TerrainRegionCell {
    unsigned char m_exits;          // +0x0
    unsigned char m_flags;          // +0x1
};

// A node of the map's searches over its cells (class name not known; 0x2c
// bytes): a cell, the cost of the way there and its parent on that way. The
// map keeps them on lists (the open list, sorted by m_total, the closed one
// and the free one, whose heads are nodes too); its constructor makes the
// map's width times 16 of them for the free list.
struct TerrainRegionNode {
    TerrainRegionCell *m_cell;      // +0x0, its cell in its level's grid
    int m_x;                        // +0x4
    int m_y;                        // +0x8
    int m_level;                    // +0xc, of the grid (0 for a tile)
    // +0x10, +0x14: the tile the way passes it by (a region's middle; the
    // search's start for its first node).
    int m_tileX;                   // +0x10
    int m_tileY;                   // +0x14
    float m_total;                  // +0x18, the cost and the estimate of the rest
    float m_cost;                   // +0x1c, of the way to it
    TerrainRegionNode *m_next;      // +0x20, on its list
    TerrainRegionNode *m_parent;    // +0x24, the node it was reached from
    char m_side;                  // +0x28, the side it was entered by (1, 2, 4, 8)
    // +0x29: its cost was taken from its parent's parent's, the way turning
    // from one axis to the other (openRegion).
    char m_turned;                  // +0x29
};

// One straight stretch of a player's wall (class name not known; 0x1c bytes,
// made by TerrainRegionMap::collectWalls): its tiles from the first to the
// last, and whether they are tiles that can be stood on.
struct TerrainWallSegment {
    int m_length;                   // +0x0, in tiles
    bool m_onLand;                  // +0x4, its tiles' cells have open sides
    int m_startX;                   // +0x8
    int m_startY;                   // +0xc
    int m_endX;                     // +0x10
    int m_endY;                     // +0x14
    TerrainWallSegment *m_next;     // +0x18
};

// A player's wall (8 bytes): what TerrainRegionMap::findWalls returns an
// array of, one for each player by number (the first, Gaia's, stays empty).
struct TerrainWall {
    int m_count;                    // +0x0, of segments
    TerrainWallSegment *m_segments; // +0x4, the last found first
};

// An area of tiles a search keeps out of (16 bytes; TerrainRegionMap::
// findPath takes an array of them): two corners, in either order.
struct TerrainArea {
    int m_x0;                       // +0x0
    int m_y0;                       // +0x4
    int m_x1;                       // +0x8
    int m_y1;                       // +0xc
};

// One terrain restriction's map of regions (class name not known; 0x138
// bytes, made by 0x7ece90 with the world and the restriction): for each of
// four sizes of cell (a tile, then doubling to 8 tiles), a grid of cells,
// which the obstruction manager's changes update, and a copy of the
// restriction's accessibility it answers for. Written in terrainregions.cpp.
class TerrainRegionMap {
public:
    TerrainRegionMap(class BaseWorld *world, std::vector<TerrainAccessibility> *restriction); // 0x7ece90
    ~TerrainRegionMap();                                                                        // 0x7ed110
    // 0x7edab0: whether it answers for a restriction: the same accessibility
    // value for every terrain, or a restriction of another number of terrains.
    bool matches(std::vector<TerrainAccessibility> *restriction);
    // TRIBE_Action_Build's 0x4b3540 and 0x4b3700 call them: whether a tile cannot be stood on (its tile cell has no
    // side, 0x7ef850), and whether none of its four neighbours can (the
    // map's edges counting as such, 0x7ef870).
    bool isTileBlocked(int x, int y);
    bool areNeighboursBlocked(int x, int y);
    // 0x7ef200: a tile's sides its neighbours can be reached by, into its
    // cell (none for a tile that cannot be stood on).
    void computeTile(int x, int y, TerrainRegionCell *cell);
    // 0x7f0ff0: a cell and its quarters emptied, the quarters off the map
    // marked; whether all of it lies off the map.
    bool resetCell(unsigned char level, int x, int y);
    // 0x7f10c0: every cell emptied.
    void resetCells();
    // 0x7f1260: the cells over an area (and the tiles around it) computed
    // again.
    void update(int x0, int y0, int x1, int y1);
    // 0x7f1370: a cell computed again from its quarters (a tile from the map,
    // inside the area being updated); its sides and flags.
    void updateCell(unsigned char level, int x, int y, unsigned char *exits, unsigned char *flags);

    // The walls of a random map (the object generator's walls, 0x5f8630; the
    // AI's 0x4f70a0): for each player, the lines of tiles a ring around its
    // town centre needs walled so that the other players cannot reach it.
    //
    // 0x7ed280: a tile next to a node of the search for one side's line,
    // put on the open list unless it is out of the area or seen: its cost
    // the parent's and the tile's (10, more on ice, shallows, near objects
    // of classes 8 and 32, on another wall; nothing at the line's start).
    void addNeighbour(int x, int y, TerrainRegionNode *parent, unsigned char side, bool diagonal);
    // 0x7ed500: a node put on the open list, at its front, or in the order
    // of m_total.
    void pushOpen(TerrainRegionNode *node, bool atFront);
    // 0x7ed5c0: a node put on a list whose head is a node, at its front or
    // in the order of m_total.
    void pushNode(TerrainRegionNode *list, TerrainRegionNode *node, bool atFront);
    // The search for a way (findPath and its helpers): over the four
    // grids, from the coarsest cell that is one region, for the cells within
    // a range of the goal (marked 0x10 in their flags), the cells it passes
    // marked 0x10 and those it has closed 0x20 in their sides' byte.
    //
    // 0x7ed600: the region over a side of the node's cell (by the cell's
    // sides, whole, through its parent or its quarters) put on the open
    // list, its cost the way's to its middle; the node when it lies in range
    // of the goal.
    TerrainRegionNode *openRegion(int level, int x, int y, float cost, TerrainRegionNode *parent,
                                  unsigned char side);
    // 0x7ed8f0: how far a tile lies past a cell (right and down only), -1
    // for a cell off the map or closed on every side.
    int cellDistance(int toX, int toY, int level, int x, int y);
    // 0x7ed950: whether a cell (inside the area being updated) has a tile
    // that can be stood on within a range (and a radius) of a place.
    bool cellInRange(int level, int x, int y, float targetX, float targetY, float radius, float range);
    // 0x7edb80: the tile of the node's side its way enters by, nearest the
    // middle of the side it shares with its parent; false without a parent.
    bool entryTile(TerrainRegionNode *node, int *x, int *y);
    // 0x7ede40: the cells over an area closed to the search (or opened).
    void markArea(int x0, int y0, int x1, int y1, bool closed);
    // 0x7ee510 (terrainregions.cpp; called at 0x4b1de9): the
    // way from a place toward another (findPath with no range or areas,
    // into a path of the world's), and its last point on a tile that can
    // be stood on (x and y) into outX and outY; whether there was one.
    bool lastStandablePoint(float fromX, float fromY, float toX, float toY, float *outX, float *outY);
    // 0x7ee600: the tile of a node's region nearest a tile, down its
    // quarters.
    void closestTile(TerrainRegionNode *node, int *outX, int *outY, int toX, int toY);
    // 0x7ee760: the search from a cell to the goal's marked cells: the node
    // reached, or NULL (m_closest then the nearest found).
    TerrainRegionNode *searchRegions(int level, int x, int y, int fromX, int fromY);
    // 0x7ee980: the way from a place to within a range of another, into a
    // path (its points from the start): 1 when it reaches it, 2 when only
    // the nearest region is, 3 for none, 0 for a place off the map; the
    // areas kept out of the search while it runs.
    unsigned char findPath(UnitPath *path, float fromX, float fromY, float toX, float toY, float radius,
                           float range, int unused, int areaCount, TerrainArea *areas);
    // 0x7eeda0: the tile of the node's side the way from the last point
    // toward the next crosses (the side's nearest open tile).
    bool crossingTile(TerrainRegionNode *node, int *outX, int *outY, int towardX, int towardY, int wayX,
                      int wayY);
    // 0x7f0be0: the cells within a range of the goal marked (or unmarked),
    // the goal's own region when none is.
    void markTarget(float x, float y, float radius, float range, bool mark);
    // 0x7f0da0: the regions under a cell within the range marked; how many.
    int markTargetCells(int level, int x, int y, float targetX, float targetY, float radius, float range,
                        bool mark);
    // 0x7f1100: the regions under a cell, inside the area being updated,
    // closed (or opened).
    void markCell(int level, int x, int y, bool closed);

    // 0x7edf00: the cheapest line across one side (1 top, 2 left, 4 right,
    // 8 bottom) of an area around a player, its tiles marked in the walls'
    // grid with the player's bit.
    void findWallLine(int x0, int y0, int x1, int y1, int player, unsigned char side, unsigned char mask);
    // 0x7ee1e0: the players' walls, `inner` to `outer` tiles around each
    // town centre: an array of the players' walls the caller deletes.
    TerrainWall *findWalls(int inner, int outer, bool byTerrain);
    // 0x7ef170: a node from the free list (or a new one) for a cell.
    TerrainRegionNode *makeNode(int x, int y, int level, float cost, float estimate, TerrainRegionNode *parent,
                                char unk_0x28, int unk_0x10, int unk_0x14);
    // 0x7ef3f0: the walls' grid cut into straight segments, onto each
    // player's wall.
    void collectWalls(TerrainWall *walls);
    // 0x7ef910: whether a tile's own terrain can be passed.
    bool isPassable(int x, int y);
    // 0x7ef950: every wall tile a player does not reach from its town
    // centre dropped (by the cells' open sides, or by the terrain).
    void keepReachedWalls(bool byTerrain);
    // 0x7efec0: every wall tile the walls' own thickness does not need
    // dropped.
    void thinWalls();
    // 0x7f0650: every wall tile a player's enemies do not reach from their
    // town centres dropped.
    void keepEnemyReachedWalls(bool byTerrain);
    // 0x7f11f0: whether a tile has an object of class 8 or 32 on it.
    bool hasBlockingObject(int x, int y);

    TerrainRegionCell ***m_grids;                           // +0x0, the four grids, a tile's first
    int m_topCellSize;                                      // +0x4, 8 tiles
    TerrainRegionNode *m_open;                              // +0x8, the open list
    TerrainRegionNode *m_openTail;                          // +0xc
    TerrainRegionNode *m_openLast;                          // +0x10, the last put on it
    int m_openCount;                                        // +0x14, of the nodes ever put on it
    TerrainRegionNode m_list18;                             // +0x18, a list's head (not used here)
    TerrainRegionNode m_closed;                             // +0x44, the closed list's head
    TerrainRegionNode m_free;                               // +0x70, the free list's head
    TerrainRegionNode *m_closest;                           // +0x9c, the search's node nearest the goal
    float m_closestDistance;                                // +0xa0, its estimate
    class BaseWorld *m_world;                               // +0xa4
    struct RGE_Tile **m_tileRows;                           // +0xa8, the map's
    std::vector<TerrainAccessibility> m_accessibility;      // +0xac
    int m_gridWidths[4];                                    // +0xb8, rounded up to 8 tiles, then halving
    int m_gridHeights[4];                                   // +0xc8
    int m_gridMaxX[4];                                      // +0xd8
    int m_gridMaxY[4];                                      // +0xe8
    int m_width;                                            // +0xf8, the map's
    int m_height;                                           // +0xfc
    int m_maxX;                                             // +0x100
    int m_maxY;                                             // +0x104
    int m_updateMinX;                                       // +0x108, the area being updated
    int m_updateMinY;                                       // +0x10c
    int m_updateMaxX;                                       // +0x110
    int m_updateMaxY;                                       // +0x114
    int m_targetX;                                          // +0x118, the goal's tile (markTarget)
    int m_targetY;                                          // +0x11c
    int unk_0x120;                                          // +0x120
    int unk_0x124;                                          // +0x124
    int m_wayX;                                             // +0x128, the tile of the path's point last put in
    int m_wayY;                                             // +0x12c
    unsigned char **m_reached;                              // +0x130, the walls' searches': players' bits, by column
    unsigned char **m_walls;                                // +0x134, the wall tiles: players' bits, by column
};

// The world's maps of regions (+0xc8; class name not known; 0xc bytes): one
// for each terrain restriction a master object uses that the world's new game
// or the random map's objects ask for. The obstruction manager tells it of
// what changes (0x7ef8f0). Written in terrainregions.cpp.
class TerrainRegionMaps {
public:
    TerrainRegionMaps(class BaseWorld *world);  // 0x7ed0f0
    ~TerrainRegionMaps();                       // 0x7ed240
    // 0x7edb10: deletes every map, and stops being told of the obstructions.
    void clear();
    // 0x7ef0f0: the map that answers for a restriction, or NULL.
    TerrainRegionMap *find(std::vector<TerrainAccessibility> *restriction);
    // 0x7ef140: the map for a master object's terrain restriction, or NULL
    // (none for no master object).
    TerrainRegionMap *findFor(RGE_Master_Static_Object *master);
    // 0x7ef720: a map for a restriction, unless one answers for it already.
    void add(std::vector<TerrainAccessibility> *restriction);
    // 0x7ef820: a map for a master object's terrain restriction (none for
    // no master object).
    void addFor(RGE_Master_Static_Object *master);
    // 0x7ef8f0: what the obstruction manager calls when an area changes,
    // with the maps it was given (none: nothing).
    static void onObstructionChanged(TerrainRegionMaps *maps, int x0, int y0, int x1, int y1);
    // 0x7f1330: every map updated over a changed area.
    void update(int x0, int y0, int x1, int y1);

    TerrainRegionMap **m_maps;          // +0x0
    int m_count;                        // +0x4
    class BaseWorld *m_world;           // +0x8
};


// The list of tasks the world reads (TRIBE_Task_List): task.h.

// The order of the set of units at +0x190 (by their address; the
// comparison is not seen yet).
struct DlcPackageUnitOrder {
    bool operator()(const ref_ptr<DlcPackageUnit> &a, const ref_ptr<DlcPackageUnit> &b) const
    {
        return a.pointer < b.pointer;
    }
};

// The active sprites' pool (aspritelist.h's RGE_Active_Sprite_Node_Manager, at 0xddeec0):
// the world makes it (createActiveSpriteNodeManager, 0x82e9a0) and its destructor
// ends it (0x82f7d0).
void createActiveSpriteNodeManager();
void destroyActiveSpriteNodeManager();

// The settings of a player of the world (0x1c bytes; class not known):
// what Game's 0x629140 makes of the comm handler's players for a new game,
// and the world's slot 30 makes its players of. The destructor is the
// compiler's (its vector's, 0x72a770, lies in this file).
struct WorldPlayerSettings {
    // 0x628c10 (in game/game.cpp): no kind (-1), no comm player, no colour
    // and no index (-1), no civilization.
    WorldPlayerSettings();
    // Inline (makeWorldPlayerSettings expands it for Gaia's).
    WorldPlayerSettings(int kind, int color, const ref_ptr<RefCounted> &civilization, int index)
        : m_type(kind), m_color(color), m_civilization(civilization), m_index(index)
    {
    }
    // Inline (the scenario editor's settings, 0x6294a0, construct them in
    // place with it: its copy in the vector's 0x628b70).
    WorldPlayerSettings(int kind, ref_ptr<RefCounted> civilization, int color, int index)
        : m_type(kind), m_color(color), m_civilization(static_cast<ref_ptr<RefCounted> &&>(civilization)),
          m_index(index)
    {
    }
    // 0x6296b0 (in game/game.cpp, where its code lies): the player's name,
    // its comm players' names joined, or "Scenario Editor Phantom" and
    // "Gaia" for the two kinds without one. The world player's constructor
    // takes it.
    String getName() const;

    int m_type;                        // +0x0, the kind of player (0 a phantom, 1 a person, 2 Gaia, 3 a computer)
    std::vector<CommPlayer *> m_commPlayers;  // +0x4, its comm players
    int m_color;                       // +0x10, its colour
    ref_ptr<RefCounted> m_civilization;       // +0x14, its civilization
    int m_index;                       // +0x18, its index among the world's players
};

// 0x629140 (in game/game.cpp, a free function among the code in front of
// Game's): the settings of the world's players for a new game: Gaia's, then
// one for each place of the game options' players a person or a computer
// plays, with its comm players, colour and civilization.
std::vector<WorldPlayerSettings> makeWorldPlayerSettings(CommHandler *comm);
// 0x6294a0 (in game/game.cpp, after makeWorldPlayerSettings): the settings
// of the scenario editor's players, for a scenario (BaseWorld's slot 5):
// Gaia's, then a phantom (kind 0) for each of the eight places, with the
// scenario's colour and civilization of the place.
// Its scenario comes as a one-pointer class taken by value: the caller
// (BaseWorld::loadOrCreateScenarioEditorScenario, 0x72f7d0) builds it in
// the stack slot debug_srand's call leaves. The name is ours.
struct ScenarioEditorScenario {
    ScenarioEditorScenario(class TribeScenario *scenario) : pointer(scenario) {}
    class TribeScenario *pointer;
};
std::vector<WorldPlayerSettings> makeScenarioEditorPlayerSettings(CommHandler *comm, ScenarioEditorScenario scenario);
// 0x6298d0 (in game/game.cpp, after makeWorldPlayerSettings's code):
// whether a computer (kind 3) plays one of the players' settings
// (World::createPlayers asks). It takes the vector in ecx: __fastcall gives
// the same call. The name is ours.
bool __fastcall hasComputerPlayer(const std::vector<WorldPlayerSettings> &settings);

// What a random map's script tells the computer players and where the
// players start (0xdd9f88; pathsys.cpp's code; class not known, it has no
// virtual table: the name is ours, PathingSystem by RTTI is the grid at
// 0xafda20): the world's new game gives it each player's start (0x803000:
// the place as floats, and the highest player).
class RandomMapInfo {
public:
    // 0x8022b0: no starts, then reset (the static initialiser 524 makes
    // g_randomMapInfo so, pathsys.cpp).
    RandomMapInfo();
    // 0x803000: a player's start (none for Gaia, 0), kept as floats; the
    // highest player given one is kept too.
    void setPlayerStart(int player, int x, int y);
    // 0x802710: tells the computer players' AI the map's kind and styles,
    // once a random map's script is read: the symbol of the kind
    // ("ARABIA-MAP" and the others) and UP-NOMAD-STYLE, UP-MICHI-STYLE,
    // UP-EXTRA-STYLE and TEAM-TOGETHER (pathsys.cpp).
    void defineAiSymbols(class AIExpert *ai);
    // 0x802550: for each player with a start that has allies on both sides
    // of it about the map's middle (by the angles of their starts: the
    // pocket), m_inPocket set and a computer's symbol UP-POCKET-POSITION;
    // nothing once +0x8 is set.
    void definePocketPositions(class World *world, class AIExpert *ai);
    // pathsys.cpp: its reset for a new game (0x802fa0) and the setters it
    // calls (0x461000 and 0x46b500 are the linker's one copies of identical
    // setters of other classes).
    void reset();
    // The script's `ai_info_map_type` sets the first four.
    void setAiMapType(int value);
    void setNomadStyle(bool value);
    void setMichiStyle(bool value);
    void setExtraStyle(bool value);
    // 0x8028e0 (the AI's up-send-scout's position 6): a place toward a
    // player's enemies. The middle of the starts of the player and its
    // allies seen from the map's middle, and the angles of the allies' own
    // starts from it (those not in a pocket) apart from that of the way
    // from the middle; the two places as far from the middle as that way
    // is long, that angle on either side of it, and the one nearer the
    // player's start taken. Nothing (and none) when a player of the starts
    // is past the world's.
    void findScoutPlace(class World *world, WorldPlayerIndexIncludingGaia player, float *x, float *y);

    // +0x0 to +0x9: what a random map's script tells (0xdd9f88 on).
    int m_aiMapType;                    // +0x0, the kind of map the AI is told (9 Arabia...)
    bool m_nomadStyle;                  // +0x4 (0xdd9f8c): the world's new game tests it with map 33
    bool m_michiStyle;                  // +0x5
    bool m_extraStyle;                  // +0x6
    bool m_teamTogether;                // +0x7, grouped_by_team (random_placement clears it)
    bool m_randomizePositions;                       // +0x8
    bool m_nomadResources;              // +0x9 (0xdd9f91), nomad_resources
    char unk_0xa[2];
    // +0xc: each player's start (x, y and a third float), the first
    // player's first (setPlayerStart).
    float m_playerStarts[8][3];
    // +0x6c: whether each player (the first player's first) has allies on
    // both sides of it about the map's middle (definePocketPositions).
    bool m_inPocket[8];
    int m_highestStartPlayer;           // +0x74, the highest player given a start
};
extern RandomMapInfo g_randomMapInfo;

// A vector of three floats (the pathing system's code; the name is ours).
// Both operators are out of line (they write a static at 0xdda000 and
// return a copy of it).
struct Vector3 {
    Vector3() : x(0.0f), y(0.0f), z(0.0f) {}
    Vector3(float x, float y, float z) : x(x), y(y), z(z) {}
    Vector3 operator*(float scale) const;               // 0x803130
    Vector3 operator-(const Vector3 &other) const;      // 0x803190
    // Inline (unoptimised code calls the copy 0x8023b0; 0x8023f0 is
    // operator+='s, below).
    Vector3 &operator*=(float scale)
    {
        x *= scale;
        y *= scale;
        z *= scale;
        return *this;
    }
    Vector3 operator+(const Vector3 &other) const;      // 0x803250
    Vector3 operator-() const;                          // 0x8031f0
    Vector3 operator/(float divisor) const;             // 0x8032b0
    // This x other.
    Vector3 cross(const Vector3 &other) const;          // 0x8030a0
    // The angle (radians, 0 to pi) to another, both of length 1 (pi / 2
    // for a dot product within 1e-7 of 0; game/pathsys.cpp).
    float angleTo(const Vector3 &other) const;          // 0x803360
    // The distance to the line through a point along a direction (0x803420),
    // and to the line through two points with whether it lies between them
    // (0x8034d0).
    float distanceToLine(const Vector3 &origin, const Vector3 &direction) const;
    float distanceToSegment(const Vector3 &start, const Vector3 &end, int *between) const;
    // The square of the distance to another (game/pathsys.cpp).
    float distanceSquared(const Vector3 &other) const;  // 0x8035c0
    // Made of length 1 (0x7e2c00, in group.cpp's code; no test for 0).
    void normalize();
    // Its length (inline: the path's length and the pathing system's
    // distances expand it).
    float length() const { return (float)sqrt(x * x + y * y + z * z); }
    // Added in place (inline: the group's update sums its units' places).
    Vector3 &operator+=(const Vector3 &other)
    {
        x += other.x;
        y += other.y;
        z += other.z;
        return *this;
    }
    // Taken away in place (inline: the group's formations shift their
    // lines).
    Vector3 &operator-=(const Vector3 &other)
    {
        x -= other.x;
        y -= other.y;
        z -= other.z;
        return *this;
    }

    float x;
    float y;
    float z;
};
// A vector scaled, the scale first (0x803040; the same static).
Vector3 operator*(float scale, const Vector3 &vector);

// A player of BaseWorld::placeTeams (0x18 bytes; class not known; its
// table holds nine, by player).
struct WorldTeamPlace {
    int m_team;                         // +0x0, the team less 1, -1 for a player that does not play
    Vector3 m_start;                    // +0x4, the player's start (x, y)
    unsigned short m_position;          // +0x10, the position chosen (1 to 9), 0 for none, 10 for the others
    bool m_placed;                      // +0x12, its place settled (or it does not play)
    bool m_plays;                       // +0x13, it takes its new start
    float m_distance;                   // +0x14, the square of its distance to the team's first (0x72b330)
};

// A tile kept in the pathing system's heap (8 bytes; the name is ours): the
// tile and its cost (what it took to get there and what is left, as
// heuristicCost estimates it).
struct PathingHeapEntry {
    unsigned short x;                   // +0x0
    unsigned short y;                   // +0x2
    int cost;                           // +0x4
};

// The pathing system (PathingSystem, by RTTI; pathsys.cpp; 0xafda20, near 3
// MB): a search over the tiles of the map (of 480 x 480 tiles at most, the
// largest map; by x, then y) for the objects the maps of regions and the
// short pather do not take (findPath, 0x8007f0).
class PathingSystem {
public:
    // 0x7ffb10: made for a size, a map and a world (the global: 480 x 480,
    // none), with the cost of each number of diagonal steps
    // (0xafd2a0) worked out.
    PathingSystem(int width, int height, int unk, RGE_Map *map, class BaseWorld *world);
    // Slot 0 (0x7ffc40; 0x7ffc50 deletes it): nothing to let go.
    virtual ~PathingSystem();
    // 0x801990: set up for a map (its width and height, else the ones given)
    // and the world: every table's word -1.
    bool initialize(int width, int height, RGE_Map *map, class BaseWorld *world);
    // 0x8007f0 (canReachPlace and canReach call it): whether an object finds
    // a way from one tile to another (or to the target's tiles, by its
    // number, -1 for none; within the range of the place when asked to), by
    // an A* search over the tiles from the start (the tiles' kinds of ground
    // of its terrain restriction, the obstruction manager's tiles in the way
    // with the gates its owner may pass, and the objects standing there but
    // the ones of its group or of the list at +0x68 that move); with a
    // path given, the way into it (buildPath). Its length (the cost of the
    // tile reached) into `length`; false after a number of tiles (by the
    // distance, 0xaad420) or with none left, the nearest tile kept.
    // `player` and `avoid` are buildPath's (the player's objects next to the
    // way); `avoid` other than -1 also lets it go where it is in the way,
    // when none of the player's objects stands next to it.
    bool findPath(int fromX, int fromY, int toX, int toY, class RGE_Moving_Object *object, float range,
                  int targetId, float *length, int player, int avoid, UnitPath *path, char toRange);
    // 0x7ffd70: the way found from the start into a path (the turns, from
    // the tile reached back by the ways each tile was entered, at the
    // object's height), with the player's objects next to it (-1 any;
    // with `avoid` other than -1) into m_nearIds; false when a point could
    // not be put in.
    bool buildPath(class RGE_Moving_Object *object, int fromX, int fromY, UnitPath *path, int player, int avoid);
    // 0x7fffe0: the objects buildPath found next to the way (m_nearIds,
    // from the one past the last down to the first) into an array, emptied
    // first, each once (a moving object's slot 116).
    void copyNearIds(ManagedArray<int> *ids);
    // 0x8005b0: the way a tile was entered (0 to 7) in this search, 0xff
    // for one not reached.
    unsigned char getDirection(int x, int y);
    // 0x801a20: whether an object with a height (its master's +0x3c above
    // 0) stands on a tile, but the ones of a list.
    bool isOccupied(int x, int y, int *ignored, int ignoredCount);
    // 0x801e90: the heap's entry of an index moved up to its place.
    void siftUp(int index);

    int m_width;                        // +0x4
    int m_height;                       // +0x8
    RGE_Map *m_map;                     // +0xc
    class BaseWorld *m_world;           // +0x10
    // +0x14: each tile's way it was entered (low 3 bits) and the search
    // that did (the high 5: m_generation); the reset writes words.
    union {
        unsigned char m_directions[480 * 480];
        int m_directionWords[0xe100];
    };
    int m_costs[480 * 480];             // +0x38414, each tile's cost
    // +0x119414: the heap of the tiles to look at, from 1 (0 holds the
    // lowest cost, below any other); the reset writes words.
    union {
        PathingHeapEntry m_heap[0x38401];
        int m_heapWords[0x70802];
    };
    int m_heapCount;                    // +0x2db41c
    int m_expanded;                     // +0x2db420, the tiles looked at in the last search
    unsigned char m_generation;         // +0x2db424, the search's mark (8 more each, from 0 again after 0xf0)
    int m_nearCount;                    // +0x2db428, of m_nearIds
    int m_nearIds[0x80];                // +0x2db42c, the objects buildPath found next to the way
    bool m_waterPassable;                  // +0x2db62c, water tiles let through the ground test; nothing in this tree sets it true
    int unk_0x2db630;                   // +0x2db630
};
extern PathingSystem g_pathingSystem;

// 0x801aa0 (pathsys.cpp): whether an object can reach a place within a
// range (of another object's, by its number, -1 for none; places are x,
// the height, y): by the maps of regions when asked to, then by the short
// pather within 10 tiles (its path's length into the pointer), else by the
// grid; 0 when it lies within a tile already or off the map. The moving
// objects' slots 113 and 114 ask it.
int canReachPlace(class RGE_Moving_Object *object, int targetId, Vector3 from, Vector3 to, float range,
                  float *length, int unk_0x30, int unk_0x34, char useRegions, int unk_0x3c, int unk_0x40);
// 0x8000d0 (pathsys.cpp): whether an object can reach another from a place
// to a place (x, the height, y) within a range (none for a target of class
// 0x21), by the maps of regions for its terrain restriction (into the path
// given, or one of its own; its length into `length`), else by the grid
// (0x8007f0, which takes the target's number: a target is needed then); 0
// off the map. The tactical AI's gatherers ask it.
int canReach(class RGE_Static_Object *object, class RGE_Static_Object *target, Vector3 from, Vector3 to,
             float range, float *length, int unk1, int unk2, int areaCount, struct TerrainArea *areas,
             UnitPath *path);
// 0x8003a0 (pathsys.cpp): whether an object can reach a place (x, y) from
// another (x, y) within a range: 0 off the map; by the maps of regions for
// its terrain restriction when asked to (1) and there is one (its path's
// length into `length`), else by the grid (0x8007f0, no target). The
// tactical AI's builders ask it with NULL, -1, -1 and 0 for a dock (45),
// else 1.
int canReachPoint(class RGE_Static_Object *object, float x, float y, float toX, float toY, float range,
                  float *length, int player, int avoid, char useRegions);
// 0x8005e0 (pathsys.cpp): the short way between two places (or to within a
// range of an object, by its number, -1 for none) for an object of a radius
// and a terrain restriction, the objects of a list ignored and those of
// another passed on to the obstruction manager's tests, into a path, by the
// obstruction manager's pathfinder (ShortPathFinder::findPath, whose results it
// returns: 0 or 1 when found); 0 already within the range of the target, 4
// with no path, a list given without its objects, or a place off the map.
int findShortPath(Vector3 *from, Vector3 *to, float radius, float range, int targetId, int *ignored,
                  int ignoredCount, int *others, int otherCount, UnitPath *path, int terrainRestriction,
                  int keepBounds, int player);

// The debugging log (0xdda27c) and its printf-like log, which does nothing
// in this build (0x44a090, the linker's one copy of empty functions).
class TDebuggingLog;
extern TDebuggingLog *g_debuggingLog;
void FUN_0044a090(TDebuggingLog *log, const char *format, ...);

// The invalid index of a world player (0xaab914, -1; game/settings/
// gameoptionsplayer.h).
extern WorldPlayerIndexIncludingGaia g_nullWorldPlayerIndex;

// A count the world's new game raises while it runs (0xaf2740).
extern int DAT_00af2740;

// The version of the data being read (0xaae3e8): FLT_MAX while the game's
// data file is read, a saved game's version while it is loaded (the world's
// 0x72f545, 0x730551, 0x7377a6 set it). Readers test it for the fields later
// versions added (a sprite's editor flag from 10.72).
extern float g_readVersion;
// The markers the players' saves write between their parts (11, 22, 33;
// game/baseworld.cpp's data, 0xaae3f3 to 0xaae3f5).
extern unsigned char g_writeMarker1;
extern unsigned char g_writeMarker2;
extern unsigned char g_writeMarker3;

// Defined in game/baseworld.cpp.

// The objects of the world by their id (0xde1160, the table at +0xe8), the
// value 0xaf4720 the constructor and slot 9 clear, the two the slot clears
// at its end (0xaf4724, 0xaf4728) and the file the destructor closes
// (0xaf472c).
extern void **DAT_00de1160;
extern int g_worldTurnCount;
extern int g_chapterPending;
extern int g_lastRecordedChatLine;
extern FILE *g_aiStatusLog;
// Thirteen numbers the world's new game clears (0xaf46ec).
extern int DAT_00af46ec[13];

class BaseWorld {
public:
    // 0x729360
    BaseWorld();
    // 0x729d90; slot 0 is the deleting destructor (0x72a540).
    virtual ~BaseWorld();
    // Slot 1 (0x72d1a0, which World does not override): the world's setup
    // for the content: takes it, opens its data set's package of resources
    // and reads the data set's data file (the mod's, when one replaces it),
    // which must start with "VER 5.7".
    virtual Result init(const ref_ptr<const DlcOptions> &dlcOptions, CommHandler *comm, bool unk);
    // Slot 2: a new game of the options, seen from a player's place
    // ("World: new_game"; World's 0x68ffd0 calls BaseWorld's 0x732ba0).
    // Game::startGame passes false for the flag.
    virtual Result new_game(const ref_ptr<GameOptions> &options, bool unk, WorldPlayerIndexIncludingGaia player);
    // Slot 3 (0x72f360): the load of a saved game, slot 4's counterpart
    // (the Definitive Edition's loadGame): the game's data let go (slot 9),
    // the file opened for reading, the world read through a stream on it
    // (slot 6, at the version of the file's header; the multiplayer load
    // for a file of kind 1) and the next autosave's name; with `replay`,
    // the comm handler's command log replays the file. Game::loadGame
    // passes whether the file is a recording (its extension's kind 2).
    virtual Result loadGame(const ref_ptr<SaveGameFileInfo> &file, bool replay);
    // Slot 4 (0x736f50, "Saving game"; the Definitive Edition's
    // saveGame): the game saved into a saved game's file: the file opened
    // for writing (its slot 3), the world written through a stream on it
    // (slot 33, the multiplayer save for a file of kind 1) and the file
    // closed; a file of kind 2 (a recording) then has the comm handler's
    // command log started on it. The game's save and autosave call it.
    virtual Result saveGame(const ref_ptr<SaveGameFileInfo> &file);
    // Slot 5 (0x72f7d0; the Definitive Edition's
    // loadOrCreateScenarioEditorScenario): the scenario editor's world: the
    // options' scenario's (its server's), else a new scenario, the seed
    // given (the commands' when 0), the editor's players for it, a new map
    // of the options' size filled with a terrain, the players made (slot
    // 30), the time and speed reset, the server's scenario read (slot 18),
    // then each player's slot 84, the whole map seen and the units checked.
    virtual Result loadOrCreateScenarioEditorScenario(const ref_ptr<GameOptions> &options, unsigned int seed,
                                                      unsigned char baseTerrain);
    // Slot 6 (0x730600): the world's part of a saved game read back, the
    // counterpart of slot 33 (the Definitive Edition's load). World's
    // (0x68df70) reads its own first and calls it.
    virtual Result load(Stream *stream, int mpSave);
    virtual void vfunc_7() {}           // 0x44a090, empty
    // Slot 8, 0x7385e0: tells each sound of the game's to stop (RGE_Sound's
    // stop, empty in this build).
    virtual void stopSounds();
    // Slot 9: the game's data let go of: the players, the map's objects, the
    // tables of objects by id, the world's time (0x72c6e0). The destructor
    // calls it; Game::startGame calls it when the new game has fewer than
    // two players.
    virtual void resetGame();
    // Slot 10 (0x738720): the world's turn (World's 0x699d30 calls it
    // first): the clock (the comm handler's cycle), a recording's or a
    // replay's records, each player's turn in order (the units' groups, its
    // slot 26, the sight its allies share meanwhile), the players' lists,
    // slot 13, the turn's random number, the AI log and the chat a
    // recording keeps. The status is what a replay goes on with (1 or 4 a
    // turn); a recording replaces it with its own. Returns the game's state
    // (+0x78), or 4 when a replay ends; GameScreen's turn (0x6c1cf0) tests
    // 1 and 4.
    virtual int update(int status);
    // Slot 11 (0x733d70): the game saved as the next autosave
    // (m_autosaveName); World's (0x696c70) shows the game screen's saving
    // message around it.
    virtual Result autoSave();
    // Slot 12 (0x4cc250, a getter folded with others'): the game's state,
    // +0x78 (the in-game menu tests it).
    virtual int getGameState() { return m_gameState; }
    // Slot 13 (0x72be70): the game's end checked each turn: a player that
    // has won (checkVictory) makes the others lose; else, under conquest,
    // with no player left playing, or with players lost and the rest one
    // allied team, they all win (+0x7c 1). Returns +0x78 (1 once over).
    virtual int checkGameOver();
    // Slot 14 (0x733d30): what the game's commands 0x17a2 and 0x17a3 turn
    // on and off: the sounds stopped when on.
    virtual void vfunc_14(bool on);
    // Slot 15 (0x739e90; World's 0x699f60): what each player sees by: its
    // own bits (and Gaia's kinds 1 and 2 their own extra ones), its allies'
    // with attribute 0x32's flag, everyone's with attribute 183, the
    // players seen through a player that shares; with attribute 209 (when
    // it has that many), a flare (0x2b9) at each town centre of every
    // player not allied both ways, once each. The game's map then redrawn
    // whole. The game's start does it once the world is checked, and the
    // attributes' setters when they change.
    virtual void updatePlayerVisibility();
    // Slot 16 (0x72aba0): an object put in the table of its id (+0xe8 or,
    // for a negative id, +0xf4), the table made twice as large (or a tenth
    // more than the id) when it is too small; 0 when that fails. An object
    // put over another while +0xd4 is set clears +0xd4 and has the other
    // one's 0x8b2530 called. Slot 17 (0x735860): the entry of an id
    // emptied; 0 for an id out of the tables.
    virtual int addObject(class RGE_Static_Object *object);
    virtual int removeObject(int id);
    // Slot 18: the world made of a scenario its game options' server
    // serves (0x72fcc0; World's 0x68dc00).
    virtual Result loadScenario(const ref_ptr<ScenarioServer> &server, bool unk);
    // Slot 19 (0x72da00; World's 0x68ceb0): the master player of a place
    // made of its type, and read (the Definitive Edition's init_player_type).
    virtual Result initPlayerType(Stream *stream, short index, int type);
    // Slot 20 (0x72d6c0): the master players: their number (two bytes into
    // an int), then each one's type (a byte) made by slot 19.
    virtual Result readMasterPlayers(Stream *stream);
    // Slots 21 to 28: the parts of the data file loadDatFile reads in turn
    // (21 "& numColorTables", 22 the terrains' restrictions, 23 "init_sounds()
    // begins", 24 "init_sprites() begins", 25 the map; 28 is given the comm
    // handler).
    virtual Result readColorTables(Stream *stream);                 // 0x72c050
    virtual Result readTerrainRestrictions(Stream *stream);         // 0x737e30
    virtual Result initSounds(Stream *stream, bool preload);        // 0x72dc20
    virtual Result initSprites(Stream *stream, bool unk);           // 0x72e190
    virtual Result createMap(Stream *stream) = 0;
    // Slot 26 (0x72cad0): the effects, read from the data file into a new
    // RGE_Effects at +0xbc.
    virtual Result initEffects(Stream *stream);
    // Slot 27 (0x732b40): slot 20's (the Definitive Edition's
    // master_player_init).
    virtual Result initMasterPlayers(Stream *stream);
    virtual void createCommands(CommHandler *comm) = 0;
    // Slot 29: reads the game's data from the data file's stream
    // ("loadDatFile() begins", 0x72ee50; World's 0x68d100).
    virtual Result loadDatFile(Stream *stream, CommHandler *comm, bool unk);
    // Slot 30: the world's players made of their settings (World's
    // 0x698e90).
    virtual void createPlayers(const std::vector<WorldPlayerSettings> &settings) = 0;
    // Slot 31 (0x49b080 here, the linker's one `return true`; World's
    // 0x68fde0): after a world is read, its objects' masters put right.
    // Out of line: World's calls it (the call is in the executable).
    virtual bool setupGaiaForScenario();
    // Slot 32, 0x7338c0: a new scenario, then the random map made for the
    // game options by the map (its slot 11) at its own size, for the
    // world's players; each step's random number logged. The second
    // argument is not read.
    virtual Result generateMap(GameOptions *options, bool unk);
    // Slot 33 (0x735a00): the world's part of a saved game (the Definitive
    // Edition's save): its times and numbers, the map, the players, the
    // scenario, the names of the players, the commands, the groups and the
    // paths; `mpSave` adds what a multiplayer game keeps. World's
    // (0x697800) writes its own first and calls it.
    virtual Result save(Stream *outfile, int mpSave);
    // Slot 34 (0x737850): the map of a scenario read, for a number of
    // players (the Definitive Edition's scenario_make_map).
    virtual Result scenario_make_map(Stream *infile, WorldPlayerIndexIncludingGaia numPlayers);
    // Slot 35 (0x7340a0; World's 0x696d10): a scenario's map, players and
    // objects read (the Definitive Edition's readScenario). `version` is the
    // four characters of the scenario's version, as an int. With
    // `forRandomMap` the objects' players go to the dummy player (+0x164),
    // and the players' second part and the AIs' set-up are left out.
    virtual Result readScenario(Stream *infile, int version, bool forRandomMap);
    // Slot 36 (0x43c7b0 here, nothing; World's 0x68fbc0): the world's part
    // of the AI log, the first time with 1.
    virtual void writeAILog(FILE *file, int first) {}

    // 0x72bb00: a failure listing the units the world has that its packages
    // do not allow, and those they do not know, when there are any
    // ("Attempt to access invalid units.").
    Result checkUnits();
    // 0x737280: the groups' part of a saved game (the Definitive
    // Edition's saveUnitGroups): their count, their numbers' counter, then
    // each group's save.
    Result saveUnitGroups(Stream *file);
    // 0x737500: a recorded game's chapter written to the log's file where
    // it stands: two zeros as they are (the chapter's size and the next
    // chapter's place, which the command log fills in), then, through the
    // compressor, a saved game's header of the comm handler's options and
    // the world's save at the header's version (not a multiplayer save).
    Result writeChapter(const ref_ptr<RgeFile> &file);
    // 0x72cda0: the rules of the scenario its game options' server serves,
    // none without options or a server.
    ref_ptr<DlcCampaignScenario> getScenarioRules();
    // 0x72cc30: the game options of the comm handler's host state.
    GameOptions *getGameOptions();
    // 0x72ce80: the game's speed (+0x16c) by the frame rate control's
    // normal speed ratio, returned unrounded (x87.h: a double in the
    // browser; its callers that compute on round once, as the executable).
    X87Float getTimeScale();
    // 0x72cea0: the game's speed (+0x16c) itself.
    float getSpeed();
    // 0x72d150: the world's time moved on by an amount, logged
    // ("incrementWorldTime by %d to %d") with the place of the call.
    void advanceWorldTime(unsigned int amount, const char *file, int line);
    // Inline: the player the world is seen from (+0x174), NULL for none.
    // The compiler kept a copy out of line (0x6866b0, among the send
    // message dialog's code) and calls it once in slot 10.
    WorldPlayer *getViewPlayer()
    {
        if (g_nullWorldPlayerIndex.m_value == m_localPlayerIndex)
            return NULL;
        return m_players[m_localPlayerIndex].get();
    }
    // Inline: a player by its index (no test; the copy out of line is
    // 0x802ed0, which unoptimised code calls).
    WorldPlayer *getPlayer(WorldPlayerIndexIncludingGaia index) { return m_players[index.m_value].get(); }
    // 0x72cc40: the players a computer plays
    // (isComputer), in their order; the comm handler's change of host
    // (0x57ea40) has each set its AI up again (0x743230).
    std::vector<WorldPlayer *> getComputerPlayers();
    // 0x739b30 (slot 10 calls it before the players' turns): the groups of
    // units (+0x48) merged with those they may merge with (their +0xe4)
    // that are within 3 of them on the ground (and, for a player that
    // breaks its formations by speed, of a speed within 0.2), when the two
    // hold 60 units at most; logged to "Main" otherwise.
    void mergeUnitGroups();
    // 0x72cd80: the player at +0x1e0, whose turn the computer players'
    // tactical AI runs.
    WorldPlayerIndexIncludingGaia getAITurnPlayer();
    // 0x72cf40: with `find`, the index of the player that
    // getPlayerByScenarioIndex finds for an index, else, or with none
    // found, the invalid index (g_nullWorldPlayerIndex). The victory conditions' load
    // maps their points' players through it.
    WorldPlayerIndexIncludingGaia findPlayerIndexByScenarioIndex(WorldPlayerIndexIncludingGaia index, bool find);
    // 0x72ada0: after a scenario's players are read: unless the game has the
    // full tech tree or the scenario's rule 2 is set, each player's allies'
    // team bonuses; then the scenario's rules for each of `count` players.
    // The count comes by value as a small class (the callers build it in
    // place on the stack); the index type is our guess at it.
    void applyScenarioPlayers(WorldPlayerIndexIncludingGaia count);
    // 0x72ed70: whether a class of objects is one a civilization's masters
    // do not replace for Gaia (5, 9, 10, 11, 14, 31, 34 and 41).
    static bool isClassKeptForGaia(short objectClass);
    // 0x72cf80: the player of a scenario's player (0 for gaia, the first
    // player; else the last whose slot 85 is the index less one), NULL for
    // none.
    WorldPlayer *getPlayerByScenarioIndex(WorldPlayerIndexIncludingGaia index);
    // What the tactical AI's runSteps reads: the time left for the computer
    // players' turns (+0x1dc; 0x540e60, the linker's one body with a getter
    // of the game's), the time (0x72cd70: TimeSystem::GetMilliseconds), some
    // of the time left spent (0x73a4b0: +0x1dc less it, 0 at least), and
    // the turn passed on to the next computer player after +0x1e0 (0x7379b0;
    // none counts as 0; it stays when there is no other).
    unsigned int getAITimeLeft();
    unsigned int getTime();
    void spendAITime(unsigned int time);
    void passAITurn();
    // 0x72ed20: g_pathingSystem initialized with the map, when there is one.
    int initPathingSystem();
    // 0x72ee30: whether +0x100 is the player (whose units' AI has its turn
    // this update).
    int isPlayerTurn(int player);
    // 0x72d0b0: the player's entry of +0x104 (the time its units' AI is
    // given).
    int getPlayerTimeDelta(int player);
    // 0x72d090: the world's time step in seconds (+0xe4; 0xaad418 instead
    // while 0xaeefa0 is set).
    float getWorldTimeDeltaSeconds();
    // 0x72d610: a new scenario of the world's content in place of the
    // world's.
    void newScenario();
    // 0x735960: before a map is filled: the world's time back to 0 and its
    // counters cleared. 0x7359d0: after it, each player's 0x751360.
    void beginMapChange();
    void endMapChange();
    // 0x72edd0: whether a recorded game is replayed (the comm handler's
    // command log's). 0x72ee00: whether the game is watched rather than
    // played: by a spectator, or in a replay (a view may then follow a
    // unit).
    bool isInReplay();
    bool isWatching();
    // 0x72ede0: whether this computer's player only watches (a spectator):
    // the view then follows the commands of its own player too.
    bool isLocalPlayerSpectator();
    // 0x72b070: a team game's players placed together, from their teams
    // (by player) and the number of the teams (or players without one):
    // each player that plays with its team, its start and its chosen
    // position (at most 9; 0 for none); when one chose a position, the
    // others take 10 and placeTeamsByPosition places them, else
    // placeTeamsFromCorners does; the
    // players placed take their new starts and positions.
    void placeTeams(int *teams, unsigned int teamCount);
    // placeTeams' two ways over its table of the players (by player; the
    // number of the teams and of the players that play): with chosen
    // positions (0x72b330; `players` unused) the lowest positions start the
    // teams, without (0x72b700) the corners of the map do.
    void placeTeamsByPosition(struct WorldTeamPlace *places, int teamCount, int players);
    void placeTeamsFromCorners(struct WorldTeamPlace *places, int teamCount, int players);
    // 0x737ae0: each player's resetColor().
    void resetPlayerColors();
    // 0x732af0: each player sees the whole map (0x755120).
    void seeAll();
    // 0x733bf0: the object of an id (a negative id in the table at +0xf4,
    // a positive one in +0xe8), NULL for none.
    class RGE_Static_Object *getObject(int id);
    // 0x733c40: the number of the first object of a class (its master's
    // +0x16) on a tile, -1 for none or off the map; the tile's count of
    // objects into `count` (0 off the map). A player (-1 for any) keeps to
    // its objects, or with `otherPlayers` to the others'.
    int findObjectOfClassAt(int player, int objectClass, int x, int y, unsigned int *count, int otherPlayers);
    // 0x733d00 (the moving objects' slot 131 calls it): the path of a
    // number (+0x8) on the list at +0xc, NULL for none or -1.
    UnitPath *findPath(int number);
    // 0x735680: an object of a class (10 to 60, 25 for a doppleganger) to
    // use again, taken from the head of the class's list; NULL for none
    // (the master objects' make_new_obj ask for one).
    class RGE_Static_Object *getRecycledObject(unsigned char type);
    // 0x735750: an object of a class kept to be used again (added to the
    // class's list); false for a class not kept.
    bool keepForRecycling(unsigned char type, class RGE_Static_Object *object);
    // 0x72ceb0: the id of a new object: the next free one in the table at
    // +0xe8, from +0x17c on (or +0xd0 while +0xd4 is set).
    int getNextObjectId();
    // 0x72d110: the id of a new object kept out of the table, counting down
    // from +0xcc (or +0xd0 while +0xd4 is set, which also moves +0xcc below
    // it).
    int getNextNegativeObjectId();
    // 0x73a4e0: an object of a master (by its id) is made: a unit none of
    // the world's packages bring goes into +0x190 when another package of
    // the data set brings it, else its id into +0x198 (checkUnits reports
    // both).
    void recordInvalidUnit(int masterId);
    // 0x72cf10: the group of units of a number, NULL for none (or -1).
    BUnitGroup *getUnitGroup(int number);
    // 0x72cbb0: the first object standing on a tile of the map that is a
    // player's (by its index, -1 any), NULL for none, off the map, or an
    // empty entry met first (the pathing system's search, pathsys.cpp).
    class RGE_Static_Object *getObjectAt(int player, int x, int y);
    // 0x72ca60: the group of a number taken out of the list and deleted
    // (its virtual destructor); 0 when there is none. 0x72c4f0: the group
    // the units of a list (their ids) all belong to (their +0x84), -1 when
    // one is in none or in another than the first unit's (units not in the
    // world skipped; the first unit's group taken only from the list's first
    // entry).
    int deleteUnitGroup(int number);
    int findCommonGroup(int *units, int count);
    // 0x72c600: a new group of units put at the end of the list; with
    // `numbered` (1) given the next number (+0x50) and counted (+0x4c).
    // NULL when it could not be made.
    BUnitGroup *newUnitGroup(int numbered);
    // A new path put at the end of the list at +0xc (numbered from +0x44,
    // its +0x10 the world's time; 0x72c560), and a path taken out of that
    // list and deleted (0x72ca20; 0 for NULL).
    UnitPath *newPath();
    int deletePath(UnitPath *path);
    // 0x72c9c0: the path of a number (above 0) taken out of the list and
    // deleted; 0 when there is none. The world's load passes 0 when a
    // path cannot be read, which deletes nothing.
    int deletePathByNumber(int number);
    // 0x72ffe0: the groups' part of a saved game read back, what
    // saveUnitGroups wrote: from version 9.64, their count and the
    // counter of their numbers, then each group made (not numbered) and
    // read; nothing before.
    Result loadUnitGroups(Stream *file);
    // 0x7301e0: writeChapter's chapter read back where the file stands:
    // the world cleared as loadGame clears it (the tactical AI's turn, the
    // thirteen numbers; not reset), the two numbers read as they are, then
    // the header (of the file's extension) and the world at its version.
    Result readChapter(const ref_ptr<RgeFile> &file);
    // 0x7358c0: frees the entries of the list at +0xc, leaving the head,
    // and its count.
    void clearList();
    // 0x735910: deletes the entries of the list the object at +0x48 heads,
    // and its count.
    void clearUnitGroups();
    // 0x738610: gives each player but Gaia its place in the scenario from
    // +0x1e8 (the ones it has), and empties that list.
    void applyScenarioPlayerIndexes();
    // 0x737ba0: the places in the scenario shuffled: those kept in +0x1e8
    // given first (as slot 9 does), then +0x1e8 holds each player's place
    // (but Gaia's) and the players take the places 0 to count-1 in a random
    // order (std::random_shuffle). Slot 35 (0x7340a0) passes the scenario,
    // which is not used. Both come by value as small classes the caller
    // builds in place on the stack: the count is a scenario place, as in the
    // Definitive Edition; the scenario's wrapper is our guess.
    void shuffleScenarioPlayerIndexes(ScenarioPlayerIndexNoGaia count, std::reference_wrapper<TribeScenario> scenario);
    // 0x737a40: sets +0x16c.
    void setSpeed(float value);
    // 0x737a60: sets the world's time, logged ("setWorldTime: %d") with the
    // place of the call.
    void setWorldTime(unsigned int time, const char *file, int line);
    // The fog of war of its map (+0x84) on or off (0x737aa0), and the
    // map's visible flag (0x737ac0); nothing without a map.
    void setFogOfWar(bool on);
    void setMapVisible(bool visible);
    // Its map's fog flag, false without a map (0x72d0d0), and its visible
    // flag, true without one (0x72d0f0).
    unsigned char getFogOfWar();
    unsigned char getMapVisible();

    int m_aiExpertCrc;                                    // +0x4, World's constructor clears it
    int m_allianceLocked;                                    // +0x8
    UnitPath m_list;                             // +0xc
    int m_listCount;                                // +0x40
    int m_pathCounter;                                   // +0x44, 1
    BUnitGroup *m_unitGroups;                          // +0x48
    int m_unitGroupCount;                                   // +0x4c, +0x48's list's count
    int m_unitGroupCounter;                                   // +0x50, 1
    GroupAttackPlanner *m_groupAttackPlanner;                          // +0x54
    int unk_0x58;                                   // +0x58
    int unk_0x5c;                                   // +0x5c
    int unk_0x60;                                   // +0x60
    CommHandler *m_comm;                            // +0x64, loadDatFile's
    int m_oldWorldTime;                                   // +0x68
    int m_worldTimeDelta;                                   // +0x6c
    int m_timer;                                   // +0x70
    unsigned int m_oldTime;                          // +0x74, the time of the last turn (old_time)
    int m_gameState;                                   // +0x78, 2 until a game is on
    // +0x7c: how the game was won (World::checkGameOver: 0x65 the relics, 0x66
    // a wonder, 0x67 the score), 0 for none.
    unsigned char m_victoryKind;
    int m_lastChapterTime;                                   // +0x80
    // +0x84, the map; the world deletes it (through its virtual destructor)
    // when it has tiles.
    RGE_Map *m_map;
    // +0x88, the sounds (RGE_Sound, slot 23), which the map and the task
    // lists are given.
    std::vector<ref_ptr<RefCounted>> m_sounds;
    std::vector<ref_ptr<RGE_Sprite>> m_sprites;      // +0x94, slot 24's; a sprite's number is its index
    std::vector<ref_ptr<RGE_Color_Table>> m_colorTables;   // +0xa0, the players' colours (slot 21)
    WorldPlayerKinds *m_playerKinds;                          // +0xac
    std::vector<RGE_Master_Player *> m_masterPlayers;      // +0xb0, owned: the master players, one for each civilization
    RGE_Effects *m_effects;                         // +0xbc, the data's effects (initEffects)
    RGE_Command *m_commands;                          // +0xc0
    ParticleSystem *m_particleSystem;                          // +0xc4
    TerrainRegionMaps *m_regionMaps;                // +0xc8
    int m_nextNegativeObjectId;                                   // +0xcc, -2 for none
    int m_presetObjectId;                                   // +0xd0
    bool m_usePresetObjectId;                                  // +0xd4
    // +0xd8 to +0xe0: where the sounds of the map are heard from, and the
    // scale of a distance to a sound's pan (the particles' sounds, 0x845e80)
    float m_soundListenerX;                                 // +0xd8
    float m_soundListenerY;                                 // +0xdc
    float m_soundPanScale;                                 // +0xe0
    float m_worldTimeDeltaSeconds;                                 // +0xe4, what Gaia's slot 26 adds to its +0x270c
    // The tables of the objects by their id: 10,000 entries and 1,000 (the
    // first is also 0xde1160).
    void **m_objects;                               // +0xe8
    int m_enteredObjectCount;                                   // +0xec, the objects entered
    int m_objectCount;                              // +0xf0, m_objects' size (10,000 first)
    void **m_negativeObjects;                       // +0xf4
    int m_enteredNegativeObjectCount;                                   // +0xf8, the objects entered
    int m_negativeObjectCount;                      // +0xfc, m_negativeObjects' size (1,000 first)
    int unk_0x100[10];                              // +0x100, the player's turn, then nine time deltas: TODO(decomp) two members
    RGE_Object_List *m_objectLists[7];              // +0x128
    // +0x144, the name of the next autosave ("Auto-save <month>-<day>-<year>
    // <number><extension>"), and +0x150 its number, the first free one.
    String m_autosaveName;
    long m_autosaveNumber;
    int m_autosaveTimer;                                  // +0x154
    RGE_Task_List **m_taskLists;                    // +0x158
    int m_taskListCount;                            // +0x15c
    float m_playerGameVersion;                                // +0x160, 1.14
    // +0x164, a player of the settings' first (World's createPlayers: Gaia's
    // settings), kept apart from the world's players.
    std::shared_ptr<WorldPlayer> m_dummyPlayer;
    float m_gameSpeed;                                // +0x16c
    // +0x170, the content the game may use; the destructor closes its data
    // set's package of resources.
    ref_ptr<const DlcOptions> m_dlcOptions;
    int m_localPlayerIndex;                                  // +0x174, a player's place (none, -1)
    unsigned long m_worldTime;                        // +0x178, the world's time, in milliseconds
    int m_nextObjectId;                                  // +0x17c
    // +0x180, the number of terrains the data file has: read as a short (its
    // upper half is the constructor's zero), and used as one.
    int m_terrainCount;
    // +0x184, its players by their index in the world (CommPlayer's
    // getWorldPlayer reads them).
    std::vector<std::shared_ptr<WorldPlayer>> m_players;
    // +0x190, the units the world has that its packages do not allow, and
    // +0x198 the ids of those the packages do not know (0x72bb00 lists
    // them).
    std::set<ref_ptr<DlcPackageUnit>, DlcPackageUnitOrder> m_invalidUnits;
    std::vector<int> m_unknownUnitIds;
    // +0x1a4, the units the world's packages bring, by their unit's id
    // (filled the first time 0x73a4e0 asks).
    std::vector<ref_ptr<DlcPackageUnit>> m_allowedUnits;
    // +0x1b0, the terrains' restrictions (slot 22): how accessible each
    // terrain is to each, +0x1bc each one's kinds of ground (1 water, 2
    // shore, 4 land: the kinds of the terrains it can use), +0x1c8 the
    // graphics of passing each terrain.
    std::vector<std::vector<TerrainAccessibility>> m_terrainRestrictions;
    std::vector<int> m_terrainRestrictionKinds;
    std::vector<std::vector<TerrainPassGraphic>> m_terrainPassGraphics;
    // +0x1d4, the last random number the world drew, logged (14 from the
    // constructor).
    int m_randomNumber;
    int m_aiTimePerTurn;                                  // +0x1d8
    int m_aiTimeLeft;                                  // +0x1dc
    int m_aiTurnPlayer;                                  // +0x1e0, a player's place (none, -1)
    // +0x1e4, the scenario of the game: a new one for each random map
    // (0x72d610), or the one loaded.
    ref_ptr<TribeScenario> m_scenario;
    // +0x1e8, the place in the scenario each player is to be given (by the
    // index of the world's player), applied and emptied by slot 9
    // (0x738610).
    std::vector<ScenarioPlayerIndexNoGaia> m_scenarioPlayerIndexes;
};

// Adds the category "BaseWorld" and its options to the command line
// (0x72ed50). The name is ours (game/baseworld.cpp says what it must sort
// between).
void installBaseWorldOptions(CommandLine *commandLine);

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(PathingSystem, m_width) == 0x4, "");
static_assert(offsetof(PathingSystem, m_directions) == 0x14, "");
static_assert(offsetof(PathingSystem, m_costs) == 0x38414, "");
static_assert(offsetof(PathingSystem, m_heap) == 0x119414, "");
static_assert(offsetof(PathingSystem, m_heapCount) == 0x2db41c, "");
static_assert(offsetof(PathingSystem, m_nearIds) == 0x2db42c, "");
static_assert(offsetof(PathingSystem, unk_0x2db630) == 0x2db630, "");
static_assert(sizeof(PathingSystem) == 0x2db634, "");
static_assert(offsetof(BaseWorld, m_list) == 0xc, "");
static_assert(sizeof(TerrainRegionCell) == 0x2, "");
static_assert(sizeof(TerrainRegionNode) == 0x2c, "");
static_assert(offsetof(TerrainRegionMap, m_free) == 0x70, "");
static_assert(offsetof(TerrainRegionMap, m_walls) == 0x134, "");
static_assert(sizeof(TerrainRegionMap) == 0x138, "");
static_assert(sizeof(TerrainWallSegment) == 0x1c, "");
static_assert(offsetof(TerrainRegionMap, m_world) == 0xa4, "");
static_assert(offsetof(TerrainRegionMap, m_gridWidths) == 0xb8, "");
static_assert(offsetof(TerrainRegionMap, m_width) == 0xf8, "");
static_assert(offsetof(TerrainRegionMap, m_updateMinX) == 0x108, "");
static_assert(offsetof(TerrainRegionMap, m_accessibility) == 0xac, "");
static_assert(sizeof(TerrainRegionMap) == 0x138, "");
static_assert(sizeof(TerrainRegionMaps) == 0xc, "");
static_assert(offsetof(BaseWorld, m_unitGroups) == 0x48, "");
static_assert(offsetof(BaseWorld, m_victoryKind) == 0x7c, "");
static_assert(offsetof(BaseWorld, m_map) == 0x84, "");
static_assert(offsetof(BaseWorld, m_playerKinds) == 0xac, "");
static_assert(offsetof(BaseWorld, m_usePresetObjectId) == 0xd4, "");
static_assert(offsetof(BaseWorld, m_objects) == 0xe8, "");
static_assert(offsetof(BaseWorld, m_objectLists) == 0x128, "");
static_assert(offsetof(BaseWorld, m_autosaveName) == 0x144, "");
static_assert(offsetof(BaseWorld, m_playerGameVersion) == 0x160, "");
static_assert(offsetof(BaseWorld, m_dummyPlayer) == 0x164, "");
static_assert(offsetof(BaseWorld, m_dlcOptions) == 0x170, "");
static_assert(offsetof(BaseWorld, m_worldTime) == 0x178, "");
static_assert(sizeof(WorldTeamPlace) == 0x18, "");
static_assert(offsetof(BaseWorld, m_players) == 0x184, "");
static_assert(offsetof(BaseWorld, m_invalidUnits) == 0x190, "");
static_assert(offsetof(BaseWorld, m_terrainPassGraphics) == 0x1c8, "");
static_assert(offsetof(BaseWorld, m_scenario) == 0x1e4, "");
static_assert(sizeof(BaseWorld) == 0x1f4, "");
static_assert(sizeof(WorldPlayerSettings) == 0x1c, "");
static_assert(sizeof(UnitPath) == 0x34, "");
static_assert(sizeof(ParticleSystem) == 0x10c, "");
static_assert(offsetof(ParticleSystem, m_bucketNow) == 0xfc, "");
static_assert(offsetof(SpriteParticle, m_sprite) == 0x28, "");
static_assert(offsetof(SpriteParticle, m_flags) == 0x44, "");
static_assert(sizeof(SpriteParticle) == 0x48, "");
static_assert(sizeof(SpriteParticleBlock) == 0x1c24, "");
static_assert(sizeof(RGE_Task_List) == 0xc, "");
#endif
