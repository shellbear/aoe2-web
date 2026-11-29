// rankedgamestatus.h: whether a game counts for the ladder, and if not, why
// (the setup screen shows it under the game's title).
//
// Original path: not known; game/settings/rankedgamestatus.h is provisional.
// The class has no virtual function, so no RTTI: its name and its members'
// are ours. The names of the statuses are the executable's (the table at
// 0xaad92c, which 0x5df310 logs from): UNRANKED_GAME and the reasons
// UNRANKED_VIA_...; statuses 1 and 2, which the table names UNRANKED_VIA_TIME
// and UNRANKED_VIA_SAVED, are the ranked random map and death match ("RANKED:
// Random Map", "RANKED: Death Match", texts 13201 and 13202).

#pragma once

#include "engine/core/refcounted.h"

class GameOptions;
class TextPanel;

// 0x14 bytes. The destructor is the compiler's (the callers expand it).
class RankedGameStatus {
public:
    enum Status {
        UNRANKED_GAME = 0,                      // the game is not a ranked one
        RANKED_RANDOM_MAP = 1,
        RANKED_DEATH_MATCH = 2,
        UNRANKED_VIA_TEAMS = 3,                 // not exactly two balanced teams
        UNRANKED_VIA_AI = 4,                    // a computer player
        UNRANKED_VIA_GAME_TYPE = 5,             // a mode with no ladder
        UNRANKED_VIA_CHEATS = 6,
        UNRANKED_VIA_TEAMS_UNLOCKED = 7,
        UNRANKED_VIA_COOP = 8,                  // two players in one place
        UNRANKED_VIA_RESTORED_GAME = 9,
        UNRANKED_VIA_WONDER_RACE_TEAMS = 10,    // a wonder race of more than two
        UNRANKED_VIA_MODDED_DATASET = 11,
    };

    // 0x5df550: the status of a game's options.
    RankedGameStatus(GameOptions *options);

    // 0x5df660: works the status out again: a game that was not made
    // ranked stays UNRANKED_GAME; otherwise the first rule it breaks, or
    // the ladder of its mode.
    void update();
    // The rules only a ranked game asks: whether the players make exactly
    // two teams of the same size (0x5df880), whether a wonder race has two
    // players (0x5dfa00), whether two humans share a place of the scenario
    // (0x5df5d0). The names are ours.
    bool hasTwoBalancedTeams();
    bool hasTwoPlayers();
    bool hasSharedPlace();
    // 0x5dfa80: whether the game is not ranked yet for one of the reasons a
    // player can change (3 and on, but a restored game).
    bool isNotRankedYet();

    // The status (0x477430: the linker folded it with
    // Panel::get_render_area, which reads the same offset).
    Status getStatus();

    int unk_0x0;                        // +0x0
    int unk_0x4;                        // +0x4
    bool m_ranked;                      // +0x8, the options' mIsRanked
    Status m_status;                    // +0xc
    ref_ptr<GameOptions> m_options;     // +0x10
};

// 0x5df3d0: shows a game's status in a text: its text (13200 and on, 1205
// "Unknown" for none of them), in one colour for a game not ranked yet and
// another otherwise.
void showRankedGameStatus(GameOptions *options, TextPanel *text);

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RankedGameStatus, m_ranked) == 0x8, "");
static_assert(offsetof(RankedGameStatus, m_status) == 0xc, "");
static_assert(offsetof(RankedGameStatus, m_options) == 0x10, "");
static_assert(sizeof(RankedGameStatus) == 0x14, "");
#endif
