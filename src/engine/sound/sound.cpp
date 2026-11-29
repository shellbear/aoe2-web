// sound.cpp: the sounds that play (soundmanager.h). A sound is not a sound
// itself: it is the state one plays in (0 idle, 1 fading out, 2 fading in,
// 3 playing, 4 finished), its volumes and fade times, and the interface by
// which its player (a StaticSoundPlayer or a StreamingSoundPlayer) gives it a
// buffer. The manager keeps it in its list of sounds and, while it plays, in
// its list of the sounds to update.
//
// The file runs from 0x46ab30 to 0x46b390, behind the instances of the
// standard library's templates the sound code uses (0x46a2f0 to 0x46ab30) and
// in front of sound::Mixer's functions (0x46b390, 0x46b510). In it: the helper
// that tells whether a state is in a list (0x46ab30), the constructor and the
// destructors, the instances of the intrusive list's templates, the volume and
// the fade helpers, Sound's own members (0x46af60 to 0x46b0e0) and the three
// getters of the mixer that fall in this range (0x46b340 to 0x46b370, which
// 0x46b260 fills and 0x46b330 keeps). Its data are the three lists of states
// (0xada1f4, 0xada200, 0xada20c), the fade times of each kind of sound (0xada218) and
// the mixer (0xada230).
//
// Sound's deleting destructor (0x46acc0, the compiler's) is claimed on the
// destructor's comment. Not written here:
//   0x46ae70               the throw of std::array::at, which the compiler
//                          makes once for both arrays (0x46ac3f, 0x46b355)
//   0x46b260               sound::Mixer's constructor: src/Decomp/Placeholders.h
//                          declares the class without its members
//   0x46b330               sound::Mixer::get, which keeps the mixer:
//                          the browser gives it (platform/web/subsystems.cpp)
// The mixer's volumes and its silence (0x46b340, 0x46b360, 0x46b370) are in
// the range but are members of sound::Mixer, which Placeholders.h declares
// without them either: they are in src/Decomp/Placeholders.h until the
// class moves to its own header. What the sound code calls of the standard
// library is declared at the top: the float and the double clamp (0x46aa90,
// 0x46aae0), in the file before this one.

#include "engine/sound/soundmanager.h"

#include <stddef.h>

#include <algorithm>
#include <array>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/clamp.h"
#include "engine/core/intrusivelist.h"
#include "engine/core/refcounted.h"
#include "engine/resource/resourcename.h"
#include "engine/strings/strings.h"

// The clamps the sound code uses, kept out of line in front of this file: a
// value kept between a minimum and a maximum (0x46aa90 for a float, 0x46aae0
// for a double). They are Clamp's instances in the original (clamp.h) and lie
// at the start of this unit; engine/sound/soundclamp.cpp defines them, so that
// the compiler keeps these calls out of line as the executable does.
float FUN_0046aa90(const float &value, const float &minimum, const float &maximum);   // 0x46aa90
double FUN_0046aae0(const double &value, const double &minimum, const double &maximum); // 0x46aae0

// 0x410b10 (static initialiser 142)
// The states of a sound that is not playing (0xada1f4): idle and finished.
// Nothing reads the list.
static std::vector<int> g_stoppedStates = {0, 4};
// 0x410a10 (static initialiser 143)
// The states of a sound that count as playing (0xada200, the static initialiser
// 0x410a10): fading in and playing.
static std::vector<int> g_playingStates = {3, 2};
// 0x410a50 (static initialiser 144)
// The states that keep a sound alive when its last reference goes (0xada20c,
// the static initialiser 0x410a50): fading out, fading in and playing.
static std::vector<int> g_aliveStates = {3, 1, 2};
// The fade in and the fade out of a kind of sound, in seconds: given as
// doubles, kept as floats (the executable converts them at start-up,
// cvtpd2ps). The name is ours.
struct FadeTimes {
    FadeTimes(double fadeIn, double fadeOut) : in((float)fadeIn), out((float)fadeOut) {}

    float in;
    float out;
};

// 0x410aa0 (static initialiser 145)
// The fade in and the fade out of each kind of sound (0xada218): the first
// kind, the streamed sounds, fades in faster and out slower than the other
// two. Made as a temporary table copied into the global, as the executable
// does (exact; a constant table this compiler would put in the
// image with no initialiser).
static std::array<FadeTimes, 3> g_fadeTimes =
    std::array<FadeTimes, 3>{{FadeTimes(1.0, 3.0), FadeTimes(0.5, 0.5), FadeTimes(0.5, 0.5)}};

// 0x46ab30
// Whether a list of ints holds a value.
bool contains(const std::vector<int> &values, const int &value)
{
    return std::find(values.begin(), values.end(), value) != values.end();
}

// 0x46ab60
// The fade times of its kind come from the table at 0xada218; the two lists it
// is in are empty, and the manager takes it in its sounds.
Sound::Sound(int kind, int unk)
    : m_state(0), m_volume(1.0f), unk_0x10(0.0f), m_fadeVolume(1.0f), m_kind(kind), m_appliedVolume(0.0f),
      m_fadeIn(g_fadeTimes.at(kind).in), m_fadeOut(g_fadeTimes.at(kind).out), unk_0x30(unk)
{
    g_soundManager->m_sounds.Append(this);
}

// 0x46ac50, 0x46acc0 (deleting)
Sound::~Sound()
{
    g_soundManager->m_sounds.Remove(this);
}

// 0x46acf0
template
void IntrusiveList<Sound, &Sound::m_playingLink>::Append(Sound *element);

// 0x46ad40
template
void IntrusiveList<Sound, &Sound::m_soundLink>::Append(Sound *element);

// 0x46ad90
template
void IntrusiveList<Sound, &Sound::m_playingLink>::Remove(Sound *element);

// 0x46adf0
template
void IntrusiveList<Sound, &Sound::m_soundLink>::Remove(Sound *element);

// 0x46ae50
template
IntrusiveListLink<Sound> *IntrusiveList<Sound, &Sound::m_playingLink>::ToLink(Sound *element);

// 0x46ae60
template
IntrusiveListLink<Sound> *IntrusiveList<Sound, &Sound::m_soundLink>::ToLink(Sound *element);

// 0x46ae80
// The volume its buffer gets: its own volume and its fade's, the mixer's master
// volume and its kind's, and nothing at all when the mixer is silent. A step of
// at most 0.1 towards it when `force` is set, and nothing when it has not moved.
void Sound::updateVolume(bool force)
{
    // The mixer is got again for each of its volumes, as 0x46b330 is called.
    float masterVolume = sound::Mixer::get()->getMasterVolume();
    float kindVolume = sound::Mixer::get()->getKindVolume(m_kind);
    float silenceVolume = sound::Mixer::get()->getUnmutedFactor();
    float volume = m_fadeVolume * m_volume * masterVolume * kindVolume * silenceVolume;
    if (force) {
        volume = stepVolume(volume, m_appliedVolume);
        if (volume == m_appliedVolume)
            return;
    }
    m_appliedVolume = volume;
    setBufferVolume(volume);
}

// 0x46af20
double Sound::clampFadeTime(double seconds) const
{
    return FUN_0046aae0(seconds, 0.01, 10.0);
}

// 0x46af60
int Sound::getUnk0x30() const
{
    return unk_0x30;
}

// 0x46af70
bool Sound::isAlive() const
{
    return contains(g_aliveStates, m_state);
}

// 0x46af90
bool Sound::isPlaying() const
{
    return contains(g_playingStates, m_state);
}

// 0x46afb0
// The last reference to it went. A sound that is alive and was not played by
// StaticSound::play (+0x30 is not 1) fades out and is deleted when it has; one
// that plays on is left to the manager, which deletes it when its buffer stops.
void Sound::onLastReferenceReleased()
{
    if (contains(g_aliveStates, m_state)) {
        if (unk_0x30 != 1)
            m_state = 1;
    }
    else {
        delete this;
    }
}

// 0x46aff0
void Sound::fadeOut()
{
    if (contains(g_playingStates, m_state))
        m_state = 1;
}

// 0x46b010
// A sound that is already fading out keeps its place in the manager's list and
// its buffer playing; one that is not alive gets both.
void Sound::start()
{
    if (!contains(g_playingStates, m_state)) {
        if (!contains(g_aliveStates, m_state)) {
            g_soundManager->m_playing.Append(this);
            playBuffer();
        }
        m_state = 2;
    }
}

// 0x46b060
void Sound::setFade(double fadeIn, double fadeOut)
{
    m_fadeIn = clampFadeTime(fadeIn);
    m_fadeOut = clampFadeTime(fadeOut);
}

// 0x46b0a0
void Sound::setUnk0x10(float unk)
{
    unk_0x10 = unk;
}

// 0x46b0c0
void Sound::setVolume(float volume)
{
    m_volume = volume;
}

// 0x46b0e0
// The fade it is in moves on by the time that has passed, and a fade that is
// over changes its state: fading in to playing, fading out to idle, out of the
// manager's list and stopped. A sound of a playing state whose buffer has
// stopped is finished (state 4) and likewise left out of the list. False when
// the last reference went, which leaves the manager to delete it.
bool Sound::update(double elapsed)
{
    int state = m_state;
    if (state == 2) {
        float fade = m_fadeVolume + static_cast<float>(elapsed / m_fadeIn);
        m_fadeVolume = FUN_0046aa90(fade, 0.0f, 1.0f);
        if (m_fadeVolume >= 1.0f) {
            m_state = 3;
            state = 3;
        }
    }
    if (state == 1) {
        float fade = m_fadeVolume - static_cast<float>(elapsed / m_fadeOut);
        m_fadeVolume = FUN_0046aa90(fade, 0.0f, 1.0f);
        if (m_fadeVolume <= 0.01f) {
            m_state = 0;
            g_soundManager->m_playing.Remove(this);
            if (m_referenceCount == 0)
                return false;
            stopBuffer();
        }
    }
    if (contains(g_aliveStates, m_state)) {
        if (!isBufferPlaying()) {
            g_soundManager->m_playing.Remove(this);
            if (m_referenceCount == 0)
                return false;
            m_state = 4;
            m_fadeVolume = 1.0f;
        }
    }
    updateVolume(true);
    return true;
}

// 0x46b340
float sound::Mixer::getKindVolume(int channel)
{
    return m_kindVolume.at(channel);
}

// 0x46b360
float sound::Mixer::getMasterVolume()
{
    return m_masterVolume;
}

// 0x46b370
float sound::Mixer::getUnmutedFactor()
{
    float factor = 0.0f;
    if (!m_silent)
        factor = 1.0f;
    return factor;
}

// 0x46b440
void sound::Mixer::setKindVolume(int channel, float volume)
{
    m_kindVolume[channel] = volume;
    g_registryOptions->setNumberOption(5, Clamp<int>((int)(volume * 100.0f), 0, 100));
}

// 0x46b4a0
void sound::Mixer::setMasterVolume(float volume)
{
    m_masterVolume = volume;
    g_registryOptions->setNumberOption(6, Clamp<int>((int)(volume * 100.0f), 0, 100));
}
