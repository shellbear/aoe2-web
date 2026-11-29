// randommapgroupmanager.h: the groups of random maps. A group is a map the
// player can choose in the game's setup that stands for a set of maps (the
// map numbers 24, 60 and 62 to 66); when a game starts, one of its maps is
// played. The manager knows which maps each group holds.
//
// Original path: game/settings/randommapgroupmanager.cpp, the path its
// choice of a map passes (0x6224d0). RandomMapGroupContainer is named by
// RTTI; RandomMapGroupManager after its file (no text names it); the rest
// are ours. Only what the engine's start reaches is reconstructed
// (randommapgroupmanager.cpp).

#pragma once

#include <unordered_map>
#include <vector>

#include "engine/core/refcounted.h"

class GameOptions;

// The maps of one group. A struct (by RTTI), so /sdl does not clear one.
struct RandomMapGroupContainer : public RefCounted {
    RandomMapGroupContainer() {}
    // 0x622150 is the deleting destructor; the destructor is inline in it.
    virtual ~RandomMapGroupContainer() { m_maps.clear(); }

    std::vector<int> m_maps;    // +0x8
};

class RandomMapGroupManager {
public:
    // Fills the groups.
    RandomMapGroupManager();                        // 0x621df0

    // 0x6222f0: whether the map of a game's options is a group.
    bool isGroupChosen(ref_ptr<GameOptions> options);
    // Whether a map number is a group.
    bool isGroup(int map) const;                    // 0x622360
    // Puts a map in a group; a number that is not a group is ignored.
    void registerMap(int group, int map);           // 0x6223c0
    // 0x6224d0: the map a game of the options plays when it chose a group:
    // one of the group's maps, at random (the game's random numbers), among
    // those a package installed on this computer brings, that can be chosen
    // for the options' game mode and kind of game and that are no group
    // themselves. A map that is not a group gives 13.
    int chooseMap(ref_ptr<GameOptions> options);
    // The maps of the game's groups.
    void setup();                                   // 0x622760

    std::unordered_map<int, ref_ptr<RandomMapGroupContainer>> m_groups;    // +0x0
};

// The groups (0xaf2b44), made by Engine::create and never deleted.
extern RandomMapGroupManager *g_randomMapGroupManager;

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RandomMapGroupContainer) == 0x14, "");
static_assert(sizeof(RandomMapGroupManager) == 0x20, "");
#endif
