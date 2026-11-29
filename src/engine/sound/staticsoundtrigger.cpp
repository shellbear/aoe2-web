// staticsoundtrigger.cpp: the trigger of a static sound
// (staticsoundtrigger.h).
//
// The file starts at 0x46bfc0, behind the sound manager's (whose last
// function, SoundManager::update at 0x46bf70, has a name in lower case),
// with the constructor; the deleting destructor (0x46c060) and slots 4, 3
// and 2 follow. Its end is not settled: StaticSoundPlayer's file starts at
// latest with that class's constructor (0x46c280). In between, three
// functions of the volume (0x46c180, a level in hundredths of a decibel to a
// factor, written here as the game's sounds reach it; 0x46c1d0, the
// reverse; 0x46c220, a step of at most 0.1 towards a value) may end this
// file or start that one. The deleting destructor is the compiler's.

#include "engine/sound/staticsoundtrigger.h"

#include <math.h>

#include <utility>

#include "engine/core/refcounted.h"
#include "engine/sound/staticsound.h"
#include "engine/strings/strings.h"
#include "keptoutofline.h"

// 0x46bfc0
StaticSoundTrigger::StaticSoundTrigger(ref_ptr<StaticSound> sound, int playMode, float volume, float unk)
    : m_sound(std::move(sound)), m_playMode(playMode), m_volume(volume), unk_0x14(unk)
{
}

// 0x46c060 (deleting)
// The compiler's destructor, expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(StaticSoundTrigger::~StaticSoundTrigger);

// 0x46c0e0
String StaticSoundTrigger::describe()
{
    return m_sound.pointer->describe();
}

// 0x46c140
bool StaticSoundTrigger::isLoaded()
{
    return m_sound.pointer->isLoaded();
}

// 0x46c150
void StaticSoundTrigger::play()
{
    m_sound.pointer->play(m_playMode, m_volume, unk_0x14);
}

// 0x46c180
float soundLevelToFactor(int level)
{
    return powf(1.0f - (float)level / -10000.0f, 4.0f);
}
