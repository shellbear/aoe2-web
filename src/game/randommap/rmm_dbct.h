// rmm_dbct.h: the random maps' database (RGE_RMM_Database_Controller, by
// RTTI): the random maps the game's data file describes, each with its
// lands, terrains, objects and elevations.
//
// Original path: game/randommap/rmm_dbct.cpp, the path its checks pass
// (0x5f39a0). The header's name is assumed. The class name is from RTTI; the
// names of the maps' parts follow the community's names for the data file's
// fields ("RandomMaps" there); the others are ours. Reconstructed in
// rmm_dbct.cpp: the constructors (from the data file, from text files), the
// destructor, slots 1 to 8 and the lands' places (0x5f39a0).
//
// In the data file (checked against empires2_x2_p1.dat, which has no maps):
// the number of maps and a pointer, then that many 0x48-byte entries, then
// for each map again its first 0x2c bytes from its fifth, its lands (0x2c
// each), its terrains (0x18), its objects (0x2c) and its elevations (0x18),
// each a count and a pointer and the entries.

#pragma once

#include <stddef.h>

#include "engine/result.h"
#include "game/randommap/rmm_base.h"
#include "game/randommap/rmm_elev.h"
#include "game/randommap/rmm_land.h"
#include "game/randommap/rmm_obj.h"
#include "game/randommap/rmm_terr.h"

class BaseWorld;
class Stream;

// A list of a map's parts: their number and the block of them.
struct RGE_Random_Map_List {
    int m_count;            // +0x0
    void *m_entries;        // +0x4, from calloc
};

// A map's land, terrain and object as the text files give them, of sizes
// 0x2c, 0x18 and 0x2c (the bytes are read as numbers and cut).
struct RGE_Random_Map_Land {
    int m_landId;
    unsigned char m_terrainType;
    int m_area;
    int m_baseSize;
    unsigned char m_zone;
    unsigned char m_placementType;
    int m_x;
    int m_y;
    unsigned char m_landPercent;
    unsigned char m_byPlayerFlag;
    int m_radius;
    int m_fade;
    int m_clumpinessFactor;                       // 8 from the text files
};
struct RGE_Random_Map_Terrain {
    int unk_0x0[5];
    int m_clumpinessFactor;                       // 20 from the text files
};
struct RGE_Random_Map_Object {
    int m_objectId;
    int m_hostTerrain;
    unsigned char m_groupFlag;
    unsigned char m_scaleFlag;
    int unk_0xc[8];                     // +0xc to +0x28, as RMM_Object_Line's from its +0xc
};

// A map's walls, water, base terrain and lands: the 0x2c bytes from a map's
// +0x4 that the data file's reader takes at once and the constructors reach
// through one pointer (a struct of its own; the name is ours).
struct RGE_Random_Map_Layout {
    int m_borders[4];                   // +0x0, south-west, north-west, north-east, south-east
    int m_borderUsage;                  // +0x10
    int m_waterShape;                   // +0x14
    int m_baseTerrain;                  // +0x18
    int m_landCoverage;                 // +0x1c
    int unk_0x20;                       // +0x20
    RGE_Random_Map_List m_lands;        // +0x24, 0x2c each
};

// A random map: 0x48 bytes, as the data file has them.
struct RGE_Random_Map_Info {
    int m_mapId;                        // +0x0
    RGE_Random_Map_Layout m_layout;     // +0x4
    RGE_Random_Map_List m_terrains;     // +0x30, 0x18 each
    RGE_Random_Map_List m_objects;      // +0x38, 0x2c each
    RGE_Random_Map_List m_elevations;   // +0x40, 0x18 each
};

// 0x5720 bytes. Slot 0 is the deleting destructor (0x5f2c80); the
// destructor (0x5f2b60) frees the maps' parts.
class RGE_RMM_Database_Controller : public RGE_Random_Map_Module {
public:
    // 0x5f2770: reads the maps from the data file; the first failure goes to
    // `result`.
    RGE_RMM_Database_Controller(Result *result, Stream *infile);
    // 0x5f2250: the maps from their text files (the maps' list, opened
    // first, is the last; a file that does not open leaves its part empty).
    RGE_RMM_Database_Controller(const char *landsFile, const char *terrainsFile, const char *objectsFile,
                                const char *mapsFile);
    ~RGE_RMM_Database_Controller();     // 0x5f2b60
    Result generate() override;         // 0x5f3e20
    String getName() override;          // 0x5f3fe0
    // Slot 3, 0x5f2f20: the lands' settings from the map of the type: the
    // map's walls and base terrain, then each land of the map (a land for
    // players once for each player, +0x40), placed by placeLands. With
    // `keepPlayerOrder`, the lands are then dealt again so that allies'
    // lands lie near each other: the lands grouped by the players' alliances
    // (each land i is player i + 1's), each group given the free lands
    // nearest its first free one (taking one from another group when none
    // is near), and the lands' places then handed out in that order.
    virtual void setupLands(char keepPlayerOrder);
    // Slot 4, 0x5f37b0: the terrains' settings from the map's terrains (each
    // a share of the land area, avoiding the hot spots) and a hot spot for
    // each land that has a radius (a player's land once for each player).
    virtual void setupTerrains();
    // Slot 5, 0x5f3630: the objects' settings from the map of the type
    // (+0x3c): its object lines (an exclusion zone of 1 each), then a land
    // to place around for each land of the lands' settings, of the map's
    // lands in turn, a land for players repeated for each player (+0x40)
    // with the player's number. TRIBE's (0x600a80) is its own.
    virtual void setupObjects();
    // Slot 6, 0x5f2cb0: the elevations' settings: four levels of hills of
    // fixed shares of the land area, and the lands' hot spots as slot 4
    // makes them.
    virtual void setupElevations();
    // Slot 7, 0x5f3f90: a map of the database set up on a map: the world,
    // the map's type and a number kept (+0x38 to +0x40), the map taken and
    // its tiles' tables made (0x5f03d0), then slots 3 (with the last
    // argument) to 6 in turn; true. RGE_Map's slot 12 passes 1 last,
    // TRIBE_Map's (0x601580) whether the options keep the players' places.
    virtual bool setupMap(RGE_Map *map, BaseWorld *world, unsigned char mapType, int playerCount, char keepPlayerOrder);
    // Slot 8, 0x5f3dd0: the world, type and number forgotten (0, -1, 0),
    // the modules it runs deleted (each takes itself off the list; TODO(decomp):
    // a node without a module would loop for ever, as in the executable),
    // the tiles' tables freed and the map forgotten; false.
    virtual bool clearMap();

    // 0x5f39a0: the places of `count` lands from `first` on, `border` tiles
    // at least from the map's edge, by the land's placement (+0x11): at
    // random; all at the land's point; or at random outside the map's middle
    // and farther apart than the map's width over the count's root (less 10
    // or 20 per cent for 4 to 6 or 7 and more lands), retried until one is
    // (too near the last land placed, that land moves there). The sync log
    // gets each step.
    void placeLands(int first, int border, int count, RGE_Random_Map_Land *land);

    BaseWorld *m_world;                 // +0x38, while a map is made (slot 7)
    int m_mapType;                      // +0x3c, -1 for none
    int m_playerCount;                       // +0x40
    // +0x44 to +0x5718: the settings of the map being made, handed to the
    // four modules slot 1 makes. The objects' lands' constructors (their
    // player -1) are what the constructors' first loop is.
    RMM_Land_Info m_landInfo;           // +0x44
    RMM_Terrain_Info m_terrainInfo;     // +0x147c
    RMM_Object_Info m_objectInfo;       // +0x2bb8
    RMM_Elevation_Info m_elevationInfo; // +0x4798
    int m_mapCount;                     // +0x5718
    RGE_Random_Map_Info *m_maps;        // +0x571c
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RGE_Random_Map_Land) == 0x2c, "");
static_assert(sizeof(RGE_Random_Map_Terrain) == 0x18, "");
static_assert(sizeof(RGE_Random_Map_Object) == 0x2c, "");
static_assert(sizeof(RGE_Random_Map_Info) == 0x48, "");
static_assert(offsetof(RGE_RMM_Database_Controller, m_objectInfo) == 0x2bb8, "");
static_assert(offsetof(RGE_RMM_Database_Controller, m_elevationInfo) == 0x4798, "");
static_assert(offsetof(RGE_RMM_Database_Controller, m_mapCount) == 0x5718, "");
static_assert(sizeof(RGE_RMM_Database_Controller) == 0x5720, "");
#endif
