// sequenceitem.h: one step of a campaign's sequence (a movie, a slide show,
// a mission screen...). Abstract.
//
// Original path: not known; game/campaign/sequenceitem.h is provisional. The
// class name is from RTTI (SequenceItem, a RefCounted, with one pure virtual
// function after the destructor; MovieSequenceItem, SlideShow,
// MissionScreenSequenceItem, AchievementsSequenceItem and
// AftermathSequenceItem derive from it). Only what the registration uses is
// declared: the rest is not reconstructed yet.

#pragma once

#include <functional>
#include <memory>

#include "engine/reflect/pending.h"

class SequenceItem : public RefCounted {
public:
    // Slot 2: plays the step, then calls onDone (StopMusic calls it at once;
    // the mission screen hands it to the screen it opens). `keep` is what the
    // sequencer holds at +0x40, copied to each step; its type is not known
    // (the executable only copies and releases it), and every step lets go
    // of it unused so far. The name is ours.
    virtual void play(std::function<void()> onDone, std::shared_ptr<void> keep) = 0;
};

// Registers the class with the reflection (0x55e8b0).
void registerSequenceItem();
