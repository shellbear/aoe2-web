// randommapscriptcontrollerbase.cpp: see randommapscriptcontrollerbase.h.
//
// The file runs from 0x5f8f10 (the constructor) to 0x5ffe50, where the
// shallows' generator (rmm_shal.cpp) starts. Written: the making of the map
// from its script (generate), the reading of the script's files and its
// words (openScript, readToken), what a command reads and does
// (processCommand and its readers), what each section's commands set
// (slots 6 to 12), a player's land (slot 14), the tree of words and the
// commands' table (slot 5), the settings' reset (slot 13), what the script
// set made ready for the modules (0x5f9500) and the players' places (slot
// 4) and the dump of the settings to the sync log (slot 3). 0x5f8af0 and
// 0x5f9120 to 0x5f9240 are the standard library's vector (m_openedScripts'
// push_back), not written here.

// The script's words are copied with strcpy and strcat, as the original
// does (no checked copies).
#define _CRT_SECURE_NO_WARNINGS

#include "game/randommap/randommapscriptcontrollerbase.h"

#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <string>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/filesystem/pathutils.h"
#include "engine/filesystem.h"
#include "game/basegame.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "game/baseworld.h"
#include "game/dlc/gamedataset.h"
#include "game/filetypes/randommap/randommapfile.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/settings/mapinfo.h"
#include "map.h"
#include "playermapinfo.h"
#include "ucs2utf8.h"

// 0x5f8ad0
// The text copies' instance for the names' 100 bytes (ucs2utf8.h), the
// first function of the file's span: addName and defineName call it, as do
// the players' offers (game/world/worldplayer.cpp, 0x748da0).
template
void CopyText<100>(char (&buffer)[100], const char *text);

// 0x5f8f10
RGE_RMM_Script_Controller::RGE_RMM_Script_Controller(const FilePath &scriptFile)
    : RGE_Random_Map_Module(NULL, NULL, false), m_scriptFile(scriptFile), m_players()
{
    m_elevation = NULL;
    m_shallows = NULL;
    m_terrain = NULL;
    m_objects = NULL;
    m_cliffs = NULL;
    m_lands = NULL;
    m_useElevation = false;
    m_useShallows = false;
    m_useTerrain = false;
    m_useObjects = false;
    m_useCliffs = false;
    m_useLands = false;
    m_names = NULL;
    m_pendingToken = NULL;
    m_commentDepth = 0;
    m_section = -1;
    m_inBraces = 0;
    m_ifDepth = 0;
    m_ifStates[0] = 2;
    m_randomDepth = 0;
}

// 0x5f9040, 0x5f90f0 (deleting)
RGE_RMM_Script_Controller::~RGE_RMM_Script_Controller()
{
    if (m_names != NULL)
        freeNames(&m_names);
}

// 0x5f92f0
void RGE_RMM_Script_Controller::addCommand(int textId, int id, unsigned char kind0, unsigned char kind1,
                                           unsigned char kind2, unsigned char kind3)
{
    addName(g_game->getStringText(textId), 0, id, kind0, kind1, kind2, kind3);
}

// 0x5f9330
// 0.906 with the walk written as a while loop, which this
// build does not rotate: the stores and the walk follow the executable's;
// it lays its stores out in another order. The name is copied by the
// game's CopyText<100> (0x5f8ad0, claimed above).
// The text is not checked against an empty one; a word whose text is
// already there is put in front of it.
void RGE_RMM_Script_Controller::addName(const char *name, unsigned char kind, int id, unsigned char kind0,
                                        unsigned char kind1, unsigned char kind2, unsigned char kind3)
{
    if (name == NULL)
        return;
    RMM_Script_Name *node = static_cast<RMM_Script_Name *>(calloc(1, sizeof(RMM_Script_Name)));
    CopyText(node->m_name, name);
    node->m_kind = kind;
    node->m_id = id;
    node->m_argumentKinds[1] = kind1;
    node->m_argumentKinds[2] = kind2;
    node->m_argumentKinds[3] = kind3;
    RMM_Script_Name **link = &m_names;
    node->m_argumentKinds[0] = kind0;
    RMM_Script_Name *other = *link;
    while (other != NULL) {
        if (compareNames(other->m_name, name) > 0) {
            node->m_right = other;
            break;
        }
        link = &other->m_right;
        if (other->m_right == NULL) {
            other->m_right = node;
            return;
        }
        other = other->m_right;
    }
    *link = node;
}

// 0x5f93d0
void RGE_RMM_Script_Controller::clearArguments()
{
    for (int i = 0; i < 4; i++) {
        m_numbers[i] = 0;
        m_texts[i][0] = '\0';
        m_constants[i] = NULL;
    }
}

// 0x5f9440
void RGE_RMM_Script_Controller::freeNames(RMM_Script_Name **tree)
{
    if ((*tree)->m_left != NULL)
        freeNames(&(*tree)->m_left);
    if ((*tree)->m_right != NULL)
        freeNames(&(*tree)->m_right);
    free(*tree);
    *tree = NULL;
}

// 0x5f9490
// 0.91: the walk and its tests follow the executable's; the returns are laid
// out in another order.
int RGE_RMM_Script_Controller::compareNames(const char *name, const char *text)
{
    int i = 0;
    if (name != NULL && text != NULL) {
        if (*name != '\0') {
            const char *p = name;
            do {
                char c = p[text - name];
                if (c == '\0')
                    break;
                if (*p != c) {
                    if (c < *p)
                        return 1;
                    return -1;
                }
                p++;
                i++;
            } while (*p != '\0');
        }
        if (name[i] != '\0')
            return 1;
        if (text[i] != '\0')
            return -1;
    }
    return 0;
}

// 0x5f9500
// 0.959 with the unplaced lands' loop taking the land
// count once (lever eg on an index loop: the executable keeps it across the
// draws' calls, so the original read it once; the loop never changes it).
// Dy's ternary is written in the flipped sense (ifflip).
// The calls, the draws, the tests and the stores follow the
// executable's in order; the rest is the frame's slots and the order of the
// loads (the distances' differences, the land loop's pointers).
// The players' teams first: a player that does not play has none (0), one
// shares the team of the first player before it that is its ally, the others
// make new teams (1 and on). Then the players' places (slot 4), the lands
// left without a place drawn at random, the lands handed to the other
// modules, the terrains' and the elevations' sizes scaled, and the places
// each connection joins. The players' starts are tested as unsigned numbers
// where the executable does (a player of the objects' lands is one of the
// world's indices).
void RGE_RMM_Script_Controller::prepareModules()
{
    int teams[9] = {};
    int teamCount = 0;
    for (unsigned int player = 1; player < m_players.pointer->getPlayerCount().m_value; player++) {
        int team;
        if (!m_players.pointer->isPlaying(WorldPlayerIndexIncludingGaia(player))) {
            team = 0;
        } else {
            bool found = false;
            for (unsigned int other = 1; other < player; other++) {
                if (m_players.pointer->areAllies(WorldPlayerIndexIncludingGaia(player),
                                                 WorldPlayerIndexIncludingGaia(other))) {
                    team = teams[other];
                    found = true;
                    break;
                }
            }
            if (!found)
                team = ++teamCount;
        }
        teams[player] = team;
    }
    doPlayerPositioning(teams, teamCount);

    // A land the script gave no place: a place drawn inside its wall
    // avoidance line, not in a corner third of it, far enough from the
    // other lands (its min_placement_distance, else both lands' base sizes
    // and the larger of their areas); the middle of the map when 990 draws
    // fail. A draw in a corner does not count.
    for (int i = 0, iCount = m_landInfo.land_count; i < iCount; i++) {
        if (m_landInfo.land[i].x >= 0 && m_landInfo.land[i].y >= 0)
            continue;
        int rangeX = m_landInfo.land[i].wall_avoidance_line[2] - m_landInfo.land[i].wall_avoidance_line[0]
                     - m_landInfo.land[i].base_size * 2;
        int rangeY = m_landInfo.land[i].wall_avoidance_line[3] - m_landInfo.land[i].wall_avoidance_line[1]
                     - m_landInfo.land[i].base_size * 2;
        int tries = 990;
        int lowX = rangeX / 3;
        int highX = rangeX - lowX;
        int lowY = rangeY / 3;
        int highY = rangeY - lowY;
        while (tries > 0) {
            m_landInfo.land[i].x = debug_rand(__FILE__, __LINE__) * rangeX / 0x7fff; // :457
            m_landInfo.land[i].y = debug_rand(__FILE__, __LINE__) * rangeY / 0x7fff; // :458
            if ((m_landInfo.land[i].x < lowX || m_landInfo.land[i].x > highX)
                && (m_landInfo.land[i].y < lowY || m_landInfo.land[i].y > highY))
                continue;
            m_landInfo.land[i].x = m_landInfo.land[i].x + m_landInfo.land[i].base_size
                                   + m_landInfo.land[i].wall_avoidance_line[0];
            m_landInfo.land[i].y = m_landInfo.land[i].wall_avoidance_line[1] + m_landInfo.land[i].base_size
                                   + m_landInfo.land[i].y;
            int other = 0;
            for (; other < m_landInfo.land_count; other++) {
                if (other != i && m_landInfo.land[other].x > -1 && m_landInfo.land[i].y > -1) {
                    int dx = m_landInfo.land[i].x - m_landInfo.land[other].x >= 0
                                 ? m_landInfo.land[i].x - m_landInfo.land[other].x
                                 : m_landInfo.land[other].x - m_landInfo.land[i].x;
                    int dy = m_landInfo.land[i].y - m_landInfo.land[other].y < 0
                                 ? m_landInfo.land[other].y - m_landInfo.land[i].y
                                 : m_landInfo.land[i].y - m_landInfo.land[other].y;
                    int area = m_landInfo.land[i].area > m_landInfo.land[other].area ? m_landInfo.land[i].area
                                                                                     : m_landInfo.land[other].area;
                    int distance = m_landPlacementDistance[i];
                    if (distance < 0)
                        distance = m_landInfo.land[other].base_size + area + m_landInfo.land[i].base_size;
                    if (dx < distance && dy < distance)
                        break;
                }
            }
            if (other == m_landInfo.land_count)
                break;
            if (--tries <= 0)
                tries = -1;
        }
        if (tries == -1) {
            m_landInfo.land[i].x = m_width / 2;
            m_landInfo.land[i].y = m_height / 2;
        }
    }

    // The lands' places to the objects and the cliffs (15 tiles kept clear).
    for (int i = 0; i < m_landInfo.land_count; i++) {
        m_objectInfo.lands[i].x = m_landInfo.land[i].x;
        m_objectInfo.lands[i].y = m_landInfo.land[i].y;
        m_cliffsInfo.lands[i].x = m_landInfo.land[i].x;
        m_cliffsInfo.lands[i].y = m_landInfo.land[i].y;
        m_cliffsInfo.lands[i].radius = 15;
    }
    m_cliffsInfo.land_count = m_landInfo.land_count;

    // No lands: the world's players' starts are the lands of the objects,
    // the cliffs' and the hot spots of the terrains and the elevation, and
    // the pathing system is told them.
    if (m_landInfo.land_count <= 0) {
        int count = 0;
        for (unsigned int player = 1; player < m_world->m_players.size(); player++) {
            WorldPlayer *worldPlayer = m_world->m_players[player].get();
            if (worldPlayer->m_startX >= 0 && worldPlayer->m_startY >= 0) {
                m_objectInfo.lands[count].x = worldPlayer->m_startX;
                m_objectInfo.lands[count].y = worldPlayer->m_startY;
                m_objectInfo.lands[count].id = 1;
                m_objectInfo.lands[count].player_id = player;
                m_terrainInfo.hot_spots[count].x = worldPlayer->m_startX;
                m_terrainInfo.hot_spots[count].y = worldPlayer->m_startY;
                m_terrainInfo.hot_spots[count].radius = 13;
                m_terrainInfo.hot_spots[count].fade = 20;
                m_cliffsInfo.lands[count].x = worldPlayer->m_startX;
                m_cliffsInfo.lands[count].y = worldPlayer->m_startY;
                m_cliffsInfo.lands[count].radius = 15;
                m_elevationInfo.hot_spots[count].x = worldPlayer->m_startX;
                m_elevationInfo.hot_spots[count].y = worldPlayer->m_startY;
                m_elevationInfo.hot_spots[count].radius = 13;
                m_elevationInfo.hot_spots[count].fade = 20;
                count++;
                g_randomMapInfo.setPlayerStart(count, worldPlayer->m_startX, worldPlayer->m_startY);
            }
        }
        m_objectInfo.land_count = count;
        m_terrainInfo.hot_spot_count = count;
        m_cliffsInfo.land_count = count;
        m_elevationInfo.hot_spot_count = count;
    }

    // The terrains' sizes (and clumps) scaled by the map's tiles (per ten
    // thousand); a negative size is a percent of the map.
    for (int i = 0; i < m_terrainInfo.terrain_count; i++) {
        RMM_Terrain_Info_Line &terrain = m_terrainInfo.terrain[i];
        switch (m_terrainScaling[i]) {
        case 1:
            if (terrain.terrain_size > 0)
                terrain.terrain_size = m_height * m_width * terrain.terrain_size / 10000;
            break;
        case 2:
            terrain.clumps = terrain.clumps * m_height * m_width / 10000;
            if (terrain.terrain_size > 0)
                terrain.terrain_size = m_height * m_width * terrain.terrain_size / 10000;
            break;
        }
        if (terrain.terrain_size < 0)
            terrain.terrain_size = m_height * m_width * terrain.terrain_size / -100;
    }
    // A player's land is a hot spot the terrains keep away from.
    for (int i = 0; i < m_landInfo.land_count; i++) {
        if ((unsigned int)m_objectInfo.lands[i].player_id > 0) {
            m_terrainInfo.hot_spots[m_terrainInfo.hot_spot_count].x = m_objectInfo.lands[i].x;
            m_terrainInfo.hot_spots[m_terrainInfo.hot_spot_count].y = m_objectInfo.lands[i].y;
            m_terrainInfo.hot_spots[m_terrainInfo.hot_spot_count].radius = 13;
            m_terrainInfo.hot_spots[m_terrainInfo.hot_spot_count].fade = 20;
            m_terrainInfo.hot_spot_count++;
        }
    }

    // The elevations' sizes or clumps scaled the same way.
    for (int i = 0; i < m_elevationInfo.elevation_count; i++) {
        RMM_Elevation_Info_Line &elevation = m_elevationInfo.elevation[i];
        switch (m_elevationScaling[i]) {
        case 1:
            elevation.elevation_size = m_height * m_width * elevation.elevation_size / 10000;
            break;
        case 2:
            elevation.clumps = m_height * m_width * elevation.clumps / 10000;
            break;
        }
    }
    // And a hot spot of the elevation.
    for (int i = 0; i < m_landInfo.land_count; i++) {
        if ((unsigned int)m_objectInfo.lands[i].player_id > 0) {
            m_elevationInfo.hot_spots[m_elevationInfo.hot_spot_count].x = m_objectInfo.lands[i].x;
            m_elevationInfo.hot_spots[m_elevationInfo.hot_spot_count].y = m_objectInfo.lands[i].y;
            m_elevationInfo.hot_spots[m_elevationInfo.hot_spot_count].radius = 13;
            m_elevationInfo.hot_spots[m_elevationInfo.hot_spot_count].fade = 20;
            m_elevationInfo.hot_spot_count++;
        }
    }

    // What each connection joins: the players' lands (63), each team's
    // lands (64: a copy of the connection for each team after the first,
    // made at the end of the list; the first team and the players of no
    // team keep this one), or all the lands (65, 66).
    for (int i = 0; i < m_shallowsInfo.connection_count; i++) {
        switch (m_connectionKinds[i]) {
        case 64:
            for (int copy = m_shallowsInfo.connection_count; copy < m_shallowsInfo.connection_count + teamCount - 1;
                 copy++) {
                m_connectionKinds[copy] = -1;
                m_shallowsInfo.connection[copy] = m_shallowsInfo.connection[i];
            }
            for (int land = 0; land < m_landInfo.land_count; land++) {
                int player = m_objectInfo.lands[land].player_id;
                if (player != 0) {
                    int target = i;
                    if (teams[player] > 1)
                        target = m_shallowsInfo.connection_count - 2 + teams[player];
                    m_shallowsInfo.connection[target].shallows[m_shallowsInfo.connection[target].shallows_count].x =
                        m_objectInfo.lands[land].x;
                    m_shallowsInfo.connection[target].shallows[m_shallowsInfo.connection[target].shallows_count].y =
                        m_objectInfo.lands[land].y;
                    m_shallowsInfo.connection[target].shallows_count++;
                }
            }
            m_shallowsInfo.connection_count += teamCount - 1;
            break;
        case 65:
        case 66:
            for (int land = 0; land < m_landInfo.land_count; land++) {
                m_shallowsInfo.connection[i].shallows[m_shallowsInfo.connection[i].shallows_count].x = m_objectInfo.lands[land].x;
                m_shallowsInfo.connection[i].shallows[m_shallowsInfo.connection[i].shallows_count].y = m_objectInfo.lands[land].y;
                m_shallowsInfo.connection[i].shallows_count++;
            }
            break;
        case 63:
            for (int land = 0; land < m_landInfo.land_count; land++) {
                if ((unsigned int)m_objectInfo.lands[land].player_id > 0) {
                    m_shallowsInfo.connection[i].shallows[m_shallowsInfo.connection[i].shallows_count].x = m_objectInfo.lands[land].x;
                    m_shallowsInfo.connection[i].shallows[m_shallowsInfo.connection[i].shallows_count].y = m_objectInfo.lands[land].y;
                    m_shallowsInfo.connection[i].shallows_count++;
                }
            }
            break;
        }
    }
}

// 0x5f9df0
bool RGE_RMM_Script_Controller::readCliffGeneration(RMM_Script_Name *command)
{
    switch (command->m_id) {
    case 35:
        m_cliffsInfo.min_number_of_cliffs = m_numbers[0];
        return true;
    case 36:
        m_cliffsInfo.max_number_of_cliffs = m_numbers[0];
        return true;
    case 37:
        m_cliffsInfo.min_length_of_cliff = m_numbers[0];
        return true;
    case 38:
        m_cliffsInfo.max_length_of_cliff = m_numbers[0];
        return true;
    case 39:
        m_cliffsInfo.cliff_curliness = m_numbers[0];
        return true;
    case 40:
        m_cliffsInfo.min_distance_cliffs = m_numbers[0];
        return true;
    case 41:
        m_cliffsInfo.min_terrain_distance = m_numbers[0];
        return true;
    }
    if (g_syncLogger->FUN_0076bc60(13))
        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, // :2453
                                   "ERROR: Command is not valid in this frame of reference.");
    return true;
}

// 0x5f9ee0
// 0.906 with two tests written in the flipped sense (ifflip),
// the condition's state pointer as a one-element
// array (lever ag, arr3 --wide), the percent test in the
// other operand order, the comment markers (69, 70) and the
// random blocks (7, 8, 9) as switches, the executable's
// subtraction ladders (lever an). The reading, the
// conditionals, the random blocks and the dispatch
// follow the executable's, in order; it keeps `done` and
// `leftOut` in its frame, and shares one call of defineName
// between #define and #const (choosing the kind and number
// before it), where this build makes two.
// The commands by their numbers (slot 5's table): 0 #define, 1 #undefine,
// 2 #const, 3 if, 4 elseif, 5 else, 6 endif, 7 start_random, 8
// percent_chance, 9 end_random, 10 #include, 67 {, 68 }, 69 /*, 70 */, 90
// ai_info_map_type, 92 #include_drs; the sections' 11, 17, 34, 42, 47, 62,
// 79. #undefine and #include are read and do nothing.
Result RGE_RMM_Script_Controller::processCommand(TFile *file, unsigned int *line, RMM_Script_Name *command)
{
    clearArguments();
    bool done = false;
    bool leftOut = m_ifStates[m_ifDepth] != 2 || m_commentDepth > 0;
    String word;
    for (int i = 0; i < 4; i++) {
        if (done)
            break;
        switch (command->m_argumentKinds[i]) {
        case 0:
            done = true;
            break;
        case 1:
            if (!readText(file, line, m_texts[i])) {
                if (!leftOut)
                    return Result(0, "", 0, "Failed to parse string");
                done = true;
            }
            break;
        case 2:
            if (!readNumber(file, line, &m_numbers[i])) {
                if (!leftOut)
                    return Result(0, "", 0, "Failed to parse number");
                done = true;
            }
            break;
        case 3:
            if (!readConstant(file, line, &m_constants[i], &word) || m_constants[i] == NULL) {
                if (!leftOut)
                    return Result("", 0, String("Encountered undefined const %s", word).cString());
                done = true;
            }
            break;
        case 4:
            if (!readConstant(file, line, &m_constants[i], &word)) {
                if (!leftOut)
                    return Result("", 0, String("Failed to parse label %s", word).cString());
                done = true;
            }
            break;
        case 5:
            if (!readFileName(file, line, m_texts[i])) {
                if (!leftOut)
                    return Result(0, "", 0, "Failed to parse filename");
                done = true;
            }
            break;
        case 6:
            if (!readNumber(file, line, &m_numbers[i]))
                done = true;
            break;
        default:
            return Result("", 0, "Encountered unhandled script parameter");
        }
    }

    if (m_commentDepth != 0) {
        switch (command->m_id) {
        case 69:
            m_commentDepth++;
            break;
        case 70:
            m_commentDepth--;
            break;
        }
        return Result();
    }

    if (m_ifStates[m_ifDepth] == 2) {
        switch (command->m_id) {
        case 7:
            m_randomDepth++;
            m_randomPercent[m_randomDepth] = debug_rand(__FILE__, __LINE__) * 100 / 0x7fff; // :1860
            m_randomStates[m_randomDepth] = 1;
            break;
        case 8: {
            unsigned char depth = m_randomDepth;
            if (depth == 0) {
                if (g_syncLogger->FUN_0076bc60(13))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, // :1866
                                               "ERROR: Syntax error. no matching start_random command");
            } else if (m_randomStates[depth] == 1) {
                if (m_randomPercent[depth] <= m_numbers[0])
                    m_randomStates[depth] = 2;
                else
                    m_randomPercent[depth] -= m_numbers[0];
            } else {
                m_randomStates[depth] = 3;
            }
            break;
        }
        case 9:
            if (m_randomDepth == 0)
                return Result("", 0, "ERROR: Syntax error. no matching start_random command");
            m_randomDepth--;
            break;
        }
    }

    int depth = m_ifDepth;
    int *state[1] = {&m_ifStates[depth]};
    int current = *state[0];
    if (m_randomDepth == 0 || m_randomStates[m_randomDepth] == 2) {
        switch (command->m_id) {
        case 3:
            m_ifDepth = depth + 1;
            if (current != 2)
                m_ifStates[depth + 1] = 3;
            else
                m_ifStates[depth + 1] = (m_constants[0] != NULL) + 1;
            break;
        case 4:
            if (depth < 1)
                return Result("", 0, "ERROR: Syntax error. no matching if command");
            if (current == 1) {
                if (m_constants[0] != NULL)
                    *state[0] = 2;
            } else {
                *state[0] = 3;
            }
            break;
        case 5:
            if (depth < 1) {
                if (g_syncLogger->FUN_0076bc60(13))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, // :1931
                                               "ERROR: Syntax error. no matching if command");
            } else {
                *state[0] = (current != 1) + 2;
            }
            break;
        case 6:
            if (depth < 1)
                return Result("", 0, "ERROR: Syntax error. no matching if command");
            m_ifDepth = depth - 1;
            break;
        }
    }

    if (m_ifStates[m_ifDepth] != 2 || (m_randomDepth != 0 && m_randomStates[m_randomDepth] != 2))
        return Result();
    switch (command->m_id) {
    case 0:
        defineName(m_texts[0], 1, 0, 0, 0, 0, 0);
        break;
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
        break;
    case 2:
        defineName(m_texts[0], 2, m_numbers[1], 0, 0, 0, 0);
        break;
    case 11:
    case 17:
    case 34:
    case 42:
    case 47:
    case 62:
    case 79:
        beginSection(command->m_id);
        break;
    default:
        switch (m_section) {
        case 11:
            readPlayerSetup(command);
            break;
        default:
            return Result("", 0, "ERROR: Command is not valid in this frame of reference.");
        case 17:
            readLandGeneration(command);
            break;
        case 34:
            readCliffGeneration(command);
            break;
        case 42:
            readTerrainGeneration(command);
            break;
        case 47:
            readObjectsGeneration(command);
            break;
        case 62:
            readConnectionGeneration(command);
            break;
        case 79:
            readElevationGeneration(command);
            break;
        }
        break;
    case 67:
        if (m_inBraces != 0)
            return Result("", 0, "ERROR: Braces can not be nested.");
        m_inBraces = 1;
        break;
    case 68:
        if (m_inBraces == 0)
            return Result("", 0, "ERROR: Close Brace with no matching open brace.");
        m_inBraces = 0;
        break;
    case 69:
        m_commentDepth++;
        break;
    case 70:
        return Result(0, "", 0, "ERROR: end mCommentLevel without beginning mCommentLevel");
    case 90:
        g_randomMapInfo.setAiMapType(m_constants[0]->m_id);
        g_randomMapInfo.setNomadStyle(m_numbers[1] != 0);
        g_randomMapInfo.setMichiStyle(m_numbers[2] != 0);
        g_randomMapInfo.setExtraStyle(m_numbers[3] != 0);
        break;
    case 92: {
        const Result result = loadScript(m_texts[0], false);
        if (!result)
            return result;
        break;
    }
    }
    return Result();
}

// 0x5fa830
bool RGE_RMM_Script_Controller::readElevationGeneration(RMM_Script_Name *command)
{
    if (m_inBraces == 0) {
        if (command->m_id != 80)
            return true;
        int i = m_elevationInfo.elevation_count;
        m_firstElevation = i;
        m_elevationInfo.elevation_count = m_numbers[0] + i;
        m_lastElevation = m_elevationInfo.elevation_count;
        for (; i < m_lastElevation; i++) {
            RMM_Elevation_Info_Line &elevation = m_elevationInfo.elevation[i];
            elevation.elevation_size = m_width;
            int height = i - m_firstElevation + 1;
            elevation.clumps = 1;
            if (height > 7)
                height = 7;
            elevation.elevation = height;
            elevation.spacing = (i == m_firstElevation) + 1;
            elevation.base_elevation = i - m_firstElevation;
            m_elevationScaling[i] = 0;
        }
        return true;
    }
    int i = m_firstElevation;
    if (i < 0 || m_lastElevation < 0) {
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, // :2667
                                       "ERROR: Must use a create command before braces.");
        return true;
    }
    switch (command->m_id) {
    case 19:
        for (; i < m_lastElevation; i++)
            m_elevationInfo.elevation[i].base_terrain_type = m_constants[0]->m_id;
        break;
    default:
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, // :2701
                                       "ERROR: Command is not valid in this frame of reference.");
        break;
    case 45:
        for (; i < m_lastElevation; i++)
            m_elevationInfo.elevation[i].clumps = m_numbers[0];
        break;
    case 74:
        for (; i < m_lastElevation; i++)
            m_elevationInfo.elevation[i].elevation_size = m_numbers[0];
        break;
    case 75:
        for (; i < m_lastElevation; i++)
            m_elevationScaling[i] = 1;
        break;
    case 76:
        for (; i < m_lastElevation; i++)
            m_elevationScaling[i] = 2;
        break;
    case 77:
        break;
    case 81:
        if (m_numbers[0] > 0)
            for (i++; i < m_lastElevation; i++)
                m_elevationInfo.elevation[i].spacing = m_numbers[0];
        break;
    }
    return true;
}

// 0x5fab10
// 0.955 with the players' indices passed by value as the
// executable passes them: those pushes match, the frame grows a slot.
// Set within braces for each land the last create command made (the
// players' lands are as many as the game's players, one for each of them
// that plays).
bool RGE_RMM_Script_Controller::readLandGeneration(RMM_Script_Name *command)
{
    if (m_inBraces == 0) {
        int id = command->m_id;
        if (id == 19) {
            m_landInfo.base_terrain = (unsigned char)m_constants[0]->m_id;
            return true;
        }
        if (id == 20) {
            m_firstLand = m_landInfo.land_count;
            int i = m_firstLand;
            m_lastLand = m_players.pointer->getPlayerCount().m_value + i;
            for (; i < m_lastLand; i++) {
                if (m_players.pointer->isPlaying(WorldPlayerIndexIncludingGaia(i - m_firstLand))) {
                    addPlayerLand(m_objectInfo.land_count, WorldPlayerIndexIncludingGaia(i - m_firstLand));
                    m_landInfo.land_count++;
                }
            }
            m_lastLand = m_firstLand + m_players.pointer->getLastPlayer().m_value;
            m_playerLands = true;
            m_singleLand = false;
            return true;
        }
        if (id == 32) {
            m_firstLand = m_landInfo.land_count;
            m_lastLand = m_landInfo.land_count;
            addPlayerLand(m_firstLand, WorldPlayerIndexIncludingGaia(0));
            m_landInfo.land_count++;
            m_playerLands = false;
            m_singleLand = true;
            return true;
        }
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, // :2175
                                       "ERROR: Command is not valid in this frame of reference.");
        return true;
    }
    int i = m_firstLand;
    if (i < 0 || m_lastLand < 0) {
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, // :2183
                                       "ERROR: Must use a create command before braces.");
        return true;
    }
    switch (command->m_id) {
    case 18:
        for (; i <= m_lastLand; i++) {
            int lands = m_lastLand - m_firstLand;
            if (lands < 1)
                lands = 1;
            m_landInfo.land[i].land_size = m_height * m_width * m_numbers[0] / (lands * 100);
        }
        break;
    default:
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, // :2317
                                       "ERROR: Command is not valid in this frame of reference.");
        break;
    case 21:
        for (; i <= m_lastLand; i++)
            m_landInfo.land[i].terrain_type = m_constants[0]->m_id;
        break;
    case 22:
        for (; i <= m_lastLand; i++)
            m_landInfo.land[i].base_size = m_numbers[0];
        break;
    case 23:
        for (; i <= m_lastLand; i++)
            m_landInfo.land[i].wall_avoidance_line[0] = m_width * m_numbers[0] / 100;
        break;
    case 24:
        for (; i <= m_lastLand; i++)
            m_landInfo.land[i].wall_avoidance_line[2] = m_width - m_numbers[0] * m_width / 100;
        break;
    case 25:
        for (; i <= m_lastLand; i++)
            m_landInfo.land[i].wall_avoidance_line[1] = m_height * m_numbers[0] / 100;
        break;
    case 26:
        for (; i <= m_lastLand; i++)
            m_landInfo.land[i].wall_avoidance_line[3] = m_height - m_numbers[0] * m_height / 100;
        break;
    case 27:
        for (; i <= m_lastLand; i++)
            m_landInfo.land[i].wall_fade = (unsigned char)m_numbers[0];
        break;
    case 28:
        for (; i <= m_lastLand; i++)
            m_landInfo.land[i].zone = (unsigned char)m_numbers[0] + 10;
        break;
    case 29:
        // The zone of the first player before this land's that is its ally
        // (or its own), plus one. The executable asks whether that player is
        // allied to the land's (`areAllies(other, player)`: the other is the
        // last one pushed at 0x5fb018; this build asked the reverse, which
        // differs only where an alliance is one-sided; found by
        // argsrcscan.py).
        for (; i <= m_lastLand; i++) {
            unsigned int player = m_objectInfo.lands[i].player_id;
            unsigned char zone = 1;
            if (player > 1) {
                unsigned int other = 1;
                for (; other < player; other++) {
                    if (m_players.pointer->areAllies(WorldPlayerIndexIncludingGaia(other), WorldPlayerIndexIncludingGaia(player)))
                        break;
                }
                zone = (unsigned char)other;
            }
            m_landInfo.land[i].zone = zone + 1;
        }
        break;
    case 30:
        for (; i <= m_lastLand; i++) {
            unsigned int players = m_players.pointer->getPlayerCount().m_value;
            m_landInfo.land[i].zone =
                (unsigned char)((unsigned int)(debug_rand(__FILE__, __LINE__) * (players - 1)) / 0x7fff) + 2; // :2266
        }
        break;
    case 31:
        for (; i <= m_lastLand; i++)
            m_landInfo.land[i].area = m_numbers[0];
        break;
    case 33:
        if (!m_singleLand) {
            if (g_syncLogger->FUN_0076bc60(13))
                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, // :2314
                                           "ERROR: Cannot set land to a certain player.");
            break;
        }
        if (m_players.pointer->getPlayerCount().m_value <= (unsigned int)m_numbers[0]) {
            if (g_syncLogger->FUN_0076bc60(13))
                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, // :2297
                                           "NOTE: %d player does not exist, removing land.");
            if (m_singleLand) {
                m_landInfo.land_count--;
                m_objectInfo.land_count--;
            }
            m_singleLand = false;
            break;
        }
        m_objectInfo.lands[m_firstLand].player_id = m_numbers[0];
        if (m_objectInfo.lands[m_firstLand].id == 0)
            m_objectInfo.lands[m_firstLand].id = 1;
        break;
    case 71:
        if (!m_singleLand) {
            if (g_syncLogger->FUN_0076bc60(13))
                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, // :2196
                                           "ERROR: Cannot set player land start location.");
            break;
        }
        m_landInfo.land[i].x = m_numbers[0] * m_width / 100;
        m_landInfo.land[m_firstLand].y = m_numbers[1] * m_height / 100;
        break;
    case 72:
        for (; i <= m_lastLand; i++)
            m_objectInfo.lands[i].id = m_numbers[0] + 10;
        break;
    case 73:
        for (; i <= m_lastLand; i++)
            m_landInfo.land[i].clumpiness_factor = m_numbers[0];
        break;
    case 74:
        for (; i <= m_lastLand; i++)
            m_landInfo.land[i].land_size = m_numbers[0];
        break;
    case 86:
        for (; i <= m_lastLand; i++)
            m_landPlacementDistance[i] = m_numbers[0];
        break;
    case 94:
        for (; i <= m_lastLand; i++)
            m_landInfo.land[i].base_elevation = (unsigned char)m_numbers[0];
        break;
    }
    return true;
}

// 0x5fb3b0
// Until the objects are grouped (number_of_groups, set_loose_grouping,
// set_tight_grouping), their number is kept as the groups' number; the
// first of those commands moves it into the objects per group.
bool RGE_RMM_Script_Controller::readObjectsGeneration(RMM_Script_Name *command)
{
    if (m_inBraces == 0) {
        if (command->m_id == 48) {
            int i = m_objectInfo.object_count;
            m_currentObject = i;
            m_objectInfo.object_count = i + 1;
            m_objectInfo.objects[i].mObjId = m_constants[0]->m_id;
            m_objectInfo.objects[m_currentObject].mObjId2 = -1;
            m_objectInfo.objects[m_currentObject].group_flag = 0;
            m_objectInfo.objects[m_currentObject].scale_flag = 0;
            m_objectInfo.objects[m_currentObject].object_number_per_group = 1;
            m_objectInfo.objects[m_currentObject].object_number_variance = 0;
            m_objectInfo.objects[m_currentObject].number_of_groups = 1;
            m_objectInfo.objects[m_currentObject].group_area = 3;
            m_objectInfo.objects[m_currentObject].mPlayerId = -1;
            m_objectInfo.objects[m_currentObject].land_id = -1;
            m_objectInfo.objects[m_currentObject].land_inner_radius = -1;
            m_objectInfo.objects[m_currentObject].land_outer_radius = -1;
            m_objectInfo.objects[m_currentObject].object_exlusion_zone = 0;
            m_objectInfo.objects[m_currentObject].personal_exclusion_zone = 0;
            m_objectInfo.objects[m_currentObject].zone_edge_distance = 0;
            return true;
        }
        return true;
    }
    int i = m_currentObject;
    if (i < 0) {
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, // :2491
                                       "ERROR: Must use a create command before braces.");
        return true;
    }
    switch (command->m_id) {
    case 49:
        m_objectInfo.objects[i].scale_flag = 1;
        return true;
    case 50:
        if (m_objectInfo.objects[i].group_flag == 0) {
            m_objectInfo.objects[i].object_number_per_group = m_objectInfo.objects[i].number_of_groups;
            m_objectInfo.objects[m_currentObject].group_flag = 1;
            i = m_currentObject;
        }
        m_objectInfo.objects[i].number_of_groups = m_numbers[0];
        return true;
    case 51:
        if (m_objectInfo.objects[i].group_flag != 0) {
            m_objectInfo.objects[i].object_number_per_group = m_numbers[0];
            return true;
        }
        m_objectInfo.objects[i].number_of_groups = m_numbers[0];
        return true;
    case 52:
        m_objectInfo.objects[i].object_number_variance = m_numbers[0];
        return true;
    case 53:
        m_objectInfo.objects[i].group_area = m_numbers[0];
        return true;
    case 54:
        if (m_objectInfo.objects[i].group_flag == 0) {
            m_objectInfo.objects[i].object_number_per_group = m_objectInfo.objects[i].number_of_groups;
            m_objectInfo.objects[m_currentObject].number_of_groups = 1;
            i = m_currentObject;
        }
        m_objectInfo.objects[i].group_flag = 1;
        return true;
    case 55:
        if (m_objectInfo.objects[i].group_flag == 0) {
            m_objectInfo.objects[i].object_number_per_group = m_objectInfo.objects[i].number_of_groups;
            m_objectInfo.objects[m_currentObject].number_of_groups = 1;
            i = m_currentObject;
        }
        m_objectInfo.objects[i].group_flag = 2;
        return true;
    case 56:
        m_objectInfo.objects[i].mObjId2 = m_constants[0]->m_id;
        return true;
    case 57:
        m_objectInfo.objects[i].mPlayerId = 0;
        return true;
    case 58:
        m_objectInfo.objects[i].land_id = 1;
        return true;
    case 59:
        m_objectInfo.objects[i].land_id = m_numbers[0] + 10;
        return true;
    case 60:
        if (m_objectInfo.objects[i].land_id == -1) {
            m_objectInfo.objects[i].land_id = -2;
            i = m_currentObject;
        }
        m_objectInfo.objects[i].land_inner_radius = m_numbers[0];
        return true;
    case 61:
        if (m_objectInfo.objects[i].land_id == -1) {
            m_objectInfo.objects[i].land_id = -2;
            i = m_currentObject;
        }
        m_objectInfo.objects[i].land_outer_radius = m_numbers[0];
        return true;
    default:
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, // :2573
                                       "ERROR: Command is not valid in this frame of reference.");
        return true;
    case 78:
        m_objectInfo.objects[i].object_exlusion_zone = m_numbers[0];
        return true;
    case 87:
        m_objectInfo.objects[i].scale_flag = 2;
        return true;
    case 91:
        m_objectInfo.objects[i].zone_edge_distance = m_numbers[0];
        return true;
    case 93:
        m_objectInfo.objects[i].personal_exclusion_zone = m_numbers[0];
        return true;
    }
}

// 0x5fb970
bool RGE_RMM_Script_Controller::readPlayerSetup(RMM_Script_Name *command)
{
    switch (command->m_id) {
    case 12:
        g_randomMapInfo.m_teamTogether = false;
        return true;
    case 13:
        g_randomMapInfo.m_teamTogether = true;
        return true;
    case 14:
    case 15:
    case 16:
        return true;
    default:
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, // :2124
                                       "ERROR: Command is not valid in this frame of reference.");
        return true;
    case 95:
        g_randomMapInfo.m_nomadResources = true;
        return true;
    }
}

// 0x5fba60
// 0.833 with the bounds' minimum and maximum written as
// std::min/std::max, lever o, which keeps them in the frame as the
// executable does: the draws (lines 748, 763, 792, 799, 806, 813), the
// tests and the stores follow the executable's in order. The executable
// computes -2 * base once for both rooms (`+ base * -2` changed nothing)
// and the right side's and the bottom side's moves apart; the compiler
// here shares the right side's draw with the left side's (the same sum).
// The players' lands go round a ring (a rectangle) inside the room every
// player's land leaves (the narrowest width and height inside the lands'
// walls, from the farthest left and top), 6/10 of it on each side and a
// margin of 2/10 of its width: the players are taken in an order of the
// eight drawn at random, each a step of the ring's length shared among the
// players after the one before, from a place drawn at random; each land is
// moved from its place on the ring by up to half the margin across it. The
// teams are not used here.
// 0.837 with `players` declared first (declup; constant-initialised,
// no earlier use of the name): the rest as above.
bool RGE_RMM_Script_Controller::doPlayerPositioning(int *teams, int teamCount)
{
    int players = 0;
    int width = m_width;
    int height = m_height;
    int left = 0;
    int top = 0;
    for (int i = 0; i < m_landInfo.land_count; i++) {
        if ((unsigned int)m_objectInfo.lands[i].player_id > 0) {
            players++;
            int base = m_landInfo.land[i].base_size;
            int roomX = m_landInfo.land[i].wall_avoidance_line[2] - m_landInfo.land[i].wall_avoidance_line[0]
                        - base * 2;
            width = (std::min)(roomX, +width);
            int roomY = m_landInfo.land[i].wall_avoidance_line[3] - m_landInfo.land[i].wall_avoidance_line[1]
                        - base * 2;
            height = (std::min)(roomY, height);
            int fromX = m_landInfo.land[i].wall_avoidance_line[0] + base;
            left = (std::max)(fromX, left);
            int fromY = m_landInfo.land[i].wall_avoidance_line[1] + base;
            if (fromY > top)
                top = fromY;
        }
    }
    if (players < 1)
        players = 1;
    int sideX = width * 6 / 10;
    int sideY = height * 6 / 10;
    int margin = width * 2 / 10;
    int halfRing = sideY + sideX;
    int ring = halfRing * 2;
    int step = ring / players;
    int threeSides = halfRing + sideX;

    // The order of the players: each of 1 to 8 once.
    int order[8];
    for (int i = 0; i < 8; i++) {
        bool unique;
        do {
            unique = true;
            int player = debug_rand(__FILE__, __LINE__) * 8 / 0x7fff + 1; // :748
            order[i] = player;
            if (player == 9) {
                order[i] = 8;
                player = 8;
            }
            for (int j = 0; j < i; j++) {
                if (order[j] == player)
                    unique = false;
            }
        } while (!unique);
    }

    // Each land's place along the ring.
    bool placed[99];
    for (int i = 0; i < m_landInfo.land_count; i++)
        placed[i] = false;
    int where[99];
    int along = debug_rand(__FILE__, __LINE__) * (halfRing * 2) / 0x7fff; // :763
    for (int turn = 0; turn < 8; turn++) {
        for (int i = 0; i < m_landInfo.land_count; i++) {
            if (!placed[i] && m_objectInfo.lands[i].player_id > 0 && m_objectInfo.lands[i].player_id == order[turn]) {
                where[i] = along;
                along += step;
                placed[i] = true;
                if (along >= ring)
                    along -= ring;
            }
        }
    }

    // The top side left to right, the right side down, the bottom side
    // right to left, the left side up.
    g_randomMapInfo.m_highestStartPlayer = 0;
    for (int i = 0; i < m_landInfo.land_count; i++) {
        if ((unsigned int)m_objectInfo.lands[i].player_id > 0) {
            int place = where[i];
            int spread = margin / 2;
            if (place < sideX) {
                m_landInfo.land[i].x = place + margin + left;
                m_landInfo.land[i].y = top + spread;
                m_landInfo.land[i].y += debug_rand(__FILE__, __LINE__) * margin / 0x7fff - spread; // :792
            } else if (place < halfRing) {
                m_landInfo.land[i].x = margin + spread + sideX + left;
                m_landInfo.land[i].y = place - sideX + margin + top;
                m_landInfo.land[i].x = m_landInfo.land[i].x - spread
                                       + debug_rand(__FILE__, __LINE__) * margin / 0x7fff; // :799
            } else if (place < threeSides) {
                m_landInfo.land[i].x = halfRing - place + margin + sideX + left;
                m_landInfo.land[i].y = spread + margin + sideY + top;
                m_landInfo.land[i].y = debug_rand(__FILE__, __LINE__) * margin / 0x7fff - spread // :806
                                       + m_landInfo.land[i].y;
            } else {
                m_landInfo.land[i].x = left + spread;
                m_landInfo.land[i].y = threeSides - place + margin + sideY + top;
                m_landInfo.land[i].x += debug_rand(__FILE__, __LINE__) * margin / 0x7fff - spread; // :813
            }
            g_randomMapInfo.setPlayerStart(m_objectInfo.lands[i].player_id, m_landInfo.land[i].x, m_landInfo.land[i].y);
        }
    }
    return true;
}

// 0x5fbed0
bool RGE_RMM_Script_Controller::readConnectionGeneration(RMM_Script_Name *command)
{
    if (m_inBraces == 0) {
        if ((unsigned int)(command->m_id - 63) < 4) {
            m_currentConnection = m_shallowsInfo.connection_count;
            m_shallowsInfo.connection_count++;
            for (int terrain = 0; terrain < 99; terrain++) {
                m_shallowsInfo.connection[m_currentConnection].terrain_cost[terrain] = 1.0f;
                m_shallowsInfo.connection[m_currentConnection].terrain_size[terrain] = 1;
                m_shallowsInfo.connection[m_currentConnection].terrain_variance[terrain] = 0;
                m_shallowsInfo.connection[m_currentConnection].replace_terrain[terrain] = -1;
            }
            m_connectionKinds[m_currentConnection] = command->m_id;
            return true;
        }
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, // :2604
                                       "ERROR: Command is not valid in this frame of reference.");
        return true;
    }
    int i = m_currentConnection;
    if (i < 0) {
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, // :2611
                                       "ERROR: Must use a create command before braces.");
        return true;
    }
    switch (command->m_id - 82) {
    case 0:
        for (int terrain = 0; terrain < 99; terrain += 3) {
            m_shallowsInfo.connection[m_currentConnection].replace_terrain[terrain] = m_constants[0]->m_id;
            m_shallowsInfo.connection[m_currentConnection].replace_terrain[terrain + 1] = m_constants[0]->m_id;
            m_shallowsInfo.connection[m_currentConnection].replace_terrain[terrain + 2] = m_constants[0]->m_id;
        }
        break;
    case 1:
        m_shallowsInfo.connection[i].replace_terrain[m_constants[0]->m_id] = m_constants[1]->m_id;
        break;
    case 2:
        m_shallowsInfo.connection[i].terrain_cost[m_constants[0]->m_id] = (float)m_numbers[1];
        break;
    case 3:
        m_shallowsInfo.connection[i].terrain_size[m_constants[0]->m_id] = m_numbers[1];
        m_shallowsInfo.connection[m_currentConnection].terrain_variance[m_constants[0]->m_id] = m_numbers[2];
        break;
    }
    return true;
}

// 0x5fc120
bool RGE_RMM_Script_Controller::readTerrainGeneration(RMM_Script_Name *command)
{
    if (m_inBraces == 0) {
        if (command->m_id == 43) {
            int i = m_terrainInfo.terrain_count;
            m_currentTerrain = i;
            m_terrainInfo.terrain_count = i + 1;
            m_terrainInfo.terrain[i].terrain_type = m_constants[0]->m_id;
            m_terrainInfo.terrain[m_currentTerrain].terrain_size = m_width;
            m_terrainInfo.terrain[m_currentTerrain].clumps = 1;
            m_terrainInfo.terrain[m_currentTerrain].spacing = 0;
            m_terrainInfo.terrain[m_currentTerrain].clumpiness_factor = 20;
            m_terrainInfo.terrain[m_currentTerrain].avoid_hot_spots = 0;
            m_terrainScaling[m_currentTerrain] = 0;
            m_terrainInfo.terrain[m_currentTerrain].min_height = 0;
            m_terrainInfo.terrain[m_currentTerrain].max_height = 255;
            m_terrainInfo.terrain[m_currentTerrain].flat_only = 0;
            return true;
        }
        return true;
    }
    int i = m_currentTerrain;
    if (i < 0) {
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, // :2378
                                       "ERROR: Must use a create command before braces.");
        return true;
    }
    switch (command->m_id) {
    case 18:
        m_terrainInfo.terrain[i].terrain_size = -m_numbers[0];
        return true;
    case 19:
        m_terrainInfo.terrain[i].base_terrain_type = m_constants[0]->m_id;
        return true;
    case 45:
        m_terrainInfo.terrain[i].clumps = m_numbers[0];
        return true;
    case 46:
        m_terrainInfo.terrain[i].spacing = m_numbers[0];
        return true;
    case 73:
        m_terrainInfo.terrain[i].clumpiness_factor = m_numbers[0];
        return true;
    case 74:
        m_terrainInfo.terrain[i].terrain_size = m_numbers[0];
        return true;
    case 75:
        m_terrainScaling[i] = 2;
        return true;
    case 76:
        m_terrainScaling[i] = 1;
        return true;
    case 77:
        m_terrainInfo.terrain[i].avoid_hot_spots = 1;
        return true;
    case 88:
        m_terrainInfo.terrain[i].min_height = m_numbers[0];
        m_terrainInfo.terrain[m_currentTerrain].max_height = m_numbers[1];
        return true;
    case 89:
        m_terrainInfo.terrain[i].flat_only = 1;
        return true;
    }
    if (g_syncLogger->FUN_0076bc60(13))
        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, // :2419
                                   "ERROR: Command is not valid in this frame of reference.");
    return true;
}

// 0x5fc410
// The script's settings written to the sync log (channel 13), as one text:
// whether the DLC is on (the data set's number 1), the script's name, then
// each module's settings, their lists one line an entry. The argument is
// not read.
// TODO(decomp): the four lists of a connection's terrains are written
// after the connections' loop, for the entry past the last one (the
// index is the count), and "terrain_size" writes the terrain costs (as
// ints), as "terrain_cost" does; the cliffs' lands are written with the
// lands' text of five numbers and four values. The text is passed to the
// log as its format.
void RGE_RMM_Script_Controller::logSettings(const char *randomMapList)
{
    String text;
    text.SetBufferSize(0x4000);
    text += "\n------------------------------\n";
    text += String("%-24s%s\n", "DLC Enabled:",
                   m_world->m_dlcOptions.pointer->m_dataSet.pointer->m_id == 1 ? "Yes" : "No");
    text += String("%-24s%s\n", "script_name:", GetDisplayPath(m_scriptFile.Resolve()));
    text += "elevation_info:\n  elevation:\n";
    for (int i = 0; i < m_elevationInfo.elevation_count; i++) {
        text += String("    [%02d]: elevation_size=%d, elevation=%d, clumps=%d, spacing=%d, base_elevation=%d, "
                       "base_terrain_type=%d\n",
                       i, (long)m_elevationInfo.elevation[i].elevation_size,
                       (long)m_elevationInfo.elevation[i].elevation, (long)m_elevationInfo.elevation[i].clumps,
                       (long)m_elevationInfo.elevation[i].spacing, (long)m_elevationInfo.elevation[i].base_elevation,
                       (long)m_elevationInfo.elevation[i].base_terrain_type);
    }
    text += "  hot_spots:\n";
    for (int i = 0; i < m_elevationInfo.hot_spot_count; i++) {
        text += String("    [%02d]: x=%d, y=%d, radius=%d\n", i, (long)m_elevationInfo.hot_spots[i].x,
                       (long)m_elevationInfo.hot_spots[i].y, (long)m_elevationInfo.hot_spots[i].radius);
    }
    text += "shallows_info:\n  shallows_entries:\n";
    int connection = 0;
    for (; connection < m_shallowsInfo.connection_count; connection++) {
        text += String("    shallows:\n");
        for (int i = 0; i < m_shallowsInfo.connection[connection].shallows_count; i++) {
            text += String("      [%02d]: x=%d, y=%d\n", i, (long)m_shallowsInfo.connection[connection].shallows[i].x,
                           (long)m_shallowsInfo.connection[connection].shallows[i].y);
        }
    }
    RMM_Connection_Info_Line *last = &m_shallowsInfo.connection[connection];
    text += "      terrain_size:";
    for (int i = 0; i < 99; i++) {
        text += i % 20 != 0 || i == 98 ? ", " : ",\n        ";
        text += String("%d", (int)last->terrain_cost[i]);
    }
    text += "\n      terrain_variance:\n";
    for (int i = 0; i < 99; i++) {
        text += i % 20 != 0 || i == 98 ? ", " : ",\n        ";
        text += String("%d", (long)last->terrain_variance[i]);
    }
    text += "\n      terrain_replace:\n";
    for (int i = 0; i < 99; i++) {
        text += i % 20 != 0 || i == 98 ? ", " : ",\n        ";
        text += String("%d", (long)last->replace_terrain[i]);
    }
    text += "\n      terrain_cost:";
    for (int i = 0; i < 99; i++) {
        text += i % 20 != 0 || i == 98 ? ", " : ",\n        ";
        text += String("%d", (int)last->terrain_cost[i]);
    }
    text += String("\nterrain_info:\n  terrain:\n");
    for (int i = 0; i < m_terrainInfo.terrain_count; i++) {
        text += String("    [%02d]: terrain_size=%d, terrain_generated=%d, terrain_type=%d, clumps=%d, spacing=%d, "
                       "base_terrain_type=%d,\n%-10s clumpiness_factor=%d, avoid_hot_spots=%d, min_height=%d, "
                       "max_height=%d, flat_only=%d\n",
                       i, (long)m_terrainInfo.terrain[i].terrain_size,
                       (long)m_terrainInfo.terrain[i].terrain_generated, (long)m_terrainInfo.terrain[i].terrain_type,
                       (long)m_terrainInfo.terrain[i].clumps, (long)m_terrainInfo.terrain[i].spacing,
                       (long)m_terrainInfo.terrain[i].base_terrain_type, "",
                       (long)m_terrainInfo.terrain[i].clumpiness_factor,
                       (long)m_terrainInfo.terrain[i].avoid_hot_spots, (long)m_terrainInfo.terrain[i].min_height,
                       (long)m_terrainInfo.terrain[i].max_height, (long)m_terrainInfo.terrain[i].flat_only);
    }
    text += "  hot_spots:\n";
    for (int i = 0; i < m_terrainInfo.hot_spot_count; i++) {
        text += String("    [%02d]: x=%d, y=%d, radius=%d, fade=%d\n", i, (long)m_terrainInfo.hot_spots[i].x,
                       (long)m_terrainInfo.hot_spots[i].y,
                       (long)m_terrainInfo.hot_spots[i].radius, (long)m_terrainInfo.hot_spots[i].fade);
    }
    text += "mObjectInfo:\n  objects:\n";
    for (int i = 0; i < m_objectInfo.object_count; i++) {
        text += String("    [%02d]: obj_id=%d, terrain=%d, group_flag=%d, scale_flag=%d, object_number_per_group=%d, "
                       "object_number_variance=%d, number_of_groups=%d, group_area=%d,\n%-10splayer_id=%d, "
                       "land_id=%d, land_inner_radius=%d, land_outer_radius=%d, object_exlusion_zone=%d, "
                       "personal_exclusion_zone=%d, zone_edge_distance=%d\n",
                       i, (long)m_objectInfo.objects[i].mObjId, (long)m_objectInfo.objects[i].mObjId2,
                       m_objectInfo.objects[i].group_flag, m_objectInfo.objects[i].scale_flag,
                       (long)m_objectInfo.objects[i].object_number_per_group,
                       (long)m_objectInfo.objects[i].object_number_variance,
                       (long)m_objectInfo.objects[i].number_of_groups, (long)m_objectInfo.objects[i].group_area, "",
                       (long)m_objectInfo.objects[i].mPlayerId,
                       (long)m_objectInfo.objects[i].land_id, (long)m_objectInfo.objects[i].land_inner_radius,
                       (long)m_objectInfo.objects[i].land_outer_radius,
                       (long)m_objectInfo.objects[i].object_exlusion_zone,
                       (long)m_objectInfo.objects[i].personal_exclusion_zone,
                       (long)m_objectInfo.objects[i].zone_edge_distance);
    }
    text += "  lands:\n";
    for (int i = 0; i < m_objectInfo.land_count; i++) {
        text += String("    [%02d]: x=%d, y=%d, id=%d, player_id=%d\n", i, (long)m_objectInfo.lands[i].x,
                       (long)m_objectInfo.lands[i].y,
                       (long)m_objectInfo.lands[i].id, (unsigned int)m_objectInfo.lands[i].player_id);
    }
    text += "cliff_info:\n";
    text += String("  %-20s:%d\n", "min_number_of_cliffs", (long)m_cliffsInfo.min_number_of_cliffs);
    text += String("  %-20s:%d\n", "max_number_of_cliffs", (long)m_cliffsInfo.max_number_of_cliffs);
    text += String("  %-20s:%d\n", "min_cliff_size", (long)m_cliffsInfo.min_length_of_cliff);
    text += String("  %-20s:%d\n", "max_cliff_size", (long)m_cliffsInfo.max_length_of_cliff);
    text += String("  %-20s:%d\n", "curliness", (long)m_cliffsInfo.cliff_curliness);
    text += String("  %-20s:%d\n", "cliff_terrain_spacing", (long)m_cliffsInfo.min_terrain_distance);
    text += String("  %-20s:%d\n", "cliff_to_cliff_spacing", (long)m_cliffsInfo.min_distance_cliffs);
    text += String("  hot_spots:\n");
    for (int i = 0; i < m_cliffsInfo.land_count; i++) {
        text += String("    [%02d]: x=%d, y=%d, id=%d, player_id=%d\n", i, (long)m_cliffsInfo.lands[i].x,
                       (long)m_cliffsInfo.lands[i].y,
                       (long)m_cliffsInfo.lands[i].radius);
    }
    text += "land_info:\n";
    text += String("  %-20s:%d\n", "base_terrain", (unsigned int)m_landInfo.base_terrain);
    text += String("  %-20s{%d,%d,%d,%d}\n", "wall_avoidance_line", (long)m_landInfo.wall_avoidance_line[0],
                   (long)m_landInfo.wall_avoidance_line[1], (long)m_landInfo.wall_avoidance_line[2],
                   (long)m_landInfo.wall_avoidance_line[3]);
    text += String("  %-20s:%d\n", "wall_fade", m_landInfo.wall_fade);
    text += String("  %-20s:%d\n", "base_elevation", m_landInfo.base_elevation);
    text += String("  land:\n");
    for (int i = 0; i < m_landInfo.land_count; i++) {
        text += String("    [%02d]: base_elevation=%d, land_size=%d, terrain_type=%d, x=%d, y=%d, base_size=%d, "
                       "area=%d, zone=%d, clumpiness_factor=%d, wall_avoidance_line={%d,%d,%d,%d}, wall_fade=%d\n",
                       i, m_landInfo.land[i].base_elevation, (long)m_landInfo.land[i].land_size,
                       (long)m_landInfo.land[i].terrain_type, (long)m_landInfo.land[i].x,
                       (long)m_landInfo.land[i].y, (long)m_landInfo.land[i].base_size, (long)m_landInfo.land[i].area,
                       m_landInfo.land[i].zone,
                       (long)m_landInfo.land[i].clumpiness_factor, (long)m_landInfo.land[i].wall_avoidance_line[0],
                       (long)m_landInfo.land[i].wall_avoidance_line[1], (long)m_landInfo.land[i].wall_avoidance_line[2],
                       (long)m_landInfo.land[i].wall_avoidance_line[3], m_landInfo.land[i].wall_fade);
    }
    text += "\n";
    if (g_syncLogger->FUN_0076bc60(13))
        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, text.m_Data); // :368
}

// 0x5fde10
RMM_Script_Name *RGE_RMM_Script_Controller::findName(const char *text)
{
    RMM_Script_Name *node = m_names;
    while (node != NULL) {
        int order = compareNames(node->m_name, text);
        if (order == 0)
            break;
        if (order > 0)
            node = node->m_left;
        else
            node = node->m_right;
    }
    return node;
}

// 0x5fde60
// 0.906 with the half as a one-element array (lever ag).
// The rotations and the two calls follow the executable's; it keeps
// `this` in its frame and picks the halves' counts with conditional moves.
// The list's middle word becomes the root; each half is balanced the same
// way, the half before it along the other links.
RMM_Script_Name *RGE_RMM_Script_Controller::balanceNames(RMM_Script_Name *list, int count, bool right)
{
    if (count <= 2)
        return list;
    int half[1] = {count / 2};
    int i = half[0];
    RMM_Script_Name *root = list;
    if (0 < half[0]) {
        do {
            if (right) {
                root = list->m_right;
                root->m_left = list;
                list->m_right = NULL;
            } else {
                root = list->m_left;
                root->m_right = list;
                list->m_left = NULL;
            }
            i--;
            list = root;
        } while (i != 0);
    }
    int rest = count - half[0] - 1;
    int rightCount = rest;
    if (!right) {
        rightCount = half[0];
        half[0] = rest;
    }
    root->m_right = balanceNames(root->m_right, rightCount, true);
    root->m_left = balanceNames(root->m_left, half[0], false);
    return root;
}

// 0x5fdf00
Result RGE_RMM_Script_Controller::generate(const ref_ptr<PlayerMapInfo> &players)
{
    m_world = g_game->world.get();
    m_players = players;
    if (g_syncLogger->FUN_0076bc60(13))
        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, "Initiating random map script (rms) generation."); // :92
    setMap(m_world->m_map);
    freeTileTables();
    makeTileTables();
    resetSettings();
    addCommands();
    String scriptName = GetFileName(m_scriptFile.m_fileName);
    bool custom = findMapInfoByScript(scriptName.cString()) == NULL;
    {
        const Result result = loadScript("random_map.def", false);
        if (!result)
            return result;
    }
    {
        const Result result = loadScript(m_scriptFile.Resolve().cString(), custom);
        if (!result)
            return result;
    }
    prepareModules();
    if (m_useTerrain)
        m_useObjects = true;
    if (m_useLands) {
        m_useTerrain = true;
        m_useObjects = true;
    }
    if (m_useElevation)
        m_elevation = new RGE_RMM_Elevation_Generator(m_map, this, &m_elevationInfo);
    if (m_useShallows)
        m_shallows = new RGE_RMM_Shallows_Generator(m_map, this, &m_shallowsInfo);
    if (m_useTerrain)
        m_terrain = new RGE_RMM_Terrain_Generator(m_map, this, &m_terrainInfo);
    if (m_useObjects)
        m_objects = new RGE_RMM_Object_Generator(m_map, this, m_world, &m_objectInfo, true);
    if (m_useCliffs)
        m_cliffs = new RGE_RMM_Cliffs_Generator(m_map, this, m_cliffsInfo);
    if (m_useLands)
        m_lands = new RGE_RMM_Land_Generator(m_map, this, &m_landInfo);
    const Result result = RGE_Random_Map_Module::generate();
    m_elevation = NULL;
    m_shallows = NULL;
    m_terrain = NULL;
    m_objects = NULL;
    m_cliffs = NULL;
    m_lands = NULL;
    if (m_names != NULL)
        freeNames(&m_names);
    return result;
}

// Clears a block a word at a time (inline: the executable has a rep stos
// for each block).
static inline void clearWords(void *block, unsigned int count)
{
    int *word = static_cast<int *>(block);
    for (; count != 0; count--)
        *word++ = 0;
}

// 0x5fe410
void RGE_RMM_Script_Controller::resetSettings()
{
    clearWords(&m_elevationInfo, sizeof m_elevationInfo / 4);
    clearWords(&m_shallowsInfo, sizeof m_shallowsInfo / 4);
    clearWords(&m_terrainInfo, sizeof m_terrainInfo / 4);
    clearWords(&m_objectInfo, sizeof m_objectInfo / 4);
    clearWords(&m_cliffsInfo, sizeof m_cliffsInfo / 4);
    clearWords(&m_landInfo, sizeof m_landInfo / 4);
    m_cliffsInfo.min_number_of_cliffs = 3;
    m_cliffsInfo.max_number_of_cliffs = 9;
    m_cliffsInfo.min_length_of_cliff = 5;
    m_cliffsInfo.max_length_of_cliff = 9;
    m_cliffsInfo.cliff_curliness = 36;
    m_cliffsInfo.min_distance_cliffs = 2;
    m_cliffsInfo.min_terrain_distance = 2;
}

// 0x5fe4b0
String RGE_RMM_Script_Controller::getName()
{
    return String("RGE_RMM_Script_Controller");
}

// 0x5fe520
// 0.85: the search, the opening, the reading loop and the logs follow the
// executable's in order; the frame's slots and the registers differ (the
// executable keeps the vector's bounds and the result's pointer in other
// slots), and the line counter has a second, unused word in the executable.
// The file as a one-element array was tried (cleared twice as the
// executable does or once, both lower), not kept.
// 0.860 with `command` declared first (declup; constant-initialised,
// no earlier use of the name): the rest as above.
Result RGE_RMM_Script_Controller::openScript(const FilePath &path, bool custom)
{
    RMM_Script_Name *command = NULL;
    std::vector<FilePath>::iterator opened = m_openedScripts.begin();
    while (opened != m_openedScripts.end()
           && (path.m_storagePoint != opened->m_storagePoint || !(path.m_fileName == opened->m_fileName)))
        ++opened;
    if (m_openedScripts.end() != opened)
        return Result();
    ref_ptr<TFile> file;
    const Result result = g_fileSystem->OpenFile(&file, path, (unsigned int)!custom * 0x8000000 + 0x1004);
    if (!result)
        return result;
    m_openedScripts.push_back(path);
    if (g_syncLogger->FUN_0076bc60(13)) {
        String name = GetDisplayPath(file.pointer->m_name);
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_005efbd0(__FILE__, __LINE__, 13, "Opening script (%s).", name); // :1217
    }
    unsigned int line = 0;
    while (readToken(file.pointer, &line, &command)) {
        if (command != NULL) {
            Result commandResult = processCommand(file.pointer, &line, command);
            if (!commandResult && g_syncLogger->FUN_0076bc60(13))
                g_syncLogger->FUN_005f8d00(__FILE__, __LINE__, 13, "%s(%d): %s", // :1237
                                           path.getDescription().cString(), line + 1,
                                           commandResult.description().c_str());
        }
    }
    if (g_game->prog_mode.pointer->m_mode != 4) {
        AIExpert *ai = static_cast<World *>(g_game->world.get())->m_aiExpert;
        if (ai != NULL)
            g_randomMapInfo.defineAiSymbols(ai);
    }
    if (m_commentDepth > 0) {
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, "ERROR: Script ended with unclosed comment."); // :1256
        m_commentDepth = 0;
    }
    if (g_syncLogger->FUN_0076bc60(13)) {
        String name = GetDisplayPath(file.pointer->m_name);
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_005efbd0(__FILE__, __LINE__, 13, "Closing script (%s).", name); // :1265
    }
    return Result();
}

// 0x5fea10
// The executable copies the failed result out (its copy constructor,
// 0x430920), as for a check's const result: the casts say so.
Result RGE_RMM_Script_Controller::loadScript(const char *name, bool custom)
{
    FilePath path;
    Result result = g_randomMapFileType.pointer->findScriptFile(m_world->m_dlcOptions.pointer, name, &path);
    if (!result)
        return static_cast<const Result &>(result);
    result = openScript(path, custom);
    if (!result)
        return static_cast<const Result &>(result);
    return Result();
}

// 0x5fec20
bool RGE_RMM_Script_Controller::readConstant(TFile *file, unsigned int *line, RMM_Script_Name **name,
                                             String *word)
{
    if (!file->ReadWord(word, line))
        return false;
    RMM_Script_Name *found = findName(word->cString());
    *name = found;
    if (found == NULL || found->m_kind != 0)
        return true;
    m_pendingToken = found;
    return false;
}

// 0x5fed00
// A word in quotes is taken without its first quote and what follows its
// second; the words up to one with a quote are joined by spaces (one
// without any quote ends the name only when it is the first). The quotes
// are looked for through String's checked operator[].
bool RGE_RMM_Script_Controller::readFileName(TFile *file, unsigned int *line, char *name)
{
    String word;
    int words = 0;
    bool more = true;
    for (;;) {
        if (!file->ReadWord(&word, line))
            return false;
        if (words == 0) {
            RMM_Script_Name *command = findName(word.cString());
            if (command != NULL && command->m_kind == 0) {
                m_pendingToken = command;
                return false;
            }
        }
        int quote = 0;
        bool closed = false;
        for (unsigned int i = 0; i < word.Length(); i++) {
            if (word[i] == '"') {
                if (quote != 0) {
                    word[i] = '\0';
                    closed = true;
                    break;
                }
                quote = i + 1;
            }
        }
        if (quote == 0) {
            if (words == 0) {
                strcpy(name, word.cString());
                more = false;
            } else {
                strcat(name, " ");
                strcat(name, word.cString());
            }
        } else {
            if (words == 0) {
                strcpy(name, word.cString() + quote);
            } else {
                word[(unsigned int)(quote - 1)] = '\0';
                strcat(name, " ");
                strcat(name, word.cString());
                more = false;
            }
            words++;
            if (closed)
                more = false;
        }
        if (!more)
            return true;
    }
}

// 0x5fef90
bool RGE_RMM_Script_Controller::readToken(TFile *file, unsigned int *line, RMM_Script_Name **token)
{
    String word;
    if (m_pendingToken == NULL) {
        if (file->m_position >= file->m_size || !file->ReadWord(&word, line))
            return false;
        m_pendingToken = findName(word.cString());
    }
    *token = m_pendingToken;
    if (m_pendingToken == NULL && m_commentDepth == 0 && g_syncLogger->FUN_0076bc60(13))
        g_syncLogger->FUN_005efbd0(__FILE__, __LINE__, 13, "ERROR: %s, unrecognized command ignored", word); // :1299
    m_pendingToken = NULL;
    return true;
}

// 0x5ff0e0
bool RGE_RMM_Script_Controller::readNumber(TFile *file, unsigned int *line, int *number)
{
    String word;
    if (!file->ReadWord(&word, line))
        return false;
    RMM_Script_Name *command = findName(word.cString());
    if (command == NULL || command->m_kind != 0) {
        *number = atoi(word.cString());
        return true;
    }
    m_pendingToken = command;
    return false;
}

// 0x5ff200
bool RGE_RMM_Script_Controller::readText(TFile *file, unsigned int *line, char *text)
{
    String word;
    if (!file->ReadWord(&word, line))
        return false;
    RMM_Script_Name *command = findName(word.cString());
    if (command == NULL || command->m_kind != 0) {
        strcpy(text, word.cString());
        return true;
    }
    m_pendingToken = command;
    return false;
}

// 0x5ff330
void RGE_RMM_Script_Controller::beginSection(int section)
{
    m_section = section;
    switch (section) {
    case 17:
        m_firstLand = -1;
        m_lastLand = -1;
        m_useLands = true;
        return;
    case 34:
        m_useCliffs = true;
        return;
    case 42:
        m_currentTerrain = -1;
        m_useTerrain = true;
        return;
    case 47:
        m_useObjects = true;
        return;
    case 62:
        m_currentConnection = -1;
        m_useShallows = true;
        return;
    case 79:
        m_useElevation = true;
        m_firstElevation = -1;
        m_lastElevation = -1;
        return;
    }
}

// 0x5ff430
void RGE_RMM_Script_Controller::addPlayerLand(int index, WorldPlayerIndexIncludingGaia player)
{
    m_objectInfo.lands[index].player_id = player.m_value;
    m_objectInfo.lands[index].id = player.m_value > 0;
    m_objectInfo.land_count = index + 1;
    m_landInfo.land[index].wall_avoidance_line[1] = 0;
    m_landInfo.land[index].wall_avoidance_line[0] = 0;
    m_landInfo.land[index].wall_avoidance_line[2] = m_width;
    m_landInfo.land[index].wall_avoidance_line[3] = m_height;
    m_landInfo.land[index].clumpiness_factor = 8;
    m_landInfo.land[index].zone = (unsigned char)player.m_value;
    m_landInfo.land[index].area = 0;
    m_landInfo.land[index].wall_fade = 20;
    m_landInfo.land[index].base_elevation = 0;
    m_landInfo.land[index].base_size = 3;
    m_landInfo.land[index].x = -1;
    m_landInfo.land[index].y = -1;
    m_landInfo.land[index].land_size = m_height * m_width;
    m_landPlacementDistance[index] = -1;
}

// 0x5ff4f0
// The numbers are the commands' (0 to 95), the texts their words in the
// game's language (8500 on); 0x217b and 0x217c come in among the others.
void RGE_RMM_Script_Controller::addCommands()
{
    addCommand(0x2134, 0, 1, 0, 0, 0);
    addCommand(0x2135, 1, 1, 0, 0, 0);
    addCommand(0x2136, 2, 1, 2, 0, 0);
    addCommand(0x2137, 3, 4, 0, 0, 0);
    addCommand(0x2138, 4, 4, 0, 0, 0);
    addCommand(0x2139, 5, 0, 0, 0, 0);
    addCommand(0x213a, 6, 0, 0, 0, 0);
    addCommand(0x213b, 7, 0, 0, 0, 0);
    addCommand(0x213c, 8, 2, 0, 0, 0);
    addCommand(0x213d, 9, 0, 0, 0, 0);
    addCommand(0x213e, 10, 5, 0, 0, 0);
    addCommand(0x213f, 11, 0, 0, 0, 0);
    addCommand(0x2140, 12, 0, 0, 0, 0);
    addCommand(0x2141, 13, 0, 0, 0, 0);
    addCommand(0x2142, 14, 0, 0, 0, 0);
    addCommand(0x2143, 15, 0, 0, 0, 0);
    addCommand(0x2144, 16, 0, 0, 0, 0);
    addCommand(0x2145, 17, 0, 0, 0, 0);
    addCommand(0x2146, 18, 2, 0, 0, 0);
    addCommand(0x217b, 71, 2, 2, 0, 0);
    addCommand(0x217c, 72, 2, 0, 0, 0);
    addCommand(0x2147, 19, 3, 0, 0, 0);
    addCommand(0x2148, 20, 0, 0, 0, 0);
    addCommand(0x2149, 21, 3, 0, 0, 0);
    addCommand(0x214a, 22, 2, 0, 0, 0);
    addCommand(0x214b, 23, 2, 0, 0, 0);
    addCommand(0x214c, 24, 2, 0, 0, 0);
    addCommand(0x214d, 25, 2, 0, 0, 0);
    addCommand(0x214e, 26, 2, 0, 0, 0);
    addCommand(0x214f, 27, 2, 0, 0, 0);
    addCommand(0x2150, 28, 2, 0, 0, 0);
    addCommand(0x2151, 29, 0, 0, 0, 0);
    addCommand(0x2152, 30, 0, 0, 0, 0);
    addCommand(0x2153, 31, 2, 0, 0, 0);
    addCommand(0x2154, 32, 0, 0, 0, 0);
    addCommand(0x2155, 33, 2, 0, 0, 0);
    addCommand(0x2156, 34, 0, 0, 0, 0);
    addCommand(0x2157, 35, 2, 0, 0, 0);
    addCommand(0x2158, 36, 2, 0, 0, 0);
    addCommand(0x2159, 37, 2, 0, 0, 0);
    addCommand(0x215a, 38, 2, 0, 0, 0);
    addCommand(0x215b, 39, 2, 0, 0, 0);
    addCommand(0x215c, 40, 2, 0, 0, 0);
    addCommand(0x215d, 41, 2, 0, 0, 0);
    addCommand(0x215e, 42, 0, 0, 0, 0);
    addCommand(0x215f, 43, 3, 0, 0, 0);
    addCommand(0x2160, 44, 2, 0, 0, 0);
    addCommand(0x2161, 45, 2, 0, 0, 0);
    addCommand(0x2162, 46, 2, 0, 0, 0);
    addCommand(0x2163, 47, 0, 0, 0, 0);
    addCommand(0x2164, 48, 3, 0, 0, 0);
    addCommand(0x2165, 49, 0, 0, 0, 0);
    addCommand(0x2166, 50, 2, 0, 0, 0);
    addCommand(0x2167, 51, 2, 0, 0, 0);
    addCommand(0x2168, 52, 2, 0, 0, 0);
    addCommand(0x2169, 53, 2, 0, 0, 0);
    addCommand(0x216a, 54, 0, 0, 0, 0);
    addCommand(0x216b, 55, 0, 0, 0, 0);
    addCommand(0x216c, 56, 3, 0, 0, 0);
    addCommand(0x216d, 57, 0, 0, 0, 0);
    addCommand(0x216e, 58, 0, 0, 0, 0);
    addCommand(0x216f, 59, 2, 0, 0, 0);
    addCommand(0x2170, 60, 2, 0, 0, 0);
    addCommand(0x2171, 61, 2, 0, 0, 0);
    addCommand(0x2172, 62, 0, 0, 0, 0);
    addCommand(0x2173, 63, 0, 0, 0, 0);
    addCommand(0x2174, 64, 0, 0, 0, 0);
    addCommand(0x2175, 65, 0, 0, 0, 0);
    addCommand(0x2176, 66, 0, 0, 0, 0);
    addCommand(0x2177, 67, 0, 0, 0, 0);
    addCommand(0x2178, 68, 0, 0, 0, 0);
    addCommand(0x2179, 69, 0, 0, 0, 0);
    addCommand(0x217a, 70, 0, 0, 0, 0);
    addCommand(0x217d, 73, 2, 0, 0, 0);
    addCommand(0x217e, 74, 2, 0, 0, 0);
    addCommand(0x217f, 75, 0, 0, 0, 0);
    addCommand(0x2180, 76, 0, 0, 0, 0);
    addCommand(0x2181, 77, 0, 0, 0, 0);
    addCommand(0x2182, 78, 2, 0, 0, 0);
    addCommand(0x2183, 79, 0, 0, 0, 0);
    addCommand(0x2184, 80, 2, 0, 0, 0);
    addCommand(0x2185, 81, 2, 0, 0, 0);
    addCommand(0x2186, 82, 3, 0, 0, 0);
    addCommand(0x2187, 83, 3, 3, 0, 0);
    addCommand(0x2188, 84, 3, 2, 0, 0);
    addCommand(0x2189, 85, 3, 2, 2, 0);
    addCommand(0x218a, 86, 2, 0, 0, 0);
    addCommand(0x218b, 87, 0, 0, 0, 0);
    addCommand(0x218c, 88, 2, 2, 0, 0);
    addCommand(0x218d, 89, 0, 0, 0, 0);
    addCommand(0x218e, 90, 3, 6, 6, 6);
    addCommand(0x218f, 91, 2, 0, 0, 0);
    addCommand(0x2190, 92, 5, 0, 0, 0);
    addCommand(0x2191, 93, 2, 0, 0, 0);
    addCommand(0x2192, 94, 2, 0, 0, 0);
    addCommand(0x2193, 95, 0, 0, 0, 0);
    m_names = balanceNames(m_names, 96, true);
}

// 0x5ffd50
// 0.906 with the link as a one-element array (lever ag).
// As addName (0x5f9330), the name copied by CopyText<100>
// (0x5f8ad0); the walk and the log follow the executable.
void RGE_RMM_Script_Controller::defineName(const char *name, unsigned char kind, int id, unsigned char kind0,
                                           unsigned char kind1, unsigned char kind2, unsigned char kind3)
{
    if (name == NULL)
        return;
    RMM_Script_Name *node = static_cast<RMM_Script_Name *>(calloc(1, sizeof(RMM_Script_Name)));
    CopyText(node->m_name, name);
    node->m_kind = kind;
    node->m_id = id;
    node->m_argumentKinds[1] = kind1;
    node->m_argumentKinds[2] = kind2;
    node->m_argumentKinds[3] = kind3;
    node->m_argumentKinds[0] = kind0;
    RMM_Script_Name *other = m_names;
    if (other == NULL) {
        m_names = node;
        return;
    }
    int order;
    while ((order = compareNames(other->m_name, name)) != 0) {
        RMM_Script_Name **link[1] = {&other->m_left};
        if (order < 1)
            link[0] = &other->m_right;
        other = *link[0];
        if (other == NULL) {
            *link[0] = node;
            return;
        }
    }
    if (g_syncLogger->FUN_0076bc60(13))
        g_syncLogger->FUN_005ae1a0(__FILE__, __LINE__, 13, "ERROR: label (%s) already defined.", name); // :1463
}
