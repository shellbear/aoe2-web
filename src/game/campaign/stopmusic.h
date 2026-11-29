// stopmusic.h: the step of a campaign's sequence that stops the music
// (StopMusic, by RTTI, derived from SequenceItem; 8 bytes).
//
// Original path: not known; game/campaign/stopmusic.h is provisional, after
// the class. Its constructor and deleting destructor are the compiler's:
// the executable zeroes a new one's 8 bytes before setting its vtable, as
// /sdl does for an implicit constructor (a user's empty one
// leaves the zeroing out).

#pragma once

#include "game/campaign/sequenceitem.h"

class StopMusic : public SequenceItem {
public:
    // 0x551eb0: goes straight on to the next step. This build stops no music
    // here: the executable only calls onDone.
    void play(std::function<void()> onDone, std::shared_ptr<void> keep) override;
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(StopMusic) == 0x8, "");
#endif
