// timesystem.h: the engine's clocks. The performance counter, as seconds
// since the computer started (getSeconds, inline wherever it is used), and the
// multimedia timer, as milliseconds or microseconds.
//
// Original path: not known; engine/core/timesystem.h is provisional. The name
// TimeSystem is from RTTI (Singleton<TimeSystem>, a struct), and TimeMs from
// the Definitive Edition (SRead<TimeSystem::TimeMs>, "&old_time"); the other
// names are ours. The names of the two timers must sort before "create" (the
// compiler emits a file's functions in the order of their decorated names),
// hence their capital letters.

#pragma once

#include <windows.h>

#include "engine/result.h"

struct TimeSystem {
    // A time in milliseconds from the multimedia timer.
    typedef unsigned int TimeMs;
    // The same in microseconds.
    typedef unsigned long long TimeUs;

    // The multimedia timer (timeGetTime) in microseconds, and in
    // milliseconds.
    static TimeUs GetMicroseconds();    // 0x4706c0
    static TimeMs GetMilliseconds();    // 0x4706d0
    // Measures the performance counter's frequency.
    static Result create();             // 0x4706e0
    static Result destroy();            // 0x4707a0

    // The performance counter in seconds. Inline: UpdateManager and the
    // slide show screen (0x7011a0) expand it; the counter is converted as an
    // unsigned number.
    static double getSeconds()
    {
        unsigned long long ticks = 0;
        QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER *>(&ticks));
        return ticks * s_secondsPerTick;
    }

    // The length of one tick of the performance counter in seconds, 0 while
    // the time system is not created (0xada2a0).
    static double s_secondsPerTick;
};
