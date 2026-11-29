// lobbybrowsersettings.h: the filters of the lobby browser
// (LobbyBrowserSettings, by RTTI, a Settings): the kind of match, the
// region, and for each option of a game the value a lobby must have, or -1
// for any. A player profile keeps one.
//
// Original path: not known; game/settings/lobbybrowsersettings.h is
// provisional. The member names are the texts of the checks of its reading
// (0x617c30, "&mMatchType" and the others); the function names are ours.
// Partly reconstructed (lobbybrowsersettings.cpp says what is left).

#pragma once

#include <stddef.h>

#include "engine/reflect/pending.h"

// 0x4c bytes. Its slot 3 is the empty function the linker folded many to
// (0x44a090); slot 1 is its deleting destructor (0x617bd0, the compiler's),
// slot 2 Settings's (0x587c90).
class SerializeStream;

class LobbyBrowserSettings : public Settings {
public:
    // 0x617b50: the defaults.
    LobbyBrowserSettings(Settings *parent);
    void makeValid() override {}

    // 0x617c30: the filters, read or written by the stream's direction.
    Result Serialize(float version, SerializeStream *pS);
    // 0x618260: any value but a ranked match in the region 3.
    void reset();

    int mGameDataSetIdOrNegative1ForAny;        // +0xc
    int mModdedFilterRulesOrNegative1ForAny;    // +0x10
    int mMatchType;                             // +0x14
    int mRegion;                                // +0x18
    int mGameMode;                              // +0x1c
    int mMapStyle;                              // +0x20
    int mMapType;                               // +0x24
    int mMapSize;                               // +0x28
    int mResourceLevel;                         // +0x2c
    int mPopCap;                                // +0x30
    int mStartingAge;                           // +0x34
    int mEndingAge;                             // +0x38
    int mGameSpeed;                             // +0x3c
    int mVictoryCondition;                      // +0x40
    int mRankedType;                            // +0x44
    bool mAllowCheats;                          // +0x48
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(LobbyBrowserSettings, mGameDataSetIdOrNegative1ForAny) == 0xc, "");
static_assert(offsetof(LobbyBrowserSettings, mMatchType) == 0x14, "");
static_assert(offsetof(LobbyBrowserSettings, mPopCap) == 0x30, "");
static_assert(offsetof(LobbyBrowserSettings, mGameSpeed) == 0x3c, "");
static_assert(offsetof(LobbyBrowserSettings, mAllowCheats) == 0x48, "");
static_assert(sizeof(LobbyBrowserSettings) == 0x4c, "");
#endif
