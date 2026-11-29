// playermapinfo.cpp: see playermapinfo.h. Complete: the three constructors and
// the game's and the editor's three slots (the deleting destructors are the compiler's).

#include "playermapinfo.h"

#include <stddef.h>

#include "game/baseworld.h"
#include "game/world/worldplayer.h"

// 0x762d60
PlayerMapInfo::PlayerMapInfo(BaseWorld *world) : m_world(world)
{
}

// 0x762dc0
PlayerMapInfoGame::PlayerMapInfoGame(BaseWorld *world) : PlayerMapInfo(world)
{
}

// 0x762e20
PlayerMapInfoScenarioEditor::PlayerMapInfoScenarioEditor(BaseWorld *world, int playerCount)
    : PlayerMapInfo(world), m_playerCount(playerCount)
{
}

// 0x762e80
WorldPlayerIndexIncludingGaia PlayerMapInfoGame::getLastPlayer()
{
    return WorldPlayerIndexIncludingGaia(m_world->m_players.size() - 1);
}

// 0x762ea0
WorldPlayerIndexIncludingGaia PlayerMapInfoScenarioEditor::getLastPlayer()
{
    return WorldPlayerIndexIncludingGaia(m_playerCount - 1);
}

// 0x762eb0
WorldPlayerIndexIncludingGaia PlayerMapInfoGame::getPlayerCount()
{
    return WorldPlayerIndexIncludingGaia(m_world->m_players.size());
}

// 0x762ed0
WorldPlayerIndexIncludingGaia PlayerMapInfoScenarioEditor::getPlayerCount()
{
    return WorldPlayerIndexIncludingGaia(m_playerCount);
}

// 0x762ee0
bool PlayerMapInfo::areAllies(WorldPlayerIndexIncludingGaia player, WorldPlayerIndexIncludingGaia other)
{
    WorldPlayer *self = m_world->m_players[player.m_value].get();
    return self->isAllyOf(m_world->m_players[other.m_value].get());
}

// 0x762f10
bool PlayerMapInfoGame::isPlaying(WorldPlayerIndexIncludingGaia player)
{
    return m_world->m_players[player.m_value]->isPlaying();
}

// 0x762f30
bool PlayerMapInfoScenarioEditor::isPlaying(WorldPlayerIndexIncludingGaia player)
{
    return player.m_value != 0;
}
