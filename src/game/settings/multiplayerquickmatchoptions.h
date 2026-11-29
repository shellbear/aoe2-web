// multiplayerquickmatchoptions.h: the options of a quick match
// (MultiPlayerQuickMatchOptions, by RTTI, a Settings): the mode, the
// civilization, the map's size, the region, whether it is ranked and the
// data set (-1 for any). A player profile keeps one.
//
// Original path: not known; game/settings/multiplayerquickmatchoptions.h is
// provisional, after the class. The member names are the texts of the
// checks of its reading (0x61dee0, "& mGameMode" and the others); every
// other name is ours. Partly reconstructed
// (multiplayerquickmatchoptions.cpp says what is left).

#pragma once

#include <stddef.h>

#include "engine/reflect/pending.h"
#include "game/settings/gameoptionsplayer.h"

// 0x2c bytes. Slot 1 is its deleting destructor (0x61dd90, the compiler's),
// slot 2 Settings's (0x587c90).
class SerializeStream;

class MultiPlayerQuickMatchOptions : public Settings {
public:
    // 0x61dc80: the standard mode with a random civilization of the current
    // data set, a map of size 2, the region 3, ranked, any data set.
    MultiPlayerQuickMatchOptions(Settings *parent);
    void makeValid() override;                      // slot 3, 0x61e240
    // 0x61e3b0: the text of a player's humanity ("Human Open", "Closed",
    // "Human", "Human Eliminated", "AI", "Spectator"); the start of a level
    // logs it, a saved game's details show it.
    static String getHumanityText(int humanity);
    // 0x61dee0: the options, read or written by the stream's direction.
    Result Serialize(SerializeStream *pS);

    int mGameMode;                                  // +0xc
    int unk_0x10;                                   // +0x10
    CivilizationChoice mCivilizationChoice;         // +0x14
    int mMapSize;                                   // +0x1c
    int mRegion;                                    // +0x20
    bool mRanked;                                   // +0x24
    int mGameDataSetIdOrNegative1ForAny;            // +0x28
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(MultiPlayerQuickMatchOptions, mCivilizationChoice) == 0x14, "");
static_assert(offsetof(MultiPlayerQuickMatchOptions, mMapSize) == 0x1c, "");
static_assert(offsetof(MultiPlayerQuickMatchOptions, mRanked) == 0x24, "");
static_assert(offsetof(MultiPlayerQuickMatchOptions, mGameDataSetIdOrNegative1ForAny) == 0x28, "");
static_assert(sizeof(MultiPlayerQuickMatchOptions) == 0x2c, "");
#endif
