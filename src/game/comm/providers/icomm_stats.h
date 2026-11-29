// icomm_stats.h: the interface of the network code to the player's
// statistics, achievements and leaderboards (IComm_Stats, by RTTI). The
// provider makes one (IComm_Provider +0x258c); through Steam it is
// TComm_Stats_Steam (game/comm/providers/steam/steam_com_stats.cpp, 0x1030
// bytes), which the browser replaces (offline). Only the constructor is
// reconstructed (icomm_stats.cpp); the slots keep their numbers.
//
// Original path: not known; game/comm/providers/icomm_stats.h is
// provisional.

#pragma once

#include <stddef.h>

#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"

class CommPlayerIndexExcludingGaiaPhantomType;
typedef TypedIndex<CommPlayerIndexExcludingGaiaPhantomType, unsigned int, 8, 0xffffffff>
    CommPlayerIndexExcludingGaia;

// What a game's end reports of a player (0x74 bytes): World's 0x699210 fills
// it. The constructor is the compiler's (0x688880, for the array's iterator;
// +0x28 is the one member it leaves).
struct GameEndPlayerReport {
    String m_name;                      // +0x0
    short m_score = 0;                  // +0xc
    short m_scores[8] = {};             // +0xe, each player's score, by comm player
    unsigned char m_won = 0;            // +0x1e, 0 or 1
    unsigned char m_civilization = 0;   // +0x1f
    unsigned char m_scenarioPlace = 0;  // +0x20, its index in the scenario, plus one
    unsigned char m_team = 0;           // +0x21
    unsigned char m_allies = 0;         // +0x22, the others in its team
    bool m_randomCivilization = false;  // +0x23, its mode's kind is 1
    unsigned char m_topOfTeam = 0;      // +0x24, 0 or 1
    int m_state;                        // +0x28, of the comm player, in a multiplayer game
    short m_militaryScore = 0;          // +0x2c
    short m_unitsKilled = 0;            // +0x2e
    short m_unitsRazed = 0;             // +0x30, the amount of kind 0x1f
    short m_amount0x58 = 0;             // +0x32
    short m_unitsLost = 0;              // +0x34, the amount of kind 1
    short m_amount0x50 = 0;             // +0x36
    short m_amount0x59 = 0;             // +0x38
    short m_amount10 = 0;               // +0x3a
    short m_economyScore = 0;           // +0x3c
    int m_amount0x54 = 0;               // +0x40
    int m_amount0x55 = 0;               // +0x44
    int m_amount0x56 = 0;               // +0x48
    int m_amount0x57 = 0;               // +0x4c
    short m_amount0x5b = 0;             // +0x50
    short m_amount0x20 = 0;             // +0x52
    short m_amount0x1c = 0;             // +0x54
    short m_amount0x1b = 0;             // +0x56
    short m_scoreGroup3 = 0;            // +0x58
    int m_feudalTime = 0;               // +0x5c, in seconds, -1 for not reached
    int m_castleTime = 0;               // +0x60
    int m_imperialTime = 0;             // +0x64
    unsigned char m_amount7 = 0;        // +0x68
    unsigned char m_techsResearched = 0; // +0x69, the amount of kind 0x11
    unsigned char m_techsPercent = 0;   // +0x6a, of those it could research
    short m_scoreGroup5 = 0;            // +0x6c
    unsigned char m_amount0x53 = 0;     // +0x6e
    unsigned char m_amount0x51 = 0;     // +0x6f
    unsigned char m_amount13 = 0;       // +0x70
    short m_amount5 = 0;                // +0x72
};

// What a game's end reports to the statistics (0x3d4 bytes, on the stack).
// The data sits in a base the report derives from without members of its
// own: World's 0x699210 then numbers its exception states as the
// executable does (the string 0, the whole report 3; 0.836 ->
// 0.858). The base's name is not known.
struct GameEndReportData {
    String m_scenarioFile;              // +0x0
    unsigned char m_playerCount = 0;    // +0xc
    unsigned char m_computerCount = 0;  // +0xd
    unsigned int m_seconds = 0;         // +0x10
    unsigned char m_cheats = 0;         // +0x14, 0 off, 1 on, 2 on and used
    unsigned char m_victoryKind = 0;    // +0x15
    int unk_0x18 = 0;                   // +0x18
    int unk_0x1c = 0;                   // +0x1c
    float m_version = 0;                // +0x20
    unsigned char m_mapSize = 0;        // +0x24
    unsigned char m_mapType = 0;        // +0x25
    short m_populationLimit = 0;        // +0x26
    unsigned char m_victory = 0;        // +0x28
    unsigned char m_startingAge = 0;    // +0x29
    unsigned char m_endingAge = 0;      // +0x2a
    unsigned char m_resourceLevel = 0;  // +0x2b
    bool m_fullTechTree = false;        // +0x2c
    bool m_randomizePositions = false;  // +0x2d
    unsigned char m_visibility = 0;     // +0x2e
    bool m_deathmatch = false;          // +0x2f, the game mode is 2
    bool m_regicide = false;            // +0x30, the game mode is 1
    unsigned char m_startingUnits = 0;  // +0x31
    bool m_teamsLocked = false;         // +0x32
    bool m_speedLocked = false;         // +0x33
    GameEndPlayerReport m_players[8];   // +0x34
};

struct GameEndReport : GameEndReportData {};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(GameEndPlayerReport) == 0x74, "");
static_assert(offsetof(GameEndPlayerReport, m_state) == 0x28, "");
static_assert(offsetof(GameEndPlayerReport, m_amount5) == 0x72, "");
static_assert(offsetof(GameEndReport, m_players) == 0x34, "");
static_assert(sizeof(GameEndReport) == 0x3d4, "");
#endif

class IComm_Stats {
public:
    IComm_Stats();                                  // 0x5b0820
    // Inline: the deleting destructor (0x5b0850, slot 0) only stores the
    // virtual table.
    virtual ~IComm_Stats() {}
    virtual void vfunc_1() = 0;
    virtual void vfunc_2() = 0;
    virtual void vfunc_3() = 0;
    virtual void vfunc_4() = 0;
    // Slot 5: a game's end reported (World's 0x699210, through the comm
    // handler's 0x57d9d0).
    virtual void reportGameEnd(const GameEndReport &report) = 0;
    // Slot 6: a statistic of a number.
    virtual int getStat(int stat) = 0;
    virtual void vfunc_7() = 0;
    virtual void vfunc_8() = 0;
    virtual void vfunc_9() = 0;
    virtual void vfunc_10() = 0;
    virtual void vfunc_11() = 0;
    // Slot 12: its work of a frame (Game::update calls it every update).
    virtual void vfunc_12() = 0;
    virtual void vfunc_13() = 0;
    virtual void vfunc_14() = 0;
    virtual void vfunc_15() = 0;
    virtual void vfunc_16() = 0;
    virtual void vfunc_17() = 0;
    virtual void vfunc_18() = 0;
    virtual void vfunc_19() = 0;
    virtual void vfunc_20() = 0;
    // Slot 21: a rank of a leaderboard of a number.
    virtual int getRank(int leaderboard) = 0;
    // Slot 22: a player's rating kept by slot 24, by comm player (the
    // table at +0x260, one before the players' 0x264; TComm_Stats_Steam's
    // 0x5be5a0). The lobby's list prefixes the local player's computer
    // players with it. Callers pass the index by value (lever w).
    virtual int getPlayerRating(CommPlayerIndexIncludingGaia number) = 0;
    // Slot 23: the random map's and the deathmatch's ratings, when known.
    virtual void getRatings(int *randomMap, int *deathmatch) = 0;
    // Slot 24: keeps a player's rating for the game: of the random maps'
    // leaderboard, or of the deathmatches' when the game's mode is 2
    // (TComm_Stats_Steam's, 0x5be510; the game setup screen gives every
    // player's).
    virtual void setPlayerRating(CommPlayerIndexExcludingGaia index, int randomMapRating, int deathmatchRating) = 0;
    virtual void vfunc_25() = 0;
    virtual void vfunc_26() = 0;
    virtual void vfunc_27() = 0;
    virtual void vfunc_28() = 0;
    virtual void vfunc_29() = 0;

    bool unk_0x4;                                   // +0x4
    int unk_0x8;                                    // +0x8, 28 at first
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(IComm_Stats, unk_0x8) == 0x8, "");
static_assert(sizeof(IComm_Stats) == 0xc, "");
#endif
