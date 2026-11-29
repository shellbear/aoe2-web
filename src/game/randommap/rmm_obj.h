// rmm_obj.h: the random map's module that places objects
// (RGE_RMM_Object_Generator, by RTTI): the objects a random map script asks
// for (around the lands, away from them, or anywhere), and the ones the
// world's new game adds for the game's modes (a monument or relic, the
// wonder's walls and guards).
//
// Original path: game/randommap/rmm_obj.cpp, the path the module's logs pass
// (0x5f6f70, 0x5f7240, 0x5f7730, 0x5f7b50, 0x5f7d50). The header's name is
// assumed. The class name is from RTTI; the member names of the object lines
// are the Definitive Edition's (RGE_RMM_Script_Controller's dump of them and
// this file's logs: "obj-id", "group-flag", "num-of-groups", "land-id",
// "land_inner_radius"), where they apply to this older layout; every other
// name is ours. Reconstructed in rmm_obj.cpp: the constructor, the
// destructor, the adding of an object, the generation, the placing of one
// line's objects in its three ways and its groups, and the helpers they use
// (the zones, the tiles' lists and flags). Not reconstructed yet: the placing
// along a land of an object of class 27 (0x5f8630, which needs the region
// maps' 0x7ee1e0).

#pragma once

#include <stddef.h>

#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "game/randommap/rmm_base.h"

class BaseWorld;
class RGE_Map;
class RGE_Zone_Map;
class TerrainRegionMaps;
class WorldPlayer;

// One line of objects to place, 0x38 bytes: what, how many, where.
struct RMM_Object_Line {
    int mObjId;                     // +0x0
    // +0x4: the terrain the objects must stand on, -1 for any (the name is
    // the one this file had before the placings were written).
    int mObjId2;
    unsigned char group_flag;       // +0x8
    // +0x9: 1 to scale the groups' number with the map's size, 2 with the
    // number of players.
    unsigned char scale_flag;
    int object_number_per_group;    // +0xc
    int object_number_variance;     // +0x10
    int number_of_groups;           // +0x14
    int group_area;                 // +0x18
    int mPlayerId;                  // +0x1c
    // +0x20: the land to place them around, -1 anywhere, -2 away from every
    // land (land_inner_radius from them).
    int land_id;
    int land_inner_radius;          // +0x24
    int land_outer_radius;          // +0x28
    // +0x2c to +0x34: the labels the script's controller dumps them under
    // (0x5fc410); set by min_distance_group_placement,
    // temp_min_distance_group_placement and max_distance_to_other_zones.
    int object_exlusion_zone;       // +0x2c
    int personal_exclusion_zone;    // +0x30
    int zone_edge_distance;         // +0x34
};

// One land the objects are placed around, 0x10 bytes.
struct RMM_Object_Land {
    // Inline: the generator's constructor expands it for each of the 99.
    RMM_Object_Land() : player_id(-1) {}
    // Inline, member by member: the generator's constructor copies a
    // script's lands one by one (its copy of the whole is not a block copy).
    RMM_Object_Land &operator=(const RMM_Object_Land &other)
    {
        x = other.x;
        y = other.y;
        id = other.id;
        player_id = other.player_id;
        return *this;
    }

    int x;                          // +0x0
    int y;                          // +0x4
    int id;                         // +0x8
    int player_id;                  // +0xc
};

// What the objects' module places, 0x1be0 bytes: a script's (copied in
// whole) or what the world's new game adds.
struct RMM_Object_Info {
    RMM_Object_Line objects[99];    // +0x0
    int object_count;               // +0x15a8
    RMM_Object_Land lands[99];      // +0x15ac
    int land_count;                 // +0x1bdc
};

// 0x1c38 bytes. Slot 0 is its deleting destructor (0x5f6b50, the
// compiler's).
class RGE_RMM_Object_Generator : public RGE_Random_Map_Module {
public:
    // 0x5f6870: the objects of a map in a world, a script's (none: an empty
    // list), and whether the generation first clears the map to terrain 1.
    RGE_RMM_Object_Generator(RGE_Map *map, void *unk, BaseWorld *world, RMM_Object_Info *info, bool clearMap);
    ~RGE_RMM_Object_Generator() override;           // 0x5f6a70
    // Slot 1 (0x5f6e40): places every line's objects.
    Result generate();
    String getName() override;      // slot 2, 0x5f7420

    // 0x5f6b80: a line of `count` objects of a kind, around a new land at
    // (x, y) at a distance from `innerRadius` to `outerRadius`, for a player.
    void add_object(int id, int count, int x, int y, int innerRadius, int outerRadius,
                    WorldPlayerIndexIncludingGaia player, int unk);
    // 0x5f6d40: whether the eight places around (x, y), `radius` away
    // straight and `diagonal` away on the diagonals, lie in the zone of
    // (x, y); true without a zone map or a radius.
    bool isZoneAround(int x, int y, int radius, int diagonal);
    // 0x5f6f70: places one line's objects: its number of groups scaled, then
    // around each of its lands, anywhere, or away from the lands.
    void create_objects(RMM_Object_Line *line);
    // 0x5f71f0: the zone of a tile, the place held to the map.
    unsigned char zoneAt(int x, int y);
    // 0x5f7240: makes `list` the tiles still free (their flag set) of the
    // square `outerRadius` around (x, y), or of the whole map for a negative
    // place or radius, row by row, then moves a quarter of the square's
    // number of tiles, picked at random, to its front.
    void gatherTiles(RMM_Tile_Info *list, int x, int y, int innerRadius, int outerRadius);
    // The three ways of placing a line's objects, by the names their logs
    // give them: away from every land (0x5f7490), around a land (0x5f7d50)
    // and anywhere (0x5f83a0).
    void place_objects(RMM_Object_Line *line, int innerRadius);
    void place_land_objects(RMM_Object_Line *line, int x, int y, int innerRadius, int outerRadius, int index);
    void place_objects(RMM_Object_Line *line);
    // 0x5f7730: a group of the line's objects in a clump (group flag 2):
    // from (x, y) on, each next object on a free neighbour of the placed
    // ones, picked in a random order, within the group's area.
    void placeClumpedGroup(RMM_Object_Line *line, int x, int y, WorldPlayer *player);
    // 0x5f7b50: a group of the line's objects scattered (group flag 1) over
    // the free tiles of the group's area around (x, y).
    void placeScatteredGroup(RMM_Object_Line *line, int x, int y, WorldPlayer *player);
    // 0x5f8630: a line's walls around a player: the region maps' walls,
    // `innerRadius` to `outerRadius` tiles around each town centre (found
    // once, for every player, by the restriction of Gaia's object 0x53),
    // the player's segments on land built of the line's object, with up to
    // two gates of each of four kinds (stone walls' own gates for object
    // 0x75) where a segment is 4 tiles long or more.
    void placeWalls(RMM_Object_Line *line, int innerRadius, int outerRadius, int player);
    // 0x5f8920: sets the flag of the tiles of the square `radius` around
    // (x, y) that the restriction of an object's kind can stand on (the
    // first player's master that has the kind).
    void setTileFlagsAround(int x, int y, int radius, unsigned char flag, int objectId);
    // 0x5f8a50: whether (x, y) lies nearer than the line's inner radius to
    // a land, on both axes.
    bool isNearLand(RMM_Object_Line *line, int x, int y);

    BaseWorld *m_world;                 // +0x38
    // +0x3c: a byte for each of the map's terrains (its tile sets),
    // cleared by the generation.
    std::vector<char> m_terrainFlags;
    bool m_clearMap;                    // +0x48
    RGE_Zone_Map *m_zoneMap;            // +0x4c, while a line is placed: the zones of its object's restriction
    TerrainRegionMaps *m_regionMaps;    // +0x50, its own, for the restriction of Gaia's object 0x53
    TerrainWall *m_walls;               // +0x54, the region maps' walls, once placeWalls needs them
    RMM_Object_Info m_info;             // +0x58
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RMM_Object_Line) == 0x38, "");
static_assert(sizeof(RMM_Object_Land) == 0x10, "");
static_assert(offsetof(RMM_Object_Info, land_count) == 0x1bdc, "");
static_assert(offsetof(RGE_RMM_Object_Generator, m_terrainFlags) == 0x3c, "");
static_assert(offsetof(RGE_RMM_Object_Generator, m_info) == 0x58, "");
static_assert(sizeof(RGE_RMM_Object_Generator) == 0x1c38, "");
#endif
