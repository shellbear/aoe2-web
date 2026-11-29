// staticsoundplayer.cpp: the player of a static sound (staticsound.h). A player
// is the Sound that a StaticSound makes each time it plays: it holds either the
// sound's own DirectSound buffer, when no other player has it, or a copy of it,
// and it is in the sound's list of players. The sound fades out and stops the
// players it made for play (1 in their +0x30) when it plays again.
//
// The file runs from 0x46c1d0 to 0x46c760: the helpers of the volume
// (0x46c1d0, a factor to hundredths of a decibel; 0x46c220, a step of at most
// 0.1 towards a value), the constructor and the destructors, the instances of
// the intrusive list's templates, and the members of the class in the order of
// their decorated names (lower case, 0x46c4a0 to 0x46c760). StaticSound's file
// lies behind it (0x46c770 on); in front of it, StaticSoundTrigger's (to
// 0x46c150) and the other volume helper (0x46c180, which StaticsoundTrigger's
// file leaves out). Its data is none, and the player shares the sound's.
//
// The deleting destructor (0x46c3b0, the compiler's) is claimed on the
// destructor's comment. Not written here:
//   0x46c620               StaticSoundPlayer::isBufferLoaded is the compiler's copy of
//                          StaticSound::isLoaded (staticsound.cpp): one code for
//                          the two, which the linker folded at this address
// setBufferVolume calls FUN_0046c1d0, the volume helper in front of the file, and
// Sound::updateVolume its step (0x46c220); both are below.

#include "engine/sound/staticsound.h"

#include <stddef.h>
#include <math.h>

#include "engine/core/intrusivelist.h"
#include "engine/core/refcounted.h"
#include "engine/resource/resourcename.h"
#include "engine/sound/soundmanager.h"
#include "engine/strings/strings.h"

// 0x46c1d0
// A factor of the volume (1 the loudest) to hundredths of a decibel, which is
// what DirectSound takes: 0 at 1, -10000 at 0. The exponent is the fourth root
// of the factor, whose inverse the other helper (0x46c180) takes.
float FUN_0046c1d0(float factor)
{
    factor = static_cast<float>(pow(factor, 1.0f / 4.0f));
    factor = 1.0f - factor;
    return factor * -100.0f;
}

// 0x46c220
// The fade of a sound's volume moves from `current` towards `target` in steps
// of at most 0.1, so that a change of volume is not a click.
float stepVolume(float target, float current)
{
    if (target > current) {
        if (target - current > 0.1f)
            target = current + 0.1f;
    }
    else if (current - target > 0.1f) {
        target = current - 0.1f;
    }
    return target;
}

// 0x46c280
// Its buffer is not got yet: loadBuffer gets it (and starts it if its state says
// it plays) once the player is in the sound's list.
StaticSoundPlayer::StaticSoundPlayer(const ref_ptr<StaticSound> &sound, int unk)
    : Sound(sound.pointer->m_kind, unk), m_sound(sound)
{
    m_sound.pointer->m_players.InsertHead(this);
    loadBuffer();
}

// 0x46c320, 0x46c3b0 (deleting)
StaticSoundPlayer::~StaticSoundPlayer()
{
    releaseBuffer();
    m_sound.pointer->m_players.Remove(this);
}

// 0x46c3e0
template
void IntrusiveList<StaticSoundPlayer, &StaticSoundPlayer::m_link>::InsertHead(StaticSoundPlayer *element);

// 0x46c430
template
void IntrusiveList<StaticSoundPlayer, &StaticSoundPlayer::m_link>::Remove(StaticSoundPlayer *element);

// 0x46c490
template
IntrusiveListLink<StaticSoundPlayer> *IntrusiveList<StaticSoundPlayer, &StaticSoundPlayer::m_link>::ToLink(
    StaticSoundPlayer *element);

// 0x46c4a0
// Its buffer's volume: the factor to hundredths of a decibel, which DirectSound
// takes.
void StaticSoundPlayer::setBufferVolume(float volume)
{
    if (m_buffer != NULL) {
        volume = FUN_0046c1d0(volume);
        m_buffer.GetInterfacePtr()->SetVolume(static_cast<int>(volume * 100.0f));
    }
}

// 0x46c4f0
// The sound's buffer is free again for another player to play itself.
void StaticSoundPlayer::releaseBuffer()
{
    if (m_sound.pointer->m_bufferPlayer == this)
        m_sound.pointer->m_bufferPlayer = NULL;
}

// 0x46c500
String StaticSoundPlayer::getDescription()
{
    return String("Static Sound: %s\n", m_sound.pointer->m_name.getDescription().cString());
}

// 0x46c5c0
const ResourceName *StaticSoundPlayer::getResourceName() const
{
    return &m_sound.pointer->m_name;
}

// 0x46c5d0
// Whether its buffer is playing (or looping); a buffer that is lost is not.
bool StaticSoundPlayer::isBufferPlaying()
{
    if (m_buffer != NULL) {
        DWORD status = 0;
        m_buffer.GetInterfacePtr()->GetStatus(&status);
        if ((status & (DSBSTATUS_PLAYING | DSBSTATUS_LOOPING)) != 0)
            return true;
    }
    return false;
}

// 0x46c620
// The same bytes as StaticSound::isLoaded, which the linker folded with it.
bool StaticSoundPlayer::isBufferLoaded()
{
    return m_buffer != NULL;
}

// 0x46c630
void StaticSoundPlayer::playBuffer()
{
    if (m_buffer != NULL) {
        updateVolume(false);
        m_buffer.GetInterfacePtr()->Play(0, 0, 0);
    }
}

// 0x46c660
// It plays the sound's buffer itself when no other player has it, and a copy of
// it otherwise, which it stops and rewinds; a state that plays starts it.
void StaticSoundPlayer::loadBuffer()
{
    if (m_sound.pointer->m_buffer == NULL)
        m_sound.pointer->reload();
    IDirectSoundBufferPtr buffer = m_sound.pointer->m_buffer;
    if (buffer != NULL) {
        if (m_sound.pointer->m_bufferPlayer == NULL) {
            m_sound.pointer->m_bufferPlayer = this;
            m_buffer = buffer;
        }
        else {
            // The address of a counted pointer lets go of the one it holds.
            g_soundManager->m_directSound.GetInterfacePtr()->DuplicateSoundBuffer(buffer, &m_buffer);
        }
        m_buffer.GetInterfacePtr()->Stop();
        m_buffer.GetInterfacePtr()->SetCurrentPosition(0);
        if (isAlive())
            playBuffer();
    }
}

// 0x46c760
void StaticSoundPlayer::stopBuffer()
{
    if (m_buffer != NULL)
        m_buffer.GetInterfacePtr()->Stop();
}
