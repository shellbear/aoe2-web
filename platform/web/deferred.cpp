// Features a first skirmish in the browser does without
// (docs/reconstruction.md, "What to rewrite"). When the run reaches one, its
// entry point is defined here to do nothing and say so once in the console;
// the feature is rewritten later and its stub removed.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Decomp/Placeholders.h"
#include "engine/sound/soundmanager.h"
#include "engine/sound/streamingsounds.h"
#include "game/game.h"
#include "game/programmode/movieprogrammode.h"
#include "game/world.h"
#include "playerhistory.h"

// Logs `deferred: <what>` the first time each feature is reached.
void Deferred(const char *what)
{
    static const char *reported[256];
    static int count;
    for (int i = 0; i < count; i++)
        if (strcmp(reported[i], what) == 0)
            return;
    if (count < 256)
        reported[count++] = what;
    printf("deferred: %s\n", what);
}

// --- movies -------------------------------------------------------------------------------

// A movie whose file is there (the intro's .wmv is not in a skirmish's data,
// and browsers do not play WMV): the player is made and set up as the
// original's 0x5ef500 marks it, but it opens nothing, so the mode ends the
// movie at once.
void MovieProgramMode::SetupVideoPlayer()
{
    Deferred("movies");
    m_player = new VideoPlayer();
    m_videoPlayerSetUp = 1;
}

VideoPlayer::~VideoPlayer()
{
}

HRESULT VideoPlayer::setEventCallback(VideoEventCallback, LONG_PTR)
{
    return 0;
}

HRESULT VideoPlayer::openFile(const wchar_t *)
{
    return (HRESULT)0x80004005; // E_FAIL
}

HRESULT VideoPlayer::play()
{
    return (HRESULT)0x80004005; // E_FAIL
}

void VideoPlayer::setVolume(int)
{
}

void VideoPlayer::stop()
{
}

void VideoPlayer::setVideoRect(const RECT *)
{
}

// --- music --------------------------------------------------------------------------------

// A streamed sound (the music: the setup screen's countdown plays the chosen
// civilization's track) is made and kept as the original does, in the sound
// manager's list of streams, but plays nothing: its buffer never plays, so
// Sound::update finds it finished.
StreamingSoundPlayer::StreamingSoundPlayer(ResourceName name, int unk1, int unk2)
    : Sound(unk1, unk2), m_name(name)
{
    g_soundManager->m_streams->add(this);
    loadBuffer();
}

StreamingSoundPlayer::~StreamingSoundPlayer()
{
    g_soundManager->m_streams->remove(this);
}

bool StreamingSoundPlayer::isBufferLoaded()
{
    return true;
}

const ResourceName *StreamingSoundPlayer::getResourceName() const
{
    return &m_name;
}

String StreamingSoundPlayer::getDescription()
{
    return String(m_name.m_filePath.m_fileName);
}

void StreamingSoundPlayer::loadBuffer()
{
    Deferred("music");
}

void StreamingSoundPlayer::releaseBuffer()
{
}

void StreamingSoundPlayer::playBuffer()
{
}

bool StreamingSoundPlayer::update(double elapsed)
{
    return Sound::update(elapsed);
}

bool StreamingSoundPlayer::isBufferPlaying()
{
    return false;
}

void StreamingSoundPlayer::setBufferVolume(float)
{
}

void StreamingSoundPlayer::stopBuffer()
{
}

// No music manager is made (GameMusicManager::create, subsystems.cpp): the
// screens' tracks (game/sound/gamemusicmanager.cpp) ask this stand-in, which
// plays nothing.
GameMusicManager *GameMusicManager::getInstance()
{
    static GameMusicManager s_silent;
    return &s_silent;
}

void GameMusicManager::playTrack(int, int)
{
    Deferred("music");
}

void GameMusicManager::stopTrack(int)
{
    Deferred("music");
}

