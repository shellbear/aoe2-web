// rankedgamestatus.cpp: whether a game counts for the ladder
// (rankedgamestatus.h). Partly reconstructed: the status, its reasons'
// order, and its text on the setup screen.
//
// Original path: not known (provisional). The functions lie from
// about 0x5df090 to 0x5dfa80, among the data sets' files. Not reconstructed:
// 0x5df090 to 0x5df310 (other users of the status, among them 0x5df310,
// which logs its name), with the class in front of them (0x5de820 on):
// only the Steam stats call them, out of scope (decomp/scope.tsv).

#include "game/settings/rankedgamestatus.h"

#include <stddef.h>

#include "Decomp/Placeholders.h"
#include "engine/core/refcounted.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/uicolor.h"
#include "game/basegame.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/settings/gamemode.h"
#include "game/settings/gameoptions.h"

// The colour of a game that is not ranked yet (0xaad95c, in .data: the
// value 0x800000, dark red, opaque, checked by datascan2.py; not 0x8000,
// green), and that of the others (0xaf26e0, in .bss: never
// written, so the empty colour).
ui::Color g_notRankedYetColor(0x800000, false);
ui::Color g_rankedStatusDefaultColor;

// 0x5df3d0
// Exact at the last commit; 0.80 since this file defines the three rules
// (0x5df5d0, 0x5df880, 0x5dfa00), even as stubs: the compiler then lays out
// this function's frame otherwise (the status and the colours in other
// slots). The instructions, calls and texts are the same; why the other
// functions' bodies move the slots is not understood.
void showRankedGameStatus(GameOptions *options, TextPanel *text)
{
    RankedGameStatus status(options);
    int id;
    switch (status.getStatus()) {
    case RankedGameStatus::UNRANKED_GAME:
        id = 13200;
        break;
    case RankedGameStatus::RANKED_RANDOM_MAP:
        id = 13201;
        break;
    case RankedGameStatus::RANKED_DEATH_MATCH:
        id = 13202;
        break;
    case RankedGameStatus::UNRANKED_VIA_TEAMS:
        id = 13203;
        break;
    case RankedGameStatus::UNRANKED_VIA_AI:
        id = 13204;
        break;
    case RankedGameStatus::UNRANKED_VIA_GAME_TYPE:
        id = 13205;
        break;
    case RankedGameStatus::UNRANKED_VIA_CHEATS:
        id = 13206;
        break;
    case RankedGameStatus::UNRANKED_VIA_TEAMS_UNLOCKED:
        id = 13207;
        break;
    case RankedGameStatus::UNRANKED_VIA_COOP:
        id = 13208;
        break;
    case RankedGameStatus::UNRANKED_VIA_RESTORED_GAME:
        id = 13209;
        break;
    case RankedGameStatus::UNRANKED_VIA_WONDER_RACE_TEAMS:
        id = 13210;
        break;
    case RankedGameStatus::UNRANKED_VIA_MODDED_DATASET:
        id = 13211;
        break;
    default:
        id = 1205;
    }
    if (status.isNotRankedYet())
        text->set_colors(ui::Color(g_notRankedYetColor), ui::Color(g_notRankedYetColor));
    else
        text->set_colors(ui::Color(g_rankedStatusDefaultColor), ui::Color(g_rankedStatusDefaultColor));
    text->set_text(id);
}

// 0x5df550
RankedGameStatus::RankedGameStatus(GameOptions *options)
{
    m_options = options;
    update();
}

// 0x5df5d0
// Each human (humanity 2) in a place of the scenario (not the invalid one,
// below 8) marks it; a place marked twice is shared. Same 0.89, layout only
// (two attempts): the executable keeps the mark's address in a register of
// its own (one more saved register); the tests and stores match.
bool RankedGameStatus::hasSharedPlace()
{
    int taken[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    for (GameOptionsPlayer &player : m_options.pointer->mPlayerInfo) {
        if (player.mHumanity == 2) {
            unsigned int place = player.mScenarioPlayerIndex.m_value;
            if (place != g_nullScenarioPlayerIndex.m_value && place < 8) {
                int &mark = taken[place];
                if (mark != 0)
                    return true;
                mark++;
            }
        }
    }
    return false;
}

// A mode by its number as a counted copy: getGameMode (0x60cfd0), which
// the executable expands here.
static __forceinline ref_ptr<const GameMode> gameModeOf(int mode)
{
    return g_gameModes[mode];
}

// 0x5df660
// 0.997 with the mode through gameModeOf, whose returned
// temporary gives the executable's flag.
void RankedGameStatus::update()
{
    m_status = UNRANKED_GAME;
    m_ranked = m_options.pointer->mIsRanked;
    if (!m_ranked)
        return;
    int mode = m_options.pointer->mGameMode;
    if (g_commHandler->m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.Length() != 0) {
        m_status = UNRANKED_VIA_RESTORED_GAME;
        return;
    }
    if (m_options.pointer->getNumComputerPlayers() != 0) {
        m_status = UNRANKED_VIA_AI;
        return;
    }
    if (mode != 7) {
        if (!hasTwoBalancedTeams()) {
            m_status = UNRANKED_VIA_TEAMS;
            return;
        }
    } else if (!hasTwoPlayers()) {
        m_status = UNRANKED_VIA_WONDER_RACE_TEAMS;
        return;
    }
    if (m_options.pointer->mCheatsEnabled) {
        m_status = UNRANKED_VIA_CHEATS;
        return;
    }
    if (mode != 7 && !m_options.pointer->mTeamsLocked) {
        m_status = UNRANKED_VIA_TEAMS_UNLOCKED;
        return;
    }
    if (hasSharedPlace()) {
        m_status = UNRANKED_VIA_COOP;
        return;
    }
    if (g_modManager->getDataMod() != NULL) {
        m_status = UNRANKED_VIA_MODDED_DATASET;
        return;
    }
    switch (gameModeOf(m_options.pointer->mGameMode).pointer->m_ranked) {
    case 0:
        m_status = UNRANKED_VIA_GAME_TYPE;
        break;
    case 1:
        m_status = RANKED_RANDOM_MAP;
        break;
    case 2:
        m_status = RANKED_DEATH_MATCH;
        break;
    }
}

// 0x5df880
// The players that play (humanity 2, 3 or 4) counted by team (1 none, 2 to 5
// a team, 6 a random one); then two sides are made: each team in turn, each
// random player first filling a side and then evening the two, each player
// without a team a side of one. The game is balanced when there are exactly
// two sides, of the same size. Same 0.80, layout only: the executable zeroes
// the counts one by one, keeps three of them in registers through the loop
// and lays out the frame otherwise; the tests, the counting and the making
// of the sides match. The counts cleared by a loop (0.796) or by
// std::array::fill (0.772) do not give the executable's stores.
bool RankedGameStatus::hasTwoBalancedTeams()
{
    int counts[6] = {0, 0, 0, 0, 0, 0};
    for (GameOptionsPlayer &player : m_options.pointer->mPlayerInfo) {
        int team = player.getTeam();
        for (int humanity : {2, 3, 4}) {
            if (player.mHumanity == humanity) {
                if (team != 0)
                    counts[team - 1]++;
                break;
            }
        }
    }
    int sides[2] = {0, 0};
    unsigned int count = 0;
    for (int team = 2; team <= 5; team++) {
        if (counts[team - 1] != 0) {
            if (count < 2)
                sides[count] = counts[team - 1];
            count++;
        }
    }
    int random = counts[5];
    if (random != 0) {
        while ((int)count < 2 && random > 0) {
            sides[count] = 1;
            random--;
            count++;
        }
        if (count == 2) {
            while (random > 0) {
                random--;
                if (sides[1] < sides[0])
                    sides[1]++;
                else
                    sides[0]++;
            }
        }
    }
    for (int alone = counts[0]; alone != 0; alone--) {
        if ((int)count < 2)
            sides[count] = 1;
        count++;
    }
    return count == 2 && sides[0] == sides[1] && sides[0] > 0;
}

// 0x5dfa00
// The players that play (humanity 2, 3 or 4: GameOptions'
// getNumPlayingPlayers, expanded) are exactly two. No stack cookie in the
// executable (safebuffers, as at 0x60e450).
__declspec(safebuffers) bool RankedGameStatus::hasTwoPlayers()
{
    int players = 0;
    for (GameOptionsPlayer &player : m_options.pointer->mPlayerInfo) {
        bool playing = false;
        for (int humanity : {2, 3, 4}) {
            if (player.mHumanity == humanity) {
                playing = true;
                break;
            }
        }
        if (playing)
            players++;
    }
    return players == 2;
}

// 0x477430 (the linker folded it with Panel::get_render_area)
RankedGameStatus::Status RankedGameStatus::getStatus()
{
    return m_status;
}

// 0x5dfa80
bool RankedGameStatus::isNotRankedYet()
{
    return m_status != UNRANKED_VIA_RESTORED_GAME && m_status >= UNRANKED_VIA_TEAMS;
}
