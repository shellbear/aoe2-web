// map.h: the map of a game's world (RGE_Map, by RTTI; TRIBE_Map, tmap.cpp,
// derives from it). Partly reconstructed: the class's layout as far as the
// functions written read it, and the making of a new map of a size
// (new_map, which the world's new game calls) with the functions it calls in
// map.cpp: the release of its paths' cache, of its tiles' sizes, their
// screen places, and the setup of its paths' cache.
//
// Original path: map.cpp, the path the file's checks pass (from 0x835160 on);
// that it has this header is assumed. The class name is from RTTI (vtable
// 0x9e594c, 15 slots). The Age of Empires names of the members (tile_width,
// elev_height, ...) are the original RGE_Map's; the names here follow them
// where the code shows the same use. Every other name is ours.

#pragma once

#include <stddef.h>

#include <memory>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "obstructionmanager.h"

class PlayerMapInfo;
class WorldPlayerIndexPhantomType;
typedef TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff> WorldPlayerIndexIncludingGaia;
class RGE_Random_Map_Module;
class BaseWorld;
class RGE_Object_List;
class SerializeStream;
class Stream;
class TShape;
template <class T>
struct StreamExchange;
class WorldPlayer;

// Not reconstructed yet.

// A tile of the map (RGE_Tile in Age of Empires; 0x24 bytes): its place on
// the screen, its terrain, its height and the objects on it.
struct RGE_Tile {
    int m_screenX;                      // +0x0
    int m_screenY;                      // +0x4
    unsigned char m_type;               // +0x8, the shape of its ground (a slope)
    unsigned char m_terrain;            // +0x9, its terrain (an index of the map's tile sets)
    unsigned char m_height;             // +0xa, the elevation
    unsigned char m_lastDrawnSeen;              // +0xb, 0xcc once a redraw is asked for
    char m_lastDrawnEdge;
    // +0xd, how the viewed player sees it: 0xf in sight, 0x80 explored
    // (vismap.cpp's 0x882530, 0x8827d0, 0x882e50)
    unsigned char m_seen;
    unsigned char m_redrawFlags;             // +0xe, what a redraw is asked for (the views pass 0x10)
    unsigned char unk_0xf;              // +0xf, bit 0: a neighbour of a higher draw level borders it (0x83aa50)
    unsigned char unk_0x10;             // +0x10
    unsigned char m_objectCount;        // +0x11, of m_objectArray's
    char m_lastDrawnBlend;                      // +0x12
    bool m_isDeletingObjects;                      // +0x13, an object leaving it does not tell the map
    RGE_Object_List *m_objects;         // +0x14, what stands on the tile
    // +0x18, the objects standing on it, m_objectCount of them (the region
    // maps' 0x7f11f0 reads their masters' classes).
    class RGE_Static_Object **m_objectArray;
    // +0x1c, the world's sprite particles on it (worldevents.cpp, the
    // world's +0xc4), at most 40 of them.
    struct SpriteParticle *m_particles;
    unsigned char m_particleCount;      // +0x20
    unsigned char unk_0x21;             // +0x21, 0xff for a new map
    char unk_0x22[0x2];
};

// A point of a building's outline, from its own tile (8 bytes; the
// Definitive Edition's UMV_Offset_Point); a list's first holds its count and
// its room.
struct UMV_Offset_Point {
    int m_x;                            // +0x0
    int m_y;                            // +0x4
};

// The size of a shape of the tiles (RGE_Tile_Size in Age of Empires; 6
// bytes): nineteen of them in the map, one for each slope.
struct RGE_Tile_Size {
    short m_width;                      // +0x0
    short m_height;                     // +0x2
    short m_deltaY;                     // +0x4
};

// A kind of border between terrains (0x5a0 bytes; the map's sixteen at
// +0x8c, "border_types"): whether it is used, its shape's file and resource,
// the shape loaded (0x83bdd0) and its sound, an index into the world's
// sounds until then.
struct RGE_Border_Type {
    unsigned char m_enabled;            // +0x0
    unsigned char unk_0x1;              // +0x1
    char m_name[13];                    // +0x2
    char m_fileName[13];                // +0xf, without the ".shp"
    int m_resourceId;                   // +0x1c
    TShape *m_shape;                    // +0x20
    void *m_sound;                      // +0x24, an index into the world's sounds, -1 for none, then the sound
    char unk_0x28[0x578];
};

// A terrain (RGE_Tile_Set in the Definitive Edition's reconstruction; 0x16c
// bytes, the map's table of them at +0x5d54). The names are the texts of its
// exchange (0x775640: "& pTileSet->loaded" ...), in the data file's order:
// checked against empires2_x2_p1.dat, 100 terrains of 552 bytes (Grass,
// Water, Beach...), with 100 borders each. Its sound is a number among the
// world's until the map is set up (0x83c8d0), its shape a number until
// loaded. The vector's resize value-initialises new entries (0x8350a0).
struct RGE_Tile_Set {
    unsigned char m_enabled;            // +0x0, "loaded"
    unsigned char m_random;             // +0x1
    char m_name[13];                    // +0x2
    char m_pictName[13];                // +0xf
    int m_resourceId;                   // +0x1c
    TShape *m_shape;                    // +0x20, deleted with the map
    void *m_sound;                      // +0x24, as a border's
    int m_drawLevel;                    // +0x28
    int m_drawClass;                    // +0x2c
    unsigned char m_mapHiColor;         // +0x30
    unsigned char m_mapMedColor;        // +0x31
    unsigned char m_mapLowColor;        // +0x32
    unsigned char m_mapLtCliffColor;    // +0x33
    unsigned char m_mapRtCliffColor;    // +0x34
    char m_passableTerrain;             // +0x35
    char m_impassableTerrain;           // +0x36
    unsigned char m_isAnimated;         // +0x37
    short m_animationFrames;            // +0x38
    short m_pauseFrames;                // +0x3a
    float m_interval;                   // +0x3c
    float m_pauseBetweenLoops;          // +0x40
    short m_frame;                      // +0x44
    short m_drawFrame;                  // +0x46
    float m_animateLast;                // +0x48
    unsigned char m_frameChanged;       // +0x4c
    unsigned char m_drawn;              // +0x4d
    RGE_Tile_Size m_tiles[19];          // +0x4e
    short m_terrainToDraw;              // +0xc0
    short m_rows;                       // +0xc2
    short m_cols;                       // +0xc4
    std::vector<short> mBorders;        // +0xc8, one for each terrain of the table
    short m_objTypes[30];               // +0xd4
    short m_objDensity[30];             // +0x110
    char m_objPlacementFlag[30];        // +0x14c
    short m_numObjType;                 // +0x16a
};

// The pools the tiles' arrays of objects come from, four of them in the map
// from +0x5b20 ("OL_Pool", 0x44 bytes each; class not known): an array of a
// tile holding n objects comes from the pool of m_poolOfCount[n], whose
// entries hold up to m_poolMaxCounts of that pool (2, 4, 12 and 250
// objects). A pool is a table of blocks of entries, a list of the entries
// given back, and the place of the next entry never given out. The map's
// 0x836700, 0x836730 and 0x836680 set one up, 0x836600 and 0x8365e0 take an
// entry and give it back.
struct ObjectListPool {
    int **m_buffers;                    // +0x0, m_count blocks
    int unk_0x4;                        // +0x4
    int *m_sizes;                       // +0x8, each block's number of entries
    int m_index;                        // +0xc
    int m_count;                        // +0x10
    int m_capacity;                     // +0x14, of both tables; 8 to start
    int *m_freeList;                    // +0x18, the entries given back, each the next's link
    int m_block;                        // +0x1c, the block of the next new entry, -1 for none
    int m_nextEntry;                    // +0x20, its index in that block
    int m_totalEntries;                       // +0x24
    int m_freeCount;                    // +0x28, the entries not in use
    int m_heapSize;                     // +0x2c, the entries of a new block
    int m_entrySize;                    // +0x30, an entry's ints: the most objects it holds
    int unk_0x34;                       // +0x34
    int unk_0x38;                       // +0x38
    int m_blocksAdded;                       // +0x3c, the blocks added
    int unk_0x40;                       // +0x40
};

// An entry of the map's dynamic tile cache at +0x5c38 (8 bytes, no
// destructor; class not known), and a node of its lists by the tiles'
// types (from +0x5c44): the tile it is used for, or once free the tile's
// entry (its objects' shape) it keeps.
struct TileCacheNode {
    void *m_owner;                      // +0x0
    TileCacheNode *m_next;              // +0x4
};



// An object of the map's copy (0x14 bytes; class not known): its master,
// its player, its facing and its place from the copy's corner.
struct MapCopyObject {
    int m_master;                       // +0x0
    int m_player;                       // +0x4
    float m_facing;                     // +0x8
    float m_x;                          // +0xc
    float m_y;                          // +0x10
};

// What the map keeps at +0x5af4 ("map_copy_data"; class not known): a
// rectangle of tiles copied (the editor's), with its objects; three blocks
// of memory, freed with it.
struct MapCopyData {
    int m_objectCount;                  // +0x0
    int m_width;                        // +0x4
    int m_height;                       // +0x8
    MapCopyObject *m_objects;       // +0xc, the objects
    unsigned char *m_terrains;            // +0x10, each tile's terrain, by rows
    unsigned char *m_heights;            // +0x14, each tile's height, by rows
};

// What the map makes at +0x5ae8 for itself: the zones of its tiles for each
// terrain restriction (zonemap.h).
class RGE_Zone_Map_List;

// What the players see of the map together (0xc bytes; class not known, the
// map's text calls it "unified_vis_map"; src/vismap.cpp): a word for each
// tile, the bits of the players that see it and have explored it, whose
// rows g_unifiedVisMapRows points at.
class UnifiedVisibleMap {
public:
    // 0x881e90: every tile's word cleared, and the rows pointed at it.
    UnifiedVisibleMap(int width, int height);
    // 0x8823d0: the rows emptied and the words freed.
    ~UnifiedVisibleMap();
    // 0x882430: the rows (g_unifiedVisMapRows) pointed at its words, the rest of
    // the 512 cleared.
    void setRows();
    // 0x882480: every tile's word or-ed with bits.
    void addBits(unsigned int bits);
    // 0x882d90: the bits taken off every tile's word.
    void removeBits(unsigned int bits);
    // 0x882dc0: every tile's word cleared.
    void clear();
    // 0x883530 (vismap.cpp; the world's load, 0x730600, sets it around a
    // read and clears it after): the global that stops every change of
    // what is seen (g_visibilityFrozen) set; its own words are not touched.
    void setFrozen(int frozen);
    // 0x8829a0: a checksum of the words: their sum plus the last of a
    // rotate-left-by-one-and-xor of each in turn (the synchroniser's
    // "Unified Vis Map Crc").
    unsigned long checksum();
    // 0x882ff0 (vismap.cpp): what a saved game keeps of it (the map's save,
    // 0x83e120, calls it): its size, then its words when it has tiles.
    Result save(Stream *stream);
    // 0x882a80 (vismap.cpp; the map's load, 0x83be70, calls
    // it): what save wrote; the words made anew (cleared) when the size
    // read differs, forgotten (not freed) for no tiles. The rows are not
    // pointed at them again.
    Result load(Stream *stream);

    int m_width;                        // +0x0
    int m_height;                       // +0x4
    unsigned int *m_tiles;              // +0x8
};
// Cleared when a map is made (0xde1190); explore_terrain and
// unexplore_terrain (vismap.cpp) test it.
extern int g_visibilityFrozen;

// A line of tiles of a shape of sight: its row, and its first and last
// column, from the shape's centre (unitmanager.cpp's tables; a list ends
// with the row 999).
struct TileSpan {
    int m_row;                          // +0x0
    int m_first;                        // +0x4
    int m_last;                         // +0x8
};
// The tiles a sight of each radius 0 to 20 covers around a tile (0xab78c0)
// and around a tile's corner, for objects of an even width (0xab7918).
extern TileSpan *g_sightCircles[21];
extern TileSpan *g_evenSightCircles[21];

// An object the unit manager lists (0xc bytes; 0x8818a0 copies it whole):
// its id and its tile (0x881070 clears +0x4; RGE_Combat_Object's
// new_location keeps the tile up to date).
struct UnitManagerEntry {
    int m_id;                           // +0x0
    // +0x4: the object's size in tiles (the search's hand-written way takes
    // it off the distance); in the search's buffers, the distance.
    unsigned char m_size;
    unsigned char m_player;             // +0x5, its owner (the search's index into the relations)
    short m_x;                          // +0x6
    short m_y;                          // +0x8
    short unk_0xa;                      // +0xa
};
// The objects of one class a player sees: an array that doubles when full
// (0x8818a0).
struct UnitManagerList {
    UnitManagerEntry *m_entries;       // +0x0
    short m_capacity;                   // +0x4
    short m_count;                      // +0x6
};

// What the map makes at +0x5af0 for the players (0x24 bytes; the data
// file's exchange calls it "unit_manager", its class name is not known;
// unitmanager.cpp): for each player and each object class (the map passes
// 0x40, one more is made) the objects of it the player sees, five work
// buffers, and a table of the radius of sight that reaches each tile of a
// 32 by 32 square. There is one: g_unitManager points at it.
class UnitManager {
public:
    // 0x880e40: the lists made for `players` players and `classes` + 1
    // classes, 0x20 entries each; the buffers (also kept at 0xde1168, their
    // counts at 0xde117c cleared) and the radius table made.
    UnitManager(int players, int classes);
    // 0x880f90: everything let go of, g_unitManager cleared.
    ~UnitManager();
    // 0x881160: the radius table made again: each tile of the square takes
    // the smallest radius whose sight (g_sightCircles) covers it, a tile none
    // covers its distance rounded.
    void setUpSightRadii();
    // 0x881290: the objects a player sees within a radius (15 at most) of a
    // tile, of a list of classes, copied into the buffers (0xde1168, 256
    // each) by the relation of their owners given (a player's +0x7c), with
    // their distance; their count. The unit AI's search (its slot 8) calls
    // it.
    int findObjects(int x, int y, int radius, int player, int *classes, int classCount, int *relations);
    // 0x8818a0: an object's change of who sees it (its id, its owner, its
    // tile, its size (+0x189), its master's class, the players' bits before
    // and now, the address of its +0x160): listed for each player that now
    // sees it, taken off for each that no longer does; a combat object's
    // destructor and moves call it.
    void updateObjectVisibility(int id, int player, int x, int y, int size, int objectClass, unsigned int before,
                      unsigned int now, UnitManagerEntry **entries);

    UnitManagerList **m_lists;         // +0x0, by player, then by class
    UnitManagerEntry *m_buffers[5];    // +0x4, 0xc00 bytes each
    int m_playerCount;                  // +0x18
    int m_listCount;                    // +0x1c
    unsigned char *m_sightRadii;        // +0x20, 32 rows of 32
};
// The unit manager (0xde1164), its buffers (0xde1168) and their counts
// (0xde117c); unitmanager.cpp.
extern UnitManager *g_unitManager;
extern UnitManagerEntry *g_foundObjects[5];
extern int g_foundObjectCounts[5];

// A terrain read or written with the size of the table it is in, its
// borders' count (0x775640, in map.cpp).
template <>
struct StreamExchange<RGE_Tile_Set> {
    static Result Do(unsigned int terrainTableSize, SerializeStream *pS, RGE_Tile_Set *value);
};

// Texts in blocks of memory (zonemap.cpp): two joined into a new block
// that replaces *joined's (0x82abd0); a copy of one replacing *text's
// (0x82ac70; NULL for none).
void joinText(char **joined, const char *first, const char *second);
void assignText(char **text, const char *source);

// Defined in map.cpp.

class RGE_Map {
public:
    // 0x834a10: the map of the data file: the part of it the data set holds
    // read (serialize) into the result, then, when that succeeded, no tiles
    // and no helpers yet, the terrains' and borders' sounds taken from the
    // world's (0x83c8d0, 0x83bdd0) and the borders' shapes loaded; with
    // `setup`, the rest of its data read (slot 1, its result dropped); the
    // tile caches empty.
    RGE_Map(Result *result, int terrainCount, unsigned int terrainTableSize, Stream *infile,
            std::vector<ref_ptr<RefCounted>> *sounds, bool setup);
    // 0x834de0: everything the map made let go of: its helpers, its tiles
    // and what stands on them, the terrains' and borders' shapes, the
    // obstruction manager, its copy and its object pools. Slot 0 is the
    // deleting destructor (0x835160).
    virtual ~RGE_Map();
    // Slot 1, 0x839a00: the rest of the map's data read from the data file,
    // the random maps' database into a new random map maker, whose failure is
    // the result (TRIBE_Map's 0x860850 makes its own kind).
    virtual Result readData(Stream *infile);
    // Slot 2, 0x83c7f0: the random maps' database made anew from its four
    // text files (the maps' list first; none of them is read here: the
    // constructor reads them, 0x5f2250) and kept; a success whatever came
    // of it. TRIBE_Map's (0x861860) makes its own kind. No caller found.
    virtual Result readTextData(const char *mapsFile, const char *landsFile, const char *terrainsFile,
                                const char *objectsFile);
    // Slot 3, 0x83a4c0: the terrain of the square of tiles `radius` around
    // a tile (cut to the map) set (setTileTerrain, no object ids); true.
    virtual bool paintTerrain(int x, int y, int radius, unsigned char terrain);
    // Slot 4, 0x83a560: slot 3 with half the width at each step of the line
    // between two tiles (cut to the map): its first end, a step for each
    // tile of its length (the square root of the squared sides, cut), and
    // its last end when the steps' sums missed it; true. The cliffs pass a
    // width of 1 and terrain 0x10.
    virtual bool paintTerrainLine(int x1, int y1, int x2, int y2, int width, unsigned char terrain);
    // Slot 5, 0x839e20: slot 3 for the tiles' height (their byte only).
    virtual bool paintHeight(int x, int y, int radius, unsigned char height);
    // Slot 6, 0x839ec0: slot 5 with half the width along the line between
    // two tiles (cut to the map), stepped as slot 4's, then the elevation
    // of the line's rectangle grown by that half smoothed with the height
    // as the highest (0x8380c0); true.
    virtual bool paintHeightLine(int x1, int y1, int x2, int y2, int width, unsigned char height);
    // Slot 7, 0x541660 (a body the linker shares): a cliff at a tile; none
    // here (false). TRIBE_Map's (0x860b90) places them.
    virtual bool placeCliff(int x, int y, int unk3, bool remove);
    // Slot 8, 0x839ca0: slot 7 along the line between two tiles, stepped as
    // slot 4's; true. The cliffs pass 0, 0.
    virtual bool placeCliffLine(int x1, int y1, int x2, int y2, int unk5, bool remove);
    // Slot 9, 0x83a080: the map's copy (+0x5af4; false without one) laid
    // with its middle at a tile: the rectangle's bounds widened by it, each
    // of its tiles on the map given its terrain and height (the cache's
    // byte reset), the objects of each tile of the rectangle deleted
    // (0x835fd0; the columns tested against the map's height, sic), then
    // each copied object on the map placed for its player (its slot 18,
    // state 2); true.
    virtual bool pasteMapCopy(int x, int y, int *minX, int *minY, int *maxX, int *maxY);
    // Slot 10, 0x83a2f0: slot 9 along the line between two tiles (cut to
    // the map), stepped as slot 4's, then the elevation of the rectangle
    // the copies covered (from the line's first end as given) smoothed with
    // 4 as the highest (0x8380c0).
    virtual void pasteMapCopyLine(int x1, int y1, int x2, int y2);
    // Slot 11: the random map's making, pure here (TRIBE_Map's 0x861b00;
    // the world's generateMap calls it): a map of a size (the map's own for
    // a negative one) from a script and a real world scenario (none for an
    // empty path), for the players.
    virtual Result generateRandomMap(int width, int height, const FilePath &scriptFile,
                                     const FilePath &scenarioFile, const ref_ptr<PlayerMapInfo> &players) = 0;
    // Slot 12, 0x83c930: a map of the random maps' database made (the
    // game's maps come from slot 11; no caller found), with the map's world
    // marked as making its map meanwhile (+0x78 3, restored after): the
    // map's seed (the game's, else a new one) kept and logged, a new map of
    // the size (the map's own for a negative one) filled with terrain 0 for
    // the world given, then the database's map of the type set up on it
    // (its slot 7), made (slot 1) and let go (slot 8).
    virtual void generateDatabaseMap(BaseWorld *world, int width, int height, unsigned char mapType, int unk5);
    // Slot 13 (0x754770, the linker's one body of one argument that returns a
    // success; no caller found).
    virtual Result vfunc_13(int unk) { return Result("", 0); }
    // Slot 14, 0x83b680: the tiles' shapes' sizes: 64 by 32 (halves 32
    // and 16), an elevation of 16, and each slope's (0x83f4d0).
    virtual void setTileSizes();

    // 0x83dd00: the map's part of a saved game (the Definitive Edition's
    // save_map).
    Result save_map(Stream *outfile);
    // 0x83e190: a scenario's map: its size, a new map of that size, each
    // tile's terrain (a failure for one the world has not), its height and a
    // byte not kept; then elevation and terrain made anew over the whole map.
    Result scenario_load(Stream *infile, WorldPlayer *unused, WorldPlayerIndexIncludingGaia numPlayers);
    // 0x83e6b0: and written (World::writeScenario): the size, then each
    // tile's terrain, height and a 0, rows and columns both to the height
    // as the load reads them.
    Result scenario_save(Stream *outfile);
    // 0x83da00: the buildings' footprints' part of it (save_map's).
    Result save_umv_data(Stream *outfile);
    // 0x83be70: the map read back from a saved game, what save_map wrote:
    // a new map of the size read for the world's players, its zone maps,
    // the flags, the tiles (whole before version 7, else each one's
    // terrain and elevation, with the fields older versions kept), the
    // footprints (from 9.09) and what the players see; from 10.8 the
    // elevation and the terrain set again over the whole map.
    Result load_map(Stream *infile, WorldPlayerIndexIncludingGaia players);
    // 0x83b8d0: the footprints read back, what save_umv_data wrote; the
    // old ones freed first.
    Result load_umv_data(Stream *infile);

    // 0x836830: the part of the map the data set holds, read or written by
    // the stream's direction: its sizes, the tile sizes, the terrain table
    // (terrainTableSize entries, then cut to terrainCount), the borders, the
    // bounds, the tile dimensions and the state of its helpers and caches,
    // most of them pointers kept as numbers.
    Result serialize(int terrainCount, unsigned int terrainTableSize, SerializeStream *pS);
    // 0x83bdd0: the borders' shapes loaded ("<file>.shp" of each used border,
    // a border without its shape no longer used) and their sounds taken from
    // the world's.
    void loadBorderShapes(std::vector<ref_ptr<RefCounted>> *sounds);
    // 0x83c8d0: the used terrains' sounds taken from the world's.
    void resolveTerrainSounds(std::vector<ref_ptr<RefCounted>> *sounds);
    // 0x835280: the dynamic tile cache emptied, when there is one: the
    // object lists its free nodes keep and those of the tiles it is used for
    // deleted, its lists and entries cleared.
    void clearTileCache();
    // 0x83aeb0: the height of the land at a place: its tile's elevation and
    // what the tile's slope adds there; off the map 0, or with `clamp` as on
    // its edge.
    float getHeight(float x, float y, char clamp);
    // 0x836260: the objects on a tile drawn at a place of the screen into
    // an area (into the view's records, whose layers it widens on a tile
    // not explored), as the viewed player sees the tile (`seen`: 0xf, 0x80
    // or 0).
    void drawTileObjects(RGE_Tile *tile, class TDrawArea *area, int x, short y, class DrawRecordList *records,
                      unsigned char seen);
    // 0x83f500: the terrain of a tile (not clipped to the map); the terrain
    // renderer's.
    int tileTerrain(int x, int y);
    // 0x83f520: the place within a tile of a point (dx, dy) from the
    // tile's screen place, in tiles (the views' pick).
    void screenToTilePoint(short dx, short dy, RGE_Tile *tile, float *x, float *y);
    // 0x836160: an object taken off a tile (an object's destructor calls
    // it): the last takes its place in the tile's array, which moves to a
    // smaller pool's entry when the count leaves its pool.
    void removeTileObject(RGE_Tile *tile, class RGE_Static_Object *object);
    // 0x836430: the first object on a tile of an object class (its
    // master's +0x16), null for none.
    class RGE_Static_Object *findObjectOfClass(RGE_Tile *tile, int objectClass);
    // 0x836480: an object on a tile of a master: with a place (x and y
    // above -1) the nearest to it, of the same zone as the place for
    // `zoneObject` when one is given; in a state when `checkState`. A place
    // of -1 takes the first.
    class RGE_Static_Object *findObject(RGE_Tile *tile, int masterId, float x, float y, char checkState,
                                        unsigned char state, class RGE_Static_Object *zoneObject);
    // 0x835f20: an object put on a tile (the static object's new_location):
    // at the end of the tile's array, moved to a larger pool's entry when
    // the count leaves its pool; a tile holds at most 250.
    void addTileObject(RGE_Tile *tile, class RGE_Static_Object *object);
    // 0x836050: the object at an index of a tile deleted (the tile's +0x13
    // set meanwhile, so that its destructor leaves the tile alone), the last
    // taking its place, the array moved to a smaller pool's entry when the
    // count leaves its pool.
    void deleteObjectAt(RGE_Tile *tile, int index);
    // 0x835fd0: every object of a tile deleted (the tile's +0x13 set
    // meanwhile), its array given back to its pool and the tile left
    // empty.
    void deleteTileObjects(RGE_Tile *tile);
    // 0x8357d0: a tile's shape of its own, from the dynamic tile cache
    // (+0x5c38), kept at its +0x14 (the views' 0x87ada0 blends into it):
    // the shared scratch shape of its slope with the cache off; else a free
    // entry of its slope, a new entry while there are some, an entry of its
    // slope whose tile lies off the view, a free entry of another slope
    // (its shape replaced), or else a used entry of another slope off the
    // view, the view's bounds narrowed until one is.
    void takeTileCache(RGE_Tile *tile);
    // 0x83f4d0: the size of a slope's shape (m_tileSizes).
    void setTileSize(unsigned char type, short width, short height, short deltaY);
    // 0x8365e0: an entry given back to its pool. 0x836600: an entry taken
    // from the pool of a level, a new block added first when none is free.
    void releaseObjectList(ObjectListPool *pool, int *entry);
    int *takeObjectList(int level);
    // 0x83ac00: the elevation of a tile, 0 for one above 8.
    unsigned char heightAt(short x, short y);
    // 0x83ae40: the terrain of a tile, 0 for one beyond the map's terrains
    // or one not loaded that stands in for none.
    unsigned char terrainAt(short x, short y);
    // 0x838b00: the bits 5 and 6 of +0xf and the byte at +0x10 of each tile
    // of a rectangle (its corners in either order, clipped to the map)
    // cleared, when a building leaves them; true at once for a single
    // tile, which is left alone, false for a rectangle outside the map.
    bool clearTileFlags(int x1, int y1, int x2, int y2);
    // 0x8380c0: the elevation of a rectangle smoothed (the toolbox and the
    // random map's modules pass 8 as the highest): over the rectangle grown
    // by 2 tiles each time, until nothing changes, a tile whose higher
    // neighbours lie so that no slope can join them (two diagonal ones not
    // joined by a side one, among others) is raised by one, or, at the
    // highest, those neighbours brought down to it; 0x83d660 before and
    // 0x83d2f0 after each pass (a change by the latter goes on too), then
    // 0x83eb40 over the last rectangle.
    void smoothElevation(int x1, int y1, int x2, int y2, unsigned char maxHeight);
    // 0x83d660: smoothElevation's step before each pass: over the rectangle
    // grown by a tile each time (inside the map), until nothing changes, a
    // tile lower than both its neighbours above and below, or left and
    // right, is raised by one, or, at the highest, its higher neighbours
    // brought down to it.
    void fillElevationTroughs(int x1, int y1, int x2, int y2, unsigned char maxHeight);
    // 0x83d2f0: smoothElevation's step after each pass, over the rectangle
    // grown by a tile (inside the map): a tile below the highest with a
    // neighbour two or more higher is raised by one, one above it with a
    // neighbour two or more lower brought down by one; whether a tile
    // changed.
    bool limitElevationSteps(int x1, int y1, int x2, int y2, unsigned char maxHeight);
    // 0x83eb40: the elevation of a rectangle (clipped to the map) changed,
    // with `apply`: set to `height` (8 at most) when `delta` is 0, else
    // raised by `delta` (kept within 0 to 8); then, with or without, the
    // slopes of its tiles and of a tile round it made again (0x83b130), the
    // objects on them told where they stand (their slot 14), the second
    // player's +0x58 told of each tile (while there is a viewed player and
    // the world is not generating its map), and their screen places and
    // redraw. smoothElevation's last step (no change), and the toolbox's.
    void setElevation(short x1, short y1, short x2, short y2, unsigned char height, short delta, char apply);
    // 0x83b130: the slope of a tile's ground (its m_type), from its eight
    // neighbours' heights; 0 for a tile off the map or flat ground.
    unsigned char tileSlope(short x, short y);
    // 0x838570: fills the gaps of a terrain in a rectangle: a tile between
    // two of the terrain (above and below, or left and right) takes it, then
    // a tile the diagonals leave alone in a pattern; again over the rectangle
    // grown by a tile each time until nothing changes. The random map's
    // lands, shallows and terrains call it over the whole map.
    void fillTerrainGaps(int x1, int y1, int x2, int y2, unsigned char terrain);
    // 0x83f1b0: a tile's terrain changed: its cache entry given back, and,
    // when the world has players, its redraw asked for, the second player's
    // list at +0x58 told (unless the world is generating its map), the
    // objects the new terrain does not take made to leave (deleted;
    // 0x838be0 with the masters' range) and Gaia's 0x83cfc0. Its border
    // flag is made again whatever the terrain.
    void setTileTerrain(BaseWorld *world, short x, short y, unsigned char terrain, int minId, int maxId);
    // 0x83cfc0: the objects of a tile's terrain made for a player (Gaia,
    // when a tile's terrain changes) where they can stand: with mode 0 as
    // many of each kind as its density says, at random places of the tile
    // or at its middle; with mode 1 one object, of the first kind that can
    // stand there. The world and the master are not used.
    void addTerrainObjects(WorldPlayer *player, BaseWorld *world, short y, short x, short master, int mode);
    // 0x835380: the paths' cache's own allocations let go of: +0x5c38, the
    // seventeen objects at +0x5d10, and the counts.
    void destroyTileCache();
    // 0x835bd0: the tile cache set up for a view: sized by the machine's
    // memory (none under 35 MB, which makes the seventeen scratch tiles
    // instead).
    void createTileCache(class RGE_View *view);
    // 0x8353f0: the tiles' object pools let go of, when there are any.
    void destroyObjectListPools();
    // 0x835db0: the tiles' object pools set up for the map's size.
    void createObjectListPools();
    // The three steps of a pool's setup (0x836700, 0x836730, 0x836680).
    void FUN_00836700(ObjectListPool *buffer);
    void growPoolTables(ObjectListPool *buffer, int unk);
    void addPoolBlock(ObjectListPool *buffer, int size);
    // 0x83cad0: a new map of a size for a number of players: the old
    // tiles and what the players' lists and the tiles hold let go of, new
    // tiles (none of them high, their +0x21 at 0xff) and their screen
    // places, and new helpers: the map's own (+0x5ae8), what the players see
    // (+0x5aec), the players' (+0x5af0) and the obstruction manager.
    void new_map(int width, int height, WorldPlayerIndexIncludingGaia players);
    // 0x8389f0: a new map (new_map) filled with one terrain at one height,
    // the world told before and after (its 0x735960 and 0x7359d0) when
    // there is one. The random map's making starts from it.
    void newFilledMap(WorldPlayer *player, BaseWorld *world, unsigned char terrain, int width, int height,
                      WorldPlayerIndexIncludingGaia players);
    // 0x838a60: every tile made anew of a terrain and a height (flat, no
    // objects' list, the rest cleared as a new map's), then the tiles'
    // screen places. BaseWorld's slot 5 calls it after its new map.
    void fillTiles(unsigned char terrain, unsigned char height);
    // 0x838be0: the objects of a tile whose master's number lies outside
    // minId..maxId made to leave it: all of them for no terrain (-1), else
    // those the terrain's tile set lists among its objects and those whose
    // master cannot stand there (slot 9). With `remove` they are deleted
    // off the tile (0x836050), else told to go (their slot 29). Returns the
    // number of the last master looked at for a terrain, -1 otherwise. The
    // world's new game passes (world, y, x, -1, 0, -1, -1).
    short evictTileObjects(BaseWorld *world, short y, short x, short terrain, int remove, int minId, int maxId);
    // 0x83f280: a rectangle of tiles (its corners in any order, clipped to
    // the map) set to a terrain the map has loaded, or one whose stand-in
    // is: with `setTerrain` each tile takes the terrain (its +0x21 back to
    // 0xff), and with a player each tile's old terrain goes to 0x839690.
    // Then the rectangle and the tiles around it are made again (the
    // objects' 0x835490, the borders' 0x83aa50) and their redraw asked for.
    void setTerrainRect(WorldPlayer *player, BaseWorld *world, short x1, short y1, short x2, short y2,
                      unsigned char terrain, char setTerrain, int unk);
    // 0x839690: a tile's change of terrain for a player: the player's
    // objects on it whose master's number lies outside minId..maxId and
    // that its old terrain lists among its objects (all of them for no old
    // terrain, -1) deleted off the tile (with `remove`) or told to go (slot
    // 29); then the new terrain's objects made on it for the player, each by
    // its density (a thousandth's chance below 1000, one for each thousand
    // above) at a random place of the tile or its middle, when the master
    // allows it there (slot 9).
    void placeTerrainObjects(WorldPlayer *player, BaseWorld *world, short y, short x, short oldTerrain, int remove,
                             int minId, int maxId);
    // 0x835490: a tile's entry of the dynamic tile cache given back: its
    // node (by the tile's type, in m_usedByTypeHead's list) takes the tile's
    // +0x14 and moves to m_freeByType's list, and the tile's +0x14 is
    // cleared.
    void releaseTileCache(RGE_Tile *tile);
    // 0x83aa50: whether a tile of the map borders one of a higher draw
    // level (its terrain's, or its stand-in's) made again: bit 0 of its
    // +0xf, which it also sets on the neighbours of a lower level it meets
    // before a higher one. The tile's cache entry is given back, and given
    // back again for each neighbour that has one (TODO(decomp): the tile's
    // own, as the executable has it).
    void updateBorderFlag(int x, int y);
    // The tiles an object covers (bits 5 and 6 of +0xf): 0x20, one of its
    // tiles, whose +0x10 holds the way to its own in two nibbles (signed,
    // g_footprintSteps); 0x40, its own tile, whose +0x10 is the number from
    // 1 of its rectangle's entry of m_umvDataGuid (four signed bytes: how
    // far it reaches left, up, right and down).
    // 0x83ac30: the rectangle the object covering a tile covers; false for
    // a tile no object covers or off the map.
    bool footprintRect(int x, int y, int *left, int *top, int *right, int *bottom);
    // 0x83ad30: the tile the object covering a tile stands on (the tile
    // itself when none covers it); false off the map.
    bool footprintOrigin(int x, int y, int *originX, int *originY);
    // 0x83ee70: the tiles of the rectangle a building covers (clipped to the
    // map) marked as covered, each with its way to the building's own tile,
    // that tile with its rectangle's entry (footprintList); false for an
    // origin outside the rectangle or a rectangle off the map, true at once
    // for a single tile.
    bool markFootprint(int x, int y, int x1, int y1, int x2, int y2);
    // 0x83a6e0: the number from 1 of the entry of m_umvDataGuid for a
    // building's rectangle about its tile, made when there is none yet (the
    // lists grown by 8), with its list of outline points: its corners and
    // every second tile of its sides; 0 for a single tile or a rectangle
    // off the map.
    int footprintList(int x, int y, int x1, int y1, int x2, int y2);
    // 0x837cf0: a point added to an outline's list, unless it is the origin,
    // the list is full or holds it already.
    void addFootprintPoint(UMV_Offset_Point *list, int x, int y);
    // 0x83add0: a place on the map to its offset on the screen, with
    // `offsetX` and `offsetY` added (by the tiles' half width and half
    // height).
    void mapToScreen(short *screenX, short *screenY, float x, float y, float z, short offsetX, short offsetY);
    // 0x83b400: the place of the screen (in the map's pixels, or from the
    // view's corner when `fromView` is set) of a point of the map on its
    // ground, over the slope of its tile. Returns true.
    bool groundToScreen(float x, float y, int *screenX, int *screenY, char fromView);
    // 0x83f050, 0x83f1a0: the fog flag and the visible flag set.
    void set_map_fog(unsigned char flag);
    void set_map_visible(unsigned char flag);
    // 0x83f060: the screen places of the tiles of a rectangle, clipped to
    // the map: from the sum and the difference of the tile's coordinates and
    // its height; the terrains of slopes lie a level lower.
    void set_tile_screen_positions(int left, int top, int right, int bottom);
    // 0x838d60: the screen places of all the tiles.
    void setAllTileScreenPositions();
    // 0x838d80: the size of the map's copy (+0x5af4: its +0x4 and +0x8);
    // false without one.
    bool getMapCopySize(int *width, int *height);
    // The scenario editor's copy of an area: 0x8392e0 copies the tiles of a
    // frame and their objects, 0x839050 turns the copy (left when `left`),
    // 0x838db0 flips it (left to right when `horizontal`); false without
    // a copy (or an empty frame).
    bool copyMapArea(int x1, int y1, int x2, int y2);
    bool rotateMapCopy(bool left);
    bool flipMapCopy(bool horizontal);
    // 0x83d940: a redraw of the tiles of a rectangle asked for (its corners
    // in any order, clipped to the map): each tile's +0xb set to 0xcc and
    // its +0xe to `flags`.
    void requestRedraw(int x1, int y1, int x2, int y2, unsigned char flags);

    // The members' names in quotes are the texts of the data file's exchange
    // (serialize, 0x836830).
    RGE_Tile *m_tiles;                  // +0x4, "map": m_width * m_height
    int m_width;                        // +0x8, "map_width"
    int m_height;                       // +0xc, "map_height"
    int m_pixelWidth;                   // +0x10, "world_width": tile_width * m_width
    int m_pixelHeight;                  // +0x14, "world_height": tile_height * m_height
    RGE_Tile_Size m_tileSizes[19];      // +0x18, "tilesizes"
    char unk_0x8a[0x2];
    RGE_Border_Type m_borderTypes[16];  // +0x8c, "border_types"
    RGE_Tile **m_tileRows;              // +0x5a8c, "map_row_offset": one more than the rows, the last is m_tiles
    float m_minX;                       // +0x5a90, "map_min_x"
    float m_minY;                       // +0x5a94, "map_min_y"
    float m_widthF;                     // +0x5a98, "map_max_x"
    float m_heightF;                    // +0x5a9c, "map_max_y"
    float m_widthPlusOne;               // +0x5aa0, "map_max_xplus1"
    float m_heightPlusOne;              // +0x5aa4, "map_max_yplus1"
    short m_numBorders;                 // +0x5aa8, "num_borders"
    short m_tileWidth;                  // +0x5aaa, "tile_width"
    short m_tileHeight;                 // +0x5aac, "tile_height"
    short m_tileHalfHeight;             // +0x5aae, "tile_half_height"
    short m_tileHalfWidth;              // +0x5ab0, "tile_half_width"
    short m_elevHeight;                 // +0x5ab2, "elev_height"
    short m_curRow;                     // +0x5ab4, "cur_row"
    short m_curCol;                     // +0x5ab6, "cur_col"
    short m_blockBegRow;                // +0x5ab8, "block_beg_row"
    short m_blockEndRow;                // +0x5aba, "block_end_row"
    short m_blockBegCol;                // +0x5abc, "block_beg_col"
    short m_blockEndCol;                // +0x5abe, "block_end_col"
    unsigned char *m_searchMap;          // +0x5ac0, "search_map": a byte for each tile
    unsigned char **m_searchMapRows;         // +0x5ac4, "search_map_rows": its rows, one more as m_tileRows
    unsigned char m_anyFrameChange;     // +0x5ac8, "any_frame_change"
    unsigned char m_mapVisibleFlag;     // +0x5ac9, "map_visible_flag"
    unsigned char m_fogFlag;            // +0x5aca, "fog_flag"
    char unk_0x5acb;
    int m_umvDataListUsed;              // +0x5acc, "UMV_Data_List_Used"
    int m_umvDataListSize;              // +0x5ad0, "UMV_Data_List_Size"
    // +0x5ad4, "UMV_Data_GUID": the reach of each building's rectangle from
    // its own tile (four bytes: left, up, right, down; footprintList)
    unsigned int *m_umvDataGuid;
    // +0x5ad8, "UMV_Data_Points": for each, its list of points
    UMV_Offset_Point **m_umvDataPoints;
    RGE_Obstruction_Manager *m_obstructions;    // +0x5adc, "OB_Manager"
    RGE_Random_Map_Module *m_randomMap; // +0x5ae0, "random_map": the random maps' database (TRIBE_Map's)
    BaseWorld *m_world;                 // +0x5ae4, "game_world"
    RGE_Zone_Map_List *m_mapZones;            // +0x5ae8, "map_zones"
    UnifiedVisibleMap *m_unifiedVisMap;      // +0x5aec, "unified_vis_map": what the players see
    UnitManager *m_unitManager;            // +0x5af0, "unit_manager"
    MapCopyData *m_mapCopyData;   // +0x5af4, "map_copy_data"
    int m_objectListPoolsActive;        // +0x5af8, "OL_SystemActive"
    unsigned char *m_poolOfCount;       // +0x5afc, "OL_ZoneNum": the pool of each count, 0xfb entries
    int m_poolMaxCounts[4];             // +0x5b00, "OL_MaxListSize"
    int m_poolHeapSizes[4];             // +0x5b10, "OL_HeapSize"
    ObjectListPool m_objectListPools[4]; // +0x5b20, "OL_Pool"
    void *m_theView;                    // +0x5c30, "theView"
    int m_disableTileCaching;                     // +0x5c34, "DisableTileCaching"
    TileCacheNode *m_dynamicTileCache;          // +0x5c38, "DynamicTileCache"
    int m_dynamicTileCacheSize;                     // +0x5c3c, "DynamicTileCacheSize"
    int m_dynamicTileCacheUsed;                     // +0x5c40, "DynamicTileCacheUsed"
    void *m_usedByTypeHead[17];         // +0x5c44, "UsedByTypeHead"
    void *m_usedByTypeTail[17];         // +0x5c88, "UsedByTypeTail"
    void *m_freeByType[17];             // +0x5ccc, "FreeByType"
    // The tile shapes when the cache is off (the views' STEMPLET.DAT
    // shapes, view.h), made by 0x835bd0.
    TShape *m_scratchTiles[17];             // +0x5d10, "ScratchTile"
    std::vector<RGE_Tile_Set> m_terrainTypes;   // +0x5d54
    int mNumValidTerrainTypes;          // +0x5d60, "mNumValidTerrainTypes", exchanged as a short
    // 0x83b670: the rows of tiles, which a random map module keeps.
    RGE_Tile **getTileRows();
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RGE_Tile) == 0x24, "");
static_assert(sizeof(RGE_Tile_Size) == 6, "");
static_assert(sizeof(RGE_Border_Type) == 0x5a0, "");
static_assert(sizeof(RGE_Tile_Set) == 0x16c, "");
static_assert(offsetof(RGE_Map, m_borderTypes) == 0x8c, "");
static_assert(offsetof(RGE_Map, m_minX) == 0x5a90, "");
static_assert(offsetof(RGE_Map, m_curRow) == 0x5ab4, "");
static_assert(offsetof(RGE_Map, m_anyFrameChange) == 0x5ac8, "");
static_assert(offsetof(RGE_Map, m_umvDataListUsed) == 0x5acc, "");
static_assert(offsetof(RGE_Map, m_usedByTypeHead) == 0x5c44, "");
static_assert(offsetof(RGE_Map, m_freeByType) == 0x5ccc, "");
static_assert(offsetof(RGE_Map, m_terrainTypes) == 0x5d54, "");
static_assert(offsetof(RGE_Map, mNumValidTerrainTypes) == 0x5d60, "");
static_assert(offsetof(RGE_Tile, m_objects) == 0x14, "");
static_assert(offsetof(RGE_Tile, m_isDeletingObjects) == 0x13, "");
static_assert(sizeof(ObjectListPool) == 0x44, "");
static_assert(sizeof(UnifiedVisibleMap) == 0xc, "");
static_assert(sizeof(UnitManager) == 0x24, "");
static_assert(offsetof(UnitManager, m_playerCount) == 0x18, "");
static_assert(offsetof(UnitManager, m_sightRadii) == 0x20, "");
static_assert(sizeof(UnitManagerList) == 8, "");
static_assert(sizeof(UnitManagerEntry) == 0xc, "");
static_assert(sizeof(TileSpan) == 0xc, "");
static_assert(offsetof(RGE_Map, m_tileRows) == 0x5a8c, "");
static_assert(offsetof(RGE_Map, m_tileWidth) == 0x5aaa, "");
static_assert(offsetof(RGE_Map, m_elevHeight) == 0x5ab2, "");
static_assert(offsetof(RGE_Map, m_searchMap) == 0x5ac0, "");
static_assert(offsetof(RGE_Map, m_obstructions) == 0x5adc, "");
static_assert(offsetof(RGE_Map, m_unifiedVisMap) == 0x5aec, "");
static_assert(offsetof(RGE_Map, m_objectListPoolsActive) == 0x5af8, "");
static_assert(offsetof(RGE_Map, m_objectListPools) == 0x5b20, "");
static_assert(offsetof(RGE_Map, m_dynamicTileCache) == 0x5c38, "");
static_assert(offsetof(RGE_Map, m_scratchTiles) == 0x5d10, "");
#endif

// The rows of the tiles' visibility, a word for each tile of the map (bits
// 0x1ff01ff: the players that see it and have explored it; 0xde1198): the
// unified visible map's (setRows).
extern unsigned int *g_unifiedVisMapRows[512];
