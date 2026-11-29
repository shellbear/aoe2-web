// m_s_obj.cpp: the master objects (m_s_obj.h).

#include "m_s_obj.h"

#include <float.h>
#include <stddef.h>
#include <stdlib.h>

#include "keptoutofline.h"
#include "engine/core/tarray.h"
#include "engine/render/shape.h"
#include "engine/render/sprite.h"
#include "engine/result.h"
#include "engine/serialize/streamserializer.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/world.h"
#include "game/world/worldplayerbase.h"
#include "map.h"
#include "masterobject.h"
#include "rgesound.h"
#include "stat_obj.h"
#include "view.h"

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x896c10
RGE_Master_Static_Object::RGE_Master_Static_Object(FILE *infile, MasterSprites *sprites, MasterSounds *sounds,
                                                   short id, int load)
{
    if (load)
        loadText(infile, sprites, sounds, id);
}

// 0x896cd0
RGE_Master_Static_Object::RGE_Master_Static_Object(RGE_Master_Static_Object *other, int copyMembers)
{
    if (copyMembers)
        copyFrom(other);
}

// 0x896d80
RGE_Master_Static_Object::RGE_Master_Static_Object(Result *result, Stream *stream, MasterSprites *sprites,
                                                   MasterSounds *sounds, int load)
{
    if (load)
        *result = this->load(stream, sprites, sounds);
}

// 0x896eb0
// A player's copy read back from a saved game (what small_save wrote),
// the rest copied from the world's master it names, when `load` is set.
RGE_Master_Static_Object::RGE_Master_Static_Object(Result *result, Stream *stream,
                                                   RGE_Master_Static_Object **worldMasters, MasterSprites *sprites,
                                                   MasterSounds *sounds, int load)
{
    if (load)
        *result = small_load(stream, worldMasters, sprites, sounds);
}

// 0x896ff0, 0x8970c0 (deleting)
RGE_Master_Static_Object::~RGE_Master_Static_Object()
{
    if (m_damageSprites != NULL) {
        free(m_damageSprites);
        m_damageSprites = NULL;
    }
}

// 0x897090
// LocalizedString's implicit copy assignment (its byte, its number and its
// text), the copy the compiler kept out of line: small_load calls it.
KEPT_OUT_OF_LINE_CALLED(LocalizedString::operator=);

// The instances of engine/core/tarray.h's members for checkPlacement's array of
// terrains (TArray<short, GrowByDoubling>), which the executable keeps out
// of line here; GetCapacity is the drawing device's (0x4531f0, folded).

// 0x8970f0
template
void TArray<short, GrowByDoubling>::Copy(const short *source, short *destination, unsigned int count);

// 0x897120
template
void TArray<short, GrowByDoubling>::Add(const short &value);

// 0x897150
template
bool TArray<short, GrowByDoubling>::CheckSize(unsigned int extra);

// 0x897180
template
short *TArray<short, GrowByDoubling>::Create(unsigned int count);

// 0x8971a0
template
void TArray<short, GrowByDoubling>::Expand(unsigned int extra);

// 0x8971c0
// 0.941: the same tests and loop; one register more (layout only).
template
int TArray<short, GrowByDoubling>::Find(const short &value, unsigned int start);

// 0x897200
template
void TArray<short, GrowByDoubling>::Move(const short *source, short *destination, unsigned int count);

// 0x897230
// 0.932: the executable calls the elements' empty Destruct (0x43c7b0,
// folded) when the block shrinks; this build drops a call to an empty
// function defined in the same unit (lever vv; the template's, so it stays).
template
void TArray<short, GrowByDoubling>::Resize(unsigned int capacity);

// 0x897300
// The place is moved onto the map by the kind's size: an object whose
// rectangle reaches past an edge is pushed back in (to just short of the far
// edges). When `snapToTile` is set it is then put where the kind stands on
// the tiles: a whole-numbered size on the corner nearest the place (its
// tile's corner, or the next when past the half), any other size on the
// middle of its tile. Always 1.
unsigned char RGE_Master_Static_Object::adjustPlacement(float *x, float *y, BaseWorld *world, char snapToTile)
{
    RGE_Map *map = world->m_map;
    float left = *x - m_radiusX;
    float right = m_radiusX + *x;
    float maxX = (float)map->m_width - 0.00001f;
    float maxY = (float)map->m_height - 0.00001f;
    float top = *y - m_radiusY;
    float bottom = m_radiusY + *y;
    if (left < 0.0f) {
        right += 0.0f - left;
        *x = (0.0f - left) + *x;
    }
    if (top < 0.0f) {
        bottom += 0.0f - top;
        *y = (0.0f - top) + *y;
    }
    if (right >= maxX)
        *x = (maxX - right) + *x;
    if (bottom >= maxY)
        *y = (maxY - bottom) + *y;
    if (snapToTile) {
        int tileX = (short)*x;
        if (m_radiusX - (float)(short)m_radiusX == 0.0f) {
            if (*x - (float)tileX > 0.5f)
                *x = (float)tileX + 1.0f;
            else
                *x = (float)tileX;
        } else {
            *x = (float)tileX + 0.5f;
        }
        int tileY = (short)*y;
        if (m_radiusY - (float)(short)m_radiusY == 0.0f) {
            if (*y - (float)tileY > 0.5f)
                *y = (float)tileY + 1.0f;
            else
                *y = (float)tileY;
        } else {
            *y = (float)tileY + 0.5f;
        }
    }
    return 1;
}

// 0x897490
// From the place's offset in its tile and the radii, the corners in turn:
// right of the place by the radii, then less twice the x radius, then less
// twice the y radius, then plus twice the x radius back.
bool RGE_Master_Static_Object::getOutlineCorners(BaseWorld *world, float x, float y, short *x1, short *y1,
                                                 short *x2, short *y2, short *x3, short *y3, short *x4, short *y4)
{
    float cornerX = x - (float)(short)x + m_radiusX;
    float cornerY = y - (float)(short)y + m_radiusY;
    int halfWidth = world->m_map->m_tileHalfWidth;
    int halfHeight = world->m_map->m_tileHalfHeight;
    *x1 = (short)((cornerY + cornerX) * (float)halfWidth);
    *y1 = (short)((cornerY + 1.0 - cornerX) * halfHeight);
    cornerX -= m_radiusX * 2.0f;
    *x2 = (short)((cornerY + cornerX) * (float)halfWidth);
    *y2 = (short)((cornerY + 1.0 - cornerX) * halfHeight);
    cornerY -= m_radiusY * 2.0f;
    *x3 = (short)((cornerY + cornerX) * (float)halfWidth);
    *y3 = (short)((cornerY + 1.0 - cornerX) * halfHeight);
    cornerX += m_radiusX * 2.0f;
    *x4 = (short)((cornerY + cornerX) * (float)halfWidth);
    *y4 = (short)((cornerY + 1.0 - cornerX) * halfHeight);
    return true;
}

// 0x897630
int RGE_Master_Static_Object::attackDamage(RGE_Master_Combat_Object *attacker)
{
    float damage = 0.0f;
    RGE_Armor_Attack *attacks = attacker->m_attacks;
    int count = attacker->m_attackCount;
    if (attacks != NULL) {
        for (int i = 0; i < count; i++) {
            float amount = (float)attacks[i].amount;
            if (amount > 0.0)
                damage += amount;
        }
    }
    if (damage < 1.0)
        damage = 1.0f;
    return (int)damage;
}

// 0x897740
// The restriction, the first radius and two
// of the bounds held in one-element arrays (lever ag: the executable keeps
// them in its frame's top words); the rest as below. The
// executable reads the player's world's map once at the top (into
// [ebp-0x30], right after the restrictions) and walks every tile through
// it; that form (a local, or a one-element array) gives 0.837 (order 0.640
// -> 0.664), the frame's slots moving further: not kept (rule 2). The
// cmp-order scan's `cmp R16, word [ebp-0x4c]` hit is the side loops' bound
// in another frame slot, not a swapped comparison. TArray's empty
// Construct and Destruct are out of the callers'
// sight (engine/core/tarray.cpp: the executable calls them, and the
// array's Resize here is exact); that moves the frame's slots, nothing else.
// The place's rectangle (its radius, or its clearance size) must lie on the
// map. With a placement terrain the tile at the place must have it (a
// terrain 1 takes 0x5f, 0x60 and 0x3a too, a terrain 4 0x36, 0x3b and
// 0x5a-0x5e), and the side terrain is then looked for around that tile
// alone; else around the rectangle (a side terrain 0x23 takes 0x1a and 0x25
// too, a terrain 2 0x33-0x35). Each tile of the rectangle (only one diagonal
// of it for the diagonal walls 0x299, 0x29a and 0x2a1, 0x2a2) must be of a
// terrain its restriction allows, explored, and of a shape its hill mode
// takes (1 flat or the four straight slopes, 2 flat, 3 the left column and
// the bottom row within a step of the bottom left tile's height). Then the
// treaty's areas, and the objects within 8 tiles whose rectangles meet its
// own.
// TODO(decomp): master 0x3b sets its own height (+0x3c) to 1 here.
// 0.832 (the map read from the world at each use,
// lever m). The calls, their arguments, the tests (in their order) and the
// returns follow the executable's; what differs is the frame's slots and
// registers of a function this large, the executable keeping the four wall
// numbers in frame slots and walking the tiles of the objects' rectangle
// by pointer where this build indexes them. The two forms of the radius
// test and of the hill mode's bounds were tried.
char RGE_Master_Static_Object::checkPlacement(WorldPlayerBase *player, float x, float y, int *obstacle, char checkExplored,
                                       char checkHill, int unused1, char useClearance, char anyHeight,
                                       char checkObjects, RGE_Static_Object *ignore, int unused2)
{
    int restriction[1] = {m_terrainRestriction};
    std::vector<TerrainAccessibility> *restrictions = &player->m_world->m_terrainRestrictions[0];
    float radiusX[1];
    float radiusY;
    if (useClearance) {
        radiusX[0] = m_clearanceSize[0];
        radiusY = m_clearanceSize[1];
    } else {
        radiusX[0] = m_radiusX;
        radiusY = m_radiusY;
    }
    float right = x + radiusX[0] - 0.001f;
    float bottom = y + radiusY - 0.001f;
    if (x - radiusX[0] < 0.0f || right >= (float)player->m_world->m_map->m_width || y - radiusY < 0.0f
        || bottom >= (float)player->m_world->m_map->m_height)
        return 7;
    short x1 = (short)(x - radiusX[0]);
    short x2 = (short)right;
    short y1[1] = {(short)(y - radiusY)};
    short y2 = (short)bottom;
    TArray<short, GrowByDoubling> terrains;
    short sideX1;
    short sideX2;
    short sideY1;
    short sideY2[1];
    if (m_placementTerrain[0] < 0 && m_placementTerrain[1] < 0) {
        sideX1 = x1;
        sideY1 = y1[0];
        sideX2 = x2;
        sideY2[0] = y2;
    } else {
        terrains.Clear();
        short tileX = (short)x;
        unsigned char terrain = player->m_world->m_map->m_tileRows[(short)y][tileX].m_terrain;
        if (terrain != m_placementTerrain[0] && terrain != m_placementTerrain[1]) {
            if (m_placementTerrain[0] == 1 || m_placementTerrain[1] == 1) {
                terrains.Add(0x5f);
                terrains.Add(0x60);
                terrains.Add(0x3a);
            }
            if (m_placementTerrain[0] == 4 || m_placementTerrain[1] == 4) {
                terrains.Add(0x36);
                terrains.Add(0x3b);
                terrains.Add(0x5a);
                terrains.Add(0x5b);
                terrains.Add(0x5c);
                terrains.Add(0x5d);
                terrains.Add(0x5e);
            }
            if (terrains.Find(terrain, 0) == -1)
                return 1;
        }
        sideX1 = tileX;
        sideX2 = tileX;
        sideY1 = (short)y;
        sideY2[0] = (short)y;
    }
    bool sideFound = false;
    if (m_placementSideTerrain[0] >= 0 || m_placementSideTerrain[1] >= 0) {
        terrains.Clear();
        if (m_placementSideTerrain[0] >= 0)
            terrains.Add(m_placementSideTerrain[0]);
        if (m_placementSideTerrain[1] >= 0)
            terrains.Add(m_placementSideTerrain[1]);
        if (m_placementSideTerrain[0] == 0x23 || m_placementSideTerrain[1] == 0x23) {
            terrains.Add(0x1a);
            terrains.Add(0x25);
        }
        if (m_placementSideTerrain[0] == 2 || m_placementSideTerrain[1] == 2) {
            terrains.Add(0x33);
            terrains.Add(0x34);
            terrains.Add(0x35);
        }
        if (sideY1 > 0 && sideX1 <= sideX2) {
            for (short i = sideX1; i <= sideX2; i++) {
                if (terrains.Find(player->m_world->m_map->m_tileRows[sideY1 - 1][i].m_terrain, 0) != -1)
                    sideFound = true;
            }
        }
        if (sideX2 + 1 < player->m_world->m_map->m_width && sideY1 <= sideY2[0]) {
            for (short i = sideY1; i <= sideY2[0]; i++) {
                if (terrains.Find(player->m_world->m_map->m_tileRows[i][sideX2 + 1].m_terrain, 0) != -1)
                    sideFound = true;
            }
        }
        if (sideY2[0] + 1 < player->m_world->m_map->m_height && sideX2 >= sideX1) {
            for (short i = sideX2; i >= sideX1; i--) {
                if (terrains.Find(player->m_world->m_map->m_tileRows[sideY2[0] + 1][i].m_terrain, 0) != -1)
                    sideFound = true;
            }
        }
        if (sideX1 > 0 && sideY2[0] >= sideY1) {
            for (short i = sideY2[0]; i >= sideY1; i--) {
                if (terrains.Find(player->m_world->m_map->m_tileRows[i][sideX1 - 1].m_terrain, 0) != -1)
                    sideFound = true;
            }
        }
        if (!sideFound)
            return 1;
    }
    bool explored = g_game->prog_mode.pointer->m_mode == 4;
    unsigned char height = player->m_world->m_map->m_tileRows[y2][x1].m_height;
    short lowest = height - 1;
    int highest = height + 1;
    for (short i = x1; i <= x2; i++) {
        for (short j = y1[0]; j <= y2; j++) {
            if (m_id == 0x299 || m_id == 0x29a) {
                if (j - y1[0] != i - x1)
                    continue;
            } else if (m_id == 0x2a1 || m_id == 0x2a2) {
                if (x2 - i != j - y1[0])
                    continue;
            }
            RGE_Tile *tile = &player->m_world->m_map->m_tileRows[j][i];
            if (restrictions[restriction[0]][tile->m_terrain].m_value <= 0.05f)
                return 2;
            if (checkExplored) {
                if (g_game->prog_mode.pointer->m_mode == 4)
                    explored = true;
                else if (player->m_visibleMap->get_visible(i, j))
                    explored = true;
            }
            if (checkHill) {
                unsigned char type = tile->m_type;
                unsigned char tileHeight = tile->m_height;
                switch (m_hillMode) {
                case 1:
                    if (type != 0 && type != 5 && type != 7 && type != 6 && type != 8)
                        return 3;
                    break;
                case 2:
                    if (type != 0)
                        return 3;
                    break;
                case 3:
                    if ((i == x1 || j == y2) && (tileHeight < lowest || tileHeight > highest))
                        return 3;
                    break;
                }
            }
        }
    }
    if (checkExplored == 1 && !explored)
        return 5;
    if (radiusX[0] <= 0.0f && radiusY <= 0.0f)
        return 0;
    if (g_game != NULL && g_game->world.get() != NULL) {
        World *world = static_cast<World *>(g_game->world.get());
        if (world->isTreatyOn() && world->m_treatyTimer != NULL
            && world->m_treatyTimer->isInEnemyTownArea(player->m_index, x, y, radiusX[0], radiusY))
            return 11;
    }
    short left = (short)(x - (4.0f + 4.0f));
    if (left < 0)
        left = 0;
    short top = (short)(y - (4.0f + 4.0f));
    if (top < 0)
        top = 0;
    short rightTile = (short)(4.0f + 4.0f + x);
    if (rightTile >= player->m_world->m_map->m_width)
        rightTile = player->m_world->m_map->m_width - 1;
    short bottomTile = (short)(4.0f + 4.0f + y);
    if (bottomTile >= player->m_world->m_map->m_height)
        bottomTile = player->m_world->m_map->m_height - 1;
    if (m_id == 0x3b)
        m_radiusZ = 1.0f;
    if (checkObjects && (anyHeight || m_radiusZ > 0.0f)) {
        for (short row = top; row <= bottomTile; row++) {
            for (short column = left; column <= rightTile; column++) {
                RGE_Tile *tile = &player->m_world->m_map->m_tileRows[row][column];
                if (tile->m_objectCount != 0) {
                    int count = tile->m_objectCount;
                    for (int k = 0; k < count; k++) {
                        RGE_Static_Object *object = tile->m_objectArray[k];
                        if (object == ignore || object->m_state >= 7)
                            continue;
                        RGE_Master_Static_Object *master = object->m_master;
                        if (master->m_canBeBuiltOn == 1)
                            continue;
                        float objectHeight = master->m_radiusZ;
                        if (master->m_id == 0x3b)
                            objectHeight = 1.0f;
                        else if (m_objectClass == 0xf && master->m_objectClass == 0x31)
                            objectHeight = 1.0f;
                        else if (objectHeight == 0.0f && master->m_masterType == 80 && master->m_id != 0x32)
                            objectHeight = 1.0f;
                        if (master->m_radiusX > 0.0f && master->m_radiusY > 0.0f && objectHeight > 0.0f
                            && m_radiusZ > 0.0f) {
                            float dy = object->m_y - y;
                            float dx = object->m_x - x;
                            if (dy < 0.0f)
                                dy = -dy;
                            if (dx < 0.0f)
                                dx = -dx;
                            if (dx < master->m_radiusX + radiusX[0] && dy < master->m_radiusY + radiusY) {
                                if (obstacle != NULL)
                                    *obstacle = object->m_id;
                                return 6;
                            }
                        }
                    }
                }
            }
        }
    }
    return 0;
}

// 0x898240
// The master takes on all of the new master's members (the compiler's
// assignment), but keeps its own id, base id, class (+0x16), +0xc0,
// availability, disabling and hiding in the editor; the new master is
// hidden in the editor from then on and its base id becomes this one's id.
// The damage sprites become an array of its own, and the name is assigned
// a second time.
void RGE_Master_Static_Object::upgradeTo(RGE_Master_Static_Object *newMaster)
{
    short baseId = m_baseId;
    short id = m_id;
    short objectClass = m_objectClass;
    int c0 = unk_0xc0;
    unsigned char available = m_available;
    unsigned char disabled = m_disabled;
    unsigned char hidden = m_hiddenInEditor;
    if (m_damageSprites != NULL) {
        free(m_damageSprites);
        m_damageSprites = NULL;
    }
    *this = *newMaster;
    m_hiddenInEditor = hidden;
    newMaster->m_hiddenInEditor = 1;
    if (m_damageSpriteCount != 0) {
        m_damageSprites = (RGE_Damage_Sprite_Info *)calloc(m_damageSpriteCount, sizeof(RGE_Damage_Sprite_Info));
        for (int i = 0; i < m_damageSpriteCount; i++) {
            m_damageSprites[i].sprite = newMaster->m_damageSprites[i].sprite;
            m_damageSprites[i].percent = newMaster->m_damageSprites[i].percent;
            m_damageSprites[i].flag = newMaster->m_damageSprites[i].flag;
        }
    }
    else
        m_damageSprites = NULL;
    m_name = newMaster->m_name;
    m_baseId = baseId;
    m_objectClass = objectClass;
    m_available = available;
    m_disabled = disabled;
    m_id = id;
    unk_0xc0 = c0;
    newMaster->m_baseId = id;
}

// 0x898680
// The kind's standing sprite drawn at the place (its shadow there too) and,
// when asked, its outline: the four corners of the outline's radii put on
// the screen, drawn as a figure of kind 1 a pixel down and to the right,
// then at the place itself with the flags given.
void RGE_Master_Static_Object::drawPlacement(TDrawArea *area, short x, short y, RGE_Color_Table *color, int facet,
                                        int frame, int outline, unsigned char flags)
{
    if (m_standingSprite == NULL)
        return;
    int row = y;
    m_standingSprite->draw(facet, frame, x, row, x, row, color, area, 10, -1);
    if (outline == 0)
        return;
    RGE_Map *map = g_game->world->m_map;
    float radiusX = m_outlineRadiusX;
    float radiusY = m_outlineRadiusY;
    short x1, y1, x2, y2, x3, y3, x4, y4;
    map->mapToScreen(&x1, &y1, radiusX, -radiusY, 0.0f, x, y);
    map->mapToScreen(&x2, &y2, radiusX, radiusY, 0.0f, x, y);
    map->mapToScreen(&x3, &y3, -radiusX, radiusY, 0.0f, x, y);
    map->mapToScreen(&x4, &y4, -radiusX, -radiusY, 0.0f, x, y);
    g_shapeRenderer->addFigure(1, row + 1, x1 + 1, y1 + 1, x2 + 1, y2 + 1, x3 + 1, y3 + 1, x4 + 1, y4 + 1, 11, 0,
                               g_shapeDrawUnk3);
    g_shapeRenderer->addFigure(1, row, x1, y1, x2, y2, x3, y3, x4, y4, 11, flags, g_shapeDrawUnk3);
}

// 0x898890
LocalizedString RGE_Master_Static_Object::getHelp()
{
    return m_help;
}

// 0x898920
int RGE_Master_Static_Object::FUN_00898920()
{
    return m_hotkeyId;
}

// 0x898930
void RGE_Master_Static_Object::setAvailable(unsigned char available)
{
    if (!m_disabled)
        m_available = available;
}

// 0x898950
RGE_Master_Static_Object *RGE_Master_Static_Object::copy()
{
    return new RGE_Master_Static_Object(this, 1);
}

// 0x8989e0
// An object of the class kept for using again when the master says so, else
// a new one.
RGE_Static_Object *RGE_Master_Static_Object::make_new_obj(WorldPlayerBase *owner, float x, float y, float z)
{
    if (m_recyclable != 0) {
        RGE_Static_Object *object = owner->m_world->getRecycledObject(m_masterType);
        if (object != NULL) {
            object->recycle(this, owner, x, y, z);
            return object;
        }
    }
    return new RGE_Static_Object(this, owner, x, y, z, 1);
}

// 0x898af0
// The attributes a static object has: 0 the hit points, 1 the line of
// sight, 2 how many it holds, 3 and 4 its size, 14 the most of what it
// holds, 21 the amount of the first attribute it holds (a whole number).
void RGE_Master_Static_Object::setAttribute(float amount, unsigned char attribute)
{
    switch (attribute) {
    case 0:
        m_hitPoints = (short)amount;
        break;
    case 1:
        m_lineOfSight = amount;
        break;
    case 2:
        m_garrisonCapacity = (unsigned char)amount;
        break;
    case 3:
        m_radiusX = amount;
        break;
    case 4:
        m_radiusY = amount;
        break;
    case 14:
        m_attributeMaxAmount = (short)amount;
        break;
    case 21:
        m_attributeAmountHeld[0] = (float)(short)amount;
        break;
    }
}

// 0x898bb0
// The same attributes raised by an amount (a whole number for the whole
// numbered ones).
void RGE_Master_Static_Object::addAttribute(float amount, unsigned char attribute)
{
    switch (attribute) {
    case 0:
        m_hitPoints += (short)amount;
        break;
    case 1:
        m_lineOfSight += amount;
        break;
    case 2:
        m_garrisonCapacity += (unsigned char)amount;
        break;
    case 3:
        m_radiusX = amount + m_radiusX;
        break;
    case 4:
        m_radiusY = amount + m_radiusY;
        break;
    case 14:
        m_attributeMaxAmount += (short)amount;
        break;
    case 21:
        m_attributeAmountHeld[0] = (float)(short)amount + m_attributeAmountHeld[0];
        break;
    }
}

// 0x898c90
// The same attributes multiplied by an amount, the whole numbered ones
// rounded to the nearest.
// 0.932: the executable loads the amount before the size in cases 3 and 4
// (the operands of one multiplication in the other order): layout only.
// `amount * m_radiusX` and `m_radiusX *= amount` compile as
// written (this compiler loads the member first either way).
void RGE_Master_Static_Object::multiplyAttribute(float amount, unsigned char attribute)
{
    switch (attribute) {
    case 0:
        m_hitPoints = (short)((float)m_hitPoints * amount + 0.5f);
        break;
    case 1:
        m_lineOfSight *= amount;
        break;
    case 2:
        m_garrisonCapacity = (unsigned char)((float)m_garrisonCapacity * amount + 0.5f);
        break;
    case 3:
        m_radiusX = m_radiusX * amount;
        break;
    case 4:
        m_radiusY = m_radiusY * amount;
        break;
    case 14:
        m_attributeMaxAmount = (short)((float)m_attributeMaxAmount * amount + 0.5f);
        break;
    case 21:
        m_attributeAmountHeld[0] = (float)(short)(m_attributeAmountHeld[0] * amount + 0.5f);
        break;
    }
}

// 0x898dc0
// The whole master, as the data file has it (a missile with its own copy
// of its master saves that copy): its kind, the name's length, its numbers
// and texts, its sprites and sounds by their numbers (-1 for none), its
// attributes, the resources it holds, the damage sprites, the name, and
// the numbers it was copied from.
// Each damage sprite's percent is written as 2 bytes, with the flag
// after it, then the flag again (as the data file's reading reads 2
// bytes into the percent): kept.
Result RGE_Master_Static_Object::save(Stream *stream)
{
    int standingSprite = -1;
    int standingSprite2 = -1;
    int dyingSprite = -1;
    int undeadSprite = -1;
    int trainSound = -1;
    int dyingSound = -1;
    int selectionSound = -1;
    int damageSound = -1;
    if (m_trainSound != NULL)
        trainSound = (unsigned short)m_trainSound->m_id;
    if (m_selectionSound != NULL)
        selectionSound = (unsigned short)m_selectionSound->m_id;
    if (m_dyingSound != NULL)
        dyingSound = (unsigned short)m_dyingSound->m_id;
    if (m_damageSound != NULL)
        damageSound = (unsigned short)m_damageSound->m_id;
    if (m_standingSprite != NULL)
        standingSprite = (unsigned short)m_standingSprite->m_id;
    if (m_standingSprite2 != NULL)
        standingSprite2 = (unsigned short)m_standingSprite2->m_id;
    if (m_dyingSprite != NULL)
        dyingSprite = (unsigned short)m_dyingSprite->m_id;
    if (m_undeadSprite != NULL)
        undeadSprite = (unsigned short)m_undeadSprite->m_id;
    RESULT_CHECK(stream->Write(&m_masterType, 1));
    unsigned int nameLength = m_name.m_Length + 1;
    RESULT_CHECK(SWriteWithTypeConversion<short>("", 0, "mName.Length() + 1", stream, &nameLength));
    RESULT_CHECK(stream->Write(&m_id, 2));
    RESULT_CHECK(stream->Write(&m_nameStringId, 2));
    RESULT_CHECK(stream->Write(&m_creationStringId, 2));
    RESULT_CHECK(stream->Write(&m_objectClass, 2));
    RESULT_CHECK(stream->Write(&standingSprite, 2));
    RESULT_CHECK(stream->Write(&standingSprite2, 2));
    RESULT_CHECK(stream->Write(&dyingSprite, 2));
    RESULT_CHECK(stream->Write(&undeadSprite, 2));
    RESULT_CHECK(stream->Write(&m_undeadMode, 1));
    RESULT_CHECK(stream->Write(&m_hitPoints, 2));
    RESULT_CHECK(stream->Write(&m_lineOfSight, 4));
    RESULT_CHECK(stream->Write(&m_garrisonCapacity, 1));
    RESULT_CHECK(stream->Write(&m_radiusX, 4));
    RESULT_CHECK(stream->Write(&m_radiusY, 4));
    RESULT_CHECK(stream->Write(&m_radiusZ, 4));
    RESULT_CHECK(stream->Write(&trainSound, 2));
    RESULT_CHECK(stream->Write(&damageSound, 2));
    RESULT_CHECK(stream->Write(&m_deadId, 2));
    RESULT_CHECK(stream->Write(&m_sortNumber, 1));
    RESULT_CHECK(stream->Write(&m_canBeBuiltOn, 1));
    RESULT_CHECK(stream->Write(&m_iconId, 2));
    RESULT_CHECK(stream->Write(&m_hiddenInEditor, 1));
    RESULT_CHECK(stream->Write(&m_oldPortraitId, 2));
    RESULT_CHECK(stream->Write(&m_available, 1));
    RESULT_CHECK(stream->Write(&m_disabled, 1));
    RESULT_CHECK(stream->Write(&m_placementSideTerrain[0], 2));
    RESULT_CHECK(stream->Write(&m_placementSideTerrain[1], 2));
    RESULT_CHECK(stream->Write(&m_placementTerrain[0], 2));
    RESULT_CHECK(stream->Write(&m_placementTerrain[1], 2));
    RESULT_CHECK(stream->Write(&m_clearanceSize[0], 4));
    RESULT_CHECK(stream->Write(&m_clearanceSize[1], 4));
    RESULT_CHECK(stream->Write(&m_hillMode, 1));
    RESULT_CHECK(stream->Write(&m_fogVisibility, 1));
    RESULT_CHECK(stream->Write(&m_terrainRestriction, 2));
    RESULT_CHECK(stream->Write(&m_flyMode, 1));
    RESULT_CHECK(stream->Write(&m_attributeMaxAmount, 2));
    RESULT_CHECK(stream->Write(&m_attributeRot, 4));
    RESULT_CHECK(stream->Write(&m_areaEffectLevel, 1));
    RESULT_CHECK(stream->Write(&m_combatLevel, 1));
    RESULT_CHECK(stream->Write(&m_selectLevel, 1));
    RESULT_CHECK(stream->Write(&m_mapDrawLevel, 1));
    RESULT_CHECK(stream->Write(&m_unitLevel, 1));
    RESULT_CHECK(stream->Write(&m_multipleAttributeMod, 4));
    RESULT_CHECK(stream->Write(&m_mapColor, 1));
    int helpId = m_help.m_id;
    RESULT_CHECK(stream->Write(&helpId, 4));
    RESULT_CHECK(stream->Write(&m_hotkeyId, 4));
    RESULT_CHECK(stream->Write(&unk_0xc0, 4));
    RESULT_CHECK(stream->Write(&m_recyclable, 1));
    RESULT_CHECK(stream->Write(&m_trackAsResource, 1));
    RESULT_CHECK(stream->Write(&m_createDopplegangerOnDeath, 1));
    RESULT_CHECK(stream->Write(&m_resourceGroup, 1));
    RESULT_CHECK(stream->Write(&m_occlusionMode, 1));
    RESULT_CHECK(stream->Write(&m_obstructionType, 1));
    RESULT_CHECK(stream->Write(&m_obstructionClass, 1));
    RESULT_CHECK(stream->Write(&m_traits, 4));
    RESULT_CHECK(stream->Write(&m_selectionEffect, 1));
    RESULT_CHECK(stream->Write(&m_editorSelectionColor, 1));
    RESULT_CHECK(stream->Write(&m_outlineRadiusX, 4));
    RESULT_CHECK(stream->Write(&m_outlineRadiusY, 4));
    RESULT_CHECK(stream->Write(&m_outlineRadiusZ, 4));
    for (short i = 0; i < 3; i++) {
        RESULT_CHECK(stream->Write(&m_attributeTypeHeld[i], 2));
        RESULT_CHECK(stream->Write(&m_attributeAmountHeld[i], 4));
        RESULT_CHECK(stream->Write(&m_attributeFlag[i], 1));
    }
    RESULT_CHECK(stream->Write(&m_damageSpriteCount, 1));
    if (m_damageSpriteCount != 0) {
        for (short i = 0; i < m_damageSpriteCount; i++) {
            RGE_Sprite *sprite = m_damageSprites[i].sprite;
            if (sprite == NULL) {
                int none = -1;
                RESULT_CHECK(stream->Write(&none, 2));
            } else {
                RESULT_CHECK(stream->Write(&sprite->m_id, 2));
            }
            RESULT_CHECK(stream->Write(&m_damageSprites[i].percent, 2));
            RESULT_CHECK(stream->Write(&m_damageSprites[i].flag, 1));
        }
    }
    RESULT_CHECK(stream->Write(&selectionSound, 2));
    RESULT_CHECK(stream->Write(&dyingSound, 2));
    RESULT_CHECK(stream->Write(&m_attackReaction, 1));
    RESULT_CHECK(stream->Write(&m_convertTerrain, 1));
    RESULT_CHECK(m_name.writeFixedBufferSize(m_name.m_Length + 1, stream));
    RESULT_CHECK(stream->Write(&m_copyId, 2));
    RESULT_CHECK(stream->Write(&m_baseId, 2));
    return Result("", 0);
}

// 0x89a580
void RGE_Master_Static_Object::setName(String name)
{
    m_name = static_cast<String &&>(name);
}

// LocalizedString::setId as the executable calls it in the load below: a
// copy the compiler kept out of line (engine/reflect/pending.h's inline,
// expanded elsewhere). The same code, called.
struct OutOfLineLocalizedString : LocalizedString {
    __declspec(noinline) void setId(int id);
};

// 0x89a610
void OutOfLineLocalizedString::setId(int id)
{
    LocalizedString::setId(id);
}

// 0x89a630
// The fields in the data file's order: the name's length, the numbers of the
// object and of its texts, the four sprites (by number), the hit points,
// sight, size, two sounds, ... the resources it holds, the damage sprites,
// two more sounds, the name, and the numbers it was copied from. The
// sprites and sounds are looked up once all is read; a negative number is
// none. Later fields of the format are read only from the version of the
// data file that has them, and get their defaults before.
Result RGE_Master_Static_Object::load(Stream *stream, MasterSprites *sprites, MasterSounds *sounds)
{
    short nameLength;
    short stringId;
    int helpId;
    short standingSprite;
    short standingSprite2;
    short dyingSprite;
    short undeadSprite;
    short trainSound;
    short damageSound;
    short selectionSound;
    short dyingSound;

    m_masterType = 10;
    m_nameStringId = -2;
    m_creationStringId = -2;
    RESULT_CHECK(stream->Read(&nameLength, 2));
    RESULT_CHECK(stream->Read(&m_id, 2));
    stringId = -1;
    RESULT_CHECK(stream->Read(&stringId, 2));
    m_nameStringId = stringId;
    if (g_readVersion >= 10.34f) {
        RESULT_CHECK(stream->Read(&stringId, 2));
        m_creationStringId = stringId;
    } else {
        m_creationStringId = -2;
    }
    RESULT_CHECK(stream->Read(&m_objectClass, 2));
    RESULT_CHECK(stream->Read(&standingSprite, 2));
    RESULT_CHECK(stream->Read(&standingSprite2, 2));
    RESULT_CHECK(stream->Read(&dyingSprite, 2));
    RESULT_CHECK(stream->Read(&undeadSprite, 2));
    RESULT_CHECK(stream->Read(&m_undeadMode, 1));
    RESULT_CHECK(stream->Read(&m_hitPoints, 2));
    RESULT_CHECK(stream->Read(&m_lineOfSight, 4));
    RESULT_CHECK(stream->Read(&m_garrisonCapacity, 1));
    RESULT_CHECK(stream->Read(&m_radiusX, 4));
    RESULT_CHECK(stream->Read(&m_radiusY, 4));
    RESULT_CHECK(stream->Read(&m_radiusZ, 4));
    RESULT_CHECK(stream->Read(&trainSound, 2));
    RESULT_CHECK(stream->Read(&damageSound, 2));
    RESULT_CHECK(stream->Read(&m_deadId, 2));
    RESULT_CHECK(stream->Read(&m_sortNumber, 1));
    RESULT_CHECK(stream->Read(&m_canBeBuiltOn, 1));
    RESULT_CHECK(stream->Read(&m_iconId, 2));
    RESULT_CHECK(stream->Read(&m_hiddenInEditor, 1));
    RESULT_CHECK(stream->Read(&m_oldPortraitId, 2));
    RESULT_CHECK(stream->Read(&m_available, 1));
    if (g_readVersion >= 11.48f) {
        RESULT_CHECK(stream->Read(&m_disabled, 1));
    } else {
        m_disabled = 0;
    }
    RESULT_CHECK(stream->Read(&m_placementSideTerrain[0], 2));
    RESULT_CHECK(stream->Read(&m_placementSideTerrain[1], 2));
    RESULT_CHECK(stream->Read(&m_placementTerrain[0], 2));
    RESULT_CHECK(stream->Read(&m_placementTerrain[1], 2));
    RESULT_CHECK(stream->Read(&m_clearanceSize[0], 4));
    RESULT_CHECK(stream->Read(&m_clearanceSize[1], 4));
    RESULT_CHECK(stream->Read(&m_hillMode, 1));
    RESULT_CHECK(stream->Read(&m_fogVisibility, 1));
    RESULT_CHECK(stream->Read(&m_terrainRestriction, 2));
    RESULT_CHECK(stream->Read(&m_flyMode, 1));
    RESULT_CHECK(stream->Read(&m_attributeMaxAmount, 2));
    RESULT_CHECK(stream->Read(&m_attributeRot, 4));
    RESULT_CHECK(stream->Read(&m_areaEffectLevel, 1));
    RESULT_CHECK(stream->Read(&m_combatLevel, 1));
    RESULT_CHECK(stream->Read(&m_selectLevel, 1));
    RESULT_CHECK(stream->Read(&m_mapDrawLevel, 1));
    RESULT_CHECK(stream->Read(&m_unitLevel, 1));
    RESULT_CHECK(stream->Read(&m_multipleAttributeMod, 4));
    RESULT_CHECK(stream->Read(&m_mapColor, 1));
    RESULT_CHECK(stream->Read(&helpId, 4));
    static_cast<OutOfLineLocalizedString &>(m_help).setId(helpId);
    RESULT_CHECK(stream->Read(&m_hotkeyId, 4));
    RESULT_CHECK(stream->Read(&unk_0xc0, 4));
    RESULT_CHECK(stream->Read(&m_recyclable, 1));
    RESULT_CHECK(stream->Read(&m_trackAsResource, 1));
    RESULT_CHECK(stream->Read(&m_createDopplegangerOnDeath, 1));
    RESULT_CHECK(stream->Read(&m_resourceGroup, 1));
    if (g_readVersion >= 9.15f) {
        RESULT_CHECK(stream->Read(&m_occlusionMode, 1));
    } else {
        m_occlusionMode = 0;
    }
    if (g_readVersion >= 9.53f) {
        RESULT_CHECK(stream->Read(&m_obstructionType, 1));
    } else {
        m_obstructionType = 0;
    }
    if (g_readVersion >= 9.56f) {
        RESULT_CHECK(stream->Read(&m_obstructionClass, 1));
    } else {
        m_obstructionClass = 0;
    }
    if (g_readVersion >= 11.55f) {
        RESULT_CHECK(stream->Read(&m_traits, 4));
    } else {
        m_traits = 0;
    }
    if (g_readVersion >= 7.04f) {
        RESULT_CHECK(stream->Read(&m_selectionEffect, 1));
        RESULT_CHECK(stream->Read(&m_editorSelectionColor, 1));
        RESULT_CHECK(stream->Read(&m_outlineRadiusX, 4));
        RESULT_CHECK(stream->Read(&m_outlineRadiusY, 4));
        RESULT_CHECK(stream->Read(&m_outlineRadiusZ, 4));
    } else {
        *(short *)&m_selectionEffect = 0;
        m_outlineRadiusX = m_radiusX;
        m_outlineRadiusY = m_radiusY;
        m_outlineRadiusZ = m_radiusZ;
    }
    for (short i = 0; i < 3; i++) {
        RESULT_CHECK(stream->Read(&m_attributeTypeHeld[i], 2));
        RESULT_CHECK(stream->Read(&m_attributeAmountHeld[i], 4));
        RESULT_CHECK(stream->Read(&m_attributeFlag[i], 1));
    }
    RESULT_CHECK(stream->Read(&m_damageSpriteCount, 1));
    if (m_damageSpriteCount == 0) {
        m_damageSprites = NULL;
    } else {
        m_damageSprites = (RGE_Damage_Sprite_Info *)calloc(m_damageSpriteCount, sizeof(RGE_Damage_Sprite_Info));
        for (short i = 0; i < m_damageSpriteCount; i++) {
            short sprite;
            RESULT_CHECK(stream->Read(&sprite, 2));
            RESULT_CHECK(stream->Read(&m_damageSprites[i].percent, 2));
            RESULT_CHECK(stream->Read(&m_damageSprites[i].flag, 1));
            m_damageSprites[i].sprite = (sprite >= 0 ? (*sprites)[sprite] : ref_ptr<RGE_Sprite>()).pointer;
        }
    }
    RESULT_CHECK(stream->Read(&selectionSound, 2));
    RESULT_CHECK(stream->Read(&dyingSound, 2));
    RESULT_CHECK(stream->Read(&m_attackReaction, 1));
    RESULT_CHECK(stream->Read(&m_convertTerrain, 1));
    if (nameLength > 0)
        RESULT_CHECK(m_name.readFixedBufferSize(nameLength, stream, false));
    if (g_readVersion >= 7.12f) {
        RESULT_CHECK(stream->Read(&m_copyId, 2));
    } else {
        m_copyId = m_id;
    }
    if (g_readVersion >= 9.49f) {
        RESULT_CHECK(stream->Read(&m_baseId, 2));
    } else {
        m_baseId = m_id;
    }
    m_selectionSound =
        static_cast<RGE_Sound *>((selectionSound >= 0 ? (*sounds)[selectionSound] : ref_ptr<RefCounted>()).pointer);
    m_dyingSound = static_cast<RGE_Sound *>((dyingSound >= 0 ? (*sounds)[dyingSound] : ref_ptr<RefCounted>()).pointer);
    m_trainSound = static_cast<RGE_Sound *>((trainSound >= 0 ? (*sounds)[trainSound] : ref_ptr<RefCounted>()).pointer);
    m_damageSound =
        static_cast<RGE_Sound *>((damageSound >= 0 ? (*sounds)[damageSound] : ref_ptr<RefCounted>()).pointer);
    m_standingSprite = (standingSprite >= 0 ? (*sprites)[standingSprite] : ref_ptr<RGE_Sprite>()).pointer;
    m_standingSprite2 = (standingSprite2 >= 0 ? (*sprites)[standingSprite2] : ref_ptr<RGE_Sprite>()).pointer;
    m_dyingSprite = (dyingSprite >= 0 ? (*sprites)[dyingSprite] : ref_ptr<RGE_Sprite>()).pointer;
    m_undeadSprite = (undeadSprite >= 0 ? (*sprites)[undeadSprite] : ref_ptr<RGE_Sprite>()).pointer;
    return Result("", 0);
}

// 0x89c720
// Reads what small_save (0x89df10) writes, the kind's byte excepted (the
// player's load reads it to choose the class): the numbers, then the
// members it does not write copied from the world's master of its copy's
// number, then the attributes it writes. Two numbers of copies are moved
// to others (0x300 to 0x1a4, 0x302 to 0x2b3) before the master is looked
// up. The disabled flag is read from version 11.48. A copy's number with
// no world master fails, once all is read.
Result RGE_Master_Static_Object::small_load(Stream *stream, RGE_Master_Static_Object **worldMasters,
                                            MasterSprites *sprites, MasterSounds *sounds)
{
    RESULT_CHECK(stream->Read(&m_id, 2));
    RESULT_CHECK(stream->Read(&m_copyId, 2));
    RESULT_CHECK(stream->Read(&m_baseId, 2));
    RESULT_CHECK(stream->Read(&m_objectClass, 2));
    if (m_copyId == 0x300)
        m_copyId = 0x1a4;
    else if (m_copyId == 0x302)
        m_copyId = 0x2b3;
    if (m_baseId == 0x300)
        m_baseId = 0x1a4;
    else if (m_baseId == 0x302)
        m_baseId = 0x2b3;
    RGE_Master_Static_Object *other = worldMasters[m_copyId];
    m_masterType = 10;
    if (other != NULL) {
        m_recyclable = other->m_recyclable;
        m_nameStringId = other->m_nameStringId;
        m_creationStringId = other->m_creationStringId;
        m_standingSprite = other->m_standingSprite;
        m_standingSprite2 = other->m_standingSprite2;
        m_dyingSprite = other->m_dyingSprite;
        m_undeadSprite = other->m_undeadSprite;
        m_undeadMode = other->m_undeadMode;
        m_radiusZ = other->m_radiusZ;
        m_trainSound = other->m_trainSound;
        m_damageSound = other->m_damageSound;
        m_deadId = other->m_deadId;
        m_sortNumber = other->m_sortNumber;
        m_canBeBuiltOn = other->m_canBeBuiltOn;
        m_iconId = other->m_iconId;
        m_oldPortraitId = other->m_oldPortraitId;
        m_available = other->m_available;
        m_disabled = other->m_disabled;
        m_placementSideTerrain[0] = other->m_placementSideTerrain[0];
        m_placementSideTerrain[1] = other->m_placementSideTerrain[1];
        m_placementTerrain[0] = other->m_placementTerrain[0];
        m_placementTerrain[1] = other->m_placementTerrain[1];
        m_clearanceSize[0] = other->m_clearanceSize[0];
        m_clearanceSize[1] = other->m_clearanceSize[1];
        m_hillMode = other->m_hillMode;
        m_fogVisibility = other->m_fogVisibility;
        m_terrainRestriction = other->m_terrainRestriction;
        m_flyMode = other->m_flyMode;
        m_attributeMaxAmount = other->m_attributeMaxAmount;
        m_attributeRot = other->m_attributeRot;
        m_areaEffectLevel = other->m_areaEffectLevel;
        m_combatLevel = other->m_combatLevel;
        m_selectLevel = other->m_selectLevel;
        m_mapDrawLevel = other->m_mapDrawLevel;
        m_unitLevel = other->m_unitLevel;
        m_multipleAttributeMod = other->m_multipleAttributeMod;
        m_selectionSound = other->m_selectionSound;
        m_dyingSound = other->m_dyingSound;
        m_attackReaction = other->m_attackReaction;
        m_convertTerrain = other->m_convertTerrain;
        m_mapColor = other->m_mapColor;
        m_help = other->m_help;
        m_hotkeyId = other->m_hotkeyId;
        m_trackAsResource = other->m_trackAsResource;
        m_createDopplegangerOnDeath = other->m_createDopplegangerOnDeath;
        m_resourceGroup = other->m_resourceGroup;
        m_selectionEffect = other->m_selectionEffect;
        m_editorSelectionColor = other->m_editorSelectionColor;
        m_outlineRadiusX = other->m_outlineRadiusX;
        m_outlineRadiusY = other->m_outlineRadiusY;
        m_outlineRadiusZ = other->m_outlineRadiusZ;
        m_occlusionMode = other->m_occlusionMode;
        m_obstructionType = other->m_obstructionType;
        m_obstructionClass = other->m_obstructionClass;
        m_traits = other->m_traits;
        for (short i = 0; i < 3; i++) {
            m_attributeTypeHeld[i] = other->m_attributeTypeHeld[i];
            m_attributeAmountHeld[i] = other->m_attributeAmountHeld[i];
            m_attributeFlag[i] = other->m_attributeFlag[i];
        }
        m_damageSpriteCount = other->m_damageSpriteCount;
        if (m_damageSpriteCount != 0) {
            m_damageSprites = (RGE_Damage_Sprite_Info *)calloc(m_damageSpriteCount, sizeof(RGE_Damage_Sprite_Info));
            for (short i = 0; i < m_damageSpriteCount; i++) {
                m_damageSprites[i].sprite = other->m_damageSprites[i].sprite;
                m_damageSprites[i].percent = other->m_damageSprites[i].percent;
                m_damageSprites[i].flag = other->m_damageSprites[i].flag;
            }
        }
        else
            m_damageSprites = NULL;
        m_name = other->m_name;
    }
    RESULT_CHECK(stream->Read(&unk_0xc0, 4));
    RESULT_CHECK(stream->Read(&m_available, 1));
    RESULT_CHECK(stream->Read(&m_hiddenInEditor, 1));
    RESULT_CHECK(stream->Read(&m_hitPoints, 2));
    RESULT_CHECK(stream->Read(&m_lineOfSight, 4));
    RESULT_CHECK(stream->Read(&m_garrisonCapacity, 1));
    RESULT_CHECK(stream->Read(&m_radiusX, 4));
    RESULT_CHECK(stream->Read(&m_radiusY, 4));
    RESULT_CHECK(stream->Read(&m_attributeMaxAmount, 2));
    RESULT_CHECK(stream->Read(&m_attributeAmountHeld[0], 4));
    if (g_readVersion >= 11.48f) {
        RESULT_CHECK(stream->Read(&m_disabled, 1));
    } else {
        m_disabled = 0;
    }
    if (other == NULL)
        return Result(0, "", 0, "Failed to resolve other object to copy: %d", m_copyId);
    return Result("", 0);
}

// 0x89d000
// The data's text form (the master player's slot 4): a line of the static
// object's fields read with fscanf, its name the first word. The fields a
// byte wide, the sprites', the sounds' and the terrain restriction's
// numbers go through short locals; a negative number is no sprite or sound.
// 0.997, each lookup written `n >= 0 ? table[n] : none`
// (the executable's js jumps to the empty case) and the damage sprites'
// count tested `!= 0` first, as the executable places the blocks.
// The resources held, the damage sprites, then the sounds and the later
// fields; an outline radius left 0 takes the size's. Its copy and base
// numbers are its own, it is not recyclable and not disabled. 1.
int RGE_Master_Static_Object::loadText(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id)
{
    char name[120];
    short standingSprite;
    short standingSprite2;
    short dyingSprite;
    short undeadSprite;
    short undeadMode;
    short hiddenInEditor;
    short sortNumber;
    short canBeBuiltOn;
    short available;
    short hillMode;
    short fogVisibility;
    short trainSound;
    short holdCount;
    short flyMode;
    short attributeFlag;
    short selectionSound;
    short dyingSound;
    short terrainRestriction;
    short areaEffectLevel;
    short combatLevel;
    short selectLevel;
    short mapDrawLevel;
    short unitLevel;
    short attackReaction;
    short convertTerrain;
    short mapColor;
    short damageSpriteCount;
    short damageSprite;
    short damagePercent;
    short damageFlag;
    short trackAsResource;
    short createDoppleganger;
    short resourceGroup;
    short selectionEffect;
    short editorSelectionColor;
    short damageSound;
    short occlusionMode;
    short obstructionType;
    short obstructionClass;
    int helpId;

    m_id = id;
    m_masterType = 10;
    fscanf(infile,
           "%s %ld %ld %hd %hd %hd %hd %hd %hd %hd %f %hd %f %f %f %hd %hd %hd %hd %hd %hd %hd %hd %hd %hd %hd %f "
           "%f %hd %hd %hd %hd %hd %hd %f %f %hd %hd %hd %hd %hd %hd %d %d %d %hd %hd %hd %hd %hd %f %f %f",
           name, &m_nameStringId, &m_creationStringId, &m_objectClass, &standingSprite, &standingSprite2, &dyingSprite,
           &undeadSprite, &undeadMode, &m_hitPoints, &m_lineOfSight, &holdCount, &m_radiusX, &m_radiusY, &m_radiusZ,
           &m_deadId, &sortNumber, &canBeBuiltOn, &m_iconId, &hiddenInEditor, &m_oldPortraitId, &available,
           &m_placementSideTerrain[0], &m_placementSideTerrain[1], &m_placementTerrain[0], &m_placementTerrain[1],
           &m_clearanceSize[0], &m_clearanceSize[1], &hillMode, &fogVisibility, &terrainRestriction, &trainSound,
           &flyMode, &m_attributeMaxAmount, &m_multipleAttributeMod, &m_attributeRot, &areaEffectLevel,
           &combatLevel, &selectLevel, &mapDrawLevel, &unitLevel, &mapColor, &helpId, &m_hotkeyId, &unk_0xc0,
           &trackAsResource, &createDoppleganger, &resourceGroup, &selectionEffect, &editorSelectionColor,
           &m_outlineRadiusX, &m_outlineRadiusY, &m_outlineRadiusZ);
    m_help.setId(helpId);
    for (short i = 0; i < 3; i++) {
        fscanf(infile, "%hd %f %hd", &m_attributeTypeHeld[i], &m_attributeAmountHeld[i], &attributeFlag);
        m_attributeFlag[i] = static_cast<unsigned char>(attributeFlag);
    }
    fscanf(infile, "%hd", &damageSpriteCount);
    m_damageSpriteCount = static_cast<unsigned char>(damageSpriteCount);
    if (m_damageSpriteCount != 0) {
        m_damageSprites = (RGE_Damage_Sprite_Info *)calloc(m_damageSpriteCount, sizeof(RGE_Damage_Sprite_Info));
        for (short i = 0; i < m_damageSpriteCount; i++) {
            fscanf(infile, "%hd %hd %hd", &damageSprite, &damagePercent, &damageFlag);
            m_damageSprites[i].sprite =
                (damageSprite >= 0 ? (*sprites)[damageSprite] : ref_ptr<RGE_Sprite>()).pointer;
            m_damageSprites[i].percent = static_cast<unsigned char>(damagePercent);
            m_damageSprites[i].flag = static_cast<unsigned char>(damageFlag);
        }
    } else {
        m_damageSprites = NULL;
    }
    fscanf(infile, "%hd %hd %hd %hd %hd %hd %hd %hd %u", &selectionSound, &dyingSound, &attackReaction,
           &convertTerrain, &damageSound, &occlusionMode, &obstructionType, &obstructionClass, &m_traits);
    m_selectionSound =
        static_cast<RGE_Sound *>((selectionSound >= 0 ? (*sounds)[selectionSound] : ref_ptr<RefCounted>()).pointer);
    m_dyingSound = static_cast<RGE_Sound *>((dyingSound >= 0 ? (*sounds)[dyingSound] : ref_ptr<RefCounted>()).pointer);
    m_trainSound = static_cast<RGE_Sound *>((trainSound >= 0 ? (*sounds)[trainSound] : ref_ptr<RefCounted>()).pointer);
    m_damageSound =
        static_cast<RGE_Sound *>((damageSound >= 0 ? (*sounds)[damageSound] : ref_ptr<RefCounted>()).pointer);
    m_occlusionMode = static_cast<unsigned char>(occlusionMode);
    m_obstructionType = static_cast<unsigned char>(obstructionType);
    m_obstructionClass = static_cast<unsigned char>(obstructionClass);
    m_standingSprite = (standingSprite >= 0 ? (*sprites)[standingSprite] : ref_ptr<RGE_Sprite>()).pointer;
    m_standingSprite2 = (standingSprite2 >= 0 ? (*sprites)[standingSprite2] : ref_ptr<RGE_Sprite>()).pointer;
    m_dyingSprite = (dyingSprite >= 0 ? (*sprites)[dyingSprite] : ref_ptr<RGE_Sprite>()).pointer;
    m_undeadSprite = (undeadSprite >= 0 ? (*sprites)[undeadSprite] : ref_ptr<RGE_Sprite>()).pointer;
    m_hillMode = static_cast<unsigned char>(hillMode);
    m_fogVisibility = static_cast<unsigned char>(fogVisibility);
    m_garrisonCapacity = static_cast<unsigned char>(holdCount);
    m_sortNumber = static_cast<unsigned char>(sortNumber);
    m_canBeBuiltOn = static_cast<unsigned char>(canBeBuiltOn);
    m_available = static_cast<unsigned char>(available);
    m_flyMode = static_cast<unsigned char>(flyMode);
    m_areaEffectLevel = static_cast<unsigned char>(areaEffectLevel);
    m_combatLevel = static_cast<unsigned char>(combatLevel);
    m_selectLevel = static_cast<unsigned char>(selectLevel);
    m_mapDrawLevel = static_cast<unsigned char>(mapDrawLevel);
    m_unitLevel = static_cast<unsigned char>(unitLevel);
    m_terrainRestriction = terrainRestriction;
    m_undeadMode = static_cast<unsigned char>(undeadMode);
    m_hiddenInEditor = static_cast<unsigned char>(hiddenInEditor);
    m_attackReaction = static_cast<unsigned char>(attackReaction);
    m_convertTerrain = static_cast<unsigned char>(convertTerrain);
    m_mapColor = static_cast<unsigned char>(mapColor);
    m_trackAsResource = static_cast<unsigned char>(trackAsResource);
    m_createDopplegangerOnDeath = static_cast<unsigned char>(createDoppleganger);
    m_resourceGroup = static_cast<unsigned char>(resourceGroup);
    m_selectionEffect = static_cast<unsigned char>(selectionEffect);
    m_editorSelectionColor = static_cast<unsigned char>(editorSelectionColor);
    if (m_outlineRadiusX == 0.0f)
        m_outlineRadiusX = m_radiusX;
    if (m_outlineRadiusY == 0.0f)
        m_outlineRadiusY = m_radiusY;
    if (m_outlineRadiusZ == 0.0f)
        m_outlineRadiusZ = m_radiusZ;
    m_copyId = m_id;
    m_baseId = m_id;
    m_recyclable = 0;
    m_disabled = 0;
    m_name = name;
    return 1;
}

// 0x439d50 (the linker's one body for functions that return 0)
int RGE_Master_Static_Object::setTurningFromRotationSpeed()
{
    return 0;
}

// Slot 21: 0 (the linker's one body of two arguments at 0x4773c0, scored
// in stat_obj.cpp).
int RGE_Master_Static_Object::setTurnRadius(float turn, float turnTime)
{
    return 0;
}

// Slot 18: 0.0 (the linker's one body at 0x439da0, scored in stat_obj.cpp).
float RGE_Master_Static_Object::getTurnRadius()
{
    return 0.0f;
}

// Slot 19: the same body as slot 18.
float RGE_Master_Static_Object::getTurnRadiusSpeed()
{
    return 0.0f;
}

// Slot 15: 0.0 (the linker's one body of one argument at 0x4b0390, scored
// in stat_obj.cpp).
float RGE_Master_Static_Object::getSpeed(int unk)
{
    return 0.0f;
}

// Slot 16: 0.0 (the linker's one body of one argument at 0x4b0390, scored
// in stat_obj.cpp).
float RGE_Master_Static_Object::getAcceleration(int terrain)
{
    return 0.0f;
}

// Slot 17: the same body as slot 16.
float RGE_Master_Static_Object::getDeceleration(int terrain)
{
    return 0.0f;
}

// 0x88b330
float RGE_Master_Static_Object::getMaxYawPerSecondMoving()
{
    return FLT_MAX;
}

// Slot 23: nothing (the linker's one empty body of one argument, 0x43a3d0,
// scored with launchlevel.cpp's).
void RGE_Master_Static_Object::setStationaryYawRevolutionTime(float turnSpeed)
{
}

// 0x89db80
// Every member but the virtual table, member by member: the kind becomes a
// plain master (10) whatever the other's, and its id is also its copy's and
// its base's. The damage sprites are copied into an array of its own.
int RGE_Master_Static_Object::copyFrom(RGE_Master_Static_Object *other)
{
    m_masterType = 10;
    m_recyclable = other->m_recyclable;
    m_nameStringId = other->m_nameStringId;
    m_creationStringId = other->m_creationStringId;
    short id = other->m_id;
    m_id = id;
    m_copyId = id;
    m_baseId = id;
    m_objectClass = other->m_objectClass;
    m_standingSprite = other->m_standingSprite;
    m_standingSprite2 = other->m_standingSprite2;
    m_dyingSprite = other->m_dyingSprite;
    m_undeadSprite = other->m_undeadSprite;
    m_undeadMode = other->m_undeadMode;
    m_hitPoints = other->m_hitPoints;
    m_lineOfSight = other->m_lineOfSight;
    m_garrisonCapacity = other->m_garrisonCapacity;
    m_radiusX = other->m_radiusX;
    m_radiusY = other->m_radiusY;
    m_radiusZ = other->m_radiusZ;
    m_trainSound = other->m_trainSound;
    m_damageSound = other->m_damageSound;
    m_deadId = other->m_deadId;
    m_sortNumber = other->m_sortNumber;
    m_canBeBuiltOn = other->m_canBeBuiltOn;
    m_iconId = other->m_iconId;
    m_hiddenInEditor = other->m_hiddenInEditor;
    m_oldPortraitId = other->m_oldPortraitId;
    m_available = other->m_available;
    m_disabled = other->m_disabled;
    m_placementSideTerrain[0] = other->m_placementSideTerrain[0];
    m_placementSideTerrain[1] = other->m_placementSideTerrain[1];
    m_placementTerrain[0] = other->m_placementTerrain[0];
    m_placementTerrain[1] = other->m_placementTerrain[1];
    m_clearanceSize[0] = other->m_clearanceSize[0];
    m_clearanceSize[1] = other->m_clearanceSize[1];
    m_hillMode = other->m_hillMode;
    m_fogVisibility = other->m_fogVisibility;
    m_terrainRestriction = other->m_terrainRestriction;
    m_flyMode = other->m_flyMode;
    m_attributeMaxAmount = other->m_attributeMaxAmount;
    m_attributeRot = other->m_attributeRot;
    m_areaEffectLevel = other->m_areaEffectLevel;
    m_combatLevel = other->m_combatLevel;
    m_selectLevel = other->m_selectLevel;
    m_mapDrawLevel = other->m_mapDrawLevel;
    m_unitLevel = other->m_unitLevel;
    m_multipleAttributeMod = other->m_multipleAttributeMod;
    m_selectionSound = other->m_selectionSound;
    m_dyingSound = other->m_dyingSound;
    m_attackReaction = other->m_attackReaction;
    m_convertTerrain = other->m_convertTerrain;
    m_mapColor = other->m_mapColor;
    m_help = other->m_help;
    m_hotkeyId = other->m_hotkeyId;
    unk_0xc0 = other->unk_0xc0;
    m_trackAsResource = other->m_trackAsResource;
    m_createDopplegangerOnDeath = other->m_createDopplegangerOnDeath;
    m_resourceGroup = other->m_resourceGroup;
    m_selectionEffect = other->m_selectionEffect;
    m_editorSelectionColor = other->m_editorSelectionColor;
    m_outlineRadiusX = other->m_outlineRadiusX;
    m_outlineRadiusY = other->m_outlineRadiusY;
    m_outlineRadiusZ = other->m_outlineRadiusZ;
    m_occlusionMode = other->m_occlusionMode;
    m_obstructionType = other->m_obstructionType;
    m_obstructionClass = other->m_obstructionClass;
    m_traits = other->m_traits;
    for (short i = 0; i < 3; i++) {
        m_attributeTypeHeld[i] = other->m_attributeTypeHeld[i];
        m_attributeAmountHeld[i] = other->m_attributeAmountHeld[i];
        m_attributeFlag[i] = other->m_attributeFlag[i];
    }
    m_damageSpriteCount = other->m_damageSpriteCount;
    if (m_damageSpriteCount != 0) {
        m_damageSprites = (RGE_Damage_Sprite_Info *)calloc(m_damageSpriteCount, sizeof(RGE_Damage_Sprite_Info));
        for (short i = 0; i < m_damageSpriteCount; i++) {
            m_damageSprites[i].sprite = other->m_damageSprites[i].sprite;
            m_damageSprites[i].percent = other->m_damageSprites[i].percent;
            m_damageSprites[i].flag = other->m_damageSprites[i].flag;
        }
    }
    else
        m_damageSprites = NULL;
    m_name = other->m_name;
    return 1;
}

// 0x89df10
// The part of a player's copy a saved game keeps (its attributes that the
// player's technologies change): its kind, its numbers, its hit points,
// sight, size and the resources it holds, and whether it is available.
Result RGE_Master_Static_Object::small_save(Stream *outfile)
{
    RESULT_CHECK(outfile->Write(&m_masterType, 1));
    RESULT_CHECK(outfile->Write(&m_id, 2));
    RESULT_CHECK(outfile->Write(&m_copyId, 2));
    RESULT_CHECK(outfile->Write(&m_baseId, 2));
    RESULT_CHECK(outfile->Write(&m_objectClass, 2));
    RESULT_CHECK(outfile->Write(&unk_0xc0, 4));
    RESULT_CHECK(outfile->Write(&m_available, 1));
    RESULT_CHECK(outfile->Write(&m_hiddenInEditor, 1));
    RESULT_CHECK(outfile->Write(&m_hitPoints, 2));
    RESULT_CHECK(outfile->Write(&m_lineOfSight, 4));
    RESULT_CHECK(outfile->Write(&m_garrisonCapacity, 1));
    RESULT_CHECK(outfile->Write(&m_radiusX, 4));
    RESULT_CHECK(outfile->Write(&m_radiusY, 4));
    RESULT_CHECK(outfile->Write(&m_attributeMaxAmount, 2));
    RESULT_CHECK(outfile->Write(&m_attributeAmountHeld[0], 4));
    RESULT_CHECK(outfile->Write(&m_disabled, 1));
    return Result("", 0);
}
