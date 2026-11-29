// stopmusic.cpp: the step of a campaign's sequence that stops the music
// (stopmusic.h).
//
// Original path: not known (provisional). Its one function lies behind
// MultiMediaShow's (0x551d80).

#include "game/campaign/stopmusic.h"

// 0x551eb0
void StopMusic::play(std::function<void()> onDone, std::shared_ptr<void> keep)
{
    onDone();
}
