// randommanager.h: the engine's seven generators of random numbers, each a
// Mersenne twister seeded with the time.
//
// Original path: not known; engine/core/randommanager.h is provisional. The
// class name is from RTTI (Singleton<RandomManager>); the member names are
// ours. Only the generator at index 3 is drawn from in this build (by
// getRandom, which the game calls twice for a number below 100, 0x604750);
// the seven are kept in a std::array, whose destructor the constructor's
// unwinding calls out of line (0x44a040).

#pragma once

#include <stddef.h>

#include <array>

#include "engine/core/mersennetwister.h"
#include "engine/result.h"

class RandomManager;
// The manager (0xad1464).
extern RandomManager *g_randomManager;

class RandomManager {
public:
    // Seeds the seven with the time and marks the first two (unk_0x9c8).
    RandomManager();                    // 0x449fa0
    ~RandomManager() {}

    static Result create()
    {
        g_randomManager = new RandomManager();
        return Result("", 0);
    }
    static Result destroy()
    {
        delete g_randomManager;
        g_randomManager = NULL;
        return Result("", 0);
    }

    // A number from `min` up to but not including `max`, from generator 3.
    int getRandom(int generator, int min, int max);     // 0x44a0a0

    std::array<MersenneTwister, 7> m_generators;        // +0x0
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RandomManager) == 0x4494, "");
#endif
