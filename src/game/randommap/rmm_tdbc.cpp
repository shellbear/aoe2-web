// rmm_tdbc.cpp: see rmm_tdbc.h. The file runs from about 0x600430 (the
// constructor from text files; game/randommap/rmm_shal.cpp's comment counts
// it in that file's span) to 0x601910 (game/randommap/rmm_terr.cpp).
// Reconstructed: the two constructors, the destructor, slots 3 to 8 and the
// shallows' module (0x6011d0).

#include "game/randommap/rmm_tdbc.h"

#include "Decomp/Placeholders.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/randommap/rmm_shal.h"
#include "game/settings/gameoptions.h"
#include "map.h"
#include "keptoutofline.h"

// 0x600430
TRIBE_RMM_Database_Controller::TRIBE_RMM_Database_Controller(const char *landsFile, const char *terrainsFile,
                                                             const char *objectsFile, const char *mapsFile)
    : RGE_RMM_Database_Controller(landsFile, terrainsFile, objectsFile, mapsFile)
{
}

// 0x6004a0
// 0.89: the two assignments match; the executable expands the copy's
// destruction and the base's construction otherwise (94 instructions
// against 80).
// The engine's result is copied out and back: a result that counts as not
// inspected again.
TRIBE_RMM_Database_Controller::TRIBE_RMM_Database_Controller(Result *result, Stream *infile)
    : RGE_RMM_Database_Controller(result, infile)
{
    Result copy;
    copy = *result;
    *result = copy;
}

// 0x6005d0 (deleting)
// The scalar deleting destructor of the compiler's destructor (implicit,
// lever ec).
KEPT_OUT_OF_LINE_CALLED(TRIBE_RMM_Database_Controller::~TRIBE_RMM_Database_Controller);

// 0x600630
void TRIBE_RMM_Database_Controller::setupElevations()
{
    RGE_RMM_Database_Controller::setupElevations();
    float scale = ((float)debug_rand(__FILE__, __LINE__) * 60.0f / 32767.0f + 70.0f) / 100.0f; // :497
    if (m_mapType == 7)
        scale *= 5.0f;
    for (int i = 0; i < m_elevationInfo.elevation_count; i++)
        m_elevationInfo.elevation[i].elevation_size = (int)((float)m_elevationInfo.elevation[i].elevation_size * scale);
    FUN_0044a090(g_debuggingLog, "Random Map elevation initilization, rand: %d", debug_rand(__FILE__, __LINE__)); // :505
}

// 0x6006e0
// 0.961 with the lands' area scaled by 0.7f in float
// (mulss), as the executable does; scaled in double, it truncates
// lower for some areas (10 * 0.7 is 7 in float, 6.99.. in double): a
// difference in the land sizes of map types 5 and 8.
void TRIBE_RMM_Database_Controller::setupLands(char keepPlayerOrder)
{
    RGE_RMM_Database_Controller::setupLands(keepPlayerOrder);
    if (m_mapType < 5) {
        if (debug_rand(__FILE__, __LINE__) < 0x3fff) { // :128
            m_landInfo.wall_avoidance_line[0] = -1;
            for (int i = 0; i < m_landInfo.land_count; i++)
                m_landInfo.land[i].wall_avoidance_line[0] = -1;
        }
        if (debug_rand(__FILE__, __LINE__) < 0x3fff) { // :135
            m_landInfo.wall_avoidance_line[1] = -1;
            for (int i = 0; i < m_landInfo.land_count; i++)
                m_landInfo.land[i].wall_avoidance_line[1] = -1;
        }
        if (debug_rand(__FILE__, __LINE__) < 0x3fff) { // :142
            m_landInfo.wall_avoidance_line[2] = m_width;
            for (int i = 0; i < m_landInfo.land_count; i++)
                m_landInfo.land[i].wall_avoidance_line[2] = m_width;
        }
        if (debug_rand(__FILE__, __LINE__) < 0x3fff) { // :149
            m_landInfo.wall_avoidance_line[3] = m_height;
            for (int i = 0; i < m_landInfo.land_count; i++)
                m_landInfo.land[i].wall_avoidance_line[3] = m_height;
        }
    }
    if (m_mapType == 8) {
        if (debug_rand(__FILE__, __LINE__) < 0x3fff) { // :159
            m_landInfo.wall_avoidance_line[0] = -1;
            m_landInfo.wall_avoidance_line[2] = m_width;
            for (int i = 0; i < m_landInfo.land_count; i++) {
                m_landInfo.land[i].wall_avoidance_line[0] = -1;
                m_landInfo.land[i].wall_avoidance_line[2] = m_width;
            }
        } else {
            m_landInfo.wall_avoidance_line[1] = -1;
            m_landInfo.wall_avoidance_line[3] = m_height;
            for (int i = 0; i < m_landInfo.land_count; i++) {
                m_landInfo.land[i].wall_avoidance_line[1] = -1;
                m_landInfo.land[i].wall_avoidance_line[3] = m_height;
            }
        }
    }
    if ((m_mapType > 1 && m_mapType < 7) || m_mapType == 8) {
        if (debug_rand(__FILE__, __LINE__) < 0x3fff) { // :184
            if (debug_rand(__FILE__, __LINE__) < 0x3fff) { // :190
                for (int i = 0; i < m_landInfo.land_count; i += 2)
                    m_landInfo.land[i].zone = 0;
            } else {
                for (int i = 0; i < m_landInfo.land_count; i += 2)
                    m_landInfo.land[i].zone = (unsigned char)i;
            }
            if (debug_rand(__FILE__, __LINE__) < 0x3fff) { // :198
                for (int i = 1; i < m_landInfo.land_count; i += 2)
                    m_landInfo.land[i].zone = 1;
            } else {
                for (int i = 1; i < m_landInfo.land_count; i += 2)
                    m_landInfo.land[i].zone = (unsigned char)i;
            }
            addShallows();
        } else if (m_mapType == 4) {
            for (int i = 0; i < m_landInfo.land_count; i++)
                m_landInfo.land[i].zone = 0;
            m_landInfo.base_terrain = 0;
        } else if (m_mapType > 4) {
            for (int i = 0; i < m_landInfo.land_count; i++)
                m_landInfo.land[i].zone = 0;
        }
    }
    if (m_mapType == 5 || m_mapType == 8) {
        int width = m_width;
        int height = m_height;
        for (int i = 0; i < m_landInfo.land_count; i++)
            m_landInfo.land[i].land_size = (int)((float)((width - 40) * (height - 20)) * 0.7f) / m_landInfo.land_count;
    }
    FUN_0044a090(g_debuggingLog, "Random Map land initilization, rand: %d", debug_rand(__FILE__, __LINE__)); // :231
}

// 0x600a80
// TODO(decomp): an extra land's walls are written into the land of its
// number from the first (land k for the k-th extra land), not into the new
// land, as the executable has it; the draw of line 327 is not used.
void TRIBE_RMM_Database_Controller::setupObjects()
{
    RGE_RMM_Database_Controller::setupObjects();
    debug_rand(__FILE__, __LINE__); // :327
    int startingAge = g_game->getGameOptions().pointer->mStartingAge;
    if (startingAge == 1) {
        for (int i = 0; i < m_objectInfo.object_count; i++) {
            if (m_objectInfo.objects[i].mObjId == 0x53)
                m_objectInfo.objects[i].number_of_groups = 1;
        }
        for (int i = 0; i < m_objectInfo.object_count; i++) {
            if (m_objectInfo.objects[i].mObjId == 0x6d)
                m_objectInfo.objects[i].number_of_groups = 0;
        }
    }
    if (m_mapType == 6) {
        for (int i = m_landInfo.land_count; i > 0; i--)
            m_landInfo.land[i] = m_landInfo.land[i - 1];
        int edge = m_width / 6;
        m_landInfo.land[0].terrain_type = 1;
        m_landInfo.land[0].area = 7;
        m_landInfo.land[0].base_size = 2;
        m_landInfo.land[0].zone = (unsigned char)m_landInfo.land_count;
        m_landInfo.land[0].clumpiness_factor = 10;
        m_landInfo.land[0].land_size = (int)((float)((m_width - edge * 2) * (m_height - edge * 2)) * 0.7f);
        m_landInfo.land[0].x = m_map->m_width / 2;
        m_landInfo.land[0].y = m_map->m_height / 2;
        m_landInfo.land[0].wall_avoidance_line[0] = edge;
        m_landInfo.land[0].wall_avoidance_line[1] = edge;
        m_landInfo.land[0].wall_avoidance_line[2] = m_width - edge;
        m_landInfo.land[0].wall_fade = 10;
        m_landInfo.land[0].wall_avoidance_line[3] = m_height - edge;
        m_landInfo.land_count++;
    }
    if (m_mapType < 2) {
        int extra = debug_rand(__FILE__, __LINE__) * 4 / 0x7fff; // :370
        int width = m_width;
        extra = m_playerCount + 1 + extra <= 10 ? extra + 1 : 10 - m_playerCount;
        int height = m_height;
        int lands = m_landInfo.land_count;
        for (int i = 0; i < m_landInfo.land_count; i++)
            m_landInfo.land[i].land_size -= (width + height) * extra / lands;
        for (int k = 0; k < extra; k++) {
            m_landInfo.land[m_landInfo.land_count + k].terrain_type = 0;
            m_landInfo.land[m_landInfo.land_count + k].area = 7;
            m_landInfo.land[m_landInfo.land_count + k].base_size = 2;
            m_landInfo.land[m_landInfo.land_count + k].zone = (unsigned char)(m_landInfo.land_count + k);
            m_landInfo.land[m_landInfo.land_count + k].land_size = (int)((double)(m_width + m_height) * 1.25);
            m_landInfo.land[m_landInfo.land_count + k].clumpiness_factor = 10;
            m_landInfo.land[k].wall_avoidance_line[0] = m_landInfo.wall_avoidance_line[0];
            m_landInfo.land[k].wall_avoidance_line[1] = m_landInfo.wall_avoidance_line[1];
            m_landInfo.land[k].wall_avoidance_line[2] = m_landInfo.wall_avoidance_line[2];
            m_landInfo.land[k].wall_avoidance_line[3] = m_landInfo.wall_avoidance_line[3];
            m_landInfo.land[k].wall_fade = m_landInfo.wall_fade;
            int tries = 0;
            int x;
            int y;
            do {
                tries++;
                char apart = 1;
                x = debug_rand(__FILE__, __LINE__) * (m_width - 16) / 0x7fff + 8; // :397
                y = debug_rand(__FILE__, __LINE__) * (m_height - 16) / 0x7fff + 8; // :398
                for (int j = 0; j < m_landInfo.land_count && apart; j++) {
                    if ((y - m_landInfo.land[j].y) * (y - m_landInfo.land[j].y)
                            + (x - m_landInfo.land[j].x) * (x - m_landInfo.land[j].x)
                        < 400)
                        apart = 0;
                }
                if (apart)
                    break;
            } while (tries < 1000);
            if (tries >= 1000)
                extra = k;
            m_landInfo.land[m_landInfo.land_count + k].x = x;
            m_landInfo.land[m_landInfo.land_count + k].y = y;
            m_objectInfo.objects[m_objectInfo.object_count].mObjId2 = -1;
            m_objectInfo.objects[m_objectInfo.object_count].group_flag = 2;
            m_objectInfo.objects[m_objectInfo.object_count].scale_flag = 0;
            m_objectInfo.objects[m_objectInfo.object_count].object_number_per_group = 8;
            m_objectInfo.objects[m_objectInfo.object_count].object_number_variance = 0;
            m_objectInfo.objects[m_objectInfo.object_count].number_of_groups = 1;
            m_objectInfo.objects[m_objectInfo.object_count].group_area = 4;
            m_objectInfo.objects[m_objectInfo.object_count].mPlayerId = 0;
            m_objectInfo.objects[m_objectInfo.object_count].land_id = m_landInfo.land_count + k;
            m_objectInfo.objects[m_objectInfo.object_count].land_inner_radius = 0;
            m_objectInfo.objects[m_objectInfo.object_count].land_outer_radius = 26;
            m_objectInfo.objects[m_objectInfo.object_count].object_exlusion_zone = 0;
            if (debug_rand(__FILE__, __LINE__) < 0x3fff) // :427
                m_objectInfo.objects[m_objectInfo.object_count].mObjId = 0x66;
            else
                m_objectInfo.objects[m_objectInfo.object_count].mObjId = 0x42;
            m_objectInfo.object_count++;
            m_objectInfo.lands[m_objectInfo.land_count].y = y;
            m_objectInfo.lands[m_objectInfo.land_count].x = x;
            m_objectInfo.lands[m_objectInfo.land_count].id = m_landInfo.land_count + k;
            m_objectInfo.lands[m_objectInfo.land_count].player_id = 0;
            m_objectInfo.land_count++;
        }
        m_landInfo.land_count += extra;
    }
    for (int i = 0; i < m_objectInfo.object_count; i++) {
        RMM_Object_Line *object = &m_objectInfo.objects[i];
        if (object->land_id < 0) {
            if (object->land_id == -2) {
                switch (object->mObjId) {
                case 0x3b:
                case 0x42:
                case 0x66:
                    object->object_exlusion_zone = m_map->m_width / 6;
                    break;
                case 0x41:
                    object->object_exlusion_zone = m_map->m_width / 8;
                    break;
                }
            }
        } else {
            switch (object->mObjId) {
            case 0x3b:
            case 0x41:
            case 0x42:
            case 0x66:
                object->object_exlusion_zone = 12;
                break;
            }
        }
    }
    FUN_0044a090(g_debuggingLog, "Random Map object initilization, rand: %d", debug_rand(__FILE__, __LINE__)); // :484
}

// 0x6011d0
void TRIBE_RMM_Database_Controller::addShallows()
{
    RMM_Shallows_Info info;
    info.connection_count = 1;
    for (int i = 0; i < 99; i++) {
        info.connection[0].terrain_size[i] = 1;
        info.connection[0].terrain_variance[i] = 0;
        info.connection[0].replace_terrain[i] = -1;
        info.connection[0].terrain_cost[i] = 1.0f;
    }
    info.connection[0].terrain_cost[1] = 7.0f;
    info.connection[0].terrain_cost[22] = 14.0f;
    info.connection[0].terrain_cost[4] = 2.0f;
    info.connection[0].terrain_size[1] = 2;
    info.connection[0].terrain_size[22] = 2;
    info.connection[0].terrain_variance[1] = 1;
    info.connection[0].terrain_variance[22] = 1;
    info.connection[0].replace_terrain[1] = 4;
    info.connection[0].replace_terrain[22] = 4;
    info.connection[0].shallows_count = m_landInfo.land_count;
    for (int i = 0; i < info.connection[0].shallows_count; i++) {
        info.connection[0].shallows[i].x = m_landInfo.land[i].x;
        info.connection[0].shallows[i].y = m_landInfo.land[i].y;
    }
    new RGE_RMM_Shallows_Generator(m_map, this, &info);
    FUN_0044a090(g_debuggingLog, "Random Map shallows initilization, rand: %d", debug_rand(__FILE__, __LINE__)); // :548
}

// 0x601360
// Same 0.899 (two attempts): the draws (lines 260, 304), the tests and the
// stores match in order; for terrain 13 the executable addresses the line
// from its index again (in a frame of its own), this build through the
// loop's pointer (layout only).
void TRIBE_RMM_Database_Controller::setupTerrains()
{
    int area = m_maps[m_mapType].m_layout.m_landCoverage * m_height * m_width / 100;
    RGE_RMM_Database_Controller::setupTerrains();
    float scale = (float)area / 20000.0f;
    for (int i = 0; i < m_terrainInfo.terrain_count; i++) {
        if (m_terrainInfo.terrain[i].terrain_type != 6 && scale > 1.0)
            m_terrainInfo.terrain[i].clumps = (int)((float)m_terrainInfo.terrain[i].clumps * scale);
    }
    if (debug_rand(__FILE__, __LINE__) < 0x1fff) { // :260
        for (int i = 0; i < m_terrainInfo.terrain_count; i++) {
            int type = m_terrainInfo.terrain[i].terrain_type;
            if (type == 13) {
                m_terrainInfo.terrain[i].avoid_hot_spots = 2;
                m_terrainInfo.terrain[i].terrain_size *= 3;
                m_terrainInfo.terrain[i].clumps *= 3;
            } else if (type == 20) {
                m_terrainInfo.terrain[i].terrain_size /= 2;
                m_terrainInfo.terrain[i].clumps /= 2;
            } else if (type == 19) {
                m_terrainInfo.terrain[i].terrain_size /= 2;
                m_terrainInfo.terrain[i].clumps /= 2;
            } else if (type == 10) {
                m_terrainInfo.terrain[i].avoid_hot_spots = 2;
                m_terrainInfo.terrain[i].terrain_size /= 2;
                m_terrainInfo.terrain[i].clumps /= 2;
            } else if (type == 6) {
                m_terrainInfo.terrain[i].avoid_hot_spots = 0;
                m_terrainInfo.terrain[i].terrain_size *= 2;
            }
        }
    } else {
        for (int i = 0; i < m_terrainInfo.terrain_count; i++) {
            int type = m_terrainInfo.terrain[i].terrain_type;
            if (type == 6)
                m_terrainInfo.terrain[i].avoid_hot_spots = 0;
            else if (type == 10 || type == 13)
                m_terrainInfo.terrain[i].avoid_hot_spots = 2;
        }
    }
    FUN_0044a090(g_debuggingLog, "Random Map terrain initilization, rand: %d", debug_rand(__FILE__, __LINE__)); // :304
}

// 0x601570
bool TRIBE_RMM_Database_Controller::clearMap()
{
    RGE_RMM_Database_Controller::clearMap();
    return true;
}

// 0x601580
bool TRIBE_RMM_Database_Controller::setupMap(RGE_Map *map, BaseWorld *world, unsigned char mapType, int playerCount,
                                             char keepPlayerOrder)
{
    keepPlayerOrder = g_game->getGameOptions().pointer->mRandomizePositions == 0;
    RGE_RMM_Database_Controller::setupMap(map, world, mapType, playerCount, keepPlayerOrder);
    return true;
}
