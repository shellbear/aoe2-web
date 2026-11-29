// intrin.h for the browser: the compiler intrinsics the game uses, as
// Microsoft's documents them (its compiler makes each one instruction).
#pragma once

#include <stddef.h>

// rep movsd: `count` 32-bit words copied forward one at a time, so a
// destination after an overlapping source repeats the source's first words
// (TreatyTimer's constructor, game/world.cpp, clears its town areas so).
inline void __movsd(unsigned long *destination, const unsigned long *source, size_t count)
{
    for (size_t i = 0; i < count; i++)
        destination[i] = source[i];
}
