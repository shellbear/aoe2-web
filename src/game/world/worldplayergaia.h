// worldplayergaia.h: the world's player 0, nature (WorldPlayerGaia, by
// RTTI), derived from WorldPlayer (game/world/worldplayer.h); its factory
// makes it (game/world/worldplayerfactory.h).
//
// Original path: game/world/worldplayergaia.cpp, the path its random draws
// pass (0x758a74, 0x758d2a). Its code runs from about 0x758030 to 0x759610.
// 0x29b0 bytes. Partly reconstructed: the constructor its factory calls,
// the destructor, the small slots and slot 28, the save (0x758e90) and its
// constructor from a saved game (0x7581f0). The members it adds are named only by what the written
// functions do with them.

#pragma once

#include "game/world/worldplayer.h"

class RGE_Object_List;
class RGE_Static_Object;

// One of Gaia's five lists of objects, with three numbers (0x10 bytes). The
// third list holds the animals of seven masters (slots 67 and 68); slot 31
// clears the first and the last number of each.
struct WorldPlayerGaiaList {
    RGE_Object_List *list;              // +0x0
    float unk_0x4;                      // +0x4, 1 when made
    int unk_0x8;                        // +0x8
    int unk_0xc;                        // +0xc, 100 when made
};

class WorldPlayerGaia : public WorldPlayer {
public:
    // 0x7581f0: read back from a saved game by its factory
    // (WorldPlayerFactoryT's slot 0): WorldPlayer's part, then what save
    // (0x758e90) wrote after it.
    WorldPlayerGaia(Result *result, Stream *stream, World *world, WorldPlayerIndexIncludingGaia index);
    // 0x7589c0
    WorldPlayerGaia(World *world, const WorldPlayerSettings &settings);
    // Deletes its five lists (0x758c10; 0x758c90 deleting).
    ~WorldPlayerGaia() override;

    // Slot 26: adds the world's +0xe4 to its +0x270c, then the base's
    // (WorldPlayerBase's, not WorldPlayer's).
    void update() override;                                      // 0x7595e0
    Result save(Stream *outfile) override;                         // 0x758e90
    // Slot 31 (placeStart): clears the first and the last number of its lists.
    void placeStart() override;                                    // 0x758da0
    // Slots 67 and 68: an animal of one of seven masters (0x405, 0x7e, 0x32c,
    // 0x1e6, 0x407, 0x471, 0x46f) also goes in its third list, at a random
    // place, and out of it; then WorldPlayer's.
    RGE_Static_Object **addObject(RGE_Static_Object *object, int alive, int doppleganger) override; // 0x758cc0
    void removeObject(RGE_Static_Object *object, int alive, int doppleganger, RGE_Static_Object **entry) override; // 0x758e10
    // No place in the scenario (g_gaiaScenarioPlayerIndex, 8); the colour 6.
    ScenarioPlayerIndexNoGaia getScenarioPlayerIndex() override;   // slot 85, 0x758d80
    void resetColor() override;                                    // slot 84, 0x7595d0

    float unk_0x270c;                   // +0x270c
    int unk_0x2710;                     // +0x2710, 59 when made
    WorldPlayerGaiaList m_lists[5];     // +0x2714
    bool unk_0x2764;                    // +0x2764
    int unk_0x2768;                     // +0x2768
    int unk_0x276c;                     // +0x276c, 1000 when made
    int unk_0x2770;                     // +0x2770, a random 1320000 to 1680000 when made
    float unk_0x2774;                   // +0x2774, 40 when made
    float unk_0x2778[9];                // +0x2778, -1 when made
    float unk_0x279c[9];                // +0x279c, -1 when made
    int unk_0x27c0;                     // +0x27c0
    int unk_0x27c4[10];                 // +0x27c4
    int unk_0x27ec;                     // +0x27ec, -1 when made
    int unk_0x27f0;                     // +0x27f0
    int unk_0x27f4[100];                // +0x27f4
    int unk_0x2984;                     // +0x2984, -1 when made
    int unk_0x2988[10];                 // +0x2988
};

// No place in the scenario: the TypedIndex of 8 (0xaad4e0).
extern ScenarioPlayerIndexNoGaia g_gaiaScenarioPlayerIndex;

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(WorldPlayerGaia, unk_0x270c) == 0x270c, "");
static_assert(offsetof(WorldPlayerGaia, m_lists) == 0x2714, "");
static_assert(offsetof(WorldPlayerGaia, unk_0x2764) == 0x2764, "");
static_assert(offsetof(WorldPlayerGaia, unk_0x2778) == 0x2778, "");
static_assert(offsetof(WorldPlayerGaia, unk_0x27f4) == 0x27f4, "");
static_assert(offsetof(WorldPlayerGaia, unk_0x2988) == 0x2988, "");
static_assert(sizeof(WorldPlayerGaia) == 0x29b0, "");
#endif
