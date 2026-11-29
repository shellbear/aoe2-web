// worldplayerkinds.cpp: what kinds of player the world's game has (the
// world's +0xac, WorldPlayerKinds in game/baseworld.h; the class is not known).
//
// Original path: not known; worldplayerkinds.cpp is provisional, after what
// the code does. It lies from 0x7d4760 to 0x7d4920, between mapsize.cpp's
// and scrollspeedscale.cpp's. Its first function (0x7d4760) is the
// constructor of the 0x10-byte object GameScreen makes (WatchingViewOptions, in
// game/ui/gamescreen.h).

#include "game/baseworld.h"

#include <stddef.h>

#include <memory>
#include <vector>

#include "game/world/worldplayer.h"
#include "game/ui/gamescreen.h"

// 0x7d4760
WatchingViewOptions::WatchingViewOptions(int value)
{
    m_visibilityMode = value;
    m_fogState = value != 3;
    m_demoLoopState = 0;
}

// 0x7d4780
WorldPlayerKinds::WorldPlayerKinds(std::vector<std::shared_ptr<WorldPlayer>> *players)
{
    m_players = players;
    unk_0x4 = -1;
    m_allComputers = 0;
    m_counted = 0;
    m_computerCount = 0;
}

// 0x7d4890
void WorldPlayerKinds::countPlayers()
{
    m_allComputers = 1;
    m_computerCount = 0;
    for (unsigned int i = 0; i < m_players->size(); i++) {
        int type = m_players->at(i)->m_type;
        m_allComputers = m_allComputers != 0 && (type == 3 || type == 0);
        if (type == 3)
            m_computerCount++;
    }
    m_counted = 1;
}

// 0x452310 (folded with other classes' identical destructors)
WorldPlayerKinds::~WorldPlayerKinds()
{
    m_players = NULL;
}

// 0x7d47b0
void WorldPlayerKinds::getPlayers(WorldPlayer ***players, int *count)
{
    *players = new WorldPlayer *[m_players->size()];
    *count = 0;
    unsigned int i = 0;
    for (; i < m_players->size(); i++) {
        if ((*m_players).at(i)->isPlaying() || i == 0) {
            (*players)[*count] = (*m_players).at(i).get();
            (*count)++;
        }
    }
    for (unsigned int rest = *count; rest < m_players->size(); rest++)
        (*players)[rest] = NULL;
}
