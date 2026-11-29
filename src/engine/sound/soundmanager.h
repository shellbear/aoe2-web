// soundmanager.h: the sounds of the game. The manager owns every sound,
// updates those that are playing once a frame (it is an Updatable) and
// deletes each when it has finished. The sound output it drives, DirectSound
// in the original, is replaced by the browser's (docs/reconstruction.md, "What
// to rewrite"): the manager's own logic is the game's.
//
// Original path: not known; engine/sound/soundmanager.h is provisional. The
// class names are from RTTI (SoundManager, an Updatable; Sound); the member
// names are ours. The link names of Sound are chosen so that the instances of
// the list's template sort as the binary has them (the list of the playing
// sounds first). Sound is written in sound.cpp; the manager is partly
// reconstructed (soundmanager.cpp says what is left).

#pragma once

#include <stddef.h>

#include <windows.h>
#include <comdef.h>
#include <dsound.h>

#include "engine/core/intrusivelist.h"
#include "engine/core/refcounted.h"
#include "engine/core/updatemanager.h"
#include "engine/resource/resourcename.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

class StaticSound;
class StreamingSoundList;

// Defined here.

// A sound that plays (Sound, by RTTI; the players of the static and the
// streamed sounds): the state it is in, the volume and the fade times it plays
// with, and the links the manager keeps it by. Its interface is the ten pure
// virtual functions its players give (slots 2 to 7 and 9 to 11) and its own
// update (slot 8). 0x46ab60 is its constructor and 0x46ac50 its destructor;
// 0x46ae80, which works out the volume of its buffer, is its players' too.
// Written in sound.cpp.
class Sound : public RefCounted {
public:
    Sound(int kind, int unk);                // 0x46ab60
    virtual ~Sound();                        // 0x46ac50; slot 1 (0x46acc0 deleting)

    // The last reference to it went: deleted, or made to fade out when it is
    // alive still and its +0x30 is not 1 (0x46afb0).
    void onLastReferenceReleased() override;                 // slot 0

    // What a player of a sound says of it: whether its buffer is loaded, the
    // resource it plays, how it describes itself, the loading and letting go of
    // its buffer, the starting of it, and its buffer's playing, volume and stop.
    virtual bool isBufferLoaded() = 0;                      // slot 2 (0x46c620 for a static sound)
    virtual const ResourceName *getResourceName() const = 0; // slot 3 (the resource it plays)
    virtual String getDescription() = 0;                    // slot 4 (as a text)
    virtual void loadBuffer() = 0;                      // slot 5 (loads its buffer again)
    virtual void releaseBuffer() = 0;                      // slot 6 (lets go of its buffer)
    virtual void playBuffer() = 0;                      // slot 7 (starts its buffer)
    // Plays on for `elapsed` seconds; false once the manager must delete it.
    virtual bool update(double elapsed);             // slot 8 (0x46b0e0)
    virtual bool isBufferPlaying() = 0;                      // slot 9 (whether its buffer is playing)
    virtual void setBufferVolume(float volume) = 0;         // slot 10 (the volume of its buffer)
    virtual void stopBuffer() = 0;                     // slot 11 (stops its buffer)

    // The +0x30 it was made with: 1 for the players StaticSound::play makes,
    // which are not faded out at their last reference (the manager deletes them
    // when they stop) and so are cut short instead (StaticSound::cutPlayers).
    int getUnk0x30() const;                  // 0x46af60
    // Whether its state keeps it alive: fading out, fading in or playing.
    bool isAlive() const;                    // 0x46af70
    // Whether it is playing or fading in (states 2 and 3).
    bool isPlaying() const;                  // 0x46af90
    // Fades out when it is playing, and stops.
    void fadeOut();                          // 0x46aff0
    // Starts it, in the manager's list of the sounds that are playing.
    void start();                            // 0x46b010
    // The durations of its fade in and its fade out, in seconds.
    void setFade(double fadeIn, double fadeOut);    // 0x46b060
    void setUnk0x10(float unk);              // 0x46b0a0, into +0x10
    void setVolume(float volume);            // 0x46b0c0, into +0xc

    int m_state;                    // +0x8, 0 idle, 1 fading out, 2 fading in, 3 playing, 4 finished
    float m_volume;                 // +0xc
    float unk_0x10;                 // +0x10
    float m_fadeVolume;             // +0x14, the fade's factor on the volume, 1 when not fading
    int m_kind;                     // +0x18, which pair of fade times it started with (0 to 2)
    float m_appliedVolume;          // +0x1c, the volume last given to its buffer
    double m_fadeIn;                // +0x20
    double m_fadeOut;               // +0x28
    int unk_0x30;                   // +0x30
    IntrusiveListLink<Sound> m_soundLink;   // +0x34, in SoundManager::m_sounds
    IntrusiveListLink<Sound> m_playingLink; // +0x3c, in SoundManager::m_playing

protected:
    // Works out the volume of its buffer, of its own and the mixer's volumes
    // and its fade, and gives it to the player; `force` steps at most 0.1
    // (0x46ae80).
    void updateVolume(bool force);

private:
    // A fade time kept between 0.01 and 10 seconds (0x46af20).
    double clampFadeTime(double seconds) const;
};

// The volume a step of at most 0.1 towards `target` from `current`, which the
// fade of a sound's volume moves in; staticsoundplayer.cpp holds it (0x46c220).
float stepVolume(float target, float current);

// The counted pointers to DirectSound's objects (comdef.h's _com_ptr_t:
// the destructor releases the object it holds).
_COM_SMARTPTR_TYPEDEF(IDirectSound8, IID_IDirectSound8);
_COM_SMARTPTR_TYPEDEF(IDirectSoundBuffer, IID_IDirectSoundBuffer);

// Defined here.

class SoundManager;
// The manager (0xada234).
extern SoundManager *g_soundManager;

class SoundManager : public Updatable {
public:
    SoundManager();                         // 0x46b5b0
    // Deletes every sound, and lets go of DirectSound.
    virtual ~SoundManager();                // 0x46b690; slot 0 (0x46b770 deleting)

    // Updates the playing sounds and deletes those that have finished.
    virtual void update(double elapsed);    // slot 1 (0x46bf70)

    static Result create()
    {
        g_soundManager = new SoundManager();
        return Result("", 0);
    }
    static Result destroy()
    {
        delete g_soundManager;
        g_soundManager = NULL;
        return Result("", 0);
    }

    // The static sound of a resource: the one already loaded, or else a
    // new one, of a kind of sound (0 to 2; the interface's are 1).
    ref_ptr<StaticSound> getStaticSound(ResourceName name, unsigned int kind);  // 0x46bba0
    // A streamed sound of a resource (a StreamingSoundPlayer, with the two
    // numbers it takes; the screens' music passes 1 and 1), after the
    // streamed sounds of the same resource and second number are stopped;
    // none for a resource without a number or a file.
    ref_ptr<Sound> createStreamingSound(ResourceName name, int kind, int unk2);   // 0x46ba10
    // Calls slot 5 of every sound.
    void reloadSounds();                                    // 0x46bca0
    // Creates DirectSound for the window and its primary buffer
    // (BaseGame::setup_sound_system), then reloads the sounds.
    Result setupDirectSound(HWND window, unsigned int frequency);   // 0x46bcd0

    HWND m_window;                                          // +0xc, given to DirectSound (0x46bcd0)
    IDirectSound8Ptr m_directSound;                         // +0x10
    IDirectSoundBufferPtr m_primaryBuffer;                  // +0x14
    IntrusiveList<Sound, &Sound::m_soundLink> m_sounds;     // +0x18, owned
    IntrusiveList<Sound, &Sound::m_playingLink> m_playing;  // +0x20
    StreamingSoundList *m_streams;                                 // +0x28, the streamed sounds (engine/sound/streamingsounds.h)
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(Sound, m_state) == 0x8, "");
static_assert(offsetof(Sound, m_volume) == 0xc, "");
static_assert(offsetof(Sound, unk_0x10) == 0x10, "");
static_assert(offsetof(Sound, m_fadeVolume) == 0x14, "");
static_assert(offsetof(Sound, m_kind) == 0x18, "");
static_assert(offsetof(Sound, m_appliedVolume) == 0x1c, "");
static_assert(offsetof(Sound, m_fadeIn) == 0x20, "");
static_assert(offsetof(Sound, m_fadeOut) == 0x28, "");
static_assert(offsetof(Sound, unk_0x30) == 0x30, "");
static_assert(offsetof(Sound, m_soundLink) == 0x34, "");
static_assert(offsetof(Sound, m_playingLink) == 0x3c, "");
static_assert(sizeof(Sound) == 0x48, "");
static_assert(offsetof(SoundManager, m_window) == 0xc, "");
static_assert(offsetof(SoundManager, m_directSound) == 0x10, "");
static_assert(offsetof(SoundManager, m_sounds) == 0x18, "");
static_assert(offsetof(SoundManager, m_playing) == 0x20, "");
static_assert(offsetof(SoundManager, m_streams) == 0x28, "");
static_assert(sizeof(SoundManager) == 0x2c, "");
#endif
