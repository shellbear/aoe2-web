// rmm_tdbc.h: the random maps' database of Age of Empires II
// (TRIBE_RMM_Database_Controller, by RTTI; vtable 0x9cc254): the engine's
// (RGE_RMM_Database_Controller) with the game's own ways of making a map's
// parts. 0x5720 bytes, no members of its own.
//
// Original path: game/randommap/rmm_tdbc.cpp, the path its checks pass
// (0x600630 on). The header's name is assumed. Reconstructed in rmm_tdbc.cpp:
// the constructors and slots 3 to 8.
//
// Its other slots are not reached: only RGE_Map's slot 12 (0x83c930) drives
// them (slots 7, 1, 8), no call of it was found, and the game's maps come
// from TRIBE_Map's scripts (0x861b00); the data file has no maps (rmm_dbct.h).

#pragma once

#include "game/randommap/rmm_dbct.h"

class TRIBE_RMM_Database_Controller : public RGE_RMM_Database_Controller {
public:
    // 0x6004a0: the engine's database read; its result is handed on.
    TRIBE_RMM_Database_Controller(Result *result, Stream *infile);
    // 0x600430: the engine's from its text files (rmm_dbct.h).
    TRIBE_RMM_Database_Controller(const char *landsFile, const char *terrainsFile, const char *objectsFile,
                                  const char *mapsFile);
    // Slot 0 is the deleting destructor (0x6005d0); the destructor is
    // the compiler's, left undeclared (lever ec): an empty declared one
    // stores the vtable, which the executable's does not.
    // Slot 3, 0x6006e0: the base's lands, then for the map types below 5
    // each wall dropped at even odds (to the map's edge), type 8's west or
    // north pair; for types 2 to 6 and 8, at even odds, the lands' zones
    // (the even lands', then the odd ones', each all one zone or each its
    // own at even odds) and the shallows between them (addShallows), else
    // type 4 and up one zone (type 4 the base terrain 0 too); types 5 and 8
    // share 70 per cent of the map's inside among the lands.
    void setupLands(char keepPlayerOrder) override;
    // Slot 4, 0x601360: the base's terrains, their clumps scaled up with the
    // land area (beyond 20000 tiles) but for terrain 6; then, one time in
    // four, some terrains' sizes and clumps changed, else only whether
    // terrains 6, 10 and 13 avoid the lands.
    void setupTerrains() override;
    // Slot 5, 0x600a80: the base's objects; starting in the Dark Age, one
    // group of objects 0x53 and none of 0x6d; type 6 gets a land in the
    // middle first; types 0 and 1 1 to 4 small extra lands (at most 10 lands
    // with the players'), each placed at random 20 tiles from the others
    // (in 1000 tries) with a group of objects 0x66 or 0x42; then the
    // exclusion zones of objects 59, 65, 66 and 102.
    void setupObjects() override;
    // Slot 6, 0x600630: the base's elevations, their sizes scaled by 70 to
    // 130 per cent (five times that for type 7).
    void setupElevations() override;
    // 0x6011d0: the shallows module for this map: one connection through
    // the lands' places, terrains 1 and 22 of size 2 and variance 1 made 4,
    // their costs and terrain 4's raised.
    void addShallows();
    // Slot 7, 0x601580: the base's, keeping the players' order unless the
    // game's options randomise their places; true.
    bool setupMap(RGE_Map *map, BaseWorld *world, unsigned char mapType, int playerCount, char keepPlayerOrder) override;
    // Slot 8, 0x601570: the base's; true.
    bool clearMap() override;
};
