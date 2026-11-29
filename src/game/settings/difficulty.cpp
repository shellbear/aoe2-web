// difficulty.cpp: the levels of difficulty (difficulty.h), which the engine
// creates as its sixteenth subsystem.
//
// Original path: not known; game/settings/difficulty.cpp is provisional,
// after its header's path. The file runs from 0x607ed0 to 0x6088e0. The
// compiler emits a file's functions in the order of their decorated names,
// templates first: the file starts with the one template it instantiates
// first (std::vector<ref_ptr<const Difficulty>>::_Resize, which no other file
// shares), behind the constructor of CivilizationMode (0x607e20) that ends
// the file in front, and ends where game/settings/gamemode.cpp starts with
// its own templates. The static initialiser 352 (0x41e3f0) registers the
// destructor of the table, which the compiler initialises statically.
//
// Not written here, as they come from templates or from the compiler:
//   0x607ed0               std::vector<ref_ptr<const Difficulty>>::_Resize,
//                          instantiated by resize()
//   0x6081b0               Difficulty's deleting destructor
//
// Difficulty::create holds each new level in a ref_ptr made of it, with
// ref_ptr's constructor from a pointer (engine/core/refcounted.h), and makes
// the names with LocalizedString's constructors (engine/reflect/pending.h).
// What is left (same 0.94) is where the compiler keeps the values on the
// stack.

#include "game/settings/difficulty.h"

#include <algorithm>
#include <utility>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "keptoutofline.h"

// Defined here.

// 0x41e3f0 (static initialiser 352)
std::vector<ref_ptr<const Difficulty>> g_difficulties;

// 0x6080f0
Difficulty::Difficulty(int id, const LocalizedString &name, const std::pair<int, int> &random)
    : m_id(id), m_name(name), m_randomBase(random.first), m_randomSpread(random.second)
{
}

// 0x608240
bool Difficulty::allows(int behaviour) const
{
    return std::find(m_behaviours.begin(), m_behaviours.end(), behaviour) != m_behaviours.end();
}

// 0x608270
// The names are the texts 11216 ("Hardest") to 11220 ("Easiest").
Result Difficulty::create()
{
    g_difficulties.resize(5);

    ref_ptr<Difficulty> hardest(new Difficulty(0, LocalizedString(11216), std::make_pair(1400, 500)));
    hardest.pointer->allow(0);
    hardest.pointer->allow(1);
    g_difficulties[0] = hardest.pointer;

    ref_ptr<Difficulty> hard(new Difficulty(1, LocalizedString(11217), std::make_pair(1000, 400)));
    hard.pointer->allow(0);
    g_difficulties[1] = hard.pointer;

    ref_ptr<Difficulty> moderate(new Difficulty(2, LocalizedString(11218), std::make_pair(700, 300)));
    moderate.pointer->allow(0);
    g_difficulties[2] = moderate.pointer;

    ref_ptr<Difficulty> standard(new Difficulty(3, LocalizedString(11219), std::make_pair(450, 200)));
    g_difficulties[3] = standard.pointer;

    ref_ptr<Difficulty> easiest(new Difficulty(4, LocalizedString(11220), std::make_pair(300, 100)));
    g_difficulties[4] = easiest.pointer;

    return Result();
}

// 0x608820
Result Difficulty::destroy()
{
    g_difficulties.clear();
    return Result();
}

// 0x6081b0 (deleting)
KEPT_OUT_OF_LINE_CALLED(Difficulty::~Difficulty);
