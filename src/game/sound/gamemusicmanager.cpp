// gamemusicmanager.cpp: the game's music (gamemusicmanager.h).
//
// Original path: not known; game/sound/gamemusicmanager.cpp is provisional.
// The unit runs from about 0x629fa0, GameMusicManager's constructor (an
// Updatable, virtual table 0x9ce9b4; the instances of templates in front of
// it may belong to it), to 0x62b2c0, where gamesoundeffectsmanager.cpp
// begins; its last function is GameMusicManager's deleting destructor
// (0x62b1c0). Its functions lie in the order of their decorated names:
// GameMusicManager's constructor, then GameMusicTrack's (0x62a0b0), then the
// destructors, GameMusicManager's (0x62a0e0) and GameMusicTrack's (0x62a130),
// so the track's class name sorts behind the manager's.
//
// Partly reconstructed: the track, which the main menu keeps. Not
// reconstructed yet: GameMusicManager (0x629fa0, 0x62a0e0, 0x62a170 to
// 0x62a9f0, 0x62ab40, 0x62ac10 to 0x62b1c0), which
// src/Decomp/Placeholders.h declares; in the browser music is deferred
// (platform/web/deferred.cpp).

#include "game/sound/gamemusicmanager.h"

#include "Decomp/Placeholders.h"

// 0x62a0b0
GameMusicTrack::GameMusicTrack(int track) : m_track(track)
{
    GameMusicManager::getInstance()->playTrack(track, 0);
}

// 0x62a130
GameMusicTrack::~GameMusicTrack()
{
    GameMusicManager::getInstance()->stopTrack(m_track);
}

// 0x62abe0
void GameMusicTrack::setFocused(unsigned char focused)
{
    int track = m_track;
    GameMusicManager *music = GameMusicManager::getInstance();
    if (focused)
        music->playTrack(track, 0);
    else
        music->stopTrack(track);
}
