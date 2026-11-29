// difficulty.h: the levels of difficulty of the computer players, from
// Hardest (0) to Easiest (4), each a shared object in one table that the
// engine's start fills (Difficulty::create) and its stop empties.
//
// Original path: game/settings/difficulty.h is a path the executable passes,
// from an inline function of this header (line 108, inlined into the AI at
// 0x516c80). The class name is from RTTI (Difficulty, derived from
// RefCounted; the game holds them as ref_ptr<const Difficulty>, by the RTTI
// of DataExchange<ref_ptr<const Difficulty>>). create and destroy are the
// engine's names for a subsystem's start and stop (engine/core/singleton.h);
// every other name is ours.

#pragma once

#include <stddef.h>

#include <utility>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "game/basegame.h"

class Difficulty : public RefCounted {
public:
    // 0x6080f0. `random` is the base and the spread of the number
    // drawRandom() draws.
    Difficulty(int id, const LocalizedString &name, const std::pair<int, int> &random);

    // 0x608270, 0x608820: fill and empty the table of the levels.
    static Result create();
    static Result destroy();

    // 0x608240: whether the level lists a behaviour of the computer players
    // (the tactical AI asks for 0, at 0x531000; Hardest lists 0 and 1, Hard
    // and Moderate 0, the two easiest none).
    bool allows(int behaviour) const;
    // Adds a behaviour to the list (inlined into create, which lists them
    // through it: the value travels as its argument).
    void allow(int behaviour) { m_behaviours.push_back(behaviour); }

    // A number from the base up to the base plus the spread, which a
    // computer player's main decision AI sends the others (0x516c80).
    int drawRandom() const
    {
        // The executable's line (108) written out: a `// :N` marker maps
        // lines only in the file compare.py scores, so __LINE__ gave the
        // draw 47 in every build (found by callorderscan --args).
        return m_randomBase + debug_rand(__FILE__, 108) % m_randomSpread;
    }

    int m_id;                       // +0x8, its index in the table
    LocalizedString m_name;         // +0xc, "Hardest" to "Easiest"
    int m_randomBase;               // +0x20
    int m_randomSpread;             // +0x24
    std::vector<int> m_behaviours;  // +0x28, what allows() looks in
};

// The levels by their numbers (0xaf28d0), Hardest first.
extern std::vector<ref_ptr<const Difficulty>> g_difficulties;

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(Difficulty, m_id) == 0x8, "");
static_assert(offsetof(Difficulty, m_name) == 0xc, "");
static_assert(offsetof(Difficulty, m_randomBase) == 0x20, "");
static_assert(offsetof(Difficulty, m_randomSpread) == 0x24, "");
static_assert(offsetof(Difficulty, m_behaviours) == 0x28, "");
static_assert(sizeof(Difficulty) == 0x34, "");
#endif
