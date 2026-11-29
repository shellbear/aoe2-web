// timesystem.cpp: the engine's clocks (timesystem.h).
//
// The unit runs from 0x4706c0 to 0x470830; its one global is the length of a
// tick (0xada2a0), between the Steam file's statics and FontManager's. In
// front of it lie the functions of a reader of words from a text (0x470360
// to 0x470640), which may belong to the same file: nothing in their code
// says. Behind it starts the code of the interface's styles (0x470830).

#include "engine/core/timesystem.h"

#include <windows.h>

#include "engine/result.h"

double TimeSystem::s_secondsPerTick;

// 0x4706c0
TimeSystem::TimeUs TimeSystem::GetMicroseconds()
{
    return static_cast<TimeUs>(timeGetTime()) * 1000;
}

// 0x4706d0
TimeSystem::TimeMs TimeSystem::GetMilliseconds()
{
    return timeGetTime();
}

// 0x4706e0
Result TimeSystem::create()
{
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    s_secondsPerTick = 1.0 / frequency.QuadPart;
    return Result();
}

// 0x4707a0
Result TimeSystem::destroy()
{
    s_secondsPerTick = 0;
    return Result();
}
