// randommanager.cpp: the engine's generators of random numbers
// (randommanager.h).
//
// The unit runs from 0x449fa0 to 0x44a120, between the string servers' file
// (StringServer, 0x449dd0) and engine/reflect/reflect.cpp. In it but not
// written here: the destructor of std::array<MersenneTwister, 7> (0x44a040),
// which the compiler writes. The manager's global (0xad1464) lies just in
// front of the reflection's registry (0xad1468).

#include "engine/core/randommanager.h"

#include "engine/core/mersennetwister.h"

RandomManager *g_randomManager;

// 0x449fa0
RandomManager::RandomManager()
{
    m_generators[0].unk_0x9c8 = true;
    m_generators[1].unk_0x9c8 = true;
    m_generators[2].unk_0x9c8 = false;
    m_generators[3].unk_0x9c8 = false;
    m_generators[4].unk_0x9c8 = false;
    m_generators[5].unk_0x9c8 = false;
    m_generators[6].unk_0x9c8 = false;
}

// 0x44a0a0
// TODO(decomp): `generator` is not read; the draw is always from generator
// 3, which is also what both callers pass.
int RandomManager::getRandom(int generator, int min, int max)
{
    return m_generators[3].range(min, max);
}
