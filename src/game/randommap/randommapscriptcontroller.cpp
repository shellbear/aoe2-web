// randommapscriptcontroller.cpp: see randommapscriptcontroller.h.
//
// The file runs from 0x602a60 (the constructor) to about 0x603b00. Not
// reconstructed yet: the rest of the file (0x6038d0...).

#include "game/randommap/randommapscriptcontroller.h"

#include <algorithm>
#include <numeric>

#include "game/baseworld.h"
#include "game/basegame.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/world/worldplayer.h"
#include "mapsize.h"
#include "keptoutofline.h"

// 0x602a60
TRIBE_RMM_Script_Controller::TRIBE_RMM_Script_Controller(const FilePath &scriptFile)
    : RGE_RMM_Script_Controller(scriptFile)
{
}

// 0x602ac0 (deleting)
// The scalar deleting destructor of the compiler's destructor (implicit).
KEPT_OUT_OF_LINE_CALLED(TRIBE_RMM_Script_Controller::~TRIBE_RMM_Script_Controller);

// 0x602b20
// 0.954 (0.934 otherwise) with each team cleared by a loop over its
// words (lever er: the executable clears the 72 bytes with xmm stores).
// 0.934 (0.867 otherwise) with the player as a one-element
// array (lever ag, arr3 --wide).
// 0.87: the calls, the draw, the tests and the stores follow the
// executable's in order; the executable counts a player of the team in each
// of the three ways out of the search for its land, and keeps other values
// in the frame.
// The teams together (the script's grouped_by_team): the players taken in
// `order`; each one not placed yet brings its team (the players of `order`
// it is allied with, itself included), whose lands are laid side by side
// along the ring (each its base's width, 5 tiles apart) around a place that
// moves a team's share of the ring each time, from a place drawn at random.
// `players` is not used.
void TRIBE_RMM_Script_Controller::placeTeamsTogether(int *where, int *order, int ring, int players, int teamCount)
{
    // A team's players, their lands and the length they take.
    struct Team {
        int players[8];
        int count;
        int lands[8];
        int length;
    };

    bool done[9] = {};
    int teamStep = ring / teamCount;
    int along = debug_rand(__FILE__, __LINE__) * ring / 0x7fff; // :381
    for (unsigned int i = 0; i < 8; i++) {
        int player[1] = {order[i]};
        if ((unsigned int)player[0] < m_world->m_players.size() && !done[player[0]]) {
            Team team;
            for (unsigned int w = 0; w < sizeof team / 4; w++)
                ((int *)&team)[w] = 0;
            for (unsigned int j = 0; j < 8; j++) {
                int other = order[j];
                if ((unsigned int)other < m_world->m_players.size()
                    && (m_world->m_players[other]->isAlly(WorldPlayerIndexIncludingGaia(player[0])) || player[0] == other)) {
                    team.players[team.count] = other;
                    for (int land = 0; land < m_landInfo.land_count; land++) {
                        if (other == m_objectInfo.lands[land].player_id) {
                            team.lands[team.count] = land;
                            team.length += m_landInfo.land[land].base_size * 2 + 5;
                            break;
                        }
                    }
                    team.count++;
                }
            }
            if (team.count > 0)
                team.length -= 5;
            int place = along - team.length / 2;
            for (int k = 0; k < team.count; k++) {
                int base = m_landInfo.land[team.lands[k]].base_size;
                if (k > 0)
                    place = (base + place + 5) % ring;
                where[team.lands[k]] = place;
                place = (base + place) % ring;
                done[team.players[k]] = true;
            }
            along = (along + teamStep) % ring;
        }
    }
}

// 0x602d50
// 0.914 (0.881 otherwise) with the step and the player as
// one-element arrays (lever ag, arr3 --wide).
// 0.88: the calls, the draws, the tests and the stores follow the
// executable's in order; the rest is the frame (the executable keeps the
// land's flag's address and the player in it) and the registers.
// The players one after the other in `order`, each followed by its allies
// (in `order` too): each land a step of the ring's length shared among the
// players after the one before, from a place drawn at random, moved by up to
// half of a share of a step either way.
void TRIBE_RMM_Script_Controller::placePlayersInOrder(int *where, int *order, int ring, int players)
{
    int step[1] = {ring / players};
    int jitter = step[0] / players;
    bool placed[99];
    for (int i = 0; i < m_landInfo.land_count; i++)
        placed[i] = false;
    int along = debug_rand(__FILE__, __LINE__) * ring / 0x7fff; // :333
    for (unsigned int i = 0; i < 8; i++) {
        int player[1] = {order[i]};
        for (int j = 0; j < 8; j++) {
            if ((unsigned int)order[j] < m_world->m_players.size()
                && (m_world->m_players[order[j]]->isAlly(WorldPlayerIndexIncludingGaia(player[0])) || player[0] == order[j])) {
                for (int land = 0; land < m_landInfo.land_count; land++) {
                    if (!placed[land] && m_objectInfo.lands[land].player_id != 0
                        && order[j] == m_objectInfo.lands[land].player_id) {
                        placed[land] = true;
                        where[land] = debug_rand(__FILE__, __LINE__) * jitter / 0x7fff - jitter / 2 + along; // :353
                        if (where[land] < 0)
                            where[land] += ring;
                        if (where[land] > ring)
                            where[land] -= ring;
                        along += step[0];
                        if (along >= ring)
                            along -= ring;
                    }
                }
            }
        }
    }
}

// 0x602f30
// 0.818 (0.814 otherwise) with the players' floor as a ternary.
// 0.814 (the bounds written as std::min/std::max, as
// in the base's, 0x5fba60, lever o): the calls, the draws, the tests and
// the stores follow the executable's in order. The executable makes the
// pathing system's flag (setne) before the game options are let go, as
// though the option were not a bool. 0.822 with the flag
// made in the option's own statement (an assignment inside the test), as
// the executable does; the rest is frame slots.
// Random places (the game's option): the base's, the pathing system told so.
// No lands: the world places the players (placeTeams). Else the base's ring,
// the players taken in an order shuffled with the C library's rand (not the
// game's random numbers: a quirk kept), placed by team (grouped_by_team) or
// in that order.
// 0.830 with the players' count declared before left
// and top (declup4; constant-initialised, none used in between).
bool TRIBE_RMM_Script_Controller::doPlayerPositioning(int *teams, int teamCount)
{
    char randomPositions;
    bool random = (randomPositions = g_game->getGameOptions().pointer->mRandomizePositions) != 0;
    g_randomMapInfo.m_randomizePositions = random;
    if (randomPositions != 0)
        return RGE_RMM_Script_Controller::doPlayerPositioning(teams, teamCount);
    if (m_landInfo.land_count == 0) {
        m_world->placeTeams(teams, teamCount);
        return true;
    }
    int width = m_width;
    int height = m_height;
    int players = 0;
    int left = 0;
    int top = 0;
    for (int i = 0; i < m_landInfo.land_count; i++) {
        if ((unsigned int)m_objectInfo.lands[i].player_id > 0) {
            players++;
            int base = m_landInfo.land[i].base_size;
            int roomX = m_landInfo.land[i].wall_avoidance_line[2] - m_landInfo.land[i].wall_avoidance_line[0]
                        - base * 2;
            width = (std::min)(roomX, width);
            int roomY = m_landInfo.land[i].wall_avoidance_line[3] - m_landInfo.land[i].wall_avoidance_line[1]
                        - base * 2;
            height = (std::min)(roomY, height);
            int fromX = m_landInfo.land[i].wall_avoidance_line[0] + base;
            left = (std::max)(fromX, +left);
            int fromY = m_landInfo.land[i].wall_avoidance_line[1] + base;
            if (fromY > top)
                top = fromY;
        }
    }
    players = players < 1 ? 1 : players;
    int order[8] = {-1, -1, -1, -1, -1, -1, -1, -1};
    int where[99];
    int sideX = width * 6 / 10;
    int sideY = height * 6 / 10;
    int margin = width * 2 / 10;
    int halfRing = sideY + sideX;
    int ring = halfRing * 2;
    int threeSides = halfRing + sideX;
    std::iota(order, order + 8, 1);
    std::random_shuffle(order, order + 8);
    if (g_randomMapInfo.m_teamTogether)
        placeTeamsTogether(where, order, ring, players, teamCount);
    else
        placePlayersInOrder(where, order, ring, players);

    g_randomMapInfo.m_highestStartPlayer = 0;
    for (int i = 0; i < m_landInfo.land_count; i++) {
        if ((unsigned int)m_objectInfo.lands[i].player_id > 0) {
            int place = where[i];
            if (place < sideX) {
                m_landInfo.land[i].x = left + margin + place;
                int spread = margin / 2;
                m_landInfo.land[i].y = top + spread;
                m_landInfo.land[i].y += debug_rand(__FILE__, __LINE__) * margin / 0x7fff - spread; // :169
            } else if (place < sideY + sideX) {
                int spread = margin / 2;
                m_landInfo.land[i].x = spread + margin + sideX + left;
                m_landInfo.land[i].y = margin - sideX + top + place;
                m_landInfo.land[i].x += debug_rand(__FILE__, __LINE__) * margin / 0x7fff - spread; // :176
            } else if (place < threeSides) {
                m_landInfo.land[i].x = halfRing - place + margin + sideX + left;
                int spread = margin / 2;
                m_landInfo.land[i].y = margin + sideY + spread + top;
                m_landInfo.land[i].y += debug_rand(__FILE__, __LINE__) * margin / 0x7fff - spread; // :183
            } else {
                int spread = margin / 2;
                m_landInfo.land[i].x = left + spread;
                m_landInfo.land[i].y = threeSides - place + margin + sideY + top;
                m_landInfo.land[i].x += debug_rand(__FILE__, __LINE__) * margin / 0x7fff - spread; // :190
            }
            g_randomMapInfo.setPlayerStart(m_objectInfo.lands[i].player_id, m_landInfo.land[i].x, m_landInfo.land[i].y);
        }
    }
    return true;
}

// 0x603500
bool TRIBE_RMM_Script_Controller::readTerrainGeneration(RMM_Script_Name *command)
{
    bool result = RGE_RMM_Script_Controller::readTerrainGeneration(command);
    if (m_inBraces == 0 && command->m_id == 43 && m_terrainInfo.terrain[m_currentTerrain].terrain_type == 1)
        m_terrainInfo.terrain[m_currentTerrain].flat_only = 1;
    return result;
}

// 0x603550
// The base's commands, then the names a script tests the game's options by:
// its map size's; one when the players' places are not random (8706); one
// for the game mode 10 (8714); one for the mode 1 (8712) or 2 (8707), else
// one for the resources (8710, 8709, 8708 for 1, 2, 3, else 8711).
void TRIBE_RMM_Script_Controller::addCommands()
{
    RGE_RMM_Script_Controller::addCommands();
    int size = getMapSizeText(g_game->getGameOptions().pointer->mMapSize);
    defineName(g_game->getStringText(size), 1, 0, 0, 0, 0, 0);
    if (!g_game->getGameOptions().pointer->mRandomizePositions)
        defineName(g_game->getStringText(0x2202), 1, 0, 0, 0, 0, 0);
    if (g_game->getGameOptions().pointer->mGameMode == 10)
        defineName(g_game->getStringText(0x220a), 1, 0, 0, 0, 0, 0);
    if (g_game->getGameOptions().pointer->mGameMode == 1) {
        defineName(g_game->getStringText(0x2208), 1, 0, 0, 0, 0, 0);
    } else if (g_game->getGameOptions().pointer->mGameMode == 2) {
        defineName(g_game->getStringText(0x2203), 1, 0, 0, 0, 0, 0);
    } else {
        switch (g_game->getGameOptions().pointer->mResourceLevel) {
        case 1:
            defineName(g_game->getStringText(0x2206), 1, 0, 0, 0, 0, 0);
            break;
        case 2:
            defineName(g_game->getStringText(0x2205), 1, 0, 0, 0, 0, 0);
            break;
        case 3:
            defineName(g_game->getStringText(0x2204), 1, 0, 0, 0, 0, 0);
            break;
        default:
            defineName(g_game->getStringText(0x2207), 1, 0, 0, 0, 0, 0);
            break;
        }
    }
}
