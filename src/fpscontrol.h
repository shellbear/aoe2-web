// fpscontrol.h: the control of the frame rate: how long a frame should last,
// the rate of the game's ticks, and the times measured with the performance
// counter that the main loop compares with them: marks where drawings,
// updates and ticks start, the times since, and their averages.
//
// Original path: not known; fpscontrol.h, directly in the source directory
// as main.cpp behind it is, is provisional. The class name is from RTTI
// (FpsControl, Singleton<FpsControl>); the member names are ours, and
// those whose meaning is not settled are unk_0x<offset>.

#pragma once

#include <stddef.h>

#include <windows.h>

#include "engine/result.h"

// Constants of the frame rate, read where they are used (0x9e0670 to
// 0x9e0694): the default rate of option 0, the lowest the chat's
// "setmaxfps" takes, the frame time of no rate, and the default camera
// acceleration (option 18).
extern const int g_defaultFrameRate;            // 0x9e0670, 60
extern const int g_minimumFrameRate;            // 0x9e0680, 10
extern const int g_unlimitedFrameTime;          // 0x9e0690, 10000
extern const int g_defaultCameraAcceleration;   // 0x9e0694, 100

class FpsControl;
// The frame rate control (0xaf5a78): the constructor sets it, the destructor
// clears it.
extern FpsControl *g_fpsControl;

// A class without pointer members: /sdl does not zero it before its
// constructor.
class FpsControl {
public:
    // Starts the clocks and takes the frame rate from the options.
    FpsControl();                       // 0x7d2bf0
    virtual ~FpsControl();              // 0x7d2d40; slot 0 (0x7d2d60 deleting)

    static Result create()
    {
        new FpsControl();
        return Result("", 0);
    }
    static Result destroy()
    {
        delete g_fpsControl;
        return Result("", 0);
    }

    // The frame rate of option 0 of the registry, at most 1000 frames a
    // second; with none, a frame time of 10000 seconds.
    void setFrameRateFromOptions();     // 0x7d3140
    // Sets how long a frame should last, in seconds, and starts the count of
    // frames of the next measure.
    void setFrameTime(double frameTime); // 0x7d31c0
    // How long a frame should last: the frame time, or a thirtieth of a
    // second while the game's screen is not shown. Inline; 0x4560d0 is the
    // copy the compiler kept out of line in engine/render/drawsystem.cpp,
    // whose Paint asks it. The thirtieth is the executable's constant
    // 0.0333333333 (0x9e0688), not 1.0 / 30 (a precision fix).
    double getFrameTime() const { return m_gameScreenShown ? m_frameTime : 0.0333333333; }

    // Counts a frame drawn; every m_framesPerAverage frames, the averages of
    // the frames' times and of their drawing, and the frame rate, which the
    // game hands its performance tracker.
    void averageFrames();               // 0x7d2d90
    // The seconds since a mark: the last frame shown (m_shown), the start of
    // the game's last update (m_frameStart), of the game screen's last
    // redraw (m_redrawStart, from the counter as last read) and of the
    // tick (m_tickStart). All but the redraw's read the counter first.
    double getSecondsSinceDraw();       // 0x7d2e90
    double getSecondsSinceFrame();      // 0x7d2ed0
    double getSecondsSinceRedraw();     // 0x7d2f10
    double getSecondsSinceTick();       // 0x7d2f50
    // The frame is drawn: the time since it was shown joins its drawing's.
    void markDrawn();                   // 0x7d2f90
    // The time of the update so far (from the counter as last read), and
    // its average over 120 updates.
    void measureFrame();                // 0x7d2fe0
    // The time of the tick so far, and its average over a second of ticks.
    void measureTick();                 // 0x7d3050
    // The game's speed: the normal 20 ticks a second over the tick rate.
    float normalSpeedRatio();           // 0x7d30e0
    // The counter now, in seconds.
    double now();                       // 0x7d3100
    // The rate of the game's ticks, kept between 1 and 240 a second.
    void setTicksPerSecond(double ticksPerSecond);  // 0x7d3210
    // A frame is shown: the times of the frame (since the last one shown)
    // and of its drawing (from startDraw to `drawEnd`, the counter read
    // before the draw system waited for the frame's end), and whether the
    // game's screen is shown.
    void showFrame(LARGE_INTEGER drawEnd);  // 0x7d3260
    // Marks the start of a drawing, of an update (with the time since the
    // last one), of the game screen's redraw, and of a tick (with the time
    // since the last one). Only startDraw reads the counter.
    void startDraw();                   // 0x7d3380
    void startFrame();                  // 0x7d33a0
    void startRedraw();                 // 0x7d33e0
    void startTick();                   // 0x7d3400

    double m_frameTime;                 // +0x8, the seconds a frame should last
    double m_tickTime;                  // +0x10, 1 / m_ticksPerSecond
    double m_updateInterval;            // +0x18, 1/120: the shortest time between updates
    double m_redrawInterval;            // +0x20, 1/10: the game screen's, between redraws
    double m_ticksPerSecond;            // +0x28, 20, set between 1 and 240 by setTicksPerSecond
    LARGE_INTEGER m_drawStart;          // +0x30, the counter when a drawing started (startDraw)
    LARGE_INTEGER m_shown;              // +0x38, when the last frame was shown (showFrame)
    LARGE_INTEGER m_tickStart;          // +0x40, when the tick started (startTick)
    LARGE_INTEGER m_frameStart;         // +0x48, when the update started (startFrame)
    LARGE_INTEGER m_redrawStart;        // +0x50, when the game screen redrew (startRedraw)
    char unk_0x58[0x8];                 // +0x58
    // Times in seconds, their averages and their sums.
    double m_lastFrameTime;             // +0x60, between the last two frames shown
    double m_lastTickTime;              // +0x68, between the last two tick starts
    double m_lastFrameInterval;         // +0x70, between the last two update starts
    double m_drawTime;                  // +0x78, of the last frame's drawing
    double m_averageDrawTime;           // +0x80
    double m_tickWork;                  // +0x88, of the tick's work (measureTick)
    double m_averageTickWork;           // +0x90
    double m_updateWork;                // +0x98, of the update's work (measureFrame)
    double m_averageUpdateWork;         // +0xa0
    double m_longestFrameTime;          // +0xa8, since the last average
    double m_frameTimeSum;              // +0xb0
    double m_drawTimeSum;               // +0xb8
    double m_tickWorkSum;               // +0xc0
    double m_updateWorkSum;             // +0xc8
    unsigned int m_framesCounted;       // +0xd0
    unsigned int m_framesPerAverage;    // +0xd4, half the frames a second
    unsigned int m_ticksCounted;        // +0xd8
    unsigned int m_updatesCounted;      // +0xdc
    double m_framesPerSecond;           // +0xe0, measured
    unsigned long long unk_0xe8;        // +0xe8
    int unk_0xf0;                       // +0xf0
    bool m_gameScreenShown;             // +0xf4, the game's screen was on top at the last frame shown
    bool m_drawing;                     // +0xf5, from startDraw to markDrawn
    bool m_redrawHalfway;               // +0xf6, set by the game screen half-way to a redraw; startRedraw clears it
    bool unk_0xf7;                      // +0xf7
    double m_firstGameFrameTime;        // +0xf8, the time of the first frame of the game's screen
    bool unk_0x100;                     // +0x100
    LARGE_INTEGER m_frequency;          // +0x108, of the performance counter
    LARGE_INTEGER m_now;                // +0x110, the counter last read
    double m_secondsPerTick;            // +0x118, 1 / m_frequency
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(FpsControl, m_frameTime) == 0x8, "");
static_assert(offsetof(FpsControl, m_ticksPerSecond) == 0x28, "");
static_assert(offsetof(FpsControl, m_drawStart) == 0x30, "");
static_assert(offsetof(FpsControl, m_lastFrameTime) == 0x60, "");
static_assert(offsetof(FpsControl, m_framesCounted) == 0xd0, "");
static_assert(offsetof(FpsControl, unk_0xe8) == 0xe8, "");
static_assert(offsetof(FpsControl, m_firstGameFrameTime) == 0xf8, "");
static_assert(offsetof(FpsControl, m_frequency) == 0x108, "");
static_assert(offsetof(FpsControl, m_secondsPerTick) == 0x118, "");
static_assert(sizeof(FpsControl) == 0x120, "");
#endif
