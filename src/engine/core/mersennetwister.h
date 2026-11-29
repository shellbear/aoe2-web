// mersennetwister.h: a generator of random numbers, the Mersenne twister
// MT19937 (Matsumoto and Nishimura): the state of 624 words, reloaded with the
// table of two words as their reference code mt19937ar.c has it, seeded with
// the multiplier 69069 as Shawn Cokus's version (cokus.c) is, and the
// tempering of both.
//
// Original path: not known; engine/core/mersennetwister.h is provisional. No
// name survives (the class has no virtual table); MersenneTwister and the
// member names are ours, reload and seed after Cokus's reloadMT and seedMT,
// which fit the order the compiler emitted them in. A struct: RandomManager
// holds seven, and /sdl does not zero it before its constructor, which it
// would if this type were a class with pointer members.

#pragma once

#include <stddef.h>

struct MersenneTwister {
    enum {
        N = 624,    // the words of the state
        M = 397,
    };

    // Seeded with the time, or with 0x243f6a88 (the first digits of pi's
    // fraction) when there is none.
    MersenneTwister();                  // 0x42c8e0
    // Empty. RandomManager destroys its seven through the copy kept out of
    // line (folded with the game's other empty functions at 0x44a090).
    ~MersenneTwister() {}

    // Makes the next 624 numbers.
    void reload();                      // 0x42c930
    // Fills the state from a seed; the next draw reloads it.
    void seed(unsigned int seed);       // 0x42c9f0

    // The next number, of 32 random bits.
    unsigned int next()
    {
        if (m_next == m_end)
            reload();
        unsigned int y = *m_next++;
        y ^= y >> 11;
        y ^= (y << 7) & 0x9d2c5680;
        y ^= (y << 15) & 0xefc60000;
        return y ^ (y >> 18);
    }
    // A number from `min` up to but not including `max`: the 32 bits scaled
    // to the range.
    int range(int min, int max)
    {
        return min + static_cast<int>((static_cast<long long>(next()) * (max - min)) >> 32);
    }

    unsigned int m_state[N];    // +0x0
    unsigned int *m_next;       // +0x9c0, the word the next draw takes
    unsigned int *m_end;        // +0x9c4, the end of the state
    // +0x9c8: false here; RandomManager sets it for its first two
    // generators. Nothing in this build reads it.
    bool unk_0x9c8;
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(MersenneTwister, m_next) == 0x9c0, "");
static_assert(offsetof(MersenneTwister, m_end) == 0x9c4, "");
static_assert(offsetof(MersenneTwister, unk_0x9c8) == 0x9c8, "");
static_assert(sizeof(MersenneTwister) == 0x9cc, "");
#endif
