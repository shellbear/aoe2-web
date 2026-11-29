// techtreelayout.h: the layout of the tech tree the game shows (the data
// file's last part): its ages, buildings, units and researches, each with
// where it stands and what it leads to. The world has one and each player a
// copy, the Definitive Edition's player's "tech_tree_help".
//
// Original path: not known; techtreelayout.cpp is provisional. The class has
// no virtual function, so no RTTI: its name and every member name are ours,
// the records' after the data file's fields in the community's description
// of its format. Partly reconstructed: the reading constructor, the reading,
// the destructor, a player's copy and the statuses for its civilization, the
// lookups and setters they use, and the save.

#pragma once

#include <stddef.h>

#include "engine/result.h"

class Stream;
class WorldPlayer;

// The statuses of the entries: 3 is not available (2 is what a tech tree
// effect's enabling gives).

// A list of the numbers of buildings, units or researches: calloc'd, the
// count first. Before version 10.84 the list has a fixed size (40, or 100
// from 10.38) and the count says how much of it is used.
struct TechTreeList {
    unsigned char count;            // +0x0
    int *items;                     // +0x4
};

// What every entry has: the slots used, and the unit or research and the
// mode of each (0x54 bytes, read whole).
struct TechTreeCommon {
    unsigned char slotsUsed;        // +0x0 (a byte: the status update reads only it)
    char unk_0x1[3];                // +0x1
    int unitResearch[10];           // +0x4
    int mode[10];                   // +0x2c
};

// 0x90 bytes.
struct TechTreeAge {
    int id;                         // +0x0
    int status;                     // +0x4, read as one byte
    int lineMode;                   // +0x8 (from version 9.51)
    TechTreeList buildings;         // +0xc
    TechTreeList units;             // +0x14
    TechTreeList researches;        // +0x1c
    TechTreeCommon common;          // +0x24
    unsigned char numBuildingLevels;        // +0x78 (from version 9.39)
    unsigned char buildingsPerZone[10];     // +0x79 (3 before version 10.38)
    unsigned char groupLengthPerZone[10];   // +0x83
    unsigned char maxAgeLength;             // +0x8d
};

// 0x88 bytes.
struct TechTreeBuilding {
    int id;                         // +0x0
    int enablingResearch;           // +0x4 (from version 9.91)
    int status;                     // +0x8, read as one byte
    int lineMode;                   // +0xc (from version 9.51)
    TechTreeList buildings;         // +0x10
    TechTreeList units;             // +0x18
    TechTreeList researches;        // +0x20
    TechTreeCommon common;          // +0x28
    unsigned char locationInAge;            // +0x7c (from version 9.39)
    unsigned char unitsTechsTotal[5];       // +0x7d
    unsigned char unitsTechsFirst[5];       // +0x82 (from version 9.42)
};

// 0x7c bytes.
struct TechTreeUnit {
    int id;                         // +0x0
    int enablingResearch;           // +0x4 (from version 9.91)
    int status;                     // +0x8, read as one byte
    int lineMode;                   // +0xc (from version 9.51)
    int upperBuilding;              // +0x10
    int requiredResearch;           // +0x14 (from version 9.5)
    TechTreeList units;             // +0x18 (from version 9.39)
    TechTreeCommon common;          // +0x20
    int verticalLine;               // +0x74 (from version 9.39)
    int locationInAge;              // +0x78 (from version 9.46)
};

// 0x84 bytes.
struct TechTreeResearch {
    int id;                         // +0x0
    int status;                     // +0x4, read as one byte
    int lineMode;                   // +0x8 (from version 9.51)
    int upperBuilding;              // +0xc
    TechTreeList buildings;         // +0x10
    TechTreeList units;             // +0x18
    TechTreeList researches;        // +0x20
    TechTreeCommon common;          // +0x28
    int verticalLine;               // +0x7c (from version 9.39)
    int locationInAge;              // +0x80 (from version 9.46)
};

// 0x2c bytes, at World's +0x2a8; each player has a copy.
class TechTreeLayout {
public:
    // 0x84e9c0: a player's copy of the world's (none when `world` is null).
    TechTreeLayout(TechTreeLayout *world, int unk);
    // 0x84ef50: empty, then read from the stream when there is one; the
    // reading's failure goes to `result`.
    TechTreeLayout(Result *result, Stream *stream, int unk);
    // 0x84f060: frees the lists and the tables.
    ~TechTreeLayout();

    // 0x84f390: an entry that needs another one that is not available (3)
    // is not available either: the buildings, units and researches, each
    // over its slots (mode 0 an age, 1 a building, 2 a unit, 3 a research).
    // Once over: an entry made unavailable after its turn stays available.
    int updateStatuses();
    // 0x84f860: the statuses for a civilization (by its number): what its
    // master player's tech tree effect (the master player's +0x2a) enables
    // or disables, the units of the technologies it cannot research, and
    // the units of the other civilizations' own technologies; then
    // updateStatuses. 0 for a number past the data set's civilizations, else 1
    // (an int: its caller compares eax with 1).
    int setCivilization(int civilization);
    // 0x84fd40: the statuses for a player: its civilization's.
    void setPlayer(WorldPlayer *player);
    // 0x84f610: every entry's places forgotten.
    void clearPlaces();
    // 0x84f710: how many technologies and units in each age a building has.
    int countBuildingItems(TechTreeBuilding *building);
    // 0x84f800: the places of the ages' units, technologies and buildings.
    int computePlaces();
    // 0x84fd60: the statuses as a player has them, from what it has built and
    // researched.
    int setPlayerStatuses(WorldPlayer *player);
    // 0x8556c0: every entry's status, but those that have `except`.
    void setAllStatuses(int status, int except);
    // Not known what it counts: every caller divides by it (folded at 0x43eb40
    // with the other functions that return 1).
    int getItemsPerColumn() { return 1; }
    // 0x850040: the number of a building's items, one more for a castle's
    // units for three civilizations and so on.
    int getColumnItems(TechTreeBuilding *building);
    // 0x84ffc0, folded for both kinds: the age (the slot of mode 0), -1 for none.
    int getAge(TechTreeBuilding *building);
    int getAge(TechTreeResearch *research);
    // 0x850000: the same for a unit.
    int getAge(TechTreeUnit *unit);
    // 0x850150: the building a building needs (the slot of mode 1), -1 for none.
    int getUpperBuilding(TechTreeBuilding *building);
    // 0x8501a0, 0x8501c0: the building of a technology, of a unit.
    int getBuilding(TechTreeResearch *research);
    int getBuilding(TechTreeUnit *unit);
    // 0x8501e0, 0x8502f0, 0x850440: what a building, a technology and a unit
    // need of another line; whether anything.
    int getBuildingLinks(TechTreeCommon *links, TechTreeBuilding *building);
    int getResearchLinks(TechTreeCommon *links, TechTreeResearch *research);
    int getUnitLinks(TechTreeCommon *links, TechTreeUnit *unit);
    // 0x84ff90, 0x850120, 0x850630, 0x8505d0: the entry of a number, null for
    // none.
    TechTreeAge *findAge(int id);
    TechTreeBuilding *findBuilding(int id);
    TechTreeResearch *findResearch(int id);
    TechTreeUnit *findUnit(int id);
    // 0x850660: the counts, then the ages, buildings, units and researches.
    Result read(Stream *stream);
    // 0x853580: into a saved game.
    Result save(Stream *outfile);
    // 0x855560: the status (1 to 5) of the entry of a number in a table (1
    // the ages, 2 the buildings, 3 the units, 4 the researches); false when
    // there is no such entry or the status is out of range.
    int setStatus(unsigned char table, int id, int status);
    // The places (0x84f800's): an age's technologies and units, then its buildings.
    int placeAgeResearches(TechTreeAge *age);                       // 0x855c60
    int placeAgeUnits(TechTreeAge *age);                            // 0x855df0
    int setAgeStatus(TechTreeAge *age);                      // 0x855800
    int placeAgeBuildings(TechTreeAge *age);                        // 0x855820
    int placeResearchLine(TechTreeResearch *research);              // 0x855780
    int placeUnitLine(TechTreeUnit *unit);                          // 0x8557c0
    int placeResearchRow(TechTreeResearch *research, TechTreeAge *age);     // 0x855ce0
    int placeUnitRow(TechTreeUnit *unit, TechTreeAge *age);         // 0x855e80
    int placeBuildingRow(TechTreeBuilding *building, TechTreeAge *age);     // 0x8558b0
    int countBuildingRows(TechTreeBuilding *building);              // 0x855970
    int setBuildingRow(TechTreeBuilding *building, int age, int row);       // 0x853380
    int setResearchLine(TechTreeResearch *research, int line);      // 0x8533f0
    int setResearchRow(TechTreeResearch *research, int age, int row);       // 0x853440
    int setUnitLine(TechTreeUnit *unit, int line);                  // 0x8534c0
    int setUnitRow(TechTreeUnit *unit, int age, int row);           // 0x853510
    int getFirstResearch(TechTreeResearch *research);        // 0x8505a0
    int getFirstUnit(TechTreeUnit *unit);                    // 0x850600

    unsigned char m_ageCount;       // +0x0
    TechTreeAge *m_ages;            // +0x4, calloc'd
    unsigned char m_buildingCount;  // +0x8
    TechTreeBuilding *m_buildings;  // +0xc, calloc'd
    unsigned char m_unitCount;      // +0x10
    TechTreeUnit *m_units;          // +0x14, calloc'd
    unsigned char m_researchCount;  // +0x18
    TechTreeResearch *m_researches; // +0x1c, calloc'd
    int unk_0x20;                   // +0x20, the constructor's last argument
    int unk_0x24;                   // +0x24, -1 from the constructor
    int m_totalUnitTechGroups;      // +0x28 (from version 9.39)
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(TechTreeList) == 0x8, "");
static_assert(sizeof(TechTreeCommon) == 0x54, "");
static_assert(offsetof(TechTreeAge, common) == 0x24, "");
static_assert(offsetof(TechTreeAge, maxAgeLength) == 0x8d, "");
static_assert(sizeof(TechTreeAge) == 0x90, "");
static_assert(offsetof(TechTreeBuilding, common) == 0x28, "");
static_assert(offsetof(TechTreeBuilding, unitsTechsFirst) == 0x82, "");
static_assert(sizeof(TechTreeBuilding) == 0x88, "");
static_assert(offsetof(TechTreeUnit, common) == 0x20, "");
static_assert(offsetof(TechTreeUnit, locationInAge) == 0x78, "");
static_assert(sizeof(TechTreeUnit) == 0x7c, "");
static_assert(offsetof(TechTreeResearch, common) == 0x28, "");
static_assert(sizeof(TechTreeResearch) == 0x84, "");
static_assert(offsetof(TechTreeLayout, m_totalUnitTechGroups) == 0x28, "");
static_assert(sizeof(TechTreeLayout) == 0x2c, "");
#endif
