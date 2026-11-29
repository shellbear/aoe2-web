// terrain.h: the kinds of terrain a map tile can have, one Terrain for each of
// the 100 terrain numbers, made when the engine starts (Terrain::create, the
// subsystem Singleton<Terrain> creates) and kept in g_terrains, where the rest
// of the game looks a tile's terrain up by its number. A Terrain says what
// kind of ground it is (water of a depth, walkable shallows, beach, land, ice,
// snow); the DLC packages that add the terrain hang their DlcPackageTerrain
// objects on it (game/dlc/dlcpackageterrain.h).
//
// Original path: not known; terrain.h is provisional (terrain.cpp's object
// lies among the files directly in Source). The class name Terrain is from
// RTTI (Singleton<Terrain>, and its own virtual table); DlcPackageTerrain is
// RTTI's too. The member and flag names are ours: WALKABLE_SHALLOWS is the
// random map generator's word for the walkable shallows ("Tile %d,%d
// converted to WALKABLE_SHALLOWS"), the others follow the names of the
// terrains that carry them ("Water, Deep", "Water, Medium", "Water,
// Shallow", "Moddable Land", ...).

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/core/intrusivelist.h"
#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "game/dlc/dlcpackageterrain.h"

class Terrain : public RefCounted {
public:
    // What kind of ground a terrain is (m_flags): one kind at most, with ICE
    // or SNOW beside it (terrains 68 and 69 have none).
    enum Flags {
        MEDIUM_WATER = 0x01,        // "Water, Medium", the moddable water
        DEEP_WATER = 0x02,          // "Water, Deep", "Water, Deep Ocean"
        SHALLOW_WATER = 0x04,       // "Water, Shallow", "Water, Azure"
        WALKABLE_SHALLOWS = 0x08,   // the shallows, the mangroves, the rice farms
        BEACH = 0x10,
        LAND = 0x20,
        ICE = 0x40,
        SNOW = 0x80,
    };

    // 0x76f260
    Terrain(unsigned char id, const LocalizedString &name, int moddable, int flags);
    // Inline, with an empty body (an implicit one would not store the class's
    // virtual table first): the deleting destructor (0x76f350) expands it.
    virtual ~Terrain() {}

    // Makes the 100 terrains (0x76f4a0), and lets go of them (0x773d00). The
    // names are those every subsystem has here (engine/core/singleton.h).
    static Result create();
    static Result destroy();

    // What kind of ground the terrain is. The farms are terrains 7, 8 and 29
    // to 31 (the farm, the dead farm and the three stages of a new one), the
    // rice farms 63 to 67; the bog is the mangroves of Bog Islands (54, the
    // mangrove shallows, and 55, the mangrove forest).
    bool isBeach() const;               // 0x773b60
    bool isBog() const;                 // 0x773b70
    bool isFarm() const;                // 0x773b80, rice farms included
    bool isIce() const;                 // 0x773bf0
    bool isLandFarm() const;            // 0x773c00
    bool isRiceFarm() const;            // 0x773c50
    bool isShore() const;               // 0x773c60, walkable shallows or beach
    bool isSnow() const;                // 0x773c70
    bool isWalkableShallows() const;    // 0x773c80
    bool isWater() const;               // 0x773c90, of any depth
    bool isWaterBody() const;           // 0x773ca0, water or walkable shallows
    // 0x773cb0: water or walkable shallows that land next to it makes a shore
    // of: not ice, and not terrain 15 ("Water 2D, Shoreless").
    bool isWaterCoastal() const;
    bool isWaterDeep() const;           // 0x773cd0
    bool isWaterMedium() const;         // 0x773ce0
    bool isWaterShallow() const;        // 0x773cf0

    unsigned char m_id;                 // +0x8, its number, its index in g_terrains
    LocalizedString m_name;             // +0xc, its name, by string id
    // +0x20, 1 for the thirty terrains (70 to 99) the texts call moddable,
    // 0 for the others.
    int m_moddable;
    int unk_0x24;                       // +0x24, not set by the constructor
    // +0x28, what kind of ground it is: the Flags the constructor takes, which
    // the predicates read bit by bit (a byte, shifted and masked).
    union {
        int m_flags;
        struct {
            bool m_mediumWater : 1;
            bool m_deepWater : 1;
            bool m_shallowWater : 1;
            bool m_walkableShallows : 1;
            bool m_beach : 1;
            bool m_land : 1;
            bool m_ice : 1;
            bool m_snow : 1;
        };
    };
    // +0x2c, the terrains of the DLC packages that add this one.
    CountedIntrusiveList<DlcPackageTerrain, &DlcPackageTerrain::m_terrainLink> m_packages;
};

// The terrains by number (0xaf541c), filled by Terrain::create.
extern std::vector<ref_ptr<Terrain>> g_terrains;

// The terrain of the game's world's map at a tile (0x76f430) or a place
// (0x76f460).
Terrain *getTerrainAt(int x, int y);
Terrain *getTerrainAt(float x, float y);

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(Terrain, m_id) == 0x8, "");
static_assert(offsetof(Terrain, m_name) == 0xc, "");
static_assert(offsetof(Terrain, m_moddable) == 0x20, "");
static_assert(offsetof(Terrain, m_flags) == 0x28, "");
static_assert(offsetof(Terrain, m_packages) == 0x2c, "");
static_assert(sizeof(Terrain) == 0x34, "");
#endif
