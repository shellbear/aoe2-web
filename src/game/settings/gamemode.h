// gamemode.h: the game modes (Random Map, Regicide, Death Match, Scenario,
// the campaigns, King of the Hill, Wonder Race, Defend the Wonder, Turbo
// Random Map, Capture the Relic, Sudden Death), each a shared object in one
// table of twelve that the engine's start fills (GameMode::create) and its
// stop empties.
//
// Original path: not known; game/settings/gamemode.h is provisional, beside
// game/settings/difficulty.h, whose file comes just in front of this one's
// and is made the same way. The class name is from RTTI (GameMode, derived
// from RefCounted); the Definitive Edition keeps the table as a
// std::array<ref_ptr<const GameMode>, 17>, and this build's stop fills one of
// twelve. create and destroy are the engine's names for a subsystem's start
// and stop (engine/core/singleton.h); every other name is ours, the members'
// after how the game reads them.

#pragma once

#include <stddef.h>

#include <array>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"

class GameMode : public RefCounted {
public:
    // 0x608a30. Without a rollover text, a mode has the empty one (false and
    // -2, as LocalizedString's default; see gamemode.cpp).
    GameMode(int id, int usesScenario, int unk_0x40, int randomMap, int ranked,
             const std::vector<int> &victoryTypes, const std::vector<int> &multiplayerVictoryTypes,
             const LocalizedString &name, const LocalizedString &rollover = LocalizedString());

    // 0x608bf0, 0x60a200: fill and empty the table of the modes.
    static Result create();
    static Result destroy();

    int m_id;                                   // +0x8, its index in the table
    LocalizedString m_name;                     // +0xc
    LocalizedString m_rollover;                 // +0x20, the text that describes it
    // 1 for the modes played on a scenario (Scenario and the campaigns);
    // read at 0x567299.
    int m_usesScenario;                         // +0x34
    // The ladder the Steam lobby advertises as "Ranked" (0x5b6ac2): 1 for the
    // random map modes, 2 for Death Match, 0 for the scenario modes.
    int m_ranked;                               // +0x38
    // 1 for the modes played on a random map, 0 for the scenario modes (read
    // by the AI, 0x52276f).
    int m_randomMap;                            // +0x3c
    // 2 for the scenario modes, 0 for Wonder Race, 1 for the others.
    int unk_0x40;                               // +0x40
    // The numbers of the kinds of victory (VictoryType) the mode offers, and
    // those it offers in a multiplayer game (the Definitive Edition's
    // reading of the two lists).
    std::vector<int> m_victoryTypes;            // +0x44
    std::vector<int> m_multiplayerVictoryTypes; // +0x50
};

// The modes by their numbers (0xaf28dc).
extern std::array<ref_ptr<const GameMode>, 12> g_gameModes;

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(GameMode, m_id) == 0x8, "");
static_assert(offsetof(GameMode, m_name) == 0xc, "");
static_assert(offsetof(GameMode, m_rollover) == 0x20, "");
static_assert(offsetof(GameMode, m_usesScenario) == 0x34, "");
static_assert(offsetof(GameMode, m_ranked) == 0x38, "");
static_assert(offsetof(GameMode, m_randomMap) == 0x3c, "");
static_assert(offsetof(GameMode, unk_0x40) == 0x40, "");
static_assert(offsetof(GameMode, m_victoryTypes) == 0x44, "");
static_assert(offsetof(GameMode, m_multiplayerVictoryTypes) == 0x50, "");
static_assert(sizeof(GameMode) == 0x5c, "");
#endif
