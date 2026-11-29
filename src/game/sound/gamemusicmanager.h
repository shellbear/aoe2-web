// gamemusicmanager.h: the game's music. A screen that has music of its own
// (the main menu's is track 0) keeps a GameMusicTrack: the track plays from
// the moment the screen is made, stops when it loses the focus and plays
// again when it has it back, and stops for good with the screen.
//
// Original path: not known; game/sound/gamemusicmanager.h is provisional (the
// file of GameMusicManager, by RTTI, lies in front of
// gamesoundeffectsmanager.cpp; gamemusicmanager.cpp says where). The class
// name GameMusicTrack and the member names are ours. The manager itself is
// not reconstructed yet: src/Decomp/Placeholders.h declares what of it the
// track calls. Music is deferred in the browser (platform/web/deferred.cpp).

#pragma once

#include <stddef.h>

// One track of the game's music, played for as long as the object lives
// (4 bytes, no virtual functions).
class GameMusicTrack {
public:
    // Plays the track.
    GameMusicTrack(int track);                  // 0x62a0b0
    // Stops it if it is the one playing.
    ~GameMusicTrack();                          // 0x62a130

    // Plays the track when its owner gets the focus, stops it when it loses
    // it.
    void setFocused(unsigned char focused);             // 0x62abe0

    int m_track;                                // +0x0
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(GameMusicTrack) == 0x4, "");
#endif
