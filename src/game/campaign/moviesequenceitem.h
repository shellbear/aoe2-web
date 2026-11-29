// moviesequenceitem.h: a step of a campaign's sequence that plays a movie.
//
// Original path: not known; game/campaign/moviesequenceitem.h is
// provisional. The class name is from RTTI (MovieSequenceItem, derived from
// SequenceItem); the member name FileName is the one the reflection
// registers (game/campaign/moviesequenceitem.cpp). Only what the
// registration uses is declared: the rest is not reconstructed yet.

#pragma once

#include "game/campaign/sequenceitem.h"

class MovieSequenceItem : public SequenceItem {
public:
    // A movie of a file's name (0x550840); the reflection makes one with no
    // name.
    MovieSequenceItem(String fileName = String());

    void play(std::function<void()> onDone, std::shared_ptr<void> keep) override; // 0x550b50

    // The setter's copy kept out of line is at 0x550b40, the getter's folded
    // with 0x499ce0.
    void setFileName(const String &value) { m_fileName = value; }
    String &getFileName() { return m_fileName; }
    const String &getFileName() const { return m_fileName; }

    String m_fileName; // +0x8, "FileName"
};

// Registers the class with the reflection (0x550a20).
void registerMovieSequenceItem();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(MovieSequenceItem, m_fileName) == 0x8, "");
static_assert(sizeof(MovieSequenceItem) == 0x14, "");
#endif
