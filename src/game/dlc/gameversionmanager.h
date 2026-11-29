// gameversionmanager.h: the game's versions and what each sells: the two
// data sets (the game's data of The Conquerors and of the expansions), the
// seven packages (The Age of Kings, The Conquerors and the expansions, with
// their icons, music and the Steam applications that unlock them) and the
// campaigns of each. The engine creates it as its fourteenth subsystem;
// Engine::createContent fills it (setup) once the file system is ready.
//
// Original path: not known; game/dlc/gameversionmanager.h is provisional.
// The class name is from RTTI (Singleton<GameVersionManager>); create and
// destroy are the engine's names for a subsystem's start and stop
// (engine/core/singleton.h). The compiler emits a file's functions in the
// order of their decorated names: the three members it emits before the
// standard library's members (`?_Check_size`, `?_Tidy`) have names that
// start with a capital letter, the three after them a small one. Every other
// name is ours.

#pragma once

#include <stddef.h>

#include <array>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/dlc/dlcpackage.h"
#include "game/dlc/gamedataset.h"

// The versions of the game, by the number the multiplayer code compares
// (CommPacketPreGameClientState's MultiPlayerGameVersion): "2.3" (25) to
// "5.8" (65), this build. The names of the values are ours, after the texts
// gameversionmanager.cpp gives them.
enum GameVersion : unsigned char {
    GAME_VERSION_2_3 = 25,
    GAME_VERSION_2_4 = 26,
    GAME_VERSION_2_5 = 27,
    GAME_VERSION_2_4A = 28,
    GAME_VERSION_2_6 = 29,
    GAME_VERSION_2_6F = 30,
    GAME_VERSION_2_7 = 31,
    GAME_VERSION_2_8 = 32,
    GAME_VERSION_2_9 = 33,
    GAME_VERSION_3_0 = 34,
    GAME_VERSION_3_1 = 35,
    GAME_VERSION_3_2 = 36,
    GAME_VERSION_3_3 = 37,
    GAME_VERSION_3_4 = 38,
    GAME_VERSION_3_5 = 39,
    GAME_VERSION_3_6 = 40,
    GAME_VERSION_3_6A = 41,
    GAME_VERSION_3_7 = 42,
    GAME_VERSION_3_8 = 43,
    GAME_VERSION_3_9 = 44,
    GAME_VERSION_4_0 = 45,
    GAME_VERSION_4_1 = 46,
    GAME_VERSION_4_2 = 47,
    GAME_VERSION_4_3 = 48,
    GAME_VERSION_4_3A = 49,
    GAME_VERSION_4_4 = 50,
    GAME_VERSION_4_5 = 51,
    GAME_VERSION_4_6 = 52,
    GAME_VERSION_4_7 = 53,
    GAME_VERSION_4_8 = 54,
    GAME_VERSION_4_9 = 55,
    GAME_VERSION_5_0 = 56,
    GAME_VERSION_5_1 = 57,
    GAME_VERSION_5_1A = 58,
    GAME_VERSION_5_2 = 59,
    GAME_VERSION_5_3 = 60,
    GAME_VERSION_5_4 = 61,
    GAME_VERSION_5_5 = 62,
    GAME_VERSION_5_6 = 63,
    GAME_VERSION_5_7 = 64,
    GAME_VERSION_5_8 = 65,
};

class DlcCampaign;

class GameVersionManager;
// The one manager (0xaf2690).
extern GameVersionManager *g_gameVersionManager;

class GameVersionManager {
public:
    // 0x5d7dd0
    GameVersionManager();
    ~GameVersionManager() {}

    // The engine's start and stop of the subsystem (inlined into
    // Singleton<GameVersionManager>, 0x81b1e0 and 0x81d8f0).
    static Result create()
    {
        g_gameVersionManager = new GameVersionManager();
        return Result("", 0);
    }
    static Result destroy()
    {
        GameVersionManager *manager = g_gameVersionManager;
        g_gameVersionManager = NULL;
        delete manager;
        return Result("", 0);
    }

    // 0x5d8290: the data set of the expansions when it can be played, that
    // of The Conquerors otherwise.
    GameDataSet *GetCurrentDataSet();
    // 0x5d82b0: the data set registered as number 0 (The Conquerors').
    GameDataSet *GetDefaultDataSet();
    // 0x5d82f0: gives each data set the enabled mods that replace its data
    // file.
    void RefreshModDataSets();
    // 0x5d8a20: the version of this build.
    GameVersion getVersion();
    // The version as the main menu shows it (0x47f940: the linker kept one
    // copy of the getters of a member at +0x24, in engine/ui's labels' file).
    const String &getVersionText();
    // 0x5d8a30: the achievement for finishing a campaign.
    void setAchievement(ref_ptr<DlcCampaign> campaign, const char *achievement);
    // 0x5d8ac0: makes the data sets, the packages and their campaigns.
    Result setup();

    // std::arrays, not arrays: the binary keeps two unwind states for
    // each (constructor 0x5d7dd0, Singleton<GameVersionManager>::destroy).
    std::array<ref_ptr<DlcPackage>, 7> m_packages;      // +0x0
    std::array<ref_ptr<GameDataSet>, 2> m_dataSets;     // +0x1c, The Conquerors', the expansions'
    String m_versionText;                               // +0x24, as the main menu shows it
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(GameVersionManager, m_packages) == 0x0, "");
static_assert(offsetof(GameVersionManager, m_dataSets) == 0x1c, "");
static_assert(offsetof(GameVersionManager, m_versionText) == 0x24, "");
static_assert(sizeof(GameVersionManager) == 0x30, "");
#endif
