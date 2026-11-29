// tvw_dmap.cpp: the game's map in the corner (tvw_dmap.h).
//
// Written here: the constructor, the drawing of the tiles (slot 52) and of
// the objects (slot 54) with what it calls, the marks (slot 56) and the
// mode's getter and setter, the mouse's releases (slots 39, 44) and the
// command modes on the map (0x86bbb0), the flares' start (0x869ef0) and
// the hotkeys to the last flares (0x86c340).

#include "tvw_dmap.h"

#include "colortable.h"
#include "comb_obj.h"
#include "command.h"
#include "dopl_obj.h"
#include "engine/core/timesystem.h"
#include "engine/render/drawarea.h"
#include "game/ai/unitaimodule.h"
#include "game/game.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "group.h"
#include "map.h"
#include "m_s_obj.h"
#include "obj_list.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "tmasterobject.h"
#include "tvw_main.h"
#include "tcommand.h"
#include "game/ui/gamescreen.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "game/comm/commhandler/commhandler.h"
#include "keptoutofline.h"

// Defined here: the colours of the map's marks (palette indexes).

// The selected objects' blink (0xab4b94) and the flares' (0xab4b95, then
// 0xddfb9c: nothing sets it, so it stays 0).
unsigned char g_mapBlinkColor = 0xff;
unsigned char g_mapFlareColor = 0xff;
unsigned char g_mapFlareBlinkColor;
// The resources, by their object's class (0xab4ba4 to 0xab4ba8): gold,
// stone, fish, food (bushes, animals, herdables) and relics.
unsigned char g_mapGoldColor = 67;   // 0xab4ba4
unsigned char g_mapStoneColor = 131; // 0xab4ba5
unsigned char g_mapFishColor = 169;  // 0xab4ba6
unsigned char g_mapFoodColor = 169;  // 0xab4ba7
unsigned char g_mapRelicColor = 255; // 0xab4ba8

// 0x869c40
TRIBE_Diamond_Map_View::TRIBE_Diamond_Map_View(Panel *parent) : RGE_Diamond_Map_View(parent)
{
    m_blinkTime = 0;
    m_blinkOn = 0;
    m_mode = 0;
    m_flareStep = 0;
    unk_0x1b0 = false;
    m_lastFlareEntry = -1;
    unk_0x1c9[0] = 0;
    unk_0x1c9[1] = 0;
    m_flaresWrapped = false;
    unk_0x1c0 = 0;
    unk_0x1c4 = 0;
    unk_0x1c8 = false;
    for (int i = 0; i < 5; i++) {
        m_flareActive[i] = 0;
        m_flareTime[i] = 0;
        m_flareObjectId[i] = 0;
        m_flareX[i] = 0;
        m_flareY[i] = 0;
        m_flareZ[i] = 0;
    }
    m_visibleTiles = 0;
    m_visibleWidth = 0;
}

// 0x869ef0
void TRIBE_Diamond_Map_View::markFlare(RGE_Static_Object *flare, int follow)
{
    if (flare == NULL)
        return;
    if (follow != 0)
        m_world->m_commands->followCommand(flare->m_id, -1, -1.0f, -1.0f);
    if (m_lastFlareEntry != -1 && m_flareActive[m_lastFlareEntry] == 1 && m_flareObjectId[m_lastFlareEntry] == flare->m_id) {
        m_flareTime[m_lastFlareEntry] = TimeSystem::GetMilliseconds();
        m_flareX[m_lastFlareEntry] = flare->m_x;
        m_lastFlareX = m_flareX[m_lastFlareEntry];
        m_flareY[m_lastFlareEntry] = flare->m_y;
        m_lastFlareY = m_flareY[m_lastFlareEntry];
        m_flareZ[m_lastFlareEntry] = flare->m_z;
        m_lastFlareZ = m_flareZ[m_lastFlareEntry];
        unk_0x1c9[1] = (unsigned char)m_lastFlareEntry;
        return;
    }
    m_flareX[unk_0x1c9[0]] = flare->m_x;
    m_lastFlareX = m_flareX[unk_0x1c9[0]];
    m_flareY[unk_0x1c9[0]] = flare->m_y;
    m_lastFlareY = m_flareY[unk_0x1c9[0]];
    m_flareZ[unk_0x1c9[0]] = flare->m_z;
    m_lastFlareZ = m_flareZ[unk_0x1c9[0]];
    m_flareTime[unk_0x1c9[0]] = TimeSystem::GetMilliseconds();
    m_flareObjectId[unk_0x1c9[0]] = flare->m_id;
    m_flareActive[unk_0x1c9[0]] = 1;
    unsigned char entry = unk_0x1c9[0];
    unk_0x1c9[1] = entry;
    m_lastFlareEntry = entry;
    unk_0x1c9[0] = entry + 1;
    if ((unsigned char)(entry + 1) >= 5) {
        m_flaresWrapped = true;
        unk_0x1c9[0] = 0;
    }
}

// 0x86a0b0
// 0.898: the same tests; the executable loads both members before the
// object's place (the members read into locals first, 0.898, and
// through an inline helper taking them last, 0.816: layout only).
void TRIBE_Diamond_Map_View::countUnexplored(RGE_Static_Object *object)
{
    if (m_plotted != 0 && (m_visibleTiles[m_visibleWidth * (int)object->m_y + (int)object->m_x] & g_mapExploredMask) == 0
        && (object->m_master->m_masterType < 0x32 || static_cast<RGE_Combat_Object *>(object)->m_multiUnifiedPoints == 0))
        g_mapNotFogTiles++;
}

// 0x86a110
void TRIBE_Diamond_Map_View::drawBlinking(RGE_Static_Object *object, unsigned char color, unsigned char unused,
                                          unsigned char blinkColor)
{
    UnitAIModule *ai = object->getUnitAI();
    if (ai != NULL) {
        int order = ai->getOrder();
        if (order != -1 && order == 700)
            color = m_blinkOn == 0 ? color : blinkColor;
    } else if (object->m_unitGroupId != -1) {
        BUnitGroup *group = object->m_owner->m_world->getUnitGroup(object->m_unitGroupId);
        if (group != NULL) {
            if (group->m_currentCommand != 9)
                return;
            drawObject(object, m_blinkOn != 0 ? blinkColor : color, m_blinkOn != 0 ? blinkColor : color, 0);
            return;
        }
    }
    drawObject(object, color, color, 0);
}

// 0x86a1b0
// Each flare's square: framed in black, in a colour from 0x47 down to 0x42
// as it shrinks; none after 2.4 seconds.
void TRIBE_Diamond_Map_View::drawFlares()
{
    for (int i = 0; i < 5; i++) {
        if (m_flareActive[i] == 0)
            continue;
        int x = (int)m_flareX[i];
        int y = (int)m_flareY[i];
        int line = m_mapWidth - x - 1 + y;
        short along = (short)(x < y ? x : y);
        float position = m_lines[line].m_ratio < 1.0f ? along * m_lines[line].m_ratio
                                                      : along * m_lines[line].m_pixelsPerTile;
        short first = m_lines[line].m_first;
        short pixelX = m_rows[first].m_start + (short)m_rect.x + (short)position;
        short pixelY = unk_0x170.first + (short)m_rect.y + first;
        unsigned long age = TimeSystem::GetMilliseconds() - m_flareTime[i];
        if (age < 700) {
            m_renderArea->DrawRect(pixelX - 15, pixelY - 15, pixelX + 17, pixelY + 17, 0);
            m_renderArea->DrawRect(pixelX - 16, pixelY - 16, pixelX + 16, pixelY + 16, 0x47);
        } else if (age < 1000) {
            m_renderArea->DrawRect(pixelX - 10, pixelY - 10, pixelX + 12, pixelY + 12, 0);
            m_renderArea->DrawRect(pixelX - 11, pixelY - 11, pixelX + 11, pixelY + 11, 0x46);
        } else if (age < 1300) {
            m_renderArea->DrawRect(pixelX - 7, pixelY - 7, pixelX + 9, pixelY + 9, 0);
            m_renderArea->DrawRect(pixelX - 8, pixelY - 8, pixelX + 8, pixelY + 8, 0x45);
        } else if (age < 1600) {
            m_renderArea->DrawRect(pixelX - 5, pixelY - 5, pixelX + 7, pixelY + 7, 0);
            m_renderArea->DrawRect(pixelX - 6, pixelY - 6, pixelX + 6, pixelY + 6, 0x44);
        } else if (age < 1900) {
            m_renderArea->DrawRect(pixelX - 3, pixelY - 3, pixelX + 5, pixelY + 5, 0);
            m_renderArea->DrawRect(pixelX - 4, pixelY - 4, pixelX + 4, pixelY + 4, 0x43);
        } else if (age < 2400) {
            m_renderArea->DrawRect(pixelX - 1, pixelY - 1, pixelX + 3, pixelY + 3, 0);
            m_renderArea->DrawRect(pixelX - 2, pixelY - 2, pixelX + 2, pixelY + 2, 0x42);
        }
    }
}

// 0x86a420
// Each stroke four pixels wide, its rightmost black.
void TRIBE_Diamond_Map_View::drawCross(short x, short y, unsigned char color, short size)
{
    int line = m_mapWidth - x + y;
    short along = x < y ? x : y;
    float position = m_lines[line - 1].m_ratio < 1.0f ? along * m_lines[line - 1].m_ratio
                                                      : along * m_lines[line - 1].m_pixelsPerTile;
    short first = m_lines[line - 1].m_first;
    short pixelX = m_rows[first].m_start + (short)m_rect.x + (short)position;
    short pixelY = unk_0x170.first + (short)m_rect.y + first;
    int bottom = (short)(pixelY + size);
    int top = (short)(pixelY - size);
    int right = (short)(pixelX + size);
    int left = (short)(pixelX - size);
    m_renderArea->DrawLine(left + 2, top, right + 2, bottom, 0);
    m_renderArea->DrawLine(left + 1, top, right + 1, bottom, color);
    m_renderArea->DrawLine(left, top, right, bottom, color);
    m_renderArea->DrawLine(left - 1, top, right - 1, bottom, color);
    m_renderArea->DrawLine(right + 2, top, left + 2, bottom, 0);
    m_renderArea->DrawLine(right + 1, top, left + 1, bottom, color);
    m_renderArea->DrawLine(right, top, left, bottom, color);
    m_renderArea->DrawLine(right - 1, top, left - 1, bottom, color);
}

// 0x86a5d0
// A building not yet started (state 0, no time to make it) is marked only
// for a player allied both ways with the viewed one. The colour blinks
// for the player's objects of pass 4 (with their owner's) and for the
// flares of pass 100. A wonder (0x114) gets the largest mark, and so does
// a building of 0x68 whose +0x228 is above 0 while the world's +0x29b is
// set.
void TRIBE_Diamond_Map_View::plot_object(short x, short y, unsigned char color, short size,
                                         RGE_Static_Object *object)
{
    if (object->m_state == 0 && object->m_master->m_masterType == 80
        && static_cast<TRIBE_Building_Object *>(object)->m_buildPoints == 0.0f) {
        if (!object->m_owner->isAllyOf(g_game->getViewedPlayer()))
            return;
        if (!g_game->getViewedPlayer()->isAllyOf(object->m_owner))
            return;
    }
    m_plotted++;
    if (m_drawPass == 4) {
        if (m_blinkOn != 0)
            color = (unsigned char)object->m_owner->m_displayColor->m_minimapColor;
        else
            color = g_mapBlinkColor;
    } else if (m_drawPass == 100) {
        color = m_blinkOn != 0 ? g_mapFlareBlinkColor : g_mapFlareColor;
    }
    short masterId = object->m_master->m_id;
    short markSize = masterId == 0x114 ? 4 : size;
    if (m_world->unk_0x29b && masterId == 0x68 && static_cast<TRIBE_Building_Object *>(object)->m_relicCount > 0)
        markSize = 4;
    RGE_Diamond_Map::plot_object(x, y, color, markSize, object);
}

// 0x86a6f0
// In passes: Gaia's objects (the resources, by the map's mode), the
// flares, each other player's then the viewed player's own (its units,
// in mode 0 its +0x1c list, its objects: by the map's mode and the
// player's relation), the viewed player's selection (and the gather
// points of those that have one), its objects that ask for it (slot 66)
// and every player's flares (their crosses blinking through three
// colours). The blink changes every third of a second.
// 0.889: the calls, tests and stores match in order; the compiler shares
// the resource cases' blocks between the modes 0 and 2 and lays the colour
// tables out in another order on the stack. The executable tests
// the gaia pass's mode 1 apart, though it leads where the default does
// (this build drops the test; `continue` there would skip countUnexplored).
// TODO(decomp): the colours of mode 1 are looked for in three tables the
// compiler unrolled (its loop kept their copies on the stack); the light
// one is passed where 0x86a110 does not read it.
// The flares' class test as a switch, the executable's subtraction
// ladder (0.893).
void TRIBE_Diamond_Map_View::draw_objects()
{
    int playerColors[8] = {242, 36, 241, 243, 133, 252, 84, 251};
    int lightColors[8] = {23, 35, 51, 67, 131, 114, 82, 98};
    int darkColors[8] = {17, 34, 51, 64, 128, 113, 80, 97};
    unsigned char shade = 0;
    unsigned char color = 0;
    int dark = 0;
    int light = 0;
    unsigned long now = TimeSystem::GetMilliseconds();
    if (now - m_blinkTime >= 333) {
        m_blinkTime = now;
        m_flareStep = (m_flareStep + 1) % 3;
        m_blinkOn = 1;
    } else {
        m_blinkOn = 0;
    }
    if (m_renderArea->Lock("diam_map_view::draw_objects") == NULL)
        return;

    RGE_Player_Object_List *gaiaObjects = m_world->m_players[0]->m_objects;
    int gaiaCount = gaiaObjects->m_count;
    RGE_Static_Object **gaiaList = gaiaObjects->m_list;
    m_drawPass = 1;
    m_visibleTiles = m_map->m_unifiedVisMap->m_tiles;
    m_visibleWidth = m_map->m_unifiedVisMap->m_width;
    for (int i = 0; i < gaiaCount; i++) {
        RGE_Static_Object *object = gaiaList[i];
        m_plotted = 0;
        if (object != NULL) {
            switch (m_mode) {
            case 0:
                switch (object->m_master->m_objectClass) {
                case 5:
                case 31:
                case 33:
                    drawObject(object, g_mapFishColor, g_mapFishColor, 1);
                    break;
                case 7:
                case 9:
                case 10:
                case 58:
                    drawObject(object, g_mapFoodColor, g_mapFoodColor, 1);
                    break;
                case 8:
                    drawObject(object, g_mapStoneColor, g_mapStoneColor, 1);
                    break;
                case 32:
                    drawObject(object, g_mapGoldColor, g_mapGoldColor, 1);
                    break;
                case 42:
                    drawObject(object, g_mapRelicColor, g_mapRelicColor, 1);
                    break;
                default:
                    drawObject(object, 0xff, 0xff, 0);
                    break;
                }
                break;
            case 1:
                break;
            case 2: {
                short objectClass = object->m_master->m_objectClass;
                switch (objectClass) {
                case 5:
                case 31:
                case 33:
                    drawObject(object, g_mapFishColor, g_mapFishColor, 1);
                    break;
                case 7:
                case 9:
                case 10:
                case 58:
                    if (objectClass == 10 && object->m_heldAmount < 0.1f)
                        break;
                    drawObject(object, g_mapFoodColor, g_mapFoodColor, 1);
                    break;
                case 8:
                    drawObject(object, g_mapStoneColor, g_mapStoneColor, 1);
                    break;
                case 32:
                    drawObject(object, g_mapGoldColor, g_mapGoldColor, 1);
                    break;
                case 42:
                    drawObject(object, g_mapRelicColor, g_mapRelicColor, 1);
                    break;
                }
                break;
            }
            }
        }
        countUnexplored(object);
    }
    drawFlares();

    m_drawPass = 2;
    for (unsigned int i = 1; i <= m_world->m_players.size(); i++) {
        if (i == (unsigned int)m_world->m_localPlayerIndex)
            continue;
        unsigned int index = i;
        WorldPlayer *player;
        if (i == m_world->m_players.size()) {
            if (m_world->m_localPlayerIndex == 0)
                continue;
            index = m_world->m_localPlayerIndex;
            player = m_world->getViewPlayer();
        } else {
            player = m_world->m_players[i].get();
        }
        int enemy = m_player->isEnemy(WorldPlayerIndexIncludingGaia(index));
        int ally = m_player->isAlly(WorldPlayerIndexIncludingGaia(index));
        int neutral = m_player->isNeutral(WorldPlayerIndexIncludingGaia(index));
        if (m_mode == 0) {
            shade = (unsigned char)player->m_displayColor->m_minimapColor;
            color = shade;
        } else if (m_mode == 1) {
            shade = (unsigned char)player->m_displayColor->m_minimapColor;
            color = shade;
            for (int j = 0; j < 8; j++) {
                if (shade == playerColors[j]) {
                    light = lightColors[j];
                    dark = darkColors[j];
                }
            }
        }

        RGE_Player_Object_List *units = player->m_dopplegangerObjects;
        int unitCount = units->m_count;
        RGE_Static_Object **unitList = units->m_list;
        for (int j = 0; j < unitCount; j++) {
            RGE_Static_Object *object = unitList[j];
            if (object == NULL)
                continue;
            if (m_mode == 2) {
                short masterId = object->m_master->m_id;
                if (masterId == 0x32 || masterId == 0x4a3)
                    drawObject(object, 0x4e, 0x4e, 0);
            } else {
                drawObject(object, color, shade, 0);
            }
        }
        if (m_mode == 0) {
            RGE_Player_Object_List *others = player->m_sleepingObjects;
            int otherCount = others->m_count;
            RGE_Static_Object **otherList = others->m_list;
            for (int j = 0; j < otherCount; j++) {
                if (otherList[j] != NULL)
                    drawObject(otherList[j], color, shade, 0);
            }
        }

        RGE_Player_Object_List *objects = player->m_objects;
        int objectCount = objects->m_count;
        RGE_Static_Object **objectList = objects->m_list;
        for (int j = 0; j < objectCount; j++) {
            RGE_Static_Object *object = objectList[j];
            m_plotted = 0;
            if (object == NULL || (object->m_selectionFlags & 1) != 0)
                continue;
            short masterId = object->m_master->m_id;
            if (masterId != 0x112) {
                if (m_mode == 0) {
                    drawObject(object, color, shade, 0);
                } else if (m_mode == 2) {
                    if (m_world->m_players[index]->m_index == m_player->m_index) {
                        switch (masterId) {
                        case 0x2d:
                        case 0x54:
                            drawObject(object, (unsigned char)player->m_displayColor->m_minimapColor,
                                       (unsigned char)player->m_displayColor->m_minimapColor, 0);
                            break;
                        case 0x80:
                        case 0xcc:
                            if (object->isIdle() != 0 && m_blinkOn != 0)
                                drawObject(object, (unsigned char)player->m_displayColor->m_minimapColor,
                                           (unsigned char)player->m_displayColor->m_minimapColor, 0);
                            break;
                        }
                        switch (object->m_master->m_objectClass) {
                        case 2:
                        case 4:
                        case 0x15:
                            if (object->isIdle() != 0 && m_blinkOn != 0)
                                drawObject(object, (unsigned char)player->m_displayColor->m_minimapColor,
                                           (unsigned char)player->m_displayColor->m_minimapColor, 0);
                            break;
                        }
                    } else if (masterId == 0x2d || masterId == 0x54) {
                        drawObject(object, (unsigned char)player->m_displayColor->m_minimapColor,
                                   (unsigned char)player->m_displayColor->m_minimapColor, 0);
                    }
                } else if (m_mode == 1) {
                    if (masterId == 0xfa || masterId == 0x215)
                        drawBlinking(object, color, (unsigned char)light, (unsigned char)dark);
                    if (m_world->m_players[index]->m_index == m_player->m_index) {
                        RGE_Master_Static_Object *master = object->m_master;
                        if (master->m_id == 0x7d) {
                            drawBlinking(object, color, (unsigned char)light, (unsigned char)dark);
                            master = object->m_master;
                        }
                        if (master->m_objectClass == 0x14
                            || (master->m_masterType == 80
                                && (static_cast<TRIBE_Master_Building_Object *>(master)->m_garrisonType & 1) != 0
                                && object->m_carried != NULL && object->m_carried->m_count > 0
                                && object->m_carried->count(-1, -1, 2, -1, -1, -1, -1, 4, NULL) > 0))
                            drawBlinking(object, color, (unsigned char)light, (unsigned char)dark);
                        if (object->m_master->m_unitLevel == 4)
                            drawBlinking(object, color, (unsigned char)light, (unsigned char)dark);
                    } else if (ally != 0) {
                        if (object->m_master->m_id == 0x7d)
                            drawBlinking(object, color, (unsigned char)light, (unsigned char)dark);
                        if (object->m_master->m_unitLevel == 4) {
                            if (object->getActionState() == 0xc)
                                drawObject(object, color + 3, shade + 3, 0);
                            else
                                drawObject(object, color, shade, 0);
                        }
                    } else if (enemy != 0 || neutral != 0) {
                        RGE_Master_Static_Object *master = object->m_master;
                        switch (master->m_unitLevel) {
                        case 2:
                        case 10:
                            if (enemy != 0 && master->m_id != 0x46 && master->m_objectClass != 0x27
                                && master->m_objectClass != 0x1b)
                                drawObject(object, color, shade, 0);
                            break;
                        case 3:
                            if (enemy != 0)
                                drawObject(object, color, shade, 0);
                            break;
                        case 4:
                            drawObject(object, color, shade, 0);
                            break;
                        }
                    }
                }
            }
            countUnexplored(object);
        }
    }

    if (m_player->m_selectionCount > 0) {
        m_drawPass = 3;
        int seen = 0;
        for (int i = 0; i < 0x3c; i++) {
            if (seen >= m_player->m_selectionCount)
                break;
            RGE_Static_Object *object = m_player->m_selection[i];
            if (object == NULL)
                continue;
            drawObject(object, 0xff, 0xff, 0);
            seen++;
            unsigned char level = object->m_master->m_unitLevel;
            TRIBE_Building_Object *building = static_cast<TRIBE_Building_Object *>(object);
            if ((level == 10 || level == 2) && building->m_hasGatherPoint != 0)
                drawCross((short)building->m_gatherPointX, (short)building->m_gatherPointY, 0xff, 2);
        }
    }

    m_drawPass = 4;
    RGE_Player_Object_List *own = m_player->m_objects;
    int ownCount = own->m_count;
    RGE_Static_Object **ownList = own->m_list;
    for (int i = 0; i < ownCount; i++) {
        RGE_Static_Object *object = ownList[i];
        if (object != NULL && object->isUnderAttack() != 0 && m_mode != 2 && m_mode != 3)
            drawObject(object, object->m_master->m_mapColor, object->m_master->m_mapColor, 0);
    }

    m_drawPass = 100;
    for (unsigned int i = 1; i < m_world->m_players.size(); i++) {
        RGE_Player_Object_List *objects = m_world->m_players[i]->m_objects;
        int objectCount = objects->m_count;
        RGE_Static_Object **objectList = objects->m_list;
        for (int j = 0; j < objectCount; j++) {
            RGE_Static_Object *object = objectList[j];
            if (object == NULL || object->m_master->m_id != 0x112 || object->m_workerCount == 0)
                continue;
            switch (m_flareStep) {
            case 0:
                drawCross((short)object->m_x, (short)object->m_y, g_mapFlareBlinkColor, 6);
                break;
            case 1:
                drawCross((short)object->m_x, (short)object->m_y, g_mapFlareColor, 6);
                break;
            case 2:
                drawCross((short)object->m_x, (short)object->m_y,
                          (unsigned char)g_game->getPlayer(object->m_owner->m_index)->m_displayColor->m_minimapColor,
                          6);
                break;
            }
        }
    }
    m_renderArea->Unlock("diam_map_view::draw_objects");
}

// 0x86b310
// Nothing for a tile on a line of the diamond no row draws, or one the
// player has not explored (the tiles drawn outside what the explored bits
// of draw give are counted, 0xddeec8). Its place: the first row of its line,
// that row's start and the tile's place along the line (a tile that falls
// between two pixels of a line shorter than its tiles is not drawn). Its
// colour, unless one is given: the terrain's for the slope of the ground
// (only its middle one in the map's modes from 4; 0 then for a slope), or
// that of an object on it or a neighbour whose master's map level is 4 (a
// cliff), the last such. Drawn as a block of pixels, the line's pixels wide
// and the map's rows high. 0.942: the calls, tests and stores match in
// order; registers and frame slots differ. The test of the
// fraction in the executable's sense, `!(ratio > ...)` (lever be: a NaN
// returns, as there): 0.945.
void TRIBE_Diamond_Map_View::draw_tile(short x, short y, int selected, char color)
{
    char tileColor = 0;
    RGE_Diamond_Map_Line *lines = m_lines;
    int line = m_mapWidth - x - 1 + y;
    if (!lines[line].m_used)
        return;
    RGE_Tile *row = m_map->m_tileRows[y];
    unsigned int bits = g_unifiedVisMapRows[y][x];
    if ((m_player->m_exploredBits & bits) == 0)
        return;
    float ratio = lines[line].m_ratio;
    short along = x;
    if (y <= x)
        along = y;
    short offset;
    if (!(ratio < 1.0f)) {
        offset = (short)(along * lines[line].m_pixelsPerTile);
    } else {
        float position = along * ratio;
        offset = (short)position;
        if (!(ratio > position - offset))
            return;
    }
    short first = lines[line].m_first;
    int pixelX = m_rows[first].m_start + offset;
    int pixelY = unk_0x170.first + first;
    g_mapNotFogTiles += (g_mapExploredMask & bits) == 0;
    unsigned char terrain = row[x].m_terrain;
    if (selected == 0) {
        if (color != 0) {
            tileColor = color;
        } else {
            switch (row[x].m_type) {
            case 0:
                tileColor = m_map->m_terrainTypes[terrain].m_mapMedColor;
                break;
            case 1:
            case 4:
            case 5:
            case 7:
            case 8:
            case 9:
            case 12:
            case 13:
            case 15:
                if ((unsigned int)m_mode <= 3)
                    tileColor = m_map->m_terrainTypes[terrain].m_mapLowColor;
                break;
            case 2:
            case 3:
            case 6:
            case 10:
            case 11:
            case 14:
            case 16:
                if ((unsigned int)m_mode <= 3)
                    tileColor = m_map->m_terrainTypes[terrain].m_mapHiColor;
                break;
            }
        }
        for (short tileY = y - 1; tileY < y + 2; tileY++) {
            if (tileY > -1 && tileY < m_mapHeight) {
                for (short tileX = x - 1; tileX < x + 2; tileX++) {
                    if (tileX > -1 && tileX < m_mapWidth) {
                        RGE_Tile *tile = &m_map->m_tileRows[tileY][tileX];
                        int count = tile->m_objectCount;
                        for (int i = 0; i < count; i++) {
                            if (tile->m_objectArray[i]->m_master->m_mapDrawLevel == 4) {
                                tileColor = tile->m_objectArray[i]->m_master->m_mapColor;
                                break;
                            }
                        }
                    }
                }
            }
        }
        short repeat = lines[line].m_repeat;
        if (m_repeat == 1) {
            if (repeat == 1) {
                m_area->SetPixel(pixelX, pixelY, tileColor);
                return;
            }
            if (repeat == 2) {
                m_area->SetPixel(pixelX, pixelY, tileColor);
                m_area->SetPixel(pixelX + 1, pixelY, tileColor);
                return;
            }
            for (short i = 0; i < repeat; i++)
                m_area->SetPixel(pixelX++, pixelY, tileColor);
        } else {
            for (short j = 0; j < m_repeat; j++) {
                for (short i = 0; i < repeat; i++)
                    m_area->SetPixel(pixelX + i, pixelY + j, tileColor);
            }
        }
    } else {
        pixelX += m_rect.x;
        pixelY += m_rect.y;
        short repeat = lines[line].m_repeat;
        if (m_repeat == 1) {
            if (repeat == 1) {
                m_renderArea->SetPixel(pixelX, pixelY, m_selectedColor);
                return;
            }
            if (repeat == 2) {
                m_renderArea->SetPixel(pixelX, pixelY, m_selectedColor);
                m_renderArea->SetPixel(pixelX + 1, pixelY, m_selectedColor);
                return;
            }
            for (short i = 0; i < repeat; i++)
                m_renderArea->SetPixel(pixelX++, pixelY, m_selectedColor);
        } else {
            for (short j = 0; j < m_repeat; j++) {
                for (short i = 0; i < repeat; i++)
                    m_renderArea->SetPixel(pixelX + i, pixelY + j, m_selectedColor);
            }
        }
    }
}

// 0x86b800
// The player read from the view at each use and the draw level
// an int, as the executable keeps them (0.956). The class
// test as a switch, the executable's subtraction ladder (0.981).
void TRIBE_Diamond_Map_View::drawObject(RGE_Static_Object *object, unsigned char color, unsigned char unused,
                                        int ownColor)
{
    int level = 0;
    if (object->m_tile == NULL)
        return;
    short x = (short)object->m_x;
    short y = (short)object->m_y;
    unsigned int bits = g_unifiedVisMapRows[y][x];
    char seen;
    if ((m_player->m_visibleBits & bits) != 0) {
        if ((m_player->m_exploredBits & bits) == 0)
            return;
        seen = 0xf;
    } else {
        if ((m_player->m_exploredBits & bits) == 0)
            return;
        seen = (char)0x80;
        if (object->m_master->m_fogVisibility == 0)
            return;
    }
    int drawColor;
    if (object->m_type == 0x19) {
        if (seen == 0xf)
            return;
        RGE_Doppleganger_Object *copy = static_cast<RGE_Doppleganger_Object *>(object);
        if (m_player->m_sharesSight[object->m_owner->m_index] != 1 || (copy->m_alsoSeenByBits & m_viewedBit) != 0) {
            level = 0;
            drawColor = 0xff;
        } else if (ownColor != 0) {
            drawColor = color;
        } else {
            level = copy->m_mapDrawLevel;
            drawColor = copy->m_mapColor;
            if (drawColor == 0)
                drawColor = copy->m_originalOwner->m_displayColor->m_minimapColor;
        }
    } else {
        level = object->m_master->m_mapDrawLevel;
        if (level == 3 && ownColor == 0)
            drawColor = m_world->m_players[object->m_owner->m_index]->m_displayColor->m_minimapColor;
        else
            drawColor = color;
    }
    switch (level) {
    case 0:
        if (m_mode == 2) {
            switch (object->m_master->m_id) {
            case 0x30:
            case 0x32:
            case 0x3b:
            case 0x41:
            case 0x7e:
            case 0x1e6:
            case 0x32c:
            case 0x336:
            case 0x3a8:
            case 0x405:
            case 0x407:
            case 0x46f:
            case 0x471:
            case 0x473:
            case 0x4a3:
                plot_object(x, y, drawColor, 2, object);
                break;
            }
        }
        if (m_mode == 3 && object->m_master->m_id == 0x59)
            plot_object(x, y, drawColor, 2, object);
        if (m_mode != 0) {
            switch (object->m_master->m_objectClass) {
            case 5:
            case 0x1f:
            case 0x21:
                plot_object(x, y, drawColor, 2, object);
                break;
            }
        }
        break;
    case 1:
        plot_object(x, y, drawColor, 1, object);
        break;
    case 2:
    case 3:
        plot_object(x, y, drawColor, 2, object);
        break;
    }
}

// 0x86bb40
int TRIBE_Diamond_Map_View::getMode()
{
    return m_mode;
}

// 0x86bb50
// The command modes first (commandMode), then the diamond map view's own.
int TRIBE_Diamond_Map_View::mouse_right_up_action(int x, int y, int control, int shift)
{
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode != 1 && mode != 3 && mode != 4 && mode != 2)
        return 0;
    int result = commandMode(0, x, y, control, shift);
    if (result == 0)
        result = RGE_Diamond_Map_View::mouse_right_up_action(x, y, control, shift);
    return result;
}

// 0x86bbb0
int TRIBE_Diamond_Map_View::commandMode(int leftButton, int x, int y, int control, int shift)
{
    int gameMode = g_game->game_mode;
    short tileX;
    short tileY;
    RGE_Tile *tile;
    RGE_Static_Object **units;
    short count;
    TRIBE_Main_View *view;
    switch (gameMode) {
    case 0: {
        if (leftButton != 0)
            return 0;
        release_mouse();
        if (tile_at(x, y, &tileX, &tileY, &tile) == 0)
            return 0;
        int sent = 0;
        if (g_game->getViewedPlayer()->findSelectedObjects(&units, &count, 3, 3, -1, -1, 0, 0, 0)) {
            m_world->m_particleSystem->setParticleShown(g_gatherPointFlag, 0);
            static_cast<TRIBE_Command *>(m_world->m_commands)->sendSetGatherPoint(units, count, -1, (float)tileX, (float)tileY);
            g_gameSoundEffectsManager->cueSound(0x1a, 0, 0);
            sent = 1;
        }
        if (g_game->getViewedPlayer()->findSelectedObjects(&units, &count, 3, 0x34, -1, -1, 0, 0, 0)) {
            m_world->m_particleSystem->setParticleShown(g_gatherPointFlag, 0);
            static_cast<TRIBE_Command *>(m_world->m_commands)->sendSetGatherPoint(units, count, -1, (float)tileX, (float)tileY);
            g_gameSoundEffectsManager->cueSound(0x1a, 0, 0);
            sent = 1;
        }
        return sent;
    }
    case 0x6f:
        release_mouse();
        if (tile_at(x, y, &tileX, &tileY, &tile) == 0)
            return 0;
        if (g_game->getViewedPlayer()->findSelectedObjects(&units, &count, 3, -1, -1, -1, 0, 0, 0)) {
            m_world->m_particleSystem->setParticleShown(g_gatherPointFlag, 0);
            static_cast<TRIBE_Command *>(m_world->m_commands)->sendSetGatherPoint(units, count, -1, (float)tileX, (float)tileY);
            g_gameSoundEffectsManager->cueSound(0x1a, 0, 0);
        }
        goto done;
    case 0x89:
        release_mouse();
        view = static_cast<TRIBE_Main_View *>(m_view);
        if (shift != 0 && view->m_waypointCount < 9)
            goto kept;
        if (tile_at(x, y, &tileX, &tileY, &tile) != 0) {
            static_cast<TRIBE_Main_View *>(m_view)->orderAttackMove((float)tileX + 0.5f, (float)tileY + 0.5f);
            return 1;
        }
        goto noTile;
    case 0x6d:
        release_mouse();
        view = static_cast<TRIBE_Main_View *>(m_view);
        if (shift != 0 && view->m_waypointCount < 9) {
        kept:
            if (tile_at(x, y, &tileX, &tileY, &tile) != 0) {
                static_cast<TRIBE_Main_View *>(m_view)->addWaypoint((float)tileX + 0.5f, (float)tileY + 0.5f);
                return 1;
            }
            g_gameSoundEffectsManager->cueSound(3, 0, 0);
            return 1;
        }
        if (tile_at(x, y, &tileX, &tileY, &tile) != 0) {
            static_cast<TRIBE_Main_View *>(m_view)->orderPatrol((float)tileX + 0.5f, (float)tileY + 0.5f);
            return 1;
        }
    noTile:
        g_gameSoundEffectsManager->cueSound(3, 0, 0);
        static_cast<TRIBE_Main_View *>(m_view)->cancelWaypointMode();
        return 1;
    case 0x82:
    case 0x83:
        release_mouse();
        if (tile_at(x, y, &tileX, &tileY, &tile) == 0
            || !g_game->getViewedPlayer()->findSelectedObjects(&units, &count, -1, -1, -1, -1, gameMode == 0x83, 0, 0))
            goto failed;
        if (gameMode == 0x83)
            static_cast<TRIBE_Command *>(m_world->m_commands)
                ->sendUnload(units, count, (float)tileX + 0.5f, (float)tileY + 0.5f, 1, g_game->sub_game_mode);
        else
            static_cast<TRIBE_Command *>(m_world->m_commands)
                ->sendUnload(units, count, (float)tileX + 0.5f, (float)tileY + 0.5f, 0, -1);
        goto done;
    case 0x84:
    case 0x85:
    case 0x86:
    case 0x87: {
        release_mouse();
        if (m_player->m_selectedObject == NULL || tile_at(x, y, &tileX, &tileY, &tile) == 0)
            goto failed;
        char kind = 0;
        switch (gameMode) {
        case 0x84:
            kind = 3;
            break;
        case 0x85:
            kind = 4;
            break;
        case 0x86:
            kind = 5;
            break;
        case 0x87:
            kind = 6;
            break;
        }
        static_cast<TRIBE_Command *>(m_world->m_commands)
            ->sendUnload(&m_player->m_selectedObject, 1, (float)tileX + 0.5f, (float)tileY + 0.5f, kind,
                           g_game->sub_game_mode);
        goto done;
    }
    case 0x88:
        release_mouse();
        if (tile_at(x, y, &tileX, &tileY, &tile) == 0)
            goto failed;
        static_cast<TRIBE_Command *>(m_world->m_commands)
            ->sendFlare(WorldPlayerIndexIncludingGaia(m_player->m_index), g_commHandler->getLocalPlayerNumber(),
                           -1, (float)tileX + 0.5f, (float)tileY + 0.5f);
        goto done;
    default:
        return 0;
    }
failed:
    g_gameSoundEffectsManager->cueSound(3, 0, 0);
done:
    g_game->set_game_mode(0, 0);
    return 1;
}

// 0x86c340
// The hotkeys that go to the last flares: the viewed player's view put on the
// entry marked (+0x1ca; else the last flare's), and the mark moved to the one
// before it, going round to the last entry once all have been used.
// 0.870, registers and argument widths only: the tests, the calls, their
// arguments' values and the stores are the executable's in order. It widens
// the low halves of the truncated place (movzx) before pushing them for
// setMapPosition's shorts, where this build pushes the whole ints (0x755100
// reads 16 bits of each: the same; `(unsigned short)` casts
// change nothing), decrements the mark in memory and reads it back for the
// test where this build keeps it in a register, and loads the flare's y
// before the viewed player. /d2SSAOptimizer-: 0.921.
void TRIBE_Diamond_Map_View::goToLastFlare()
{
    if (m_flareActive[unk_0x1c9[1]] == 0) {
        if (m_lastFlareEntry == -1)
            return;
        unk_0x1c9[1] = (unsigned char)m_lastFlareEntry;
        if (m_flareActive[unk_0x1c9[1]] == 0)
            goto next;
    }
    g_game->getViewedPlayer()->setViewPosition(m_flareX[unk_0x1c9[1]], m_flareY[unk_0x1c9[1]], 0);
    g_game->getViewedPlayer()->setMapPosition((short)(int)m_flareX[unk_0x1c9[1]], (short)(int)m_flareY[unk_0x1c9[1]]);
next:
    unk_0x1c9[1]--;
    if (unk_0x1c9[1] > 0x7f) {
        if (m_flaresWrapped) {
            unk_0x1c9[1] = 4;
            return;
        }
        unk_0x1c9[1] = (unsigned char)m_lastFlareEntry;
    }
}

// 0x86c410
// As the right button's (0x86bb50), for the left.
int TRIBE_Diamond_Map_View::mouse_left_up_action(int x, int y, int control, int shift)
{
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode != 1 && mode != 3 && mode != 4 && mode != 2)
        return 0;
    int result = commandMode(1, x, y, control, shift);
    if (result == 0)
        result = RGE_Diamond_Map_View::mouse_left_up_action(x, y, control, shift);
    return result;
}

// 0x869e40
// The same destructor kept out of line for the unwinding of the views'
// makers (its two callers are unwinding funclets).
KEPT_OUT_OF_LINE_CALLED(TRIBE_Diamond_Map_View::~TRIBE_Diamond_Map_View);

// 0x869e90 (deleting)
// The compiler's destructor, left implicit (no declaration in the class):
// the executable has only the deleting one, scored against it. An empty one
// declared, even `inline` here (lever dv), stored the virtual table once
// more (0.98); the implicit one is exact.
KEPT_OUT_OF_LINE_CALLED(TRIBE_Diamond_Map_View::~TRIBE_Diamond_Map_View);

// 0x86c470
void TRIBE_Diamond_Map_View::setMode(int value)
{
    m_mode = value;
}
