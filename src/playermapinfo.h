// playermapinfo.h: what the random map's making is told of the players
// (PlayerMapInfo, by RTTI): how many there are and which play. The game's
// version (PlayerMapInfoGame) answers from the world's players; the map's
// generator (TRIBE_Map's slot 11) and its modules ask it.
//
// Original path: not known; playermapinfo.cpp is provisional. The file lies
// directly under the source tree, after performancetracker.cpp, and starts at
// 0x762d60 with PlayerMapInfo's constructor. The class names are from RTTI
// (vtables 0x9ddb2c and 0x9ddb44); every other name is ours.

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"

class BaseWorld;
class WorldPlayerIndexPhantomType;
typedef TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff> WorldPlayerIndexIncludingGaia;

// 0xc bytes. Slot 1 is the deleting destructor (0x57d460, the linker's copy
// shared with other classes'); slots 2 to 4 are pure.
class PlayerMapInfo : public RefCounted {
public:
    // 0x762d60
    PlayerMapInfo(BaseWorld *world);

    // Slot 2: the number of the players, Gaia's included.
    virtual WorldPlayerIndexIncludingGaia getPlayerCount() = 0;
    // Slot 3: the last player's index.
    virtual WorldPlayerIndexIncludingGaia getLastPlayer() = 0;
    // Slot 4: whether a player plays. The players are passed as indices by
    // value (a temporary the caller builds on the stack).
    virtual bool isPlaying(WorldPlayerIndexIncludingGaia player) = 0;

    // 0x762ee0: whether a player counts another as its ally (or is it).
    bool areAllies(WorldPlayerIndexIncludingGaia player, WorldPlayerIndexIncludingGaia other);

    BaseWorld *m_world;                 // +0x8
};

// 0xc bytes. Slot 1 is the deleting destructor (0x467d50, the linker's copy
// shared with other classes').
class PlayerMapInfoGame : public PlayerMapInfo {
public:
    // 0x762dc0
    PlayerMapInfoGame(BaseWorld *world);

    WorldPlayerIndexIncludingGaia getPlayerCount() override;    // slot 2, 0x762eb0
    WorldPlayerIndexIncludingGaia getLastPlayer() override;     // slot 3, 0x762e80
    bool isPlaying(WorldPlayerIndexIncludingGaia player) override;                        // slot 4, 0x762f10
};

// 0x10 bytes: the scenario editor's (its Generate Map, 0x66b360): a number
// of players given, all of them but Gaia playing. Slot 1 is the deleting
// destructor (0x4a03d0, the linker's copy shared with other classes').
class PlayerMapInfoScenarioEditor : public PlayerMapInfo {
public:
    // 0x762e20
    PlayerMapInfoScenarioEditor(BaseWorld *world, int playerCount);

    WorldPlayerIndexIncludingGaia getPlayerCount() override;    // slot 2, 0x762ed0
    WorldPlayerIndexIncludingGaia getLastPlayer() override;     // slot 3, 0x762ea0
    bool isPlaying(WorldPlayerIndexIncludingGaia player) override;                        // slot 4, 0x762f30

    int m_playerCount;                  // +0xc, Gaia's included
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(PlayerMapInfoScenarioEditor) == 0x10, "");
static_assert(offsetof(PlayerMapInfo, m_world) == 0x8, "");
static_assert(sizeof(PlayerMapInfoGame) == 0xc, "");
#endif
