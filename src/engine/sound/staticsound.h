// staticsound.h: a sound read whole into a sound buffer: a .wav file of the
// game's data, loaded once and kept in a tree of every such sound by its
// resource name, so that the next one to ask for it shares it. Each time it
// is played it makes a player (StaticSoundPlayer, a Sound) that plays a copy
// of the buffer, or the buffer itself when no other player has it.
//
// Original path: not known; engine/sound/staticsound.h is provisional. The
// class names are from RTTI (StaticSound, a RefCounted; StaticSoundPlayer, a
// Sound); the member names are ours, chosen to fall in the order of the
// decorated names of staticsound.cpp. StaticSoundPlayer is written in
// staticsoundplayer.cpp; StaticSound is partly reconstructed (staticsound.cpp
// says what is left).

#pragma once

#include <stddef.h>

#include <windows.h>
#include <dsound.h>

#include "engine/core/intrusivelist.h"
#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/resource/resourcename.h"
#include "engine/sound/soundmanager.h"
#include "engine/strings/strings.h"

class StaticSound;

// Defined in staticsoundplayer.cpp.

// The player of a static sound (StaticSoundPlayer, by RTTI, a Sound; 0x58
// bytes): the buffer it plays, either the sound's own buffer or a copy of it
// when another player has that one, and the sound it plays it for, in whose
// list of players it is. Written in staticsoundplayer.cpp.
class StaticSoundPlayer : public Sound {
public:
    // 0x46c280: made by a sound, which it counts a reference to, of the state
    // the sound gives, and put in that sound's list of players.
    StaticSoundPlayer(const ref_ptr<StaticSound> &sound, int unk);

    virtual ~StaticSoundPlayer();                   // 0x46c320; slot 1 (0x46c3b0 deleting)

    // Its buffer is loaded, the resource it plays, and how it describes itself.
    // 0x46c620 is the copy the linker kept of it (StaticSound::isLoaded's
    // bytes), and 0x46c500's text is "Static Sound: <the resource>\n".
    bool isBufferLoaded() override;                        // +slot 2 (0x46c620)
    const ResourceName *getResourceName() const override;   // +slot 3 (0x46c5c0, the sound's name)
    String getDescription() override;                      // +slot 4 (0x46c500)
    // Gets its buffer, the sound's or a copy, stops and rewinds it, and starts
    // it when its state says it plays; lets go of it.
    void loadBuffer() override;                        // +slot 5 (0x46c660)
    void releaseBuffer() override;                        // +slot 6 (0x46c4f0)
    // Starts its buffer, at the volume it works out first; its buffer is
    // playing; sets its buffer's volume; stops its buffer.
    void playBuffer() override;                        // +slot 7 (0x46c630)
    bool isBufferPlaying() override;                        // +slot 9 (0x46c5d0)
    void setBufferVolume(float volume) override;           // +slot 10 (0x46c4a0)
    void stopBuffer() override;                       // +slot 11 (0x46c760)

    IDirectSoundBufferPtr m_buffer;                 // +0x48, the buffer it plays
    ref_ptr<StaticSound> m_sound;                  // +0x4c, the sound
    IntrusiveListLink<StaticSoundPlayer> m_link;    // +0x50, in the sound's list of players
};

// Defined here.

class StaticSound : public RefCounted {
public:
    // Puts itself in the tree of static sounds and loads the file when
    // DirectSound is there.
    StaticSound(const ResourceName &name, unsigned int kind);  // 0x46c930
    // Takes itself out of the tree and lets go of its players and buffer.
    virtual ~StaticSound();                                     // 0x46ca50; slot 1 (0x46caf0 deleting)

    // Whether the buffer is made. 0x46c620 is the copy the linker kept,
    // StaticSoundPlayer's slot 2 (the same bytes).
    virtual bool isLoaded() const;                              // slot 2
    // "StaticSound: <the resource>\n".
    virtual String describe();                                  // slot 3 (0x46d050)

    // Makes the player that plays it, of state 1 (the state cutPlayers cuts),
    // and returns it: the caller plays it.
    ref_ptr<StaticSoundPlayer> createPlayer(int unk);            // 0x46cf20
    // Fades out and stops the players that are playing.
    void cutPlayers();                                          // 0x46d000
    // How many of its players are playing.
    int getPlayingCount();                                      // 0x46d110
    // Reads the .wav file into a new buffer: a RIFF file of PCM samples,
    // whose "data" chunk may follow a "fact" chunk. False when the file
    // cannot be read, is not one, or the buffer cannot be made.
    bool load();                                                // 0x46d150
    // Plays the sound: 1 cuts the players that are playing, 2 plays only
    // when none is.
    void play(int playMode, float volume, float unk);           // 0x46d500
    // Loads the file again, when there is DirectSound to load it for.
    void reload();                                              // 0x46d5d0

    ResourceName m_name;                    // +0x8
    unsigned int m_kind;                    // +0x20, the kind of sound its players are (0 to 2)
    DSBUFFERDESC m_description;             // +0x24, of the buffer
    IDirectSoundBufferPtr m_buffer;         // +0x48
    WAVEFORMATEX m_format;                  // +0x4c, cleared and not used
    StaticSoundPlayer *m_bufferPlayer;      // +0x60, the player that plays m_buffer itself
    IntrusiveTreeLink m_treeLink;           // +0x64, in g_staticSounds
    IntrusiveList<StaticSoundPlayer, &StaticSoundPlayer::m_link> m_players;    // +0x74
};

// The order of the tree of static sounds: by their resource names.
struct StaticSoundOrder {
    int operator()(const StaticSound &sound, const StaticSound &other) const
    {
        return compareResourceNames(sound.m_name, other.m_name);
    }
    int operator()(const StaticSound &sound, const ResourceName &name) const
    {
        return compareResourceNames(sound.m_name, name);
    }
    // The same, expanded: the order of the tree's loops (intrusivetree.h).
    struct InLoop {
        __forceinline int operator()(const StaticSound &sound, const StaticSound &other) const
        {
            return compareResourceNamesExpanded(sound.m_name, other.m_name);
        }
        __forceinline int operator()(const StaticSound &sound, const ResourceName &name) const
        {
            return compareResourceNamesExpanded(sound.m_name, name);
        }
    };
};

// Every static sound, by its resource name (0xada238).
extern IntrusiveTree<StaticSound, &StaticSound::m_treeLink, StaticSoundOrder> g_staticSounds;

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(StaticSoundPlayer, m_buffer) == 0x48, "");
static_assert(offsetof(StaticSoundPlayer, m_link) == 0x50, "");
static_assert(sizeof(StaticSoundPlayer) == 0x58, "");
static_assert(offsetof(StaticSound, m_name) == 0x8, "");
static_assert(offsetof(StaticSound, m_kind) == 0x20, "");
static_assert(offsetof(StaticSound, m_description) == 0x24, "");
static_assert(offsetof(StaticSound, m_buffer) == 0x48, "");
static_assert(offsetof(StaticSound, m_format) == 0x4c, "");
static_assert(offsetof(StaticSound, m_bufferPlayer) == 0x60, "");
static_assert(offsetof(StaticSound, m_treeLink) == 0x64, "");
static_assert(offsetof(StaticSound, m_players) == 0x74, "");
static_assert(sizeof(StaticSound) == 0x7c, "");
#endif
