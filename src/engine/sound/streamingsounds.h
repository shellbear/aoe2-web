// streamingsounds.h: the sounds that are streamed from their files as they
// play (the music, the voices), as the sound manager keeps them: a list of
// their players, which put themselves in it when they are made and take
// themselves out when they go.
//
// Original path: not known; engine/sound/streamingsounds.h is provisional.
// The class has no virtual functions and so no name in RTTI: it keeps its
// placeholder name, StreamingSoundList. StreamingSoundPlayer is RTTI's. Partly
// reconstructed (streamingsounds.cpp says what is left).

#pragma once

#include <stddef.h>

#include "engine/core/intrusivelist.h"
#include "engine/sound/soundmanager.h"

// Not reconstructed yet.

// The player of a streamed sound (StreamingSoundPlayer, by RTTI, a Sound;
// 0x158 bytes): what the list and the sound manager need. Its own file
// starts at 0x46d920; nothing of it is reconstructed yet. Its constructor
// keeps the resource at +0x48, puts the player in the sound manager's list
// of streams and loads it (slot 5). Music streaming is replaced in the
// browser (platform/web/deferred.cpp: a player that plays nothing yet).
class StreamingSoundPlayer : public Sound {
public:
    // A player of a resource, with the two numbers the sound manager's
    // createStreamingSound passes on (0x46d9e0).
    StreamingSoundPlayer(ResourceName name, int unk1, int unk2);
    ~StreamingSoundPlayer() override;                   // slot 1 (0x46dd70, deleting)

    bool isBufferLoaded() override;                            // slot 2 (0x46eb20)
    const ResourceName *getResourceName() const override;       // slot 3 (0x46eab0)
    String getDescription() override;                          // slot 4 (0x46e430)
    void loadBuffer() override;                            // slot 5 (0x46f1c0)
    void releaseBuffer() override;                            // slot 6 (0x46dfc0)
    void playBuffer() override;                            // slot 7 (0x46efe0)
    bool update(double elapsed) override;               // slot 8 (0x46f2b0)
    bool isBufferPlaying() override;                            // slot 9 (0x46eac0)
    void setBufferVolume(float volume) override;               // slot 10 (0x46dda0)
    void stopBuffer() override;                           // slot 11 (0x46f290)

    ResourceName m_name;                                // +0x48, the resource it plays
    char unk_0x60[0xf0];
    IntrusiveListLink<StreamingSoundPlayer> m_streamLink;  // +0x150, in StreamingSoundList's list
};

// Defined here.

class StreamingSoundList {
public:
    StreamingSoundList();                                  // 0x46d5e0
    // Takes every player out (the list does it again when it goes).
    ~StreamingSoundList();                                 // 0x46d640

    // Puts a player in, and takes one out; nothing for null.
    void add(StreamingSoundPlayer *player);         // 0x46d7d0
    void remove(StreamingSoundPlayer *player);      // 0x46d900
    // The number of the players of a resource made with a +0x30 (0x46d880),
    // and their fading out in a fifth of a second and stopping (0x46d7f0).
    int countPlayers(const ResourceName &name, int unk);    // 0x46d880
    void stopPlayers(const ResourceName &name, int unk);    // 0x46d7f0

    IntrusiveList<StreamingSoundPlayer, &StreamingSoundPlayer::m_streamLink> m_players;   // +0x0
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(StreamingSoundPlayer, m_name) == 0x48, "");
static_assert(offsetof(StreamingSoundPlayer, m_streamLink) == 0x150, "");
static_assert(sizeof(StreamingSoundPlayer) == 0x158, "");
static_assert(sizeof(StreamingSoundList) == 0x8, "");
#endif
