// movieprogrammode.cpp: the program mode that plays a movie
// (movieprogrammode.h). Partly reconstructed: everything but the setup of
// the video player (0x5ef500), which only a movie whose file is there
// reaches. The movie is deferred in the browser: its file is not there, so
// enter() ends the mode at once and calls the function the game gave it,
// which shows the main menu.
//
// Original path: game/programmode/movieprogrammode.cpp, the path its log
// calls pass (0x5ef000). The file runs from 0x5eeb90 to 0x5ef770: in front
// of it lies FixMultiPlayerReplayFileExtensions's slot 2 (0x5ee850, a file
// type of saved games); it starts with MovieProgramMode's constructor, and
// from 0x5ef770 MultiPlayerWaitProgramMode's constructor starts the next
// file. In between, in the order of their decorated names: the constructor,
// the destructor (0x5eed10), the deleting destructor (0x5eedf0, the
// compiler's), then the methods: 0x5eee20, 0x5eee50, slot 8 (0x5eefe0),
// slot 2 (0x5ef000), slots 6, 7 and 9 (0x5ef310 to 0x5ef350), 0x5ef380,
// 0x5ef500, 0x5ef640, 0x5ef730, slot 3 (0x5ef740) and slot 4 (0x5ef750).
// The names of the slots are ProgramMode's in game/basegame.h, which are
// ours and do not fit that order (slot 8 sorts in front of slot 2, and
// slots 2, 6, 7, 8 and 9 in front of 3 and 4); the names of the other
// methods are ours, chosen to sort where they lie with respect to each
// other. EndMovie and endMovieFunction are after the log's
// "endMovieFunction complete".
//
// Deferred: 0x5ef500 (SetupVideoPlayer; platform/web/deferred.cpp).

#include "game/programmode/movieprogrammode.h"

#include <string>

#include <windows.h>

#include "Decomp/Placeholders.h"
#include "engine/core/log.h"
#include "engine/core/refcounted.h"
#include "engine/core/timesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/localization/common/utf8conversion.h"
#include "engine/strings/strings.h"
#include "game/basegame.h"
#include "game/game.h"

// Not reconstructed yet.

// The colours of the game (Palette, by RTTI) and the palette file
// (PaletteResource), as game/basegame.cpp declares them. Unit O's
// engine/render/palette.h, engine/render/drawsystem.h and paletteresource.h
// declare them with these names; this block gives way to them once they are
// merged.
class Palette : public RefCounted {
public:
    struct Colours {
        unsigned int entries[256];
    };
    Palette(const Palette &other) : m_colours(other.m_colours), m_invertAlpha(other.m_invertAlpha) {}
    Colours m_colours;              // +0x8
    int m_invertAlpha;              // +0x408
};
class PaletteResource : public RefCounted {
public:
    ref_ptr<Palette> m_palette;     // +0x8
};

// The draw system (TDrawSystem, by RTTI; engine/render/drawsystem.h, unit O,
// whose names these are): only what the movie uses. 0x4528e0 clears the
// back buffer, 0x455320 sets the palette and 0x456130 the size.
class TDrawSystem {
public:
    void ClearBackBuffer();                     // 0x4528e0
    void SetPalette(ref_ptr<Palette> palette);  // 0x455320
    void setSize(const POINT &size);            // 0x456130
};

// A volume factor in hundredths of a decibel (0x46c1d0).
float FUN_0046c1d0(float factor);

// The notification the video player posts to the game's window when it has
// events (WM_APP + 1).
static const UINT WM_VIDEO_EVENT = 0x8001;

// 0x5eeb90
// Program mode 5. The mouse pointer is hidden while it lives.
MovieProgramMode::MovieProgramMode(TDrawSystem *drawSystem, HWND window, String movie,
                                   std::function<void()> endMovieFunction)
    : ProgramMode(5), m_window(window), unk_0x10(0), m_startTime(0), m_videoPlayerSetUp(0), unk_0x1c(0),
      m_sizeChanged(0), unk_0x24(0), m_size{0, 0}, m_player(NULL), m_endMovieFunction(std::move(endMovieFunction)),
      m_drawSystem(drawSystem), m_movie(std::move(movie)), m_hiddenPointer(true)
{
}

// 0x5eed10, 0x5eedf0 (deleting)
MovieProgramMode::~MovieProgramMode()
{
    if (m_player != NULL) {
        delete m_player;
        m_player = NULL;
    }
}

// 0x5eee20
// EC_COMPLETE (1), EC_USERABORT (2) and EC_ERRORABORT (3) stop the movie.
void CALLBACK MovieProgramMode::DirectShowEventCallback(HWND window, long eventCode, LONG_PTR param1,
                                                       LONG_PTR param2, LONG_PTR user)
{
    switch (eventCode) {
    case 1:
    case 2:
        reinterpret_cast<MovieProgramMode *>(user)->m_player->stop();
        break;
    case 3:
        reinterpret_cast<MovieProgramMode *>(user)->m_player->stop();
        break;
    }
}

// 0x5eee50
// The function is taken out before it is called, so that it runs once.
void MovieProgramMode::EndMovie()
{
    if (m_player != NULL && m_window != NULL) {
        m_player->stop();
        m_window = NULL;
        m_drawSystem->ClearBackBuffer();
        m_drawSystem->SetPalette(g_game->palette_resource.pointer->m_palette.pointer);
        m_drawSystem->ClearBackBuffer();
    }
    ShutdownVideoPlayer();
    std::function<void()> endMovieFunction = m_endMovieFunction;
    m_endMovieFunction = std::function<void()>();
    if (endMovieFunction) {
        g_log->log(__FILEW__, __LINE__, "Main", true, "VideoPlayer finished shutting down. Advance to main menu..."); // :210
        endMovieFunction();
        g_log->log(__FILEW__, __LINE__, "Main", true, "endMovieFunction complete"); // :212
    }
}

// 0x5eefe0
// While the movie plays, the window needs no painting.
bool MovieProgramMode::handle_paint(HWND window)
{
    if (m_player == NULL)
        return false;
    ValidateRect(window, NULL);
    return true;
}

// 0x5ef000
// Skipped with the option SKIPINTRO or when the movie's file is not there;
// otherwise the player opens the file, fills the window's client area and
// plays the movie at the sound's volume. A failure ends the movie.
// Same calls and branches (same 0.84): the executable numbers the wide
// name's exception state 4 where this has 2 (two states of something
// compiled away) and expands its destructor, which this calls.
void MovieProgramMode::enter()
{
    FilePath path;
    if (g_game->prog_info->skipIntro) {
        g_log->log(__FILEW__, __LINE__, "Main", true, "  ...Skipping due to commandline"); // :125
        EndMovie();
    }
    else if (!LocateMovie(m_movie.cString(), &path)) {
        g_log->log(__FILEW__, __LINE__, "Main", true, "  ...Skipping due to file not found"); // :132
        EndMovie();
    }
    else {
        g_log->log(__FILEW__, __LINE__, "Main", true, "  About to setup video player..."); // :137
        SetupVideoPlayer();
        g_log->log(__FILEW__, __LINE__, "Main", true, "  ...success!"); // :139
        std::wstring file;
        Utf8ToWide(path.Resolve().cString(), &file);
        g_log->log(__FILEW__, __LINE__, "Main", true, "  Opening video..."); // :145
        if (m_player->openFile(file.c_str()) < 0) {
            g_log->log(__FILEW__, __LINE__, "Main", true, "  ...failed! Abort..."); // :150
            EndMovie();
        }
        else {
            g_log->log(__FILEW__, __LINE__, "Main", true, "  ...success! "); // :154
            RECT client;
            GetClientRect(m_window, &client);
            m_player->setVideoRect(&client);
            m_drawSystem->ClearBackBuffer();
            unk_0x10 = 0;
            m_startTime = TimeSystem::GetMilliseconds();
            float movieVolume = sound::Mixer::get()->getKindVolume(0);
            float masterVolume = sound::Mixer::get()->getMasterVolume();
            float decibels = FUN_0046c1d0(masterVolume * movieVolume);
            m_player->setVolume((int)(decibels * 100.0f));
            if (m_player->play() < 0) {
                g_log->log(__FILEW__, __LINE__, "Main", true, "  VideoPlayer failed. Abort! "); // :181
                EndMovie();
            }
        }
    }
}

// 0x5ef310
// Enter, Escape or Space ends the movie.
bool MovieProgramMode::handle_key(const KeyPress *key)
{
    if (key->key == VK_RETURN || key->key == VK_ESCAPE || key->key == VK_SPACE) {
        EndMovie();
        return true;
    }
    return false;
}

// 0x5ef340
// A click ends the movie.
bool MovieProgramMode::handle_mouse()
{
    EndMovie();
    return true;
}

// 0x5ef350
// The player's notification: its events go to the callback.
bool MovieProgramMode::handle_message(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_VIDEO_EVENT) {
        if (m_player != NULL)
            m_player->setEventCallback(DirectShowEventCallback, reinterpret_cast<LONG_PTR>(this));
        return true;
    }
    return false;
}

// 0x5ef380
// The name is the movie's file without its extension.
bool MovieProgramMode::LocateMovie(const char *name, FilePath *path)
{
    String movie(name);
    if (movie.FindNoCase("none", 0) != -1)
        return false;
    FilePath file(StoragePoint::MOVIES, std::move(movie));
    file.setExtension(".wmv");
    if (!file.exists()) {
        file.setExtension(".avi");
        if (!file.exists())
            return false;
    }
    if (path != NULL)
        *path = file;
    return true;
}

// 0x5ef640
void MovieProgramMode::ShutdownVideoPlayer()
{
    if (m_videoPlayerSetUp) {
        if (m_player != NULL) {
            delete m_player;
            m_player = NULL;
        }
        if (m_sizeChanged) {
            m_drawSystem->setSize(m_size);
            m_drawSystem->ClearBackBuffer();
            m_drawSystem->SetPalette(m_palette);
            m_sizeChanged = 0;
            g_game->canPaint();
        }
        m_drawSystem->ClearBackBuffer();
        m_drawSystem->SetPalette(m_palette);
        m_videoPlayerSetUp = 0;
    }
}

// 0x5ef730
void MovieProgramMode::StopMovie()
{
    EndMovie();
}

// 0x5ef740
void MovieProgramMode::exit()
{
    StopMovie();
}

// 0x5ef750
// The mode lasts while the player has not finished.
bool MovieProgramMode::update()
{
    return m_player != NULL && m_player->m_state != 3;
}
