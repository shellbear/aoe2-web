// gamescreenoptions.h: the options of the game's screen a player profile
// keeps (GameScreenOptions, the Definitive Edition's name for the file and
// the class; this build has no RTTI for it): the score's mode and whether the
// score and the time are shown. 8 bytes, at +0xc of a profile.
//
// Original path: game/settings/gamescreenoptions.cpp is provisional (the
// Definitive Edition's Game/Settings/GameScreenOptions.cpp). The member
// names are the texts of the checks of its writing (0x616360); the function
// names are ours.

#pragma once

#include "engine/result.h"

class Stream;

class GameScreenOptions {
public:
    GameScreenOptions() : mScoreMode(0), mScoreDisplayOn(false), mTimeDisplayOn(false) {}

    // 0x616120, 0x616360: read and write the three values (the mode as a
    // byte).
    Result read(Stream *pS);
    Result write(Stream *pS) const;

    int mScoreMode;             // +0x0, 0 to 3 (the game screen's switch)
    bool mScoreDisplayOn;       // +0x4
    bool mTimeDisplayOn;        // +0x5
};
