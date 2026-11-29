// effects.h: the effects of the game's data (RGE_Effects, by RTTI): what a
// technology, a civilization or a team bonus does, each a name and a list of
// commands on a player (an attribute of its master objects set, raised or
// multiplied, a master object enabled or upgraded, a resource changed...).
// The data file holds them after the map's part, read by the world's
// initEffects (BaseWorld's slot 26; the world makes a TRIBE_Effects,
// teffects.h).
//
// Original path: not known; effects.cpp is provisional (the code lies between
// the minimap's and map.cpp's, 0x8332c0 to 0x834a10). The class names are
// from RTTI; the commands' fields follow the community's names for the data
// file's effects (type, A, B, C, D); the other names are ours.

#pragma once

#include <stddef.h>

#include "engine/result.h"

class Stream;
class WorldPlayer;

// A command of an effect: 0xc bytes, its fields read one by one. `c` is read
// as two bytes, but only its first is used.
struct RGE_Effect_Command {
    unsigned char m_type;   // +0x0, 0 to 6 and 10 to 16 (RGE_Effects), 101 to 103 (TRIBE_Effects)
    short m_a;              // +0x2, a master object's or a resource's number
    short m_b;              // +0x4, a class, a new master object, or a flag
    unsigned char m_c;      // +0x6, an attribute or a flag
    char unk_0x7;           // +0x7, the second byte read with `c`
    float m_d;              // +0x8, the amount
};

// An effect: 0x2c bytes. The name is read and written as 31 bytes, from +0x2
// (both the reading and the writing pass that address).
struct RGE_Effect {
    short unk_0x0;                      // +0x0, not in the data file
    char m_name[31];                    // +0x2
    char unk_0x21[3];                   // +0x21
    short m_commandCount;               // +0x24
    RGE_Effect_Command *m_commands;     // +0x28, null for none
};

// 0xc bytes. The deleting destructor (0x833840) is the compiler's.
class RGE_Effects {
public:
    // 0x8332c0: reads the effects: their number, then each one's name, its
    // number of commands and its commands. The first failure goes to
    // `result` and ends the reading.
    RGE_Effects(Result *result, Stream *stream);
    virtual ~RGE_Effects();             // 0x8337a0
    // Slot 1 (0x833b80): writes the effects as the constructor reads them.
    virtual Result write(Stream *stream);
    // Slot 2 (0x833870): the effect of a number done to a player: each of its
    // commands on the player; nothing for a number out of range.
    virtual void applyEffect(short effect, WorldPlayer *player);

    // 0x833b50: the effect of a number, null when it is out of range.
    RGE_Effect *getEffect(short effect);

    RGE_Effect *m_effects;              // +0x4
    int m_count;                        // +0x8
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RGE_Effect_Command) == 0xc, "");
static_assert(offsetof(RGE_Effect, m_commandCount) == 0x24, "");
static_assert(sizeof(RGE_Effect) == 0x2c, "");
static_assert(sizeof(RGE_Effects) == 0xc, "");
#endif
