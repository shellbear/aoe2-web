// performancetracker.h: PerformanceTracker, which runs a script of games and
// measures how long their updates take (RUN_PERFORMANCE_TRACKER=<script>).
//
// Original path: not known; performancetracker.h, among the files directly
// under the source tree where the class's code lies (performancetracker.cpp),
// is provisional. The class name is the one its command-line category takes.

#pragma once

#include <stddef.h>

class CommandLine;

// The tracker (0xf0 bytes), a member of the game (game/game.h): the game's
// loop marks with it where each frame's update and drawing begin and end,
// and asks it whether its script is done. Not reconstructed yet: only what
// the game calls is declared, at its address.
class PerformanceTracker {
public:
    PerformanceTracker();               // 0x761220
    ~PerformanceTracker();              // 0x761540

    void beginDraw();                // the drawing begins
    void beginUpdate();                // the update begins
    void endDraw();                // the drawing ends
    void endUpdate();                // the update ends
    // Reads the script the option names (the game's setup calls it).
    void FUN_00761a10();
    // Whether a script runs (the tracker's first byte): the game then shows
    // no intro and no menu.
    bool isRunning();
    // Whether the script is done: the game's loop ends then (the tracker's
    // second byte).
    bool isDone();
    // Takes the frame rate the frame rate control measured.
    void addFrameRateSample(double framesPerSecond);
    void endFrame();                // the frame ends

    short unk_0x0;                      // +0x0
    char unk_0x2[0xee];
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(PerformanceTracker) == 0xf0, "");
#endif

// Adds the category "PerformanceTracker" to the command line (0x761ed0).
void installPerformanceTrackerOptions(CommandLine *commandLine);
