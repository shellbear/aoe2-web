// limitedcivpool.h: the civilizations a game may be played with when its
// pool is limited ("IDS_GAME_OPTIONS_FIELD_LIMITED_CIV_POOL"): four of the
// original civilizations (those of The Age of Kings and The Conquerors in
// the expansions' data set), one of The Forgotten's and one of each of The
// African Kingdoms' and Rise of the Rajas', chosen by the day, so that the
// pool changes with it and is the same for every player on one day. A
// game's options (game/settings/gameoptions.h) make a new one with each
// reset.
//
// Original path: not known; game/dlc/limitedcivpool.cpp is provisional,
// after the class. The class name is from RTTI (LimitedCivPool, derived from
// RefCounted); every other name is ours.

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/steam/steamapp.h"

class Civilization;
class DlcPackageCivilization;

// 0xa0 bytes. A class with a pointer: /sdl zeroes it before its constructor
// runs, which is what gives m_chosen its zeros.
class LimitedCivPool : public RefCounted {
public:
    // 0x5dd8d0: the pool of a day (only the day's place in the cycle is
    // kept; the time stamp and the day's number are -1).
    LimitedCivPool(int dayNumber);
    // 0x5dd990: the pool of today.
    LimitedCivPool();
    // 0x5dda40. Slot 1 is the deleting destructor (0x5ddab0, the
    // compiler's).
    ~LimitedCivPool();

    // 0x5ddae0: chooses the civilizations of the day.
    void choose();
    // 0x5de7c0: whether the pool has a civilization, of a package whose
    // subscription state is at least `minimum`.
    bool contains(const Civilization *civilization, SteamApp::SubscriptionState minimum) const;
    // 0x5ddfb0: the description of the pool: for each package of its
    // civilizations, by the packages' numbers, a line with the package's
    // name and its civilizations ("\n    * %s: " and ", " between them),
    // for a saved game's details (GameOptions::getDetails). The name is
    // ours, chosen to sort between choose and contains as the code lies
    // (the game setup screen's status, gamesetupscreen_status.cpp, still
    // reaches it through its own placeholder).
    String civilizationsDescription() const;

    // +0x8, the civilizations chosen, each as a package brings it.
    std::vector<ref_ptr<DlcPackageCivilization>> m_civilizations;
    // +0x14: how many times each place was chosen, by the place of the
    // civilization in the list it was chosen from (whichever list that is).
    int m_chosen[32];
    int m_timeStamp;        // +0x94, of when it was made (engine/core/timestamp.h)
    int m_dayNumber;        // +0x98, of that time stamp
    int m_cycleDay;         // +0x9c, the day's place in the cycle of 180 days
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(LimitedCivPool, m_civilizations) == 0x8, "");
static_assert(offsetof(LimitedCivPool, m_chosen) == 0x14, "");
static_assert(offsetof(LimitedCivPool, m_timeStamp) == 0x94, "");
static_assert(offsetof(LimitedCivPool, m_dayNumber) == 0x98, "");
static_assert(offsetof(LimitedCivPool, m_cycleDay) == 0x9c, "");
static_assert(sizeof(LimitedCivPool) == 0xa0, "");
#endif
