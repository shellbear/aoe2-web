// rmm_dbct.cpp: see rmm_dbct.h. The file runs from about 0x5f2250 (the
// constructor from text files; game/randommap/rmm_clif.cpp's comment counts
// it in that file's span) to the elevation's at 0x5f4130
// (game/randommap/rmm_elev.cpp). Reconstructed: the two constructors, the
// destructor, slots 1 to 8 and the lands' places (0x5f39a0).

// The text files are read with fopen and fscanf, which /sdl refuses without
// this.
#define _CRT_SECURE_NO_WARNINGS

#include "game/randommap/rmm_dbct.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "Decomp/Placeholders.h"
#include "engine/strings/strings.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/world/worldplayerbase.h"

// 0x5f2250
// 0.914 with the two lists' tests as `m_count >
// 0` first (ifflip).
// The 0x2c bytes from a map's +0x4 are a
// struct of their own, reached through one pointer as the executable does,
// and the lands' calloc branch is first: the files, the reads, their
// formats and order, the tests and the stores match the executable's; its
// frame is 0x10 bytes larger, the fscanf byte locals elsewhere and the
// maps' list's branches ordered otherwise (layout only). The
// maps' index is read into a one-element array (lever s).
// The maps' list (its count, then each map's number), then, when it has
// maps, each part file in turn, a missing one skipped: its count of maps,
// then for each the map's index and its parts (the lands' file the map's
// land counts and borders first). The elevations have no file.
RGE_RMM_Database_Controller::RGE_RMM_Database_Controller(const char *landsFile, const char *terrainsFile,
                                                         const char *objectsFile, const char *mapsFile)
    : RGE_Random_Map_Module(NULL, NULL, false)
{
    m_world = NULL;
    m_mapType = -1;
    m_playerCount = 0;
    FILE *file = fopen(mapsFile, "r");
    if (file != NULL) {
        fscanf(file, " %d", &m_mapCount);
        if (m_mapCount > 0) {
            m_maps = (RGE_Random_Map_Info *)calloc(m_mapCount, 0x48);
            for (int i = 0; i < m_mapCount; i++)
                fscanf(file, "%d", &m_maps[i].m_mapId);
            fclose(file);
        } else {
            m_maps = NULL;
            fclose(file);
        }
    } else {
        m_maps = NULL;
        m_mapCount = 0;
    }
    if (m_mapCount <= 0) {
        m_mapCount = 0;
        m_maps = NULL;
        return;
    }
    int index[1];
    file = fopen(landsFile, "r");
    if (file != NULL) {
        int count;
        fscanf(file, "%d", &count);
        for (int i = 0; i < count; i++) {
            fscanf(file, "%d", index);
            RGE_Random_Map_Layout *layout = &m_maps[index[0]].m_layout;
            fscanf(file, "%d %d %d %d %d %d %d %d %d", &layout->m_lands.m_count, &layout->m_borders[0],
                   &layout->m_borders[1], &layout->m_borders[2], &layout->m_borders[3], &layout->m_borderUsage,
                   &layout->m_waterShape, &layout->m_baseTerrain, &layout->m_landCoverage);
            if (layout->m_lands.m_count > 0) {
                layout->m_lands.m_entries = calloc(layout->m_lands.m_count, 0x2c);
                for (int j = 0; j < layout->m_lands.m_count; j++) {
                    RGE_Random_Map_Land *land = &((RGE_Random_Map_Land *)layout->m_lands.m_entries)[j];
                    int b4, b10, b11, b1c, b1d;
                    fscanf(file, "%d %d %d %d %d %d %d %d %d %d %d %d", &land->m_landId, &b4, &land->m_area,
                           &land->m_baseSize, &b10, &b11, &land->m_x, &land->m_y, &b1c, &b1d, &land->m_radius,
                           &land->m_fade);
                    ((RGE_Random_Map_Land *)layout->m_lands.m_entries)[j].m_terrainType = (unsigned char)b4;
                    ((RGE_Random_Map_Land *)layout->m_lands.m_entries)[j].m_zone = (unsigned char)b10;
                    ((RGE_Random_Map_Land *)layout->m_lands.m_entries)[j].m_placementType = (unsigned char)b11;
                    ((RGE_Random_Map_Land *)layout->m_lands.m_entries)[j].m_landPercent = (unsigned char)b1c;
                    ((RGE_Random_Map_Land *)layout->m_lands.m_entries)[j].m_byPlayerFlag = (unsigned char)b1d;
                    ((RGE_Random_Map_Land *)layout->m_lands.m_entries)[j].m_clumpinessFactor = 8;
                }
            } else {
                layout->m_lands.m_entries = NULL;
            }
        }
        fclose(file);
    }
    file = fopen(terrainsFile, "r");
    if (file != NULL) {
        int count;
        fscanf(file, "%d", &count);
        for (int i = 0; i < count; i++) {
            fscanf(file, "%d", index);
            RGE_Random_Map_List *list = &m_maps[index[0]].m_terrains;
            fscanf(file, "%d", &list->m_count);
            if (list->m_count > 0) {
                list->m_entries = calloc(list->m_count, 0x18);
                for (int j = 0; j < list->m_count; j++) {
                    RGE_Random_Map_Terrain *terrain = &((RGE_Random_Map_Terrain *)list->m_entries)[j];
                    fscanf(file, "%d %d %d %d %d", &terrain->unk_0x0[0], &terrain->unk_0x0[1], &terrain->unk_0x0[2],
                           &terrain->unk_0x0[3], &terrain->unk_0x0[4]);
                    ((RGE_Random_Map_Terrain *)list->m_entries)[j].m_clumpinessFactor = 20;
                }
            } else {
                list->m_entries = NULL;
            }
        }
        fclose(file);
    }
    file = fopen(objectsFile, "r");
    if (file != NULL) {
        int count;
        fscanf(file, "%d", &count);
        for (int i = 0; i < count; i++) {
            fscanf(file, "%d", index);
            RGE_Random_Map_List *list = &m_maps[index[0]].m_objects;
            fscanf(file, "%d", &list->m_count);
            if (list->m_count > 0) {
                list->m_entries = calloc(list->m_count, 0x2c);
                for (int j = 0; j < list->m_count; j++) {
                    RGE_Random_Map_Object *object = &((RGE_Random_Map_Object *)list->m_entries)[j];
                    int b8, b9;
                    fscanf(file, "%d %d %d %d %d %d %d %d %d %d %d %d", &object->m_objectId, &object->m_hostTerrain, &b8, &b9,
                           &object->unk_0xc[0], &object->unk_0xc[1], &object->unk_0xc[2], &object->unk_0xc[3],
                           &object->unk_0xc[4], &object->unk_0xc[5], &object->unk_0xc[6], &object->unk_0xc[7]);
                    ((RGE_Random_Map_Object *)list->m_entries)[j].m_groupFlag = (unsigned char)b8;
                    ((RGE_Random_Map_Object *)list->m_entries)[j].m_scaleFlag = (unsigned char)b9;
                }
            } else {
                list->m_entries = NULL;
            }
        }
        fclose(file);
    }
}

// Result's assignment as the executable calls it here: out of line.
static Result &(Result::*const s_assignResult)(const Result &) = &Result::operator=;

// 0x5f2770
// 0.980: the executable calls Result's assignment
// out of line (0x45bac0) at every read; called here through a pointer to
// it (s_assignResult), which this compiler does not expand. What is left is
// registers and the layout pointer's slot (layout only).
// A module of no map. The maps' table, then each map's parts after it; the
// first failure stops the reading.
RGE_RMM_Database_Controller::RGE_RMM_Database_Controller(Result *result, Stream *infile)
    : RGE_Random_Map_Module(NULL, NULL, false)
{
    m_world = NULL;
    m_mapType = -1;
    m_playerCount = 0;
    (result->*s_assignResult)(infile->Read(&m_mapCount, 8));
    if (result->failure || m_mapCount <= 0)
        return;
    m_maps = (RGE_Random_Map_Info *)calloc(m_mapCount, 0x48);
    (result->*s_assignResult)(infile->Read(m_maps, m_mapCount * 0x48));
    if (result->failure)
        return;
    for (int i = 0; i < m_mapCount; i++) {
        RGE_Random_Map_Layout *layout[1] = {&m_maps[i].m_layout};
        RGE_Random_Map_List *terrains[1] = {&m_maps[i].m_terrains};
        RGE_Random_Map_List *objects = &m_maps[i].m_objects;
        RGE_Random_Map_List *elevations = &m_maps[i].m_elevations;
        (result->*s_assignResult)(infile->Read(layout[0], 0x2c));
        if (result->failure)
            return;
        if (layout[0]->m_lands.m_count > 0) {
            layout[0]->m_lands.m_entries = calloc(layout[0]->m_lands.m_count, 0x2c);
            (result->*s_assignResult)(infile->Read(layout[0]->m_lands.m_entries, layout[0]->m_lands.m_count * 0x2c));
            if (result->failure)
                return;
        }
        (result->*s_assignResult)(infile->Read(terrains[0], 8));
        if (result->failure)
            return;
        if (terrains[0]->m_count > 0) {
            terrains[0]->m_entries = calloc(terrains[0]->m_count, 0x18);
            (result->*s_assignResult)(infile->Read(terrains[0]->m_entries, terrains[0]->m_count * 0x18));
            if (result->failure)
                return;
        }
        (result->*s_assignResult)(infile->Read(objects, 8));
        if (result->failure)
            return;
        if (objects->m_count > 0) {
            objects->m_entries = calloc(objects->m_count, 0x2c);
            (result->*s_assignResult)(infile->Read(objects->m_entries, objects->m_count * 0x2c));
            if (result->failure)
                return;
        }
        (result->*s_assignResult)(infile->Read(elevations, 8));
        if (result->failure)
            return;
        if (elevations->m_count > 0) {
            elevations->m_entries = calloc(elevations->m_count, 0x18);
            (result->*s_assignResult)(infile->Read(elevations->m_entries, elevations->m_count * 0x18));
            if (result->failure)
                return;
        }
    }
}

// 0x5f2b60, 0x5f2c80 (deleting)
RGE_RMM_Database_Controller::~RGE_RMM_Database_Controller()
{
    if (m_mapCount > 0 && m_maps != NULL) {
        for (int i = 0; i < m_mapCount; i++) {
            if (m_maps[i].m_layout.m_lands.m_count > 0)
                free(m_maps[i].m_layout.m_lands.m_entries);
            if (m_maps[i].m_terrains.m_count > 0)
                free(m_maps[i].m_terrains.m_entries);
            if (m_maps[i].m_objects.m_count > 0)
                free(m_maps[i].m_objects.m_entries);
            if (m_maps[i].m_elevations.m_count > 0)
                free(m_maps[i].m_elevations.m_entries);
        }
        free(m_maps);
        m_mapCount = 0;
    }
}

// 0x5f2cb0
void RGE_RMM_Database_Controller::setupElevations()
{
    RGE_Random_Map_Info *map = &m_maps[m_mapType];
    int coverage = map->m_layout.m_landCoverage;
    m_elevationInfo.elevation_count = 4;
    m_elevationInfo.elevation[0].elevation = 1;
    m_elevationInfo.elevation[0].clumps = 10;
    m_elevationInfo.elevation[0].base_terrain_type = 0;
    m_elevationInfo.elevation[0].base_elevation = 0;
    m_elevationInfo.elevation[0].spacing = 2;
    int area = coverage * m_height * m_width / 100;
    m_elevationInfo.elevation[1].elevation = 2;
    m_elevationInfo.elevation[1].clumps = 8;
    m_elevationInfo.elevation[1].base_terrain_type = 0;
    m_elevationInfo.elevation[1].base_elevation = 1;
    m_elevationInfo.elevation[1].spacing = 1;
    m_elevationInfo.elevation[2].elevation = 3;
    m_elevationInfo.elevation[2].clumps = 6;
    m_elevationInfo.elevation[2].base_terrain_type = 0;
    m_elevationInfo.elevation[2].base_elevation = 2;
    m_elevationInfo.elevation[2].spacing = 1;
    m_elevationInfo.elevation[0].elevation_size = area * 10 / 100;
    m_elevationInfo.elevation[3].elevation = 4;
    m_elevationInfo.elevation[3].clumps = 4;
    m_elevationInfo.elevation[3].base_terrain_type = 0;
    m_elevationInfo.elevation[1].elevation_size = area * 8 / 100;
    m_elevationInfo.elevation[3].base_elevation = 3;
    m_elevationInfo.elevation[3].spacing = 1;
    m_elevationInfo.elevation[2].elevation_size = area * 6 / 100;
    int spot = 0;
    m_elevationInfo.elevation[3].elevation_size = area * 4 / 100;
    for (int i = 0; i < map->m_layout.m_lands.m_count; i++) {
#define LAND ((RGE_Random_Map_Land *)map->m_layout.m_lands.m_entries)[i]
        if (LAND.m_radius >= 0) {
            if (LAND.m_byPlayerFlag == 0) {
                m_elevationInfo.hot_spots[spot].x = m_landInfo.land[spot].x;
                m_elevationInfo.hot_spots[spot].y = m_landInfo.land[spot].y;
                m_elevationInfo.hot_spots[spot].radius = LAND.m_radius;
                m_elevationInfo.hot_spots[spot].fade = LAND.m_fade;
                spot++;
            } else {
                for (int player = 0; player < m_playerCount; player++) {
                    m_elevationInfo.hot_spots[spot].x = m_landInfo.land[spot].x;
                    m_elevationInfo.hot_spots[spot].y = m_landInfo.land[spot].y;
                    m_elevationInfo.hot_spots[spot].radius = LAND.m_radius;
                    m_elevationInfo.hot_spots[spot].fade = LAND.m_fade;
                    spot++;
                }
            }
        }
#undef LAND
    }
    m_elevationInfo.hot_spot_count = spot;
}

// 0x5f2f20
// 0.931 with the land count read once for two loops
// that only fill local arrays (lever eg on an index loop).
// The land count's ternary is written in the flipped sense (ifflip).
// The land's index, the bound, the counter and
// the land taken as one-element arrays (lever ag, arr3 --wide): the
// executable keeps each in a frame slot of its own.
// Same 0.878 (two attempts after the branches' order): the lands' calls
// (placeLands, the players' relations), the tests and the stores match in
// order; the executable lays the dealing's blocks out otherwise, walks the
// players and the lands' fields with pointers of its own and keeps the
// count in a frame slot (layout only).
// No stack cookie in the executable for the arrays (as getLocalPlayerIndex,
// game/settings/gameoptions.cpp): safebuffers keeps this build from adding
// one.
__declspec(safebuffers) void RGE_RMM_Database_Controller::setupLands(char keepPlayerOrder)
{
    RGE_Random_Map_Info *map = &m_maps[m_mapType];
    int area = m_width * m_height * map->m_layout.m_landCoverage / 100;
    int border = map->m_layout.m_waterShape;
#define LANDS ((RGE_Random_Map_Land *)map->m_layout.m_lands.m_entries)
    m_landInfo.land_count = 0;
    for (int i = 0; i < map->m_layout.m_lands.m_count; i++)
        m_landInfo.land_count += LANDS[i].m_byPlayerFlag != 0 ? m_playerCount : 1;
    int index[1] = {0};
    m_landInfo.base_terrain = (unsigned char)map->m_layout.m_baseTerrain;
    m_landInfo.wall_avoidance_line[0] = map->m_layout.m_borders[0];
    m_landInfo.wall_avoidance_line[1] = map->m_layout.m_borders[1];
    m_landInfo.wall_avoidance_line[2] = m_width - map->m_layout.m_borders[2];
    m_landInfo.wall_avoidance_line[3] = m_height - map->m_layout.m_borders[3];
    m_landInfo.wall_fade = (unsigned char)map->m_layout.m_borderUsage;
    for (int i = 0; i < map->m_layout.m_lands.m_count; i++) {
        if (LANDS[i].m_byPlayerFlag != 0) {
            placeLands(index[0], border, m_playerCount, &LANDS[i]);
            for (int player = 0; player < m_playerCount; player++) {
                RMM_Land_Info_Line *line = &m_landInfo.land[index[0]];
                line->terrain_type = LANDS[i].m_terrainType;
                line->area = LANDS[i].m_area;
                line->base_size = LANDS[i].m_baseSize;
                line->zone = LANDS[i].m_byPlayerFlag == 1 ? LANDS[i].m_zone : (unsigned char)player;
                line->land_size = LANDS[i].m_landPercent * area / (m_playerCount * 100);
                index[0]++;
                line->clumpiness_factor = LANDS[i].m_clumpinessFactor;
                line->wall_avoidance_line[0] = m_landInfo.wall_avoidance_line[0];
                line->wall_avoidance_line[1] = m_landInfo.wall_avoidance_line[1];
                line->wall_avoidance_line[2] = m_landInfo.wall_avoidance_line[2];
                line->wall_avoidance_line[3] = m_landInfo.wall_avoidance_line[3];
                line->wall_fade = m_landInfo.wall_fade;
            }
        } else {
            RMM_Land_Info_Line *line = &m_landInfo.land[index[0]];
            line->terrain_type = LANDS[i].m_terrainType;
            line->area = LANDS[i].m_area;
            line->base_size = LANDS[i].m_baseSize;
            line->zone = LANDS[i].m_zone;
            placeLands(index[0], border, 1, &LANDS[i]);
            line->land_size = LANDS[i].m_landPercent * area / 100;
            line->clumpiness_factor = LANDS[i].m_clumpinessFactor;
            line->wall_avoidance_line[0] = m_landInfo.wall_avoidance_line[0];
            line->wall_avoidance_line[1] = m_landInfo.wall_avoidance_line[1];
            index[0]++;
            line->wall_avoidance_line[2] = m_landInfo.wall_avoidance_line[2];
            line->wall_avoidance_line[3] = m_landInfo.wall_avoidance_line[3];
            line->wall_fade = m_landInfo.wall_fade;
        }
    }
#undef LANDS
    if (keepPlayerOrder == 0)
        return;
    // The lands nearest each land, in order (order[i]), and their squared
    // distances while they are sorted; the lands' groups of allies and the
    // groups' sizes.
    int order[8][8];
    int groups[8];
    int sizes[8];
    int values[8];
    for (int i = 0; i < m_landInfo.land_count; i++) {
        for (int j = 0, jCount = m_landInfo.land_count; j < jCount; j++)
            values[j] = (m_landInfo.land[i].y - m_landInfo.land[j].y) * (m_landInfo.land[i].y - m_landInfo.land[j].y)
                        + (m_landInfo.land[i].x - m_landInfo.land[j].x) * (m_landInfo.land[i].x - m_landInfo.land[j].x);
        for (int j = 0; j < m_landInfo.land_count; j++)
            order[i][j] = j;
        int sorted;
        do {
            sorted = 1;
            for (int k = 1; k < m_landInfo.land_count; k++) {
                if (values[k - 1] > values[k]) {
                    int value = values[k - 1];
                    values[k - 1] = values[k];
                    values[k] = value;
                    int land = order[i][k - 1];
                    order[i][k - 1] = order[i][k];
                    order[i][k] = land;
                    sorted = 0;
                }
            }
        } while (sorted == 0);
    }
    for (int i = 0; i < m_landInfo.land_count; i++)
        groups[i] = -1;
    int groupCount = 0;
    for (int i = 0; i < m_landInfo.land_count; i++) {
        if (groups[i] == -1) {
            groups[i] = groupCount;
            sizes[groupCount] = 1;
            for (int j = 0; j < m_landInfo.land_count; j++) {
                if (m_world->m_players[i + 1]->getRelation(WorldPlayerIndexIncludingGaia(j + 1)) == 0) {
                    sizes[groupCount]++;
                    groups[j] = groupCount;
                }
            }
            groupCount++;
        }
    }
    // Now the group each land is dealt to (values).
    for (int i = 0; i < m_landInfo.land_count; i++)
        values[i] = -1;
    // TODO(decomp): the farthest free land keeps the last one found when
    // none is free, and the land given up the last one taken, as the
    // executable has them.
    int given = 0;
    int farthest;
    for (int group = 0; group < groupCount; group++) {
        int count = m_landInfo.land_count;
        int first;
        for (first = 0; first < count; first++) {
            if (values[first] == -1)
                break;
        }
        int extra = 0;
        int placed = 0;
        while (placed < sizes[group]) {
            int limit[1] = {extra + sizes[group]};
            int k[1];
            for (k[0] = 0; k[0] < limit[0]; k[0]++) {
                if (values[order[first][k[0]]] == -1) {
                    values[order[first][k[0]]] = group;
                    break;
                }
            }
            if (k[0] < limit[0]) {
                placed++;
                continue;
            }
            if (limit[0] < count)
                extra++;
            for (int m = count - 1; m >= 0; m--) {
                if (values[order[first][m]] == -1) {
                    farthest = order[first][m];
                    break;
                }
            }
            int taken[1] = {-1};
            for (int n = 0; n < count; n++) {
                int other = order[farthest][n];
                if (values[other] != group && values[other] > -1) {
                    taken[0] = values[other];
                    given = other;
                    for (int q = 0; q < extra + sizes[group]; q++) {
                        if (values[order[first][q]] == taken[0]) {
                            given = order[first][q];
                            break;
                        }
                    }
                    break;
                }
            }
            values[farthest] = taken[0];
            values[given] = -1;
            if (taken[0] >= 0) {
                for (int m = count - 1; m >= 0; m--) {
                    int *owner = &values[order[taken[0]][m]];
                    if (*owner == taken[0]) {
                        for (int r = 0; r < count; r++) {
                            int land = order[farthest][r];
                            if (values[land] == -1 && land != given) {
                                *owner = -1;
                                values[land] = taken[0];
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
    // The lands in their new order (sizes), and their places (groups and
    // values) handed out so.
    for (int i = 0, iCount = m_landInfo.land_count; i < iCount; i++)
        sizes[i] = -1;
    for (int i = 0; i < m_landInfo.land_count; i++) {
        for (int j = 0; j < m_landInfo.land_count; j++) {
            if (sizes[j] == -1 && groups[j] == values[i]) {
                sizes[j] = i;
                break;
            }
        }
    }
    for (int i = 0; i < m_landInfo.land_count; i++) {
        groups[i] = m_landInfo.land[sizes[i]].x;
        values[i] = m_landInfo.land[sizes[i]].y;
    }
    for (int i = 0; i < m_landInfo.land_count; i++) {
        m_landInfo.land[i].x = groups[i];
        m_landInfo.land[i].y = values[i];
    }
}

// 0x5f3630
// 0.88 (two attempts): the copies, the tests and their order match the
// executable's, which reads the map's lists' blocks again at each copy (the
// macros below say so); it indexes them from their start where this build
// biases its pointer (layout only).
void RGE_RMM_Database_Controller::setupObjects()
{
    RGE_Random_Map_Info *map = &m_maps[m_mapType];
    m_objectInfo.object_count = map->m_objects.m_count;
    for (int i = 0; i < map->m_objects.m_count; i++) {
#define OBJECT ((RGE_Random_Map_Object *)map->m_objects.m_entries)[i]
        m_objectInfo.objects[i].mObjId = OBJECT.m_objectId;
        m_objectInfo.objects[i].mObjId2 = OBJECT.m_hostTerrain;
        m_objectInfo.objects[i].group_flag = OBJECT.m_groupFlag;
        m_objectInfo.objects[i].scale_flag = OBJECT.m_scaleFlag;
        m_objectInfo.objects[i].object_number_per_group = OBJECT.unk_0xc[0];
        m_objectInfo.objects[i].object_number_variance = OBJECT.unk_0xc[1];
        m_objectInfo.objects[i].number_of_groups = OBJECT.unk_0xc[2];
        m_objectInfo.objects[i].mPlayerId = OBJECT.unk_0xc[4];
        m_objectInfo.objects[i].land_id = OBJECT.unk_0xc[5];
        m_objectInfo.objects[i].land_inner_radius = OBJECT.unk_0xc[6];
        m_objectInfo.objects[i].land_outer_radius = OBJECT.unk_0xc[7];
        m_objectInfo.objects[i].group_area = OBJECT.unk_0xc[3];
        m_objectInfo.objects[i].object_exlusion_zone = 1;
#undef OBJECT
    }
    m_objectInfo.land_count = m_landInfo.land_count;
    int entry = 0;
#define LANDS ((RGE_Random_Map_Land *)map->m_layout.m_lands.m_entries)
    int player = LANDS[0].m_byPlayerFlag != 0;
    for (int i = 0; i < m_landInfo.land_count; i++) {
        m_objectInfo.lands[i].x = m_landInfo.land[i].x;
        m_objectInfo.lands[i].y = m_landInfo.land[i].y;
        m_objectInfo.lands[i].id = LANDS[entry].m_landId;
        m_objectInfo.lands[i].player_id = player;
        if (player <= 0 || ++player <= m_playerCount) {
            if (player != 0)
                continue;
        } else {
            player = 0;
        }
        entry++;
        if (LANDS[entry].m_byPlayerFlag != 0)
            player = 1;
    }
#undef LANDS
}

// 0x5f37b0
// 0.976 with the share divided by 100 in float (divss
// by 100.0f), as the executable does; it was divided in double (the same
// sizes for every share below 5 million, measured).
void RGE_RMM_Database_Controller::setupTerrains()
{
    RGE_Random_Map_Info *map = &m_maps[m_mapType];
    int coverage = map->m_layout.m_landCoverage;
    int height = m_height;
    int width = m_width;
    m_terrainInfo.terrain_count = map->m_terrains.m_count;
    for (int i = 0; i < map->m_terrains.m_count; i++) {
#define TERRAIN ((RGE_Random_Map_Terrain *)map->m_terrains.m_entries)[i]
        m_terrainInfo.terrain[i].terrain_size =
            (int)((float)(TERRAIN.unk_0x0[0] * (coverage * height * width / 100)) / 100.0f);
        m_terrainInfo.terrain[i].terrain_type = TERRAIN.unk_0x0[1];
        m_terrainInfo.terrain[i].clumps = TERRAIN.unk_0x0[2];
        m_terrainInfo.terrain[i].base_terrain_type = TERRAIN.unk_0x0[4];
        m_terrainInfo.terrain[i].terrain_generated = 0;
        m_terrainInfo.terrain[i].spacing = TERRAIN.unk_0x0[3];
        m_terrainInfo.terrain[i].clumpiness_factor = TERRAIN.m_clumpinessFactor;
        m_terrainInfo.terrain[i].avoid_hot_spots = 1;
#undef TERRAIN
    }
    int spot = 0;
    for (int i = 0; i < map->m_layout.m_lands.m_count; i++) {
#define LAND ((RGE_Random_Map_Land *)map->m_layout.m_lands.m_entries)[i]
        if (LAND.m_radius >= 0) {
            if (LAND.m_byPlayerFlag == 0) {
                m_terrainInfo.hot_spots[spot].x = m_landInfo.land[spot].x;
                m_terrainInfo.hot_spots[spot].y = m_landInfo.land[spot].y;
                m_terrainInfo.hot_spots[spot].radius = LAND.m_radius;
                m_terrainInfo.hot_spots[spot].fade = LAND.m_fade;
                spot++;
            } else {
                for (int player = 0; player < m_playerCount; player++) {
                    m_terrainInfo.hot_spots[spot].x = m_landInfo.land[spot].x;
                    m_terrainInfo.hot_spots[spot].y = m_landInfo.land[spot].y;
                    m_terrainInfo.hot_spots[spot].radius = LAND.m_radius;
                    m_terrainInfo.hot_spots[spot].fade = LAND.m_fade;
                    spot++;
                }
            }
        }
#undef LAND
    }
    m_terrainInfo.hot_spot_count = spot;
}

// 0x5f39a0
// Same 0.944 (two attempts): the draws (lines 450 to 508), the log's calls
// and arguments, the tests and the stores match in order; the executable
// keeps the map's sizes and twice the border in frame slots of their own
// (layout only).
void RGE_RMM_Database_Controller::placeLands(int first, int border, int count, RGE_Random_Map_Land *land)
{
    FUN_0044a090(g_debuggingLog, "********Random Map calc land start, rand: %d",
                 debug_rand(__FILE__, __LINE__)); // :450
    float spacing = (float)((m_width - border * 2) / sqrt((double)count));
    if (count > 3 && count < 7)
        spacing *= 0.9f;
    else if (count >= 7)
        spacing *= 0.8f;
    float nearest = spacing * spacing;
    int halfWidth = m_width / 2;
    int halfHeight = m_height / 2;
    int left = (int)(halfWidth - spacing * 0.9);
    int top = (int)(halfHeight - spacing * 0.9);
    int right = (int)(spacing * 0.9 + halfWidth);
    int bottom = (int)(spacing * 0.9 + halfHeight);
    if (left <= border)
        left = border + 1;
    if (top <= border)
        top = border + 1;
    if (right >= m_width - border - 1)
        right = m_width - border - 2;
    if (bottom >= m_height - border - 1)
        bottom = m_height - border - 2;
    switch (land->m_placementType) {
    case 0:
        FUN_0044a090(g_debuggingLog, "********Random Map calc land end (point1) ");
        for (int i = first; i < first + count; i++) {
            m_landInfo.land[i].x = debug_rand(__FILE__, __LINE__) * (m_width - border * 2) / 0x7fff + border; // :484
            m_landInfo.land[i].y = debug_rand(__FILE__, __LINE__) * (m_height - border * 2) / 0x7fff + border; // :485
        }
        break;
    case 1:
        FUN_0044a090(g_debuggingLog, "********Random Map calc land end (point2) ");
        for (int i = first; i < first + count; i++) {
            m_landInfo.land[i].x = land->m_x;
            m_landInfo.land[i].y = land->m_y;
        }
        break;
    case 2:
        FUN_0044a090(g_debuggingLog, "********Random Map calc land end (point3) ");
        for (int i = first; i < first + count;) {
            int x = debug_rand(__FILE__, __LINE__) * (m_width - border * 2) / 0x7fff + border; // :507
            int y = border + debug_rand(__FILE__, __LINE__) * (m_height - border * 2) / 0x7fff; // :508
            if (x > left && x < right && y > top && y < bottom)
                continue;
            int j;
            for (j = first; j < i; j++) {
                int dx = x - m_landInfo.land[j].x < 0 ? m_landInfo.land[j].x - x : x - m_landInfo.land[j].x;
                int dy = y - m_landInfo.land[j].y < 0 ? m_landInfo.land[j].y - y : y - m_landInfo.land[j].y;
                if ((float)(dy * dy + dx * dx) <= nearest)
                    break;
            }
            if (j < i) {
                if (j == i - 1) {
                    m_landInfo.land[j].y = y;
                    m_landInfo.land[j].x = x;
                    FUN_0044a090(g_debuggingLog, "********Random Map calc land xy player %d (%d, %d)", j, x, y);
                }
                continue;
            }
            m_landInfo.land[i].x = x;
            m_landInfo.land[i].y = y;
            FUN_0044a090(g_debuggingLog, "********Random Map calc land xy player %d (%d, %d)", i, x, y);
            i++;
        }
        break;
    }
    FUN_0044a090(g_debuggingLog, "********Random Map calc land end, rand:");
}

// 0x5f3dd0
bool RGE_RMM_Database_Controller::clearMap()
{
    RMM_Module_Node *node = m_modules;
    m_world = NULL;
    m_mapType = -1;
    m_playerCount = 0;
    while (node != NULL) {
        if (node->m_module != NULL) {
            delete node->m_module;
            node = m_modules;
        }
    }
    freeTileTables();
    setMap(NULL);
    return false;
}

// 0x5f3e20
// Slot 1: the four modules of the map's parts made for this map, each run
// by this one with its settings (the terrains', the lands', the objects'
// in the world, clearing the map first, and the elevation's), then the
// base's run of them.
Result RGE_RMM_Database_Controller::generate()
{
    new RGE_RMM_Terrain_Generator(m_map, this, &m_terrainInfo);
    new RGE_RMM_Land_Generator(m_map, this, &m_landInfo);
    new RGE_RMM_Object_Generator(m_map, this, m_world, &m_objectInfo, true);
    new RGE_RMM_Elevation_Generator(m_map, this, &m_elevationInfo);
    return RGE_Random_Map_Module::generate();
}

// 0x5f3f90
bool RGE_RMM_Database_Controller::setupMap(RGE_Map *map, BaseWorld *world, unsigned char mapType, int playerCount,
                                           char keepPlayerOrder)
{
    m_world = world;
    m_mapType = mapType;
    m_playerCount = playerCount;
    setMap(map);
    makeTileTables();
    setupLands(keepPlayerOrder);
    setupTerrains();
    setupObjects();
    setupElevations();
    return true;
}

// 0x5f3fe0
String RGE_RMM_Database_Controller::getName()
{
    return String("RGE_RMM_Database_Controller");
}
