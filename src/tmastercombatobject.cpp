// tmastercombatobject.cpp: the template of the game's fighting objects (TRIBE_Master_Combat_Object,
// tmasterobject.h). Partly reconstructed: its reading from the data file (the
// constructor and load) and the destructor; its other slots are declared in
// the header and not reconstructed yet.
//
// Original path: not known; tmastercombatobject.cpp is provisional, after the class.

#include "tmasterobject.h"

#include "engine/render/sprite.h"
#include "t_c_obj.h"
#include "task.h"
#include "game/baseworld.h"
#include "game/basegame.h"
#include "game/world/worldplayer.h"
#include "ani_obj.h"
#include "t_b_obj.h"
#include "map.h"
#include "stat_obj.h"

// The game's two speed factors (0xaadfd8, 0xaadfdc; game/game.cpp's): the
// reading scales some times and rates by them.
extern float g_turboSpeedFactor;
extern float g_turboTradeFactor;

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0x8ce680
TRIBE_Master_Combat_Object::TRIBE_Master_Combat_Object(FILE *infile, MasterSprites *sprites, MasterSounds *sounds,
                                                       short id, int load)
    : RGE_Master_Combat_Object(infile, sprites, sounds, id, 0)
{
    if (load)
        loadText(infile, sprites, sounds, id);
}

// 0x8ce700
// The base's members are not copied by the base: this class's own copy
// copies them all when asked to.
TRIBE_Master_Combat_Object::TRIBE_Master_Combat_Object(TRIBE_Master_Combat_Object *other, int copyMembers) : RGE_Master_Combat_Object(other, 0)
{
    if (copyMembers)
        copyFrom(other);
}

// 0x8ce770
TRIBE_Master_Combat_Object::TRIBE_Master_Combat_Object(Result *result, Stream *stream, MasterSprites *sprites,
                                                       MasterSounds *sounds, int load)
    : RGE_Master_Combat_Object(result, stream, sprites, sounds, 0)
{
    *result = Result(*result);
    if (!result->failure && load)
        *result = this->load(stream, sprites, sounds);
}

// 0x8ce8c0
// Its base's part first, read only by this class's own reading of a
// player's copy (which reads the base's too).
TRIBE_Master_Combat_Object::TRIBE_Master_Combat_Object(Result *result, Stream *stream, RGE_Master_Static_Object **worldMasters,
                 MasterSprites *sprites, MasterSounds *sounds, int load)
    : RGE_Master_Combat_Object(result, stream, worldMasters, sprites, sounds, 0)
{
    *result = Result(*result);
    if (!result->failure && load)
        *result = small_load(stream, worldMasters, sprites, sounds);
}

// 0x8cea10, 0x8cea60 (deleting)
TRIBE_Master_Combat_Object::~TRIBE_Master_Combat_Object()
{
}

// 0x8cea90
// Slot 9: the static object's tests without its objects' (and with no
// `ignore`); then, with checkObjects, the objects within 8 tiles whose
// rectangles meet its own (its radius, or its clearance size; 0 at once
// when both are none): not `ignore`, not gone (state 7 on), not one that
// can be built on, a building only when of the classes 0x33 or 0x36 or not
// +0x255; with `mode` 1 no animal (master type 70), with 2 none moving
// (+0xc0 above 0). A height of none is 1 for the master 0x3b and for a
// building other than 0x32 and 0x4a3. One in the way is 6 (its number into
// `obstacle`), or 9 in the scenario editor (program mode 4) when the
// master placed (the game's +0xcc) can go into it (0x8c4510, for the
// viewed player). Else the static object's result.
// TODO(decomp): master 0x3b sets its own height (+0x3c) to 1 here too.
// 0.921 (two attempts, below the 0.95 of game logic): the calls with their
// arguments, the tests in their order and the returns follow the
// executable's; it computes the four bounds interleaved, keeps the world
// from the start and walks the tiles by pointer where this build indexes
// them (registers and frame slots only).
char TRIBE_Master_Combat_Object::checkPlacement(WorldPlayerBase *player, float x, float y, int *obstacle,
                                         char checkExplored, char checkHill, int unused1, char useClearance,
                                         char anyHeight, char checkObjects, RGE_Static_Object *ignore, int mode)
{
    RGE_Map *map = player->m_world->m_map;
    char result = RGE_Master_Static_Object::checkPlacement(player, x, y, obstacle, checkExplored, checkHill, unused1,
                                                   useClearance, anyHeight, 0, ignore, 0);
    if (checkObjects == 0)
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
    if (radiusX <= 0.0f && radiusY <= 0.0f)
        return 0;
    short left = (short)(x - (4.0f + 4.0f));
    if (left < 0)
        left = 0;
    short right = (short)(4.0f + 4.0f + x);
    if (right >= map->m_width)
        right = map->m_width - 1;
    short top = (short)(y - (4.0f + 4.0f));
    if (top < 0)
        top = 0;
    short bottom = (short)(4.0f + 4.0f + y);
    if (bottom >= map->m_height)
        bottom = map->m_height - 1;
    if (m_id == 0x3b)
        m_radiusZ = 1.0f;
    if (anyHeight || m_radiusZ > 0.0f) {
        for (short row = top; row <= bottom; row++) {
            for (short column = left; column <= right; column++) {
                RGE_Tile *tile = &map->m_tileRows[row][column];
                for (int k = 0; k < tile->m_objectCount; k++) {
                    RGE_Static_Object *object = tile->m_objectArray[k];
                    if (object == ignore || object->m_state >= 7)
                        continue;
                    RGE_Master_Static_Object *master = object->m_master;
                    if (master->m_canBeBuiltOn == 1)
                        continue;
                    unsigned char type = master->m_masterType;
                    if (type == 80 && master->m_objectClass != 0x33 && master->m_objectClass != 0x36
                        && static_cast<TRIBE_Building_Object *>(object)->m_isNotSolid != 0)
                        continue;
                    if ((char)mode == 1) {
                        if (type == 70)
                            continue;
                    } else if ((char)mode == 2 && type == 70
                               && static_cast<RGE_Animated_Object *>(object)->m_currentSpeed > 0.0f) {
                        continue;
                    }
                    short id = master->m_id;
                    float objectRadiusX = master->m_radiusX;
                    float objectRadiusY = master->m_radiusY;
                    float objectHeight = master->m_radiusZ;
                    if (id == 0x3b || (objectHeight == 0.0f && type == 80 && id != 0x32 && id != 0x4a3))
                        objectHeight = 1.0f;
                    if (objectRadiusX > 0.0f && objectRadiusY > 0.0f && objectHeight > 0.0f && m_radiusZ > 0.0f) {
                        float dx = object->m_x - x;
                        float dy = object->m_y - y;
                        if (dy < 0.0f)
                            dy = -dy;
                        if (dx < 0.0f)
                            dx = -dx;
                        if (dx < objectRadiusX + radiusX && dy < objectRadiusY + radiusY) {
                            if (obstacle != NULL)
                                *obstacle = object->m_id;
                            if (g_baseGame->prog_mode.pointer->m_mode == 4) {
                                RGE_Static_Object *holder = player->m_world->getObject(object->m_id);
                                int placed;
                                if (holder != NULL && (placed = g_baseGame->placed_master_id) != -1
                                    && holder->m_master->m_masterType >= 70
                                    && static_cast<TRIBE_Combat_Object *>(holder)
                                               ->canHoldMaster(g_baseGame->getViewedPlayer(), placed, 0)
                                           == 1)
                                    return 9;
                            }
                            return 6;
                        }
                    }
                }
            }
        }
    }
    return result;
}

// 0x8cee50
// The combat object's upgrade, then the game's unit members.
void TRIBE_Master_Combat_Object::upgradeTo(RGE_Master_Static_Object *newMaster)
{
    RGE_Master_Combat_Object::upgradeTo(newMaster);
    TRIBE_Master_Combat_Object *other = (TRIBE_Master_Combat_Object *)newMaster;
    for (int i = 0; i < 3; i++)
        m_resourceCosts[i] = other->m_resourceCosts[i];
    m_trainTime = other->m_trainTime;
    m_trainLocationId = other->m_trainLocationId;
    m_buttonId = other->m_buttonId;
    m_displayedPierceArmor = other->m_displayedPierceArmor;
    m_rearAttackModifier = other->m_rearAttackModifier;
    m_flankAttackModifier = other->m_flankAttackModifier;
    m_creatableType = other->m_creatableType;
    m_totalProjectiles = other->m_totalProjectiles;
    m_maxTotalProjectiles = other->m_maxTotalProjectiles;
    m_projectileSpawningArea[0] = other->m_projectileSpawningArea[0];
    m_projectileSpawningArea[1] = other->m_projectileSpawningArea[1];
    m_projectileSpawningArea[2] = other->m_projectileSpawningArea[2];
    m_secondaryProjectileUnit = other->m_secondaryProjectileUnit;
    m_specialGraphic = other->m_specialGraphic;
    m_specialAbility = other->m_specialAbility;
    m_heroMode = other->m_heroMode;
    m_garrisonGraphic = other->m_garrisonGraphic;
}

// 0x8cef90
// Slot 24: a new list of the game's tasks (an old data file's own lists).
RGE_Task_List *TRIBE_Master_Combat_Object::createTaskList()
{
    return new TRIBE_Task_List();
}

// 0x8cf030
RGE_Master_Static_Object *TRIBE_Master_Combat_Object::copy()
{
    return new TRIBE_Master_Combat_Object(this, 1);
}

// 0x8cf0c0
RGE_Static_Object *TRIBE_Master_Combat_Object::make_new_obj(WorldPlayerBase *owner, float x, float y, float z)
{
    return new TRIBE_Combat_Object(this, owner, x, y, z, 1);
}

// 0x8cf180
// Attribute 100 sets every paid cost, 103-106 the paid cost of food, wood,
// gold (3) and stone (2); 101 the training time, 102 the projectiles, 107
// their most; the others the combat object's.
void TRIBE_Master_Combat_Object::setAttribute(float amount, unsigned char attribute)
{
    short resource = 0;
    switch (attribute) {
    case 100:
    case 103:
    case 104:
    case 105:
    case 106:
        switch (attribute) {
        case 100:
            resource = -1;
            break;
        case 103:
            resource = 0;
            break;
        case 104:
            resource = 1;
            break;
        case 105:
            resource = 3;
            break;
        case 106:
            resource = 2;
            break;
        }
        for (int i = 0; i < 3; i++) {
            if ((char)m_resourceCosts[i].paid != 0 && (resource == -1 || m_resourceCosts[i].type == resource))
                m_resourceCosts[i].amount = (short)amount;
        }
        return;
    case 101:
        m_trainTime = (short)amount;
        return;
    case 102:
        m_totalProjectiles = amount;
        return;
    case 107:
        m_maxTotalProjectiles = (unsigned char)amount;
        return;
    default:
        RGE_Master_Combat_Object::setAttribute(amount, attribute);
        return;
    }
}

// 0x8cf280
void TRIBE_Master_Combat_Object::addAttribute(float amount, unsigned char attribute)
{
    short resource = 0;
    switch (attribute) {
    case 100:
    case 103:
    case 104:
    case 105:
    case 106:
        switch (attribute) {
        case 100:
            resource = -1;
            break;
        case 103:
            resource = 0;
            break;
        case 104:
            resource = 1;
            break;
        case 105:
            resource = 3;
            break;
        case 106:
            resource = 2;
            break;
        }
        for (int i = 0; i < 3; i++) {
            if ((char)m_resourceCosts[i].paid != 0 && (resource == -1 || m_resourceCosts[i].type == resource))
                m_resourceCosts[i].amount += (short)amount;
        }
        return;
    case 101:
        m_trainTime += (short)amount;
        return;
    case 102:
        m_totalProjectiles += amount;
        return;
    case 107:
        m_maxTotalProjectiles += (unsigned char)amount;
        return;
    default:
        RGE_Master_Combat_Object::addAttribute(amount, attribute);
        return;
    }
}

// 0x8cf390
// The executable loads the projectiles before the amount in case 102 (one
// multiplication's operands the other way round): layout only.
void TRIBE_Master_Combat_Object::multiplyAttribute(float amount, unsigned char attribute)
{
    short resource = 0;
    switch (attribute) {
    case 100:
    case 103:
    case 104:
    case 105:
    case 106:
        switch (attribute) {
        case 100:
            resource = -1;
            break;
        case 103:
            resource = 0;
            break;
        case 104:
            resource = 1;
            break;
        case 105:
            resource = 3;
            break;
        case 106:
            resource = 2;
            break;
        }
        for (int i = 0; i < 3; i++) {
            if ((char)m_resourceCosts[i].paid != 0 && (resource == -1 || m_resourceCosts[i].type == resource))
                m_resourceCosts[i].amount = (short)((float)m_resourceCosts[i].amount * amount + 0.5f);
        }
        return;
    case 101:
        m_trainTime = (short)((float)m_trainTime * amount + 0.5f);
        return;
    case 102:
        m_totalProjectiles *= amount;
        return;
    case 107:
        m_maxTotalProjectiles = (unsigned char)((float)m_maxTotalProjectiles * amount + 0.5f);
        return;
    default:
        RGE_Master_Combat_Object::multiplyAttribute(amount, attribute);
        return;
    }
}

// 0x8cf4f0
// The combat object's whole master, then what load reads after it: the
// three resource costs, the training time and place, the button, the
// attack modifiers, the creatable type, the hero mode, the garrison
// graphic by its number (-1 for none), the projectiles, the secondary
// projectile, the special graphic and ability, and the displayed pierce
// armor.
Result TRIBE_Master_Combat_Object::save(Stream *stream)
{
    int garrisonGraphic = -1;
    if (m_garrisonGraphic != NULL)
        garrisonGraphic = m_garrisonGraphic->m_id;
    RESULT_CHECK(RGE_Master_Combat_Object::save(stream));
    for (int i = 0; i < 3; i++)
        RESULT_CHECK(stream->Write(&m_resourceCosts[i], 6));
    RESULT_CHECK(stream->Write(&m_trainTime, 2));
    RESULT_CHECK(stream->Write(&m_trainLocationId, 2));
    RESULT_CHECK(stream->Write(&m_buttonId, 1));
    RESULT_CHECK(stream->Write(&m_rearAttackModifier, 4));
    RESULT_CHECK(stream->Write(&m_flankAttackModifier, 4));
    RESULT_CHECK(stream->Write(&m_creatableType, 1));
    RESULT_CHECK(stream->Write(&m_heroMode, 1));
    RESULT_CHECK(stream->Write(&garrisonGraphic, 4));
    RESULT_CHECK(stream->Write(&m_totalProjectiles, 4));
    RESULT_CHECK(stream->Write(&m_maxTotalProjectiles, 1));
    RESULT_CHECK(stream->Write(&m_projectileSpawningArea[0], 4));
    RESULT_CHECK(stream->Write(&m_projectileSpawningArea[1], 4));
    RESULT_CHECK(stream->Write(&m_projectileSpawningArea[2], 4));
    RESULT_CHECK(stream->Write(&m_secondaryProjectileUnit, 4));
    RESULT_CHECK(stream->Write(&m_specialGraphic, 4));
    RESULT_CHECK(stream->Write(&m_specialAbility, 1));
    RESULT_CHECK(stream->Write(&m_displayedPierceArmor, 2));
    return Result("", 0);
}

// 0x8cfce0
// The combat object's part, then the three resource costs, the training
// time (scaled by the game's speed for some classes and objects, as the
// work rates), where it is trained, its button, its creatable type and
// attack modifiers, the hero mode, the garrison graphic (by number), the
// projectiles, the secondary projectile, the special graphic and ability,
// and the displayed pierce armor: read from version 7.01; before it, the
// best armor of the class 3 (else the base armor), and the displayed armor
// is the best of the class 4.
// 0.999 with the version tests in the executable's sense
// (`if (v >= K) read; else default;`: a NaN version takes the default, as the
// executable's jb does; lever bk) and the armour maximum tests with the
// entry first (lever ll).
Result TRIBE_Master_Combat_Object::load(Stream *stream, MasterSprites *sprites, MasterSounds *sounds)
{
    int garrisonGraphic;

    RESULT_CHECK(RGE_Master_Combat_Object::load(stream, sprites, sounds));
    m_masterType = 70;
    for (int i = 0; i < 3; i++)
        RESULT_CHECK(stream->Read(&m_resourceCosts[i], 6));
    RESULT_CHECK(stream->Read(&m_trainTime, 2));
    short objectClass = m_objectClass;
    if (objectClass == 4 || objectClass == 21)
        m_attributeMaxAmount = (short)(int)((float)m_attributeMaxAmount * g_turboSpeedFactor);
    if (objectClass == 4 || objectClass == 3 || objectClass == 21 || objectClass == 49)
        m_workRate = m_workRate * g_turboSpeedFactor;
    if (objectClass == 2 || m_id == 128 || m_id == 204)
        m_workRate = m_workRate * g_turboTradeFactor;
    if (objectClass == 52 || m_id == 82 || m_id == 276 || objectClass == 4 || objectClass == 2 ||
        objectClass == 21 || m_id == 128 || m_id == 204)
        m_trainTime = (short)(int)((float)m_trainTime * g_turboSpeedFactor);
    RESULT_CHECK(stream->Read(&m_trainLocationId, 2));
    RESULT_CHECK(stream->Read(&m_buttonId, 1));
    RESULT_CHECK(stream->Read(&m_rearAttackModifier, 4));
    RESULT_CHECK(stream->Read(&m_flankAttackModifier, 4));
    RESULT_CHECK(stream->Read(&m_creatableType, 1));
    if (g_readVersion >= 10.49f) {
        RESULT_CHECK(stream->Read(&m_heroMode, 1));
    } else {
        m_heroMode = 0;
    }
    if (g_readVersion >= 10.73f) {
        RESULT_CHECK(stream->Read(&garrisonGraphic, 4));
    } else {
        garrisonGraphic = -1;
    }
    m_garrisonGraphic = (garrisonGraphic >= 0 ? (*sprites)[garrisonGraphic] : ref_ptr<RGE_Sprite>()).pointer;
    if (g_readVersion >= 9.07f) {
        RESULT_CHECK(stream->Read(&m_totalProjectiles, 4));
        RESULT_CHECK(stream->Read(&m_maxTotalProjectiles, 1));
        RESULT_CHECK(stream->Read(&m_projectileSpawningArea[0], 4));
        RESULT_CHECK(stream->Read(&m_projectileSpawningArea[1], 4));
        RESULT_CHECK(stream->Read(&m_projectileSpawningArea[2], 4));
    } else {
        m_totalProjectiles = 1.0f;
        m_maxTotalProjectiles = 10;
        m_projectileSpawningArea[0] = 2.0f;
        m_projectileSpawningArea[1] = 0.5f;
        m_projectileSpawningArea[2] = 1.0f;
    }
    if (g_readVersion >= 9.08f) {
        RESULT_CHECK(stream->Read(&m_secondaryProjectileUnit, 4));
    } else {
        m_secondaryProjectileUnit = -1;
    }
    if (g_readVersion >= 9.2f) {
        RESULT_CHECK(stream->Read(&m_specialGraphic, 4));
        RESULT_CHECK(stream->Read(&m_specialAbility, 1));
    } else {
        m_specialGraphic = -1;
        m_specialAbility = 0;
    }
    if (g_readVersion >= 7.01f) {
        RESULT_CHECK(stream->Read(&m_displayedPierceArmor, 2));
    } else {
        RGE_Armor_Attack *armors = m_armors;
        m_displayedPierceArmor = -1;
        if (armors != NULL) {
            for (int i = 0; i < m_armorCount; i++) {
                if (armors[i].type == 3 && armors[i].amount > m_displayedPierceArmor)
                    m_displayedPierceArmor = armors[i].amount;
            }
        }
        if (armors == NULL || m_displayedPierceArmor == -1)
            m_displayedPierceArmor = m_baseArmor;
        m_displayedArmor = 0;
        if (armors != NULL) {
            for (int i = 0; i < m_armorCount; i++) {
                if (armors[i].type == 4 && armors[i].amount > m_displayedArmor)
                    m_displayedArmor = armors[i].amount;
            }
        }
    }
    return Result("", 0);
}

// 0x8d0830
// Reads what small_save (0x8d11b0) writes: the combat object's part, then
// the master type, 70, the members it does not write copied from the
// world's master of its copy's number, the costs, the train time, the
// projectiles and, from version 11.49, their most (the save always writes
// it).
Result TRIBE_Master_Combat_Object::small_load(Stream *stream, RGE_Master_Static_Object **worldMasters,
                                              MasterSprites *sprites, MasterSounds *sounds)
{
    RESULT_CHECK(RGE_Master_Combat_Object::small_load(stream, worldMasters, sprites, sounds));
    TRIBE_Master_Combat_Object *other = static_cast<TRIBE_Master_Combat_Object *>(worldMasters[m_copyId]);
    m_masterType = 70;
    if (other != NULL) {
        for (int i = 0; i < 3; i++)
            m_resourceCosts[i] = other->m_resourceCosts[i];
        m_trainTime = other->m_trainTime;
        m_trainLocationId = other->m_trainLocationId;
        m_buttonId = other->m_buttonId;
        m_displayedPierceArmor = other->m_displayedPierceArmor;
        m_rearAttackModifier = other->m_rearAttackModifier;
        m_flankAttackModifier = other->m_flankAttackModifier;
        m_creatableType = other->m_creatableType;
        m_totalProjectiles = other->m_totalProjectiles;
        m_maxTotalProjectiles = other->m_maxTotalProjectiles;
        m_projectileSpawningArea[0] = other->m_projectileSpawningArea[0];
        m_projectileSpawningArea[1] = other->m_projectileSpawningArea[1];
        m_projectileSpawningArea[2] = other->m_projectileSpawningArea[2];
        m_secondaryProjectileUnit = other->m_secondaryProjectileUnit;
        m_specialGraphic = other->m_specialGraphic;
        m_specialAbility = other->m_specialAbility;
        m_heroMode = other->m_heroMode;
        m_garrisonGraphic = other->m_garrisonGraphic;
    }
    for (int i = 0; i < 3; i++)
        RESULT_CHECK(stream->Read(&m_resourceCosts[i], 6));
    RESULT_CHECK(stream->Read(&m_trainTime, 2));
    RESULT_CHECK(stream->Read(&m_totalProjectiles, 4));
    if (g_readVersion >= 11.49f)
        RESULT_CHECK(stream->Read(&m_maxTotalProjectiles, 1));
    return Result();
}

// 0x8d0dc0
// The combat object's line, then the three costs (each on a line), the
// training, the modifiers, the projectiles, the special ability, the hero
// mode and the garrison graphic; the pierce armor shown is the best armor
// of class 3 (else the base armor), the armor shown the best of class 4
// (else 0); 1.
// TODO(decomp): a cost's "paid" is read with %hd and only its low byte
// kept; the hero mode and the garrison graphic are read with %c into
// shorts whose high bytes are never set (the hero mode then compared with
// 1 whole); the special ability is set from its number, then cleared.
int TRIBE_Master_Combat_Object::loadText(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id)
{
    short paid;
    short buttonId;
    short creatableType;
    int specialAbility;
    short heroMode;
    short garrisonGraphic;

    RGE_Master_Combat_Object::loadText(infile, sprites, sounds, id);
    m_masterType = 70;
    for (int i = 0; i < 3; i++) {
        fscanf(infile, "%hd %hd %hd", &m_resourceCosts[i].type, &m_resourceCosts[i].amount, &paid);
        *reinterpret_cast<unsigned char *>(&m_resourceCosts[i].paid) = static_cast<unsigned char>(paid);
    }
    fscanf(infile, "%hd %hd %hd %f %f %hd %f %c %f %f %f %ld %ld %ld %c %c", &m_trainTime, &m_trainLocationId,
           &buttonId, &m_rearAttackModifier, &m_flankAttackModifier, &creatableType, &m_totalProjectiles,
           &m_maxTotalProjectiles, &m_projectileSpawningArea[0], &m_projectileSpawningArea[1],
           &m_projectileSpawningArea[2], &m_secondaryProjectileUnit, &m_specialGraphic, &specialAbility, &heroMode,
           &garrisonGraphic);
    m_heroMode = heroMode == 1;
    if (specialAbility < 0)
        m_specialAbility = 0;
    else
        m_specialAbility = static_cast<unsigned char>(specialAbility);
    m_specialAbility = 0;
    m_garrisonGraphic = (garrisonGraphic >= 0 ? (*sprites)[garrisonGraphic] : ref_ptr<RGE_Sprite>()).pointer;
    RGE_Armor_Attack *armors = m_armors;
    m_buttonId = static_cast<unsigned char>(buttonId);
    m_creatableType = static_cast<unsigned char>(creatableType);
    m_displayedPierceArmor = -1;
    if (armors != NULL) {
        for (int i = 0; i < m_armorCount; i++) {
            if (armors[i].type == 3 && armors[i].amount > m_displayedPierceArmor)
                m_displayedPierceArmor = armors[i].amount;
        }
        if (m_displayedPierceArmor != -1)
            goto pierceSet;
    }
    m_displayedPierceArmor = m_baseArmor;
pierceSet:
    m_displayedArmor = 0;
    if (armors != NULL) {
        for (int i = 0; i < m_armorCount; i++) {
            if (armors[i].type == 4 && armors[i].amount > m_displayedArmor)
                m_displayedArmor = armors[i].amount;
        }
    }
    return 1;
}

// 0x8d1060
int TRIBE_Master_Combat_Object::copyFrom(TRIBE_Master_Combat_Object *other)
{
    RGE_Master_Combat_Object::copyFrom(other);
    m_masterType = 70;
    for (int i = 0; i < 3; i++)
        m_resourceCosts[i] = other->m_resourceCosts[i];
    m_trainTime = other->m_trainTime;
    m_trainLocationId = other->m_trainLocationId;
    m_buttonId = other->m_buttonId;
    m_displayedPierceArmor = other->m_displayedPierceArmor;
    m_rearAttackModifier = other->m_rearAttackModifier;
    m_flankAttackModifier = other->m_flankAttackModifier;
    m_creatableType = other->m_creatableType;
    m_totalProjectiles = other->m_totalProjectiles;
    m_maxTotalProjectiles = other->m_maxTotalProjectiles;
    m_projectileSpawningArea[0] = other->m_projectileSpawningArea[0];
    m_projectileSpawningArea[1] = other->m_projectileSpawningArea[1];
    m_projectileSpawningArea[2] = other->m_projectileSpawningArea[2];
    m_secondaryProjectileUnit = other->m_secondaryProjectileUnit;
    m_specialGraphic = other->m_specialGraphic;
    m_specialAbility = other->m_specialAbility;
    m_heroMode = other->m_heroMode;
    m_garrisonGraphic = other->m_garrisonGraphic;
    return 1;
}

// 0x8d11b0
// The combat object's part of a player's copy, then its costs, its train
// time and its projectiles.
Result TRIBE_Master_Combat_Object::small_save(Stream *outfile)
{
    RESULT_CHECK(RGE_Master_Combat_Object::small_save(outfile));
    for (int i = 0; i < 3; i++)
        RESULT_CHECK(outfile->Write(&m_resourceCosts[i], 6));
    RESULT_CHECK(outfile->Write(&m_trainTime, 2));
    RESULT_CHECK(outfile->Write(&m_totalProjectiles, 4));
    RESULT_CHECK(outfile->Write(&m_maxTotalProjectiles, 1));
    return Result();
}
