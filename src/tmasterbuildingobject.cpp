// tmasterbuildingobject.cpp: the template of the buildings (TRIBE_Master_Building_Object,
// tmasterobject.h). Partly reconstructed: its reading from the data file (the
// constructor and load) and the destructor; its other slots are declared in
// the header and not reconstructed yet.
//
// Original path: not known; tmasterbuildingobject.cpp is provisional, after the class.

#include "tmasterobject.h"

#include "engine/render/sprite.h"
#include "t_b_obj.h"
#include "game/baseworld.h"
#include "rgesound.h"
#include "game/world/worldplayerbase.h"
#include "move_obj.h"
#include "masterobject.h"
#include "m_s_obj.h"
#include "map.h"
#include "engine/render/shape.h"
#include "game/basegame.h"
#include "view.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0x8cb2c0
TRIBE_Master_Building_Object::TRIBE_Master_Building_Object(FILE *infile, MasterSprites *sprites,
                                                           MasterSounds *sounds, short id, int load)
    : TRIBE_Master_Combat_Object(infile, sprites, sounds, id, 0)
{
    if (load)
        loadText(infile, sprites, sounds, id);
}

// 0x8cb340
// The base's members are not copied by the base: this class's own copy
// copies them all when asked to.
TRIBE_Master_Building_Object::TRIBE_Master_Building_Object(TRIBE_Master_Building_Object *other, int copyMembers) : TRIBE_Master_Combat_Object(other, 0)
{
    if (copyMembers)
        copyFrom(other);
}

// 0x8cb3b0
TRIBE_Master_Building_Object::TRIBE_Master_Building_Object(Result *result, Stream *stream, MasterSprites *sprites,
                                                           MasterSounds *sounds, int load)
    : TRIBE_Master_Combat_Object(result, stream, sprites, sounds, 0)
{
    *result = Result(*result);
    if (!result->failure && load)
        *result = this->load(stream, sprites, sounds);
}

// 0x8cb500
// Its base's part first, read only by this class's own reading of a
// player's copy (which reads the base's too).
TRIBE_Master_Building_Object::TRIBE_Master_Building_Object(Result *result, Stream *stream, RGE_Master_Static_Object **worldMasters,
                 MasterSprites *sprites, MasterSounds *sounds, int load)
    : TRIBE_Master_Combat_Object(result, stream, worldMasters, sprites, sounds, 0)
{
    *result = Result(*result);
    if (!result->failure && load)
        *result = small_load(stream, worldMasters, sprites, sounds);
}

// 0x8cb650, 0x8cb6a0 (deleting)
TRIBE_Master_Building_Object::~TRIBE_Master_Building_Object()
{
}

// 0x8cb6d0
// A building's place is always put on the tiles.
unsigned char TRIBE_Master_Building_Object::adjustPlacement(float *x, float *y, BaseWorld *world, char snapToTile)
{
    return RGE_Master_Static_Object::adjustPlacement(x, y, world, 1);
}

// 0x8cb6e0
// Slot 9: a wall or a gate (classes 0x36, 0x33) takes the game's combat
// object's tests as they are; any other building those without the objects
// of any height (and the 12th argument given as checkObjects), then, when
// they pass and with checkObjects, its own look at the objects within 8
// tiles whose rectangles meet its own (its radius or its clearance size):
// not `ignore`, not gone (state 7 on); for a farm (0x32, 0x4a3) none moving
// with a speed; for the class 0x27 (a dock) no ship of its class 0x1b of
// the same player; a building of +0x255 only between allies both ways;
// none standing (state 2) and moving with a speed that is gaia's, the
// player's own, or an ally's both ways out of the game mode 7; not one the
// master may be built on; a tree (class 0xf) fallen (state 3 on) only on
// the terrains 10, 13, 17 to 21, 48 to 50, 55 and 56; with both radii and
// a height (none is 1 for a building other than a farm, and for the
// classes 5 and 0x21), or a farm's or 0x3b's master. One in the way is 6
// (its number into `obstacle`); else 0.
// TODO(decomp): the 12th argument is passed on as checkObjects (and 0 in
// its own place); kept.
char TRIBE_Master_Building_Object::checkPlacement(WorldPlayerBase *player, float x, float y, int *obstacle,
                                           char checkExplored, char checkHill, int unused1, char useClearance,
                                           char anyHeight, char checkObjects, RGE_Static_Object *ignore, int mode)
{
    RGE_Map *map = player->m_world->m_map;
    if (m_objectClass == 0x36 || m_objectClass == 0x33)
        return TRIBE_Master_Combat_Object::checkPlacement(player, x, y, obstacle, checkExplored, checkHill, unused1,
                                                   useClearance, anyHeight, checkObjects, ignore, mode);
    char result = TRIBE_Master_Combat_Object::checkPlacement(player, x, y, obstacle, checkExplored, checkHill, unused1,
                                                      useClearance, 0, (char)mode, ignore, 0);
    if (result != 0 || checkObjects == 0)
        return result;
    float radiusX;
    float radiusY;
    if (useClearance) {
        radiusX = m_clearanceSize[0];
        radiusY = m_clearanceSize[1];
    } else {
        radiusX = m_radiusX;
        radiusY = m_radiusY;
    }
    short left = (short)(x - (4.0f + 4.0f));
    if (left < 0)
        left = 0;
    short top = (short)(y - (4.0f + 4.0f));
    short right = (short)(4.0f + 4.0f + x);
    if (right >= map->m_width)
        right = map->m_width - 1;
    short bottom = (short)(4.0f + 4.0f + y);
    if (bottom >= map->m_height)
        bottom = map->m_height - 1;
    if (top < 0)
        top = 0;
    for (short row = top; row <= bottom; row++) {
        for (short column = left; column <= right; column++) {
            RGE_Tile *tile = &map->m_tileRows[row][column];
            for (int k = 0; k < tile->m_objectCount; k++) {
                RGE_Static_Object *object = tile->m_objectArray[k];
                if (object == ignore || object->m_state >= 7)
                    continue;
                if ((m_id == 0x32 || m_id == 0x4a3) && object->m_master->m_masterType >= 30
                    && static_cast<RGE_Master_Moving_Object *>(object->m_master)->m_speed > 0.0f)
                    continue;
                if (m_objectClass == 0x27 && object->m_master->m_objectClass == 0x1b && object->m_owner == player)
                    continue;
                if (object->m_master->m_masterType == 80 && object->m_master->m_objectClass != 0x33
                    && object->m_master->m_objectClass != 0x36 && static_cast<TRIBE_Building_Object *>(object)->m_isNotSolid
                    && (!player->isAllyOf(object->m_owner) || !object->m_owner->isAllyOf(player)))
                    continue;
                bool passable = object->m_master->m_masterType >= 30 && object->m_state == 2
                                && static_cast<RGE_Master_Moving_Object *>(object->m_master)->m_speed > 0.0f
                                && ((player->isAllyOf(object->m_owner) && object->m_owner->isAllyOf(player)
                                     && g_game->getGameOptions().pointer->mGameMode != 7)
                                    || object->m_owner->m_index == 0 || object->m_owner->m_index == player->m_index);
                if (passable)
                    continue;
                RGE_Master_Static_Object *master = object->m_master;
                if (master->m_canBeBuiltOn == 1)
                    continue;
                short objectClass = master->m_objectClass;
                if (objectClass == 0xf && object->m_state > 2 && object->m_tile != NULL) {
                    switch (object->m_tile->m_terrain) {
                    case 10:
                    case 0xd:
                    case 0x11:
                    case 0x12:
                    case 0x13:
                    case 0x14:
                    case 0x15:
                    case 0x30:
                    case 0x31:
                    case 0x32:
                    case 0x37:
                    case 0x38:
                        break;
                    default:
                        continue;
                    }
                }
                float objectHeight = master->m_radiusZ;
                float objectRadiusX = master->m_radiusX;
                float objectRadiusY = master->m_radiusY;
                if (objectHeight == 0.0f && master->m_masterType == 80 && master->m_id != 0x32
                    && master->m_id != 0x4a3)
                    objectHeight = 1.0f;
                else if (objectHeight == 0.0f && (objectClass == 5 || objectClass == 0x21))
                    objectHeight = 1.0f;
                if (!(objectRadiusX > 0.0f) || !(objectRadiusY > 0.0f))
                    continue;
                if (!(objectHeight > 0.0f) && master->m_id != 0x32 && master->m_id != 0x4a3 && master->m_id != 0x3b)
                    continue;
                float dy = object->m_y - y;
                float dx = object->m_x - x;
                if (dy < 0.0f)
                    dy = -dy;
                if (dx < 0.0f)
                    dx = -dx;
                if (dx < objectRadiusX + radiusX && dy < objectRadiusY + radiusY) {
                    if (obstacle != NULL)
                        *obstacle = object->m_id;
                    return 6;
                }
            }
        }
    }
    return 0;
}

// 0x8cbc20
// The objects on the tiles within 8 of the place, but the two given and the
// gone (state 7 on), that stand in the way: for a farm (0x32, 0x4a3) not a
// moving one (master type 30 on) with a speed; a building of +0x255 only
// between allies both ways; not one the master may be built on (+0x53),
// with both radii, and a height or a farm's or 0x3b's master; within the
// master's radii of the place on both axes. Such an object of a moving
// master, standing (state 2) and not tied to the first one given (its slot
// 55), is sent out of the building's rectangle (one tile round it, two to
// the left). The reach, 8, is 4.0f + 4.0f: the executable adds the two
// at run time.
char TRIBE_Master_Building_Object::checkObjectsInWay(WorldPlayerBase *player, float x, float y,
                                                RGE_Static_Object *ignore1, RGE_Static_Object *ignore2)
{
    float radiusX = m_radiusX;
    float radiusY = m_radiusY;
    RGE_Map *map = player->m_world->m_map;
    char blocked = 0;
    short left = 0;
    if ((short)(int)(x - (4.0f + 4.0f)) >= 0)
        left = (short)(int)(x - (4.0f + 4.0f));
    short top = (short)(int)(y - (4.0f + 4.0f));
    short right = (short)(int)(x + (4.0f + 4.0f));
    if (!(right < map->m_width))
        right = (short)(map->m_width - 1);
    short bottom = (short)(int)(y + (4.0f + 4.0f));
    if (!(bottom < map->m_height))
        bottom = (short)(map->m_height - 1);
    if (top < 0)
        top = 0;
    for (short row = top; row <= bottom; row++) {
        RGE_Tile *tile = &map->m_tileRows[row][left];
        for (short column = left; column <= right; column++, tile++) {
            for (int i = 0; i < tile->m_objectCount; i++) {
                RGE_Static_Object *object = tile->m_objectArray[i];
                if (object == ignore1 || object == ignore2 || object->m_state >= 7)
                    continue;
                if (m_id == 0x32 || m_id == 0x4a3) {
                    if (object->m_master->m_masterType >= 30
                        && static_cast<RGE_Master_Moving_Object *>(object->m_master)->m_speed > 0.0f)
                        continue;
                }
                if (object->m_master->m_masterType == 80 && static_cast<TRIBE_Building_Object *>(object)->m_isNotSolid
                    && (!player->isAllyOf(object->m_owner) || !object->m_owner->isAllyOf(player)))
                    continue;
                RGE_Master_Static_Object *master = object->m_master;
                if (master->m_canBeBuiltOn == 1 || !(master->m_radiusX > 0.0f) || !(master->m_radiusY > 0.0f))
                    continue;
                if (!(master->m_radiusZ > 0.0f) && master->m_id != 0x32 && master->m_id != 0x4a3 && master->m_id != 0x3b)
                    continue;
                float dy = object->m_y - y;
                float dx = object->m_x - x;
                if (dy < 0.0f)
                    dy = -dy;
                if (dx < 0.0f)
                    dx = -dx;
                if (!(dx < radiusX) || !(dy < radiusY))
                    continue;
                if (object->getActionTarget() != ignore1 && object->m_master->m_masterType >= 30 && object->m_state == 2)
                    static_cast<RGE_Moving_Object *>(object)->moveOutOfRectangle(
                        (int)(x - radiusX - 2.0f), (int)(y - radiusY - 1.0f), (int)(radiusX + x + 1.0f),
                        (int)(radiusY + y + 1.0f));
                blocked = 1;
            }
        }
    }
    if (blocked)
        return 6;
    return 0;
}

// 0x8cbfb0
// The game's unit upgrade, then the building's members.
void TRIBE_Master_Building_Object::upgradeTo(RGE_Master_Static_Object *newMaster)
{
    TRIBE_Master_Combat_Object::upgradeTo(newMaster);
    TRIBE_Master_Building_Object *other = (TRIBE_Master_Building_Object *)newMaster;
    m_constructionGraphic = other->m_constructionGraphic;
    m_snowGraphic = other->m_snowGraphic;
    m_constructionSound = other->m_constructionSound;
    m_adjacentMode = other->m_adjacentMode;
    m_graphicsAngle = other->m_graphicsAngle;
    m_disappearsWhenBuilt = other->m_disappearsWhenBuilt;
    m_stackUnitId = other->m_stackUnitId;
    m_foundationTerrainId = other->m_foundationTerrainId;
    m_oldOverlayId = other->m_oldOverlayId;
    m_researchId = other->m_researchId;
    m_canBurn = other->m_canBurn;
    for (int i = 0; i < 4; i++) {
        m_annexUnits[i] = other->m_annexUnits[i];
        m_annexMisplacementX[i] = other->m_annexMisplacementX[i];
        m_annexMisplacementY[i] = other->m_annexMisplacementY[i];
    }
    m_headUnit = other->m_headUnit;
    m_transformUnit = other->m_transformUnit;
    m_transformSound = other->m_transformSound;
    m_garrisonType = other->m_garrisonType;
    m_garrisonHealRate = other->m_garrisonHealRate;
    m_garrisonRepairRate = other->m_garrisonRepairRate;
    m_pileUnit = other->m_pileUnit;
    for (int i = 0; i < 6; i++)
        m_lootingTable[i] = other->m_lootingTable[i];
}

// 0x8cc1a0
// 0.924: the same calls and stores in order; the executable's frame is smaller
// and its slots and the annexes' offsets' registers differ (layout only).
// Slot 14: the static object's draw with the building's own facet (its
// graphics angle, or with the adjacent mode the facet before the one
// given, 2 for 0), then for a stacked building (+0x1ea) each of the
// standing sprite's deltas but one of itself with a height, at its
// offset (the records' row moved by it); the outline is its radius's, on
// the world's map of the base game.
void TRIBE_Master_Building_Object::drawPlacement(TDrawArea *area, short x, short y, RGE_Color_Table *color, int facet,
                                            int frame, int outline, unsigned char flags)
{
    if (m_standingSprite == NULL)
        return;
    int angle = m_graphicsAngle;
    if (m_adjacentMode != 0)
        angle = facet == 0 ? 2 : facet - 1;
    m_standingSprite->draw(angle, frame, x, y, x, y, color, area, 10, -1);
    if (m_stackUnitId != -1 && m_standingSprite != NULL) {
        short count = m_standingSprite->m_deltaCount;
        if (count > 1) {
            int row = g_shapeDrawUnk1;
            for (short i = 0; i < count; i++) {
                RGE_Sprite *sprite = m_standingSprite;
                RGE_Sprite_Delta *delta;
                if (i < sprite->m_deltaCount && (delta = &sprite->m_deltas[i]) != NULL && delta->m_sprite != sprite) {
                    int offsetY = delta->m_offsetY;
                    if (offsetY != 0) {
                        g_shapeDrawUnk1 = row + offsetY;
                        delta->m_sprite->draw(angle, frame, delta->m_offsetX + x, y + offsetY, delta->m_offsetX + x,
                                              y + offsetY, color, area, 10, -1);
                    }
                }
            }
            g_shapeDrawUnk1 = row;
        }
    }
    if (outline == 0)
        return;
    RGE_Map *map = g_baseGame->world->m_map;
    float radiusX = m_radiusX;
    float radiusY = m_radiusY;
    short x1, y1, x2, y2, x3, y3, x4, y4;
    map->mapToScreen(&x1, &y1, radiusX, -radiusY, 0.0f, x, y);
    map->mapToScreen(&x2, &y2, radiusX, radiusY, 0.0f, x, y);
    map->mapToScreen(&x3, &y3, -radiusX, radiusY, 0.0f, x, y);
    map->mapToScreen(&x4, &y4, -radiusX, -radiusY, 0.0f, x, y);
    g_shapeRenderer->addFigure(1, y + 1, x1 + 1, y1 + 1, x2 + 1, y2 + 1, x3 + 1, y3 + 1, x4 + 1, y4 + 1, 11, 0,
                               g_shapeDrawUnk3);
    g_shapeRenderer->addFigure(1, y, x1, y1, x2, y2, x3, y3, x4, y4, 11, flags, g_shapeDrawUnk3);
}

// 0x8cc490
RGE_Master_Static_Object *TRIBE_Master_Building_Object::copy()
{
    return new TRIBE_Master_Building_Object(this, 1);
}

// 0x8cc520
RGE_Static_Object *TRIBE_Master_Building_Object::make_new_obj(WorldPlayerBase *owner, float x, float y, float z)
{
    return new TRIBE_Building_Object(this, owner, x, y, z, 1);
}

// 0x8cc5e0
RGE_Static_Object *TRIBE_Master_Building_Object::make_new_building(WorldPlayerBase *owner, float x, float y, float z,
                                                                   int uniqueBuildId)
{
    return new TRIBE_Building_Object(this, owner, x, y, z, uniqueBuildId, 1);
}

// 0x8cc6a0
// Attribute 17, the graphics' angle; 108, the garrison's heal rate; the
// others the game's combat object's.
void TRIBE_Master_Building_Object::setAttribute(float amount, unsigned char attribute)
{
    switch (attribute) {
    case 17:
        m_graphicsAngle = (short)amount;
        break;
    case 108:
        m_garrisonHealRate = amount;
        break;
    default:
        TRIBE_Master_Combat_Object::setAttribute(amount, attribute);
        break;
    }
}

// 0x8cc6e0
void TRIBE_Master_Building_Object::addAttribute(float amount, unsigned char attribute)
{
    switch (attribute) {
    case 17:
        m_graphicsAngle += (short)amount;
        break;
    case 108:
        m_garrisonHealRate += amount;
        break;
    default:
        TRIBE_Master_Combat_Object::addAttribute(amount, attribute);
        break;
    }
}

// 0x8cc730
// Attribute 17 is not multiplied: the game's combat object's (which
// passes it on to the engine's, where nothing takes it).
void TRIBE_Master_Building_Object::multiplyAttribute(float amount, unsigned char attribute)
{
    if (attribute != 108)
        TRIBE_Master_Combat_Object::multiplyAttribute(amount, attribute);
    else
        m_garrisonHealRate *= amount;
}

// 0x8cc770
// The TRIBE combat object's whole master, then what load reads after it:
// the construction and snow graphics by their numbers (-1 for none), the
// adjacent mode and the members behind it, the four annexes, the head and
// transform units, the transform and construction sounds by their numbers,
// the garrison, the pile unit and the looting table.
Result TRIBE_Master_Building_Object::save(Stream *stream)
{
    RESULT_CHECK(TRIBE_Master_Combat_Object::save(stream));
    int constructionGraphic = m_constructionGraphic == NULL ? -1 : (unsigned short)m_constructionGraphic->m_id;
    int snowGraphic = m_snowGraphic == NULL ? -1 : (unsigned short)m_snowGraphic->m_id;
    int constructionSound = m_constructionSound == NULL ? -1 : (unsigned short)m_constructionSound->m_id;
    int transformSound = m_transformSound == NULL ? -1 : (unsigned short)m_transformSound->m_id;
    RESULT_CHECK(stream->Write(&constructionGraphic, 2));
    RESULT_CHECK(stream->Write(&snowGraphic, 2));
    RESULT_CHECK(stream->Write(&m_adjacentMode, 1));
    RESULT_CHECK(stream->Write(&m_graphicsAngle, 2));
    RESULT_CHECK(stream->Write(&m_disappearsWhenBuilt, 1));
    RESULT_CHECK(stream->Write(&m_stackUnitId, 2));
    RESULT_CHECK(stream->Write(&m_foundationTerrainId, 2));
    RESULT_CHECK(stream->Write(&m_oldOverlayId, 2));
    RESULT_CHECK(stream->Write(&m_researchId, 2));
    RESULT_CHECK(stream->Write(&m_canBurn, 1));
    for (int i = 0; i < 4; i++) {
        RESULT_CHECK(stream->Write(&m_annexUnits[i], 2));
        RESULT_CHECK(stream->Write(&m_annexMisplacementX[i], 4));
        RESULT_CHECK(stream->Write(&m_annexMisplacementY[i], 4));
    }
    RESULT_CHECK(stream->Write(&m_headUnit, 2));
    RESULT_CHECK(stream->Write(&m_transformUnit, 2));
    RESULT_CHECK(stream->Write(&transformSound, 2));
    RESULT_CHECK(stream->Write(&constructionSound, 2));
    RESULT_CHECK(stream->Write(&m_garrisonType, 1));
    RESULT_CHECK(stream->Write(&m_garrisonHealRate, 4));
    RESULT_CHECK(stream->Write(&m_garrisonRepairRate, 4));
    RESULT_CHECK(stream->Write(&m_pileUnit, 2));
    for (int i = 0; i < 6; i++)
        RESULT_CHECK(stream->Write(&m_lootingTable[i], 1));
    return Result("", 0);
}

// 0x8ccf60
// The game's combat object's part, then the construction graphic (by
// number), the snow graphic (from version 11.53), the adjacent mode, the
// angle, whether it disappears once built, the stack unit, the foundation
// terrain, the old overlay, the research, whether it burns, the four annexes
// (the object, then where it stands), the head unit (from 9.89), the
// transform unit and sound, the construction sound, the garrison, the pile
// unit and the looting table (from 9.26; versions 9.06 to 9.26 read the pile
// unit and five pairs of numbers they drop), and the graphics and sounds by
// their numbers.
Result TRIBE_Master_Building_Object::load(Stream *stream, MasterSprites *sprites, MasterSounds *sounds)
{
    short constructionGraphic;
    short snowGraphic;
    short transformSound;
    short constructionSound;
    short dropped;

    RESULT_CHECK(TRIBE_Master_Combat_Object::load(stream, sprites, sounds));
    m_masterType = 80;
    RESULT_CHECK(stream->Read(&constructionGraphic, 2));
    if (g_readVersion >= 11.53f) {
        RESULT_CHECK(stream->Read(&snowGraphic, 2));
    } else {
        snowGraphic = -1;
    }
    RESULT_CHECK(stream->Read(&m_adjacentMode, 1));
    RESULT_CHECK(stream->Read(&m_graphicsAngle, 2));
    RESULT_CHECK(stream->Read(&m_disappearsWhenBuilt, 1));
    RESULT_CHECK(stream->Read(&m_stackUnitId, 2));
    RESULT_CHECK(stream->Read(&m_foundationTerrainId, 2));
    RESULT_CHECK(stream->Read(&m_oldOverlayId, 2));
    RESULT_CHECK(stream->Read(&m_researchId, 2));
    RESULT_CHECK(stream->Read(&m_canBurn, 1));
    for (int i = 0; i < 4; i++) {
        RESULT_CHECK(stream->Read(&m_annexUnits[i], 2));
        RESULT_CHECK(stream->Read(&m_annexMisplacementX[i], 4));
        RESULT_CHECK(stream->Read(&m_annexMisplacementY[i], 4));
    }
    if (g_readVersion >= 9.89f) {
        RESULT_CHECK(stream->Read(&m_headUnit, 2));
    } else {
        m_headUnit = -1;
    }
    RESULT_CHECK(stream->Read(&m_transformUnit, 2));
    RESULT_CHECK(stream->Read(&transformSound, 2));
    RESULT_CHECK(stream->Read(&constructionSound, 2));
    RESULT_CHECK(stream->Read(&m_garrisonType, 1));
    RESULT_CHECK(stream->Read(&m_garrisonHealRate, 4));
    RESULT_CHECK(stream->Read(&m_garrisonRepairRate, 4));
    if (g_readVersion >= 9.26f) {
        RESULT_CHECK(stream->Read(&m_pileUnit, 2));
        for (int i = 0; i < 6; i++)
            RESULT_CHECK(stream->Read(&m_lootingTable[i], 1));
    } else {
        if (g_readVersion >= 9.06f) {
            RESULT_CHECK(stream->Read(&m_pileUnit, 2));
            for (int i = 0; i < 5; i++) {
                RESULT_CHECK(stream->Read(&dropped, 2));
                RESULT_CHECK(stream->Read(&dropped, 2));
            }
        } else {
            m_pileUnit = -1;
        }
        for (int i = 0; i < 6; i++)
            m_lootingTable[i] = 0;
    }
    m_transformSound =
        static_cast<RGE_Sound *>((transformSound >= 0 ? (*sounds)[transformSound] : ref_ptr<RefCounted>()).pointer);
    m_constructionGraphic =
        (constructionGraphic >= 0 ? (*sprites)[constructionGraphic] : ref_ptr<RGE_Sprite>()).pointer;
    m_snowGraphic = (snowGraphic >= 0 ? (*sprites)[snowGraphic] : ref_ptr<RGE_Sprite>()).pointer;
    m_constructionSound = static_cast<RGE_Sound *>(
        (constructionSound >= 0 ? (*sounds)[constructionSound] : ref_ptr<RefCounted>()).pointer);
    return Result("", 0);
}

// 0x8cdac0
// Reads what small_save (0x8ce4c0) writes: the game's combat object's
// part, then the master type, 80, the members it does not write copied
// from the world's master of its copy's number, and the graphics' angle.
Result TRIBE_Master_Building_Object::small_load(Stream *stream, RGE_Master_Static_Object **worldMasters,
                                                MasterSprites *sprites, MasterSounds *sounds)
{
    RESULT_CHECK(TRIBE_Master_Combat_Object::small_load(stream, worldMasters, sprites, sounds));
    TRIBE_Master_Building_Object *other = static_cast<TRIBE_Master_Building_Object *>(worldMasters[m_copyId]);
    m_masterType = 80;
    if (other != NULL) {
        m_constructionGraphic = other->m_constructionGraphic;
        m_snowGraphic = other->m_snowGraphic;
        m_adjacentMode = other->m_adjacentMode;
        m_graphicsAngle = other->m_graphicsAngle;
        m_disappearsWhenBuilt = other->m_disappearsWhenBuilt;
        m_stackUnitId = other->m_stackUnitId;
        m_foundationTerrainId = other->m_foundationTerrainId;
        m_oldOverlayId = other->m_oldOverlayId;
        m_researchId = other->m_researchId;
        m_canBurn = other->m_canBurn;
        for (int i = 0; i < 4; i++) {
            m_annexUnits[i] = other->m_annexUnits[i];
            m_annexMisplacementX[i] = other->m_annexMisplacementX[i];
            m_annexMisplacementY[i] = other->m_annexMisplacementY[i];
        }
        m_headUnit = other->m_headUnit;
        m_transformUnit = other->m_transformUnit;
        m_transformSound = other->m_transformSound;
        m_constructionSound = other->m_constructionSound;
        m_garrisonType = other->m_garrisonType;
        m_garrisonHealRate = other->m_garrisonHealRate;
        m_garrisonRepairRate = other->m_garrisonRepairRate;
        m_pileUnit = other->m_pileUnit;
        for (int i = 0; i < 6; i++)
            m_lootingTable[i] = other->m_lootingTable[i];
    }
    RESULT_CHECK(stream->Read(&m_graphicsAngle, 2));
    return Result();
}

// 0x8cdee0
// The game's combat object's line, then the building's: its graphics, its
// modes and numbers, the four annexes (each on a line), the head and
// transform units, the sounds, the garrison and the pile, and the looting
// table (a number each); 1.
int TRIBE_Master_Building_Object::loadText(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id)
{
    short constructionGraphic;
    short snowGraphic;
    short adjacentMode;
    short disappearsWhenBuilt;
    short canBurn;
    short transformSound;
    short constructionSound;
    short garrisonType;
    short loot;

    TRIBE_Master_Combat_Object::loadText(infile, sprites, sounds, id);
    m_masterType = 80;
    fscanf(infile, "%hd %hd %hd %hd %hd %hd %hd %hd %hd %hd", &constructionGraphic, &snowGraphic, &adjacentMode,
           &m_graphicsAngle, &disappearsWhenBuilt, &m_stackUnitId, &m_foundationTerrainId, &m_oldOverlayId,
           &m_researchId, &canBurn);
    for (int i = 0; i < 4; i++)
        fscanf(infile, "%hd %f %f", &m_annexUnits[i], &m_annexMisplacementX[i], &m_annexMisplacementY[i]);
    fscanf(infile, "%hd %hd %hd %hd %hd %f %f %hd", &m_headUnit, &m_transformUnit, &transformSound,
           &constructionSound, &garrisonType, &m_garrisonHealRate, &m_garrisonRepairRate, &m_pileUnit);
    for (int i = 0; i < 6; i++) {
        fscanf(infile, "%hd", &loot);
        m_lootingTable[i] = static_cast<unsigned char>(loot);
    }
    m_adjacentMode = static_cast<unsigned char>(adjacentMode);
    m_disappearsWhenBuilt = static_cast<unsigned char>(disappearsWhenBuilt);
    m_transformSound =
        static_cast<RGE_Sound *>((transformSound >= 0 ? (*sounds)[transformSound] : ref_ptr<RefCounted>()).pointer);
    m_constructionGraphic =
        (constructionGraphic >= 0 ? (*sprites)[constructionGraphic] : ref_ptr<RGE_Sprite>()).pointer;
    m_snowGraphic = (snowGraphic >= 0 ? (*sprites)[snowGraphic] : ref_ptr<RGE_Sprite>()).pointer;
    m_constructionSound = static_cast<RGE_Sound *>(
        (constructionSound >= 0 ? (*sounds)[constructionSound] : ref_ptr<RefCounted>()).pointer);
    m_canBurn = static_cast<unsigned char>(canBurn);
    m_garrisonType = static_cast<unsigned char>(garrisonType);
    return 1;
}

// 0x8ce2c0
int TRIBE_Master_Building_Object::copyFrom(TRIBE_Master_Building_Object *other)
{
    TRIBE_Master_Combat_Object::copyFrom(other);
    m_masterType = 80;
    m_constructionGraphic = other->m_constructionGraphic;
    m_snowGraphic = other->m_snowGraphic;
    m_adjacentMode = other->m_adjacentMode;
    m_graphicsAngle = other->m_graphicsAngle;
    m_disappearsWhenBuilt = other->m_disappearsWhenBuilt;
    m_stackUnitId = other->m_stackUnitId;
    m_foundationTerrainId = other->m_foundationTerrainId;
    m_oldOverlayId = other->m_oldOverlayId;
    m_researchId = other->m_researchId;
    m_canBurn = other->m_canBurn;
    for (int i = 0; i < 4; i++) {
        m_annexUnits[i] = other->m_annexUnits[i];
        m_annexMisplacementX[i] = other->m_annexMisplacementX[i];
        m_annexMisplacementY[i] = other->m_annexMisplacementY[i];
    }
    m_headUnit = other->m_headUnit;
    m_transformUnit = other->m_transformUnit;
    m_transformSound = other->m_transformSound;
    m_constructionSound = other->m_constructionSound;
    m_garrisonType = other->m_garrisonType;
    m_garrisonHealRate = other->m_garrisonHealRate;
    m_garrisonRepairRate = other->m_garrisonRepairRate;
    m_pileUnit = other->m_pileUnit;
    for (int i = 0; i < 6; i++)
        m_lootingTable[i] = other->m_lootingTable[i];
    return 1;
}

// 0x8ce4c0
// The game's combat object's part of a player's copy, then the graphics'
// angle.
Result TRIBE_Master_Building_Object::small_save(Stream *outfile)
{
    RESULT_CHECK(TRIBE_Master_Combat_Object::small_save(outfile));
    RESULT_CHECK(outfile->Write(&m_graphicsAngle, 2));
    return Result();
}
