// movieprogrammode.h: the program mode that plays a movie (MovieProgramMode,
// by RTTI): the intro movie before the main menu. When it is over (or
// skipped: with the option SKIPINTRO, or when the movie's file is not
// there) it calls the function it was given, which shows the main menu.
// Partly reconstructed (movieprogrammode.cpp says what is left).
//
// Original path: game/programmode/movieprogrammode.cpp is the path its log
// calls pass (0x5ef000); the header's is assumed. The names of the members
// are ours, but for the overrides of ProgramMode's slots (game/basegame.h).

#pragma once

#include <stddef.h>

#include <functional>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/render/pointerhider.h"
#include "engine/strings/strings.h"
#include "game/basegame.h"

class FilePath;
class Palette;
class TDrawSystem;
// What the video player tells of the movie, through DirectShow's events
// (IMediaEventEx::GetEvent): the window it was given, the event's code and
// its two parameters, and the value given with the callback.
typedef void(CALLBACK *VideoEventCallback)(HWND window, long eventCode, LONG_PTR param1, LONG_PTR param2,
                                           LONG_PTR user);

// The player of a video file through DirectShow (VideoPlayer, the name its
// log texts give; 0x1c bytes; the renderers CVMR7, CVMR9 and CEVR lie with
// it): opens a file (0x82da20), plays it (0x82daa0), stops it (0x82dc60),
// sets its volume in hundredths of a decibel (0x82dc40) and its rectangle in
// the window (0x82dd00), and hands its events to a callback (0x82d890). Its
// state is 3 once the movie is over. Replaced in the browser
// (platform/web/deferred.cpp: no movie opens), with the setup that makes it.
class VideoPlayer {
public:
    ~VideoPlayer();                                                 // 0x82d720
    HRESULT setEventCallback(VideoEventCallback callback, LONG_PTR user);
    HRESULT openFile(const wchar_t *file);
    HRESULT play();
    void setVolume(int volume);
    void stop();
    void setVideoRect(const RECT *rect);
    int m_state;                        // +0x0, the state
    char unk_0x4[0x18];
};

// The movie plays in the game's window as program mode 5; a key (Enter,
// Escape or Space) or a click ends it.
class MovieProgramMode : public ProgramMode {
public:
    MovieProgramMode(TDrawSystem *drawSystem, HWND window, String movie,
                     std::function<void()> endMovieFunction);       // 0x5eeb90
    ~MovieProgramMode() override;                                   // 0x5eed10; slot 1 (0x5eedf0 deleting)

    void enter() override;                                          // slot 2 (0x5ef000)
    void exit() override;                                           // slot 3 (0x5ef740)
    bool update() override;                                         // slot 4 (0x5ef750)
    bool handle_key(const KeyPress *key) override;                  // slot 6 (0x5ef310)
    bool handle_mouse() override;                                   // slot 7 (0x5ef340)
    bool handle_paint(HWND window) override;                        // slot 8 (0x5eefe0)
    bool handle_message(HWND window, UINT message, WPARAM wParam, LPARAM lParam) override; // slot 9 (0x5ef350)

    // Not virtual.

    // What the video player tells of the movie (DirectShow's events): the
    // end of the movie, or its abort, stops it.
    static void CALLBACK DirectShowEventCallback(HWND window, long eventCode, LONG_PTR param1, LONG_PTR param2,
                                                 LONG_PTR user);    // 0x5eee20
    // Stops the movie, puts the screen back and calls the function once.
    void EndMovie();                                                // 0x5eee50
    // The file of a movie by its name, in the movies' storage point, as a
    // .wmv or else an .avi; false when there is none (or the name holds
    // "none").
    static bool LocateMovie(const char *name, FilePath *path);      // 0x5ef380
    // Makes the video player and takes the draw system's palette (0x5ef500,
    // deferred: only a movie that is there reaches it; platform/web/
    // deferred.cpp's makes a player that opens nothing).
    void SetupVideoPlayer();
    // Deletes the video player and gives the draw system its size and
    // palette back, once the player was set up.
    void ShutdownVideoPlayer();                                     // 0x5ef640
    void StopMovie();                                               // 0x5ef730

    HWND m_window;                          // +0xc, null once the movie stopped
    int unk_0x10;                           // +0x10
    unsigned int m_startTime;               // +0x14, when the movie started (milliseconds)
    int m_videoPlayerSetUp;                 // +0x18
    int unk_0x1c;                           // +0x1c
    int m_sizeChanged;                      // +0x20, the draw system's size is to be put back
    int unk_0x24;                           // +0x24
    POINT m_size;                           // +0x28, the draw system's size to put back
    ref_ptr<Palette> m_palette;             // +0x30, the draw system's palette to put back
    int unk_0x34;                           // +0x34, not set
    VideoPlayer *m_player;                  // +0x38
    std::function<void()> m_endMovieFunction;   // +0x40
    TDrawSystem *m_drawSystem;              // +0x68
    String m_movie;                         // +0x6c, the movie's name
    PointerHider m_hiddenPointer;           // +0x78
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(MovieProgramMode, m_window) == 0xc, "");
static_assert(offsetof(MovieProgramMode, m_size) == 0x28, "");
static_assert(offsetof(MovieProgramMode, m_palette) == 0x30, "");
static_assert(offsetof(MovieProgramMode, m_player) == 0x38, "");
static_assert(offsetof(MovieProgramMode, m_endMovieFunction) == 0x40, "");
static_assert(offsetof(MovieProgramMode, m_drawSystem) == 0x68, "");
static_assert(offsetof(MovieProgramMode, m_movie) == 0x6c, "");
static_assert(offsetof(MovieProgramMode, m_hiddenPointer) == 0x78, "");
static_assert(sizeof(MovieProgramMode) == 0x80, "");
#endif
