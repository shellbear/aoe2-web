// rmm_obj.cpp: see rmm_obj.h. The file's own code starts with the
// generator's constructor (0x5f6870), behind the instances of the log's
// template for its lines (0x5f5c60 to 0x5f6770: 0x5f6770 is std::vector's
// copy of a restriction), and runs to about 0x5f8a50.
//

#include "game/randommap/rmm_obj.h"

#include <stdlib.h>

#include "Decomp/Placeholders.h"
#include "game/baseworld.h"
#include "game/world/worldplayer.h"
#include "game/basegame.h"
#include "game/dlc/civilization.h"
#include "m_s_obj.h"
#include "map.h"
#include "zonemap.h"

// 0x5f6870
RGE_RMM_Object_Generator::RGE_RMM_Object_Generator(RGE_Map *map, void *unk, BaseWorld *world, RMM_Object_Info *info,
                                                   bool clearMap)
    : RGE_Random_Map_Module(map, unk, true)
{
    m_terrainFlags.resize(map->m_terrainTypes.end() - map->m_terrainTypes.begin());
    m_world = world;
    if (info != NULL) {
        m_info = *info;
    } else {
        m_info.object_count = 0;
        m_info.land_count = 0;
    }
    m_priority = 3.0f;
    m_zoneMap = NULL;
    m_clearMap = clearMap;
    m_regionMaps = new TerrainRegionMaps(m_world);
    m_regionMaps->addFor(m_world->m_players[0]->m_masterObjects[0x53]);
    m_walls = NULL;
}

// 0x5f6a70, 0x5f6b50 (deleting)
RGE_RMM_Object_Generator::~RGE_RMM_Object_Generator()
{
    delete m_regionMaps;
    // TODO(decomp): the walls are walked as many as the first one (Gaia's)
    // has segments, none, so the players' segments are not let go of.
    if (m_walls != NULL) {
        for (int i = 0; i < m_walls->m_count; i++) {
            while (m_walls[i].m_segments != NULL) {
                TerrainWallSegment *segment = m_walls[i].m_segments;
                TerrainWallSegment *next = segment->m_next;
                delete segment;
                m_walls[i].m_segments = next;
            }
        }
        delete[] m_walls;
    }
}

// 0x5f6b80
void RGE_RMM_Object_Generator::add_object(int id, int count, int x, int y, int innerRadius, int outerRadius,
                                          WorldPlayerIndexIncludingGaia player, int unk)
{
    m_info.objects[m_info.object_count].mObjId = id;
    m_info.objects[m_info.object_count].mObjId2 = -1;
    m_info.objects[m_info.object_count].group_flag = 0;
    m_info.objects[m_info.object_count].scale_flag = 0;
    m_info.objects[m_info.object_count].object_number_per_group = 1;
    m_info.objects[m_info.object_count].object_number_variance = 1;
    m_info.objects[m_info.object_count].number_of_groups = count;
    m_info.objects[m_info.object_count].group_area = 2;
    m_info.objects[m_info.object_count].mPlayerId = player.m_value;
    m_info.objects[m_info.object_count].land_id = m_info.land_count;
    m_info.objects[m_info.object_count].land_inner_radius = innerRadius;
    m_info.objects[m_info.object_count].land_outer_radius = outerRadius;
    m_info.objects[m_info.object_count].object_exlusion_zone = unk;
    m_info.objects[m_info.object_count].personal_exclusion_zone = 0;
    m_info.objects[m_info.object_count].zone_edge_distance = 0;
    m_info.lands[m_info.land_count].x = x;
    m_info.lands[m_info.land_count].y = y;
    m_info.lands[m_info.land_count].id = m_info.land_count;
    m_info.lands[m_info.land_count].player_id = player.m_value;
    m_info.object_count++;
    m_info.land_count++;
}

// 0x5f6d40
bool RGE_RMM_Object_Generator::isZoneAround(int x, int y, int radius, int diagonal)
{
    if (m_zoneMap == NULL || radius < 1 || diagonal < 0)
        return true;
    unsigned char zone = zoneAt(x, y);
    if (zoneAt(x, y - radius) == zone && zoneAt(x + diagonal, y - diagonal) == zone && zoneAt(x + radius, y) == zone
        && zoneAt(x + diagonal, y + diagonal) == zone && zoneAt(x, y + radius) == zone
        && zoneAt(x - diagonal, y + diagonal) == zone && zoneAt(x - radius, y) == zone
        && zoneAt(x - diagonal, y - diagonal) == zone)
        return true;
    return false;
}

// 0x5f6e40
Result RGE_RMM_Object_Generator::generate()
{
    if (m_clearMap)
        m_map->setTerrainRect(m_world->m_players[0].get(), m_world, 0, 0, (unsigned short)(m_width - 1), (unsigned short)(m_height - 1),
                            1, 0, 0);
    int tiles = m_height * m_width;
    unsigned char *flags = m_tileFlags;
    for (int i = 0; i < tiles; i++)
        flags[i] = 1;
    clearTileInfo();
    for (unsigned int i = 0; i < m_terrainFlags.size(); i++)
        m_terrainFlags[i] = 0;
    for (int i = 0; i < m_info.object_count; i++)
        create_objects(&m_info.objects[i]);
    return Result();
}

// 0x5f6f70
// 0.932 with the land's index logged as a temporary,
// `+index`, which drops the stack cookie this build gave the function; the
// executable passes the named index's own address and has no cookie, not
// understood. The calls, tests and their order match; frame slots differ.
// The log reads the land through a pointer walked along (0.900
// with an index).
void RGE_RMM_Object_Generator::create_objects(RMM_Object_Line *line)
{
    if (g_syncLogger->FUN_0076bc60(13))
        g_syncLogger->FUN_005f5c60(__FILE__, __LINE__, 13, // :161
                                   "create objects: obj-id: %d, group-flag: %d, num-of-groups: %d, land-id: %d",
                                   line->mObjId, line->group_flag, line->number_of_groups, line->land_id);
    if (line->scale_flag == 1) {
        int groups = m_height * m_width * line->number_of_groups / 10000;
        if (groups < 1)
            groups = 1;
        line->number_of_groups = groups;
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_005acf60(__FILE__, __LINE__, 13, "^scale map size - numGroups=%d", // :171
                                       line->number_of_groups);
    } else if (line->scale_flag == 2) {
        int groups = ((int)m_world->m_players.size() - 1) * line->number_of_groups;
        if (groups < 1)
            groups = 1;
        line->number_of_groups = groups;
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_005acf60(__FILE__, __LINE__, 13, "^scale player num - numGroups=%d", // :181
                                       line->number_of_groups);
    }
    if (line->land_id >= 0) {
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_005acf60(__FILE__, __LINE__, 13, "land_id=%d", line->land_id); // :189
        RMM_Object_Land *land = m_info.lands;
        for (int index = 0; index < m_info.land_count; index++, land++) {
            if (m_info.lands[index].id == line->land_id) {
                if (g_syncLogger->FUN_0076bc60(13))
                    g_syncLogger->FUN_005f60e0(
                        __FILE__, __LINE__, 13, // :195
                        "place_land_objects(info_line, info.lands[index].x=%d, info.lands[index].y=%d, "
                        "info_line.land_inner_radius=%d, info_line.land_outer_radius=%d, index=%d",
                        land->x, land->y, line->land_inner_radius, line->land_outer_radius, +index);
                place_land_objects(line, m_info.lands[index].x, m_info.lands[index].y, line->land_inner_radius,
                             line->land_outer_radius, index);
            }
        }
    } else if (line->land_id == -1) {
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, "ANYWHERE - place_objects(info_line)"); // :203
        place_objects(line);
    } else if (line->land_id == -2) {
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_005acf60(__FILE__, __LINE__, 13, "AVOIDLAND - place_objects(info_line, inner_radius=%d", // :210
                                       line->land_inner_radius);
        place_objects(line, line->land_inner_radius);
    }
}

// 0x5f71f0
unsigned char RGE_RMM_Object_Generator::zoneAt(int x, int y)
{
    if (x < 0)
        x = 0;
    else if (x > m_maxX)
        x = m_maxX;
    if (y < 0)
        y = 0;
    else if (y > m_maxY)
        y = m_maxY;
    return (unsigned char)m_zoneMap->getZone(x, y);
}

// 0x5f7240
void RGE_RMM_Object_Generator::gatherTiles(RMM_Tile_Info *list, int x, int y, int innerRadius, int outerRadius)
{
    list->m_next = NULL;
    list->m_prev = NULL;
    int left;
    int top;
    int right;
    int bottom;
    if (x < 0 || y < 0 || outerRadius < 0) {
        left = 0;
        top = 0;
        right = m_width - 1;
        bottom = m_height - 1;
    } else {
        left = x - outerRadius;
        top = y - outerRadius;
        right = x + outerRadius;
        bottom = y + outerRadius;
        if (left < 0)
            left = 0;
        if (top < 0)
            top = 0;
        if (right >= m_width)
            right = m_width - 1;
        if (bottom >= m_height)
            bottom = m_height - 1;
    }
    RMM_Tile_Info *last = list;
    for (int tileY = top; tileY <= bottom; tileY++) {
        for (int tileX = left; tileX <= right; tileX++) {
            if (m_tileFlagRows[tileY][tileX]) {
                RMM_Tile_Info *tile = &m_tileInfoRows[tileY][tileX];
                pushTile(last, tile);
                last = tile;
            }
        }
    }
    int width = right - left - 1;
    int height = bottom - top - 1;
    if (width > 1 && height > 1) {
        for (int count = width * height / 4; count > 0; count--) {
            int tileX = debug_rand(__FILE__, __LINE__) * width / 0x7fff + left; // :274
            int tileY = debug_rand(__FILE__, __LINE__) * height / 0x7fff + top; // :275
            if (m_tileFlagRows[tileY][tileX])
                pushTile(list, &m_tileInfoRows[tileY][tileX]);
        }
    }
}

// 0x5f7420
String RGE_RMM_Object_Generator::getName()
{
    return String("RGE_RMM_Object_Generator");
}

// 0x5f7490
// The inner radius is not read: the distance from the lands is the line's
// own (isNearLand).
void RGE_RMM_Object_Generator::place_objects(RMM_Object_Line *line, int innerRadius)
{
    int spacing = line->zone_edge_distance;
    int diagonal = spacing * 10 / 14;
    RMM_Tile_Info tiles;
    initTileList(&tiles);
    gatherTiles(&tiles, -1, -1, -1, -1);
    int playerIndex = line->mPlayerId;
    if (playerIndex <= -1)
        playerIndex = 0;
    WorldPlayer *player = m_world->m_players[playerIndex].get();
    RGE_Master_Static_Object *master = player->m_masterObjects[line->mObjId];
    m_zoneMap = m_map->m_mapZones->getZoneMap(m_world->m_terrainRestrictions[master->m_terrainRestriction], false,
                                              NULL);
    int count = line->number_of_groups;
    int tileX;
    int tileY;
    float value;
    while (popTile(&tiles, &tileX, &tileY, &value) && count > 0) {
        if (isZoneAround(tileX, tileY, spacing, diagonal)
            && (line->mObjId2 < 0 || m_tileRows[tileY][tileX].m_terrain == line->mObjId2)
            && !isNearLand(line, tileX, tileY)) {
            float objectX = (float)tileX;
            float objectY = (float)tileY;
            if (master->m_radiusX - (short)master->m_radiusX > 0.0f)
                objectX += 0.5f;
            if (master->m_radiusY - (short)master->m_radiusY > 0.0f)
                objectY += 0.5f;
            if (!master->checkPlacement(player, objectX, objectY, NULL, 0, 1, 1, 1, 0, 1, 0, 1)) {
                removeTilesAround(tileX, tileY, line->object_exlusion_zone);
                removeTilesAround(tileX, tileY, line->personal_exclusion_zone);
                switch (line->group_flag) {
                case 0:
                    player->createObject(line->mObjId, objectX, objectY, 0.0f, 1);
                    break;
                case 1:
                    placeScatteredGroup(line, tileX, tileY, player);
                    break;
                case 2:
                    placeClumpedGroup(line, tileX, tileY, player);
                    break;
                }
                setTileFlagsAround(tileX, tileY, line->object_exlusion_zone, 0, line->mObjId);
                count--;
            }
        }
    }
    detachTiles(&tiles);
}

// 0x5f7730
void RGE_RMM_Object_Generator::placeClumpedGroup(RMM_Object_Line *line, int x, int y, WorldPlayer *player)
{
    RMM_Tile_Info tiles;
    tiles.m_next = NULL;
    tiles.m_prev = NULL;
    initTileList(&tiles);
    pushTile(&tiles, &m_tileInfoRows[y][x]);
    int area = line->group_area;
    int left = x - area;
    int top = y - area;
    int right = x + area;
    int bottom = y + area;
    if (left < 0)
        left = 0;
    if (top < 0)
        top = 0;
    if (right >= m_width)
        right = m_width - 1;
    if (bottom >= m_height)
        bottom = m_height - 1;
    int variance = line->object_number_variance;
    int count = line->object_number_per_group
                + (debug_rand(__FILE__, __LINE__) * (variance * 2) / 0x7fff - variance); // :903
    if (count < 1)
        count = 1;
    int tileX;
    int tileY;
    float value;
    while (popTile(&tiles, &tileX, &tileY, &value) && count > 0) {
        float objectX = (float)tileX;
        float objectY = (float)tileY;
        RGE_Master_Static_Object *master = player->m_masterObjects[line->mObjId];
        if (master->m_radiusX - (short)master->m_radiusX > 0.0f)
            objectX += 0.5f;
        if (master->m_radiusY - (short)master->m_radiusY > 0.0f)
            objectY += 0.5f;
        master->adjustPlacement(&objectX, &objectY, m_world, 1);
        player->createObject(line->mObjId, objectX, objectY, 0.0f, 1);
        count--;
        m_tileFlagRows[tileY][tileX] = 0;
        if (tileX > left && !master->checkPlacement(player, objectX - 1.0f, objectY, NULL, 0, 1, 1, 1, 0, 1, 0, 1))
            insertTileSorted(&tiles, tileX - 1, tileY, 0.0f, (float)debug_rand(__FILE__, __LINE__)); // :930
        if (tileX < right && !master->checkPlacement(player, objectX + 1.0f, objectY, NULL, 0, 1, 1, 1, 0, 1, 0, 1))
            insertTileSorted(&tiles, tileX + 1, tileY, 0.0f, (float)debug_rand(__FILE__, __LINE__)); // :934
        if (tileY > top && !master->checkPlacement(player, objectX, objectY - 1.0f, NULL, 0, 1, 1, 1, 0, 1, 0, 1))
            insertTileSorted(&tiles, tileX, tileY - 1, 0.0f, (float)debug_rand(__FILE__, __LINE__)); // :938
        if (tileY < bottom && !master->checkPlacement(player, objectX, objectY + 1.0f, NULL, 0, 1, 1, 1, 0, 1, 0, 1))
            insertTileSorted(&tiles, tileX, tileY + 1, 0.0f, (float)debug_rand(__FILE__, __LINE__)); // :942
    }
    detachTiles(&tiles);
}

// 0x5f7b50
void RGE_RMM_Object_Generator::placeScatteredGroup(RMM_Object_Line *line, int x, int y, WorldPlayer *player)
{
    RMM_Tile_Info tiles;
    initTileList(&tiles);
    gatherTiles(&tiles, x, y, 0, line->group_area);
    int count = line->object_number_per_group;
    int variance = line->object_number_variance;
    count += debug_rand(__FILE__, __LINE__) * variance * 2 / 0x7fff - variance; // :835
    if (count < 1)
        count = 1;
    int tileX;
    int tileY;
    float value;
    while (popTile(&tiles, &tileX, &tileY, &value) && count > 0) {
        if (line->mObjId2 < 0 || m_tileRows[tileY][tileX].m_terrain == line->mObjId2) {
            float objectX = (float)tileX;
            RGE_Master_Static_Object *master = player->m_masterObjects[line->mObjId];
            float objectY = (float)tileY;
            if (master->m_radiusX - (short)master->m_radiusX > 0.0f)
                objectX += 0.5f;
            if (master->m_radiusY - (short)master->m_radiusY > 0.0f)
                objectY += 0.5f;
            if (!master->checkPlacement(player, objectX, objectY, NULL, 0, 1, 1, 1, 0, 1, 0, 1)) {
                player->createObject(line->mObjId, objectX, objectY, 0.0f, 1);
                count--;
            }
        }
    }
    detachTiles(&tiles);
}

// 0x5f7d50
// 0.916 with the logged values passed as temporaries (`+objectX`, `+objectY`, `+playerNumber`): a
// named local's address given to the log made this build add a frame cookie
// or slot the executable does not have.
// The calls, their arguments, the tests and their order match; the
// executable lays the frame out in other slots (the popped place, the list's
// head, the restriction's copy), and keeps a select (a cmovne) for a land's
// player that this build folds into a copy.
void RGE_RMM_Object_Generator::place_land_objects(RMM_Object_Line *line, int x, int y, int innerRadius,
                                                  int outerRadius, int index)
{
    int spacing = line->zone_edge_distance;
    int diagonal = spacing * 10 / 14;
    if (g_syncLogger->FUN_0076bc60(2))
        g_syncLogger->FUN_005f5e90(__FILE__, __LINE__, 2, // :603
                                   "placing land objs: obj-id:%d, group-fl:%d, pos:<%d,%d>, land-id:%d", line->mObjId,
                                   line->group_flag, x, y, index);
    int left = x - innerRadius;
    int top = y - innerRadius;
    int right = x + innerRadius;
    int bottom = y + innerRadius;
    if (left < 0)
        left = 0;
    if (top < 0)
        top = 0;
    if (right >= m_width)
        right = m_width - 1;
    if (bottom >= m_height)
        bottom = m_height - 1;
    RMM_Tile_Info tiles;
    initTileList(&tiles);
    gatherTiles(&tiles, x, y, innerRadius, outerRadius);
    int playerIndex = line->mPlayerId;
    if (playerIndex <= -1)
        playerIndex = m_info.lands[index].player_id != 0 ? m_info.lands[index].player_id : 0;
    WorldPlayer *player = m_world->m_players[playerIndex].get();
    // The scout of the three civilizations without horses (the Aztecs, the
    // Mayans and the Incas) is their own (object 751 for 448).
    bool replaced = false;
    if (line->mObjId == 0x1c0) {
        CivType civilization = player->m_civilization.pointer->m_id;
        if (civilization >= AZTEC_CIV && (civilization <= MAYAN_CIV || civilization == INCAS_CIV)) {
            line->mObjId = 0x2ef;
            replaced = true;
        }
    }
    RGE_Master_Static_Object *master = player->m_masterObjects[line->mObjId];
    // TODO(decomp): without a master, or for an object placed along a land
    // (class 27), a scout replaced above is not given back to the line.
    if (master == NULL) {
        detachTiles(&tiles);
        return;
    }
    if (master->m_objectClass == 0x1b) {
        placeWalls(line, innerRadius, outerRadius, playerIndex);
        m_zoneMap = NULL;
        detachTiles(&tiles);
        return;
    }
    std::vector<TerrainAccessibility> restriction = m_world->m_terrainRestrictions[master->m_terrainRestriction];
    unsigned char terrain = m_tileRows[y][x].m_terrain;
    if (restriction[terrain].m_value <= 0.0f)
        restriction[terrain].m_value = 1.0f;
    m_zoneMap = m_map->m_mapZones->getZoneMap(restriction, false, NULL);
    unsigned char zone = (unsigned char)m_zoneMap->getZone(x, y);
    int count = line->number_of_groups;
    if (line->mObjId == 0x53 && count == 1)
        count = (int)player->m_attributes[84];
    int tileX;
    int tileY;
    float value;
    while (popTile(&tiles, &tileX, &tileY, &value) && count > 0) {
        if (!isNearLand(line, tileX, tileY) && zone == m_zoneMap->getZone(tileX, tileY)
            && isZoneAround(tileX, tileY, spacing, diagonal)
            && (line->mObjId2 < 0 || m_tileRows[tileY][tileX].m_terrain == line->mObjId2)
            && (tileX <= left || tileX >= right || tileY <= top || tileY >= bottom)) {
            float objectX = (float)tileX;
            float objectY = (float)tileY;
            if (master->m_radiusX - (short)master->m_radiusX > 0.0f)
                objectX += 0.5f;
            if (master->m_radiusY - (short)master->m_radiusY > 0.0f)
                objectY += 0.5f;
            if (!master->checkPlacement(player, objectX, objectY, NULL, 0, 1, 1, 1, 1, 1, 0, 1)) {
                removeTilesAround(tileX, tileY, line->object_exlusion_zone);
                removeTilesAround(tileX, tileY, line->personal_exclusion_zone);
                switch (line->group_flag) {
                case 0: {
                    int id = line->mObjId;
                    if (id == 0x6d && player->m_attributes[82] > 0.0f && player->isComputer() == 0)
                        id = 0x1bc;
                    if (line->mObjId == 0x53 && debug_rand(__FILE__, __LINE__) > 0x3fff) // :759
                        id = 0x125;
                    if (g_syncLogger->FUN_0076bc60(2))
                        g_syncLogger->FUN_005f6560(__FILE__, __LINE__, 2, "placing obj: obj-id:%d, pos:<%.1f,%.1f>", // :764
                                                   line->mObjId, +objectX, +objectY);
                    player->createObject(id, objectX, objectY, 0.0f, 1);
                    break;
                }
                case 1:
                    if (g_syncLogger->FUN_0076bc60(2)) {
                        int playerNumber = player->m_index;
                        g_syncLogger->FUN_005f6330(__FILE__, __LINE__, 2, // :773
                                                   "placing obj group: obj-id:%d, pos:<%d,%d>, player:%d", line->mObjId,
                                                   tileX, tileY, +playerNumber);
                    }
                    placeScatteredGroup(line, tileX, tileY, player);
                    break;
                case 2:
                    placeClumpedGroup(line, tileX, tileY, player);
                    break;
                }
                setTileFlagsAround(tileX, tileY, line->object_exlusion_zone, 0, line->mObjId);
                count--;
            } else if (line->group_flag == 0 && tiles.m_next == NULL && master->m_id != 0x32 && master->m_id != 0x4a3) {
                // The last tile: a single object (but a farm) stands on it even
                // where it does not fit.
                removeTilesAround(tileX, tileY, line->object_exlusion_zone);
                player->createObject(line->mObjId, objectX, objectY, 0.0f, 1);
                setTileFlagsAround(tileX, tileY, line->object_exlusion_zone, 0, line->mObjId);
            }
        }
    }
    m_zoneMap = NULL;
    detachTiles(&tiles);
    if (replaced)
        line->mObjId = 0x1c0;
}

// 0x5f83a0
void RGE_RMM_Object_Generator::place_objects(RMM_Object_Line *line)
{
    int spacing = line->zone_edge_distance;
    int diagonal = spacing * 10 / 14;
    RMM_Tile_Info tiles;
    initTileList(&tiles);
    gatherTiles(&tiles, -1, -1, -1, -1);
    int playerIndex = line->mPlayerId;
    if (playerIndex <= -1)
        playerIndex = 0;
    WorldPlayer *player = m_world->m_players[playerIndex].get();
    RGE_Master_Static_Object *master = player->m_masterObjects[line->mObjId];
    m_zoneMap = m_map->m_mapZones->getZoneMap(m_world->m_terrainRestrictions[master->m_terrainRestriction], false,
                                              NULL);
    int count = line->number_of_groups;
    int tileX;
    int tileY;
    float value;
    while (popTile(&tiles, &tileX, &tileY, &value) && count > 0) {
        if (isZoneAround(tileX, tileY, spacing, diagonal)
            && (line->mObjId2 < 0 || m_tileRows[tileY][tileX].m_terrain == line->mObjId2)) {
            float objectX = (float)tileX;
            float objectY = (float)tileY;
            if (master->m_radiusX - (short)master->m_radiusX > 0.0f)
                objectX += 0.5f;
            if (master->m_radiusY - (short)master->m_radiusY > 0.0f)
                objectY += 0.5f;
            if (!master->checkPlacement(player, objectX, objectY, NULL, 0, 1, 1, 1, 0, 1, 0, 1)) {
                removeTilesAround(tileX, tileY, line->object_exlusion_zone);
                removeTilesAround(tileX, tileY, line->personal_exclusion_zone);
                switch (line->group_flag) {
                case 0:
                    player->createObject(line->mObjId, objectX, objectY, 0.0f, 1);
                    break;
                case 1:
                    placeScatteredGroup(line, tileX, tileY, player);
                    break;
                case 2:
                    placeClumpedGroup(line, tileX, tileY, player);
                    break;
                }
                setTileFlagsAround(tileX, tileY, line->object_exlusion_zone, 0, line->mObjId);
                count--;
            }
        }
    }
    detachTiles(&tiles);
}

// The gates of each kind (0xaadbfc to 0xaadc18): one master number for a
// stone wall's line (object 0x75) and one for the others', for a segment
// going up, down, across and along. Not reconstructed yet (another file's
// data).
extern const int DAT_00aadbfc;
extern const int DAT_00aadc00;
extern const int DAT_00aadc04;
extern const int DAT_00aadc08;
extern const int DAT_00aadc0c;
extern const int DAT_00aadc10;
extern const int DAT_00aadc14;
extern const int DAT_00aadc18;

// 0x5f8630
// 0.866 with the length's test `>= 4` first
// (ifflip),
// the owner and the run across
// as one-element arrays (lever ag, arr3 --wide).
// The calls, their arguments and the tests follow the executable's.
// It counts the gates through a pointer to the kind's byte where this build
// indexes them (a pointer here gets a stack cookie the executable does not
// have), and keeps its locals in the parameters' slots.
void RGE_RMM_Object_Generator::placeWalls(RMM_Object_Line *line, int innerRadius, int outerRadius, int player)
{
    unsigned char gates[4] = {0, 0, 0, 0};
    if (m_walls == NULL)
        m_walls = m_regionMaps->findFor(m_world->m_players[0]->m_masterObjects[0x53])
                      ->findWalls(innerRadius, outerRadius, true);
    WorldPlayer *owner[1] = {m_world->m_players[player].get()};
    int id = line->mObjId;
    if (m_walls == NULL || player <= 0)
        return;
    for (TerrainWallSegment *segment = m_walls[player].m_segments; segment != NULL; segment = segment->m_next) {
        if (!segment->m_onLand)
            continue;
        int x = segment->m_startX;
        int y = segment->m_startY;
        int across[1] = {x - segment->m_endX};
        int along = y - segment->m_endY;
        if (across[0] < 0)
            across[0] = -across[0];
        int length = segment->m_endY - y;
        if (along >= 0)
            length = along;
        if (across[0] > length)
            length = across[0];
        int skipped;
        if (length >= 4) {
            float gateX = (float)x;
            float gateY = (float)y;
            int kind;
            const int *gate;
            const int *stoneGate;
            if (y > segment->m_endY) {
                gateX += 2.0f;
                gateY -= 1.0f;
                kind = 0;
                gate = &DAT_00aadc0c;
                stoneGate = &DAT_00aadbfc;
            } else {
                if (x < segment->m_endX) {
                    gateX += 2.0f;
                    if (y >= segment->m_endY) {
                        gateY += 0.5f;
                        kind = 2;
                        gate = &DAT_00aadc14;
                        stoneGate = &DAT_00aadc04;
                        goto counted;
                    }
                    kind = 1;
                    gate = &DAT_00aadc10;
                    stoneGate = &DAT_00aadc00;
                } else {
                    gateX += 0.5f;
                    kind = 3;
                    gate = &DAT_00aadc18;
                    stoneGate = &DAT_00aadc08;
                }
                gateY += 2.0f;
            }
        counted:
            if (gates[kind] >= 2) {
                skipped = 0;
            } else {
                gates[kind]++;
                owner[0]->createObject(id == 0x75 ? *stoneGate : *gate, gateX, gateY, 0.0f, 1);
                skipped = 4;
            }
        } else {
            skipped = 0;
        }
        bool more;
        do {
            float atX = (float)x + 0.5f;
            float atY = (float)y + 0.5f;
            if (skipped > 0)
                skipped--;
            else
                owner[0]->createObject(line->mObjId, atX, atY, 0.0f, 1);
            int nextX = x < segment->m_endX ? x + 1 : x;
            more = x < segment->m_endX;
            if (segment->m_startY > segment->m_endY) {
                if (y > segment->m_endY)
                    more = true;
                y = y > segment->m_endY ? y - 1 : y;
            } else if (y < segment->m_endY) {
                y++;
                more = true;
            }
            x = nextX;
        } while (more);
    }
}

// 0x5f8880
// The base module's (see rmm_base.h); its code lies here.
void RGE_Random_Map_Module::removeTilesAround(int x, int y, int radius)
{
    int left = x - radius;
    int right = x + radius;
    int top = y - radius;
    int bottom = y + radius;
    if (left < 0)
        left = 0;
    if (right >= m_width)
        right = m_width - 1;
    if (bottom >= m_height)
        bottom = m_height - 1;
    if (top < 0)
        top = 0;
    for (int tileY = top; tileY <= bottom; tileY++) {
        for (int tileX = left; tileX <= right; tileX++)
            removeTile(&m_tileInfoRows[tileY][tileX]);
    }
}

// 0x5f8920
void RGE_RMM_Object_Generator::setTileFlagsAround(int x, int y, int radius, unsigned char flag, int objectId)
{
    int left = x - radius;
    int right = x + radius;
    int top = y - radius;
    int bottom = y + radius;
    std::vector<TerrainAccessibility> *restriction = NULL;
    if (radius > 0) {
        int players = m_world->m_players.size();
        for (int i = 0; i < players; i++) {
            RGE_Master_Static_Object *master = m_world->m_players[i]->m_masterObjects[objectId];
            if (master != NULL) {
                restriction = &m_world->m_terrainRestrictions[master->m_terrainRestriction];
                break;
            }
        }
        if (left < 0)
            left = 0;
        if (right >= m_width)
            right = m_width - 1;
        if (bottom >= m_height)
            bottom = m_height - 1;
        if (top < 0)
            top = 0;
        for (int tileY = top; tileY <= bottom; tileY++) {
            for (int tileX = left; tileX <= right; tileX++) {
                if (restriction != NULL && (*restriction)[m_tileRows[tileY][tileX].m_terrain].m_value > 0.0f)
                    m_tileFlagRows[tileY][tileX] = flag;
            }
        }
    }
}

// 0x5f8a50
// 0.962: both differences taken first, then each
// made positive with a ternary (the executable's cmovns); the tests and
// their order match, the executable keeps the radius in the argument's
// slot.
bool RGE_RMM_Object_Generator::isNearLand(RMM_Object_Line *line, int x, int y)
{
    int radius = line->land_inner_radius;
    if (radius > -1) {
        for (int i = 0; i < m_info.land_count; i++) {
            RMM_Object_Land &land = m_info.lands[i];
            int dy = y - land.y;
            int dx = x - land.x;
            dy = dy >= 0 ? dy : land.y - y;
            dx = dx >= 0 ? dx : land.x - x;
            if (dx < radius && dy < radius)
                return true;
        }
    }
    return false;
}
