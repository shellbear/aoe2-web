// scenariofileheader.h: the plain part at the front of a scenario's file,
// what can be read without the compressor: when it was made, its
// instructions, its players and the content it needs.
//
// Original path: not known; game/filetypes/scenario/scenariofileheader.h is
// provisional, and so is the class's name (the Definitive Edition's scenario
// reading reads the same fields). The member names are the executable's:
// its reads pass them as texts ("& mTimeStamp", "& mrefDlcOptions"), but for
// the instructions, whose reader takes no text.

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

class DlcOptions;
class Stream;
class TribeScenario;

class ScenarioFileHeader {
public:
    // Empty (0x5ec310).
    ScenarioFileHeader();
    // 0x5ec200: made for a scenario's write: the time now, the scenario's
    // description (its text, or its number's text), whether a player has
    // an individual victory condition, the players that play and the
    // content the scenario needs.
    explicit ScenarioFileHeader(TribeScenario *scenario);
    // Every member back to nothing (0x5ecf20).
    void reset();
    // Read from a stream (0x5ec910). A file of a version before 3 does not
    // hold the content it needs: its extension, the text given, tells.
    Result read(Stream *stream, const String &extension);
    // 0x5ecf60: written as read: a size of 0, the version (3), then the
    // members in order.
    Result write(Stream *stream);
    // 0x5ed2b0: a scenario's header made and written (World::writeScenario
    // calls it; the Definitive Edition's ScenarioHeader::writeScenarioHeader).
    static Result writeScenarioHeader(Stream *stream, TribeScenario *scenario);

    ref_ptr<const DlcOptions> mrefDlcOptions;       // +0x0
    int mTimeStamp;                                 // +0x4
    String mInstructions;                           // +0x8
    bool mHasAnySinglePlayerVictoryConditions;      // +0x14
    int mActivePlayerCount;                         // +0x18
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ScenarioFileHeader, mTimeStamp) == 0x4, "");
static_assert(offsetof(ScenarioFileHeader, mInstructions) == 0x8, "");
static_assert(offsetof(ScenarioFileHeader, mHasAnySinglePlayerVictoryConditions) == 0x14, "");
static_assert(offsetof(ScenarioFileHeader, mActivePlayerCount) == 0x18, "");
static_assert(sizeof(ScenarioFileHeader) == 0x1c, "");
#endif
