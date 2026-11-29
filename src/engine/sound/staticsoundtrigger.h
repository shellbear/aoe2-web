// staticsoundtrigger.h: what the game holds to play a sound when something
// happens (SoundTrigger), and the trigger of one static sound
// (StaticSoundTrigger): the sound, how it plays when it is already playing,
// its volume and a second factor.
//
// Original path: not known; engine/sound/staticsoundtrigger.h is
// provisional. The class names are from RTTI (SoundTrigger, a RefCounted
// with three functions of its own; StaticSoundTrigger). The names of the
// three are ours, chosen so that StaticSoundTrigger's fall in the order of
// their decorated names in staticsoundtrigger.cpp (slot 4, slot 3, slot 2).

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/sound/staticsound.h"
#include "engine/strings/strings.h"

class SoundTrigger : public RefCounted {
public:
    // Plays the sound.
    virtual void play() = 0;            // slot 2
    // Whether the sound is loaded.
    virtual bool isLoaded() = 0;        // slot 3
    // The sound as a text.
    virtual String describe() = 0;      // slot 4
};

class StaticSoundTrigger : public SoundTrigger {
public:
    StaticSoundTrigger(ref_ptr<StaticSound> sound, int playMode, float volume, float unk);   // 0x46bfc0

    void play() override;               // 0x46c150
    bool isLoaded() override;           // 0x46c140
    String describe() override;         // 0x46c0e0

    ref_ptr<StaticSound> m_sound;       // +0x8
    int m_playMode;                     // +0xc, how it plays when it is already playing (1 or 2, StaticSound::play)
    float m_volume;                     // +0x10
    float unk_0x14;                     // +0x14, 1 for every trigger of the interface
};

// 0x46c180: a level in hundredths of a decibel (0 the loudest, below it
// quieter) as a volume factor, the fourth power of 1 + level / 10000.
float soundLevelToFactor(int level);

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(StaticSoundTrigger, m_sound) == 0x8, "");
static_assert(offsetof(StaticSoundTrigger, m_playMode) == 0xc, "");
static_assert(offsetof(StaticSoundTrigger, m_volume) == 0x10, "");
static_assert(offsetof(StaticSoundTrigger, unk_0x14) == 0x14, "");
static_assert(sizeof(StaticSoundTrigger) == 0x18, "");
#endif
