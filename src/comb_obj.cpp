// comb_obj.cpp: the objects that fight (comb_obj.h).

#include "comb_obj.h"

#include <stddef.h>
#include <math.h>
#include <stdlib.h>

#include "game/basegame.h"
#include "game/game.h"
#include "game/baseworld.h"
#include "game/ai/actions/action.h"
#include "game/ai/actions/rgeactions.h"
#include "game/ai/unitaimodule.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "game/world/worldplayer.h"
#include "game/world/worldplayerbase.h"
#include "map.h"
#include "m_s_obj.h"
#include "masterobject.h"
#include "miss_obj.h"
#include "rgesound.h"
#include "t_b_obj.h"
#include "view.h"
#include "engine/serialize/stream.h"

// A call that must succeed: its failure is the function's. The result is
// not const: so the save (0x5a9870) is exact (const, 0.978).
#define RESULT_CHECK(expression)               \
    {                                          \
        Result checked = (expression);         \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0x5a72d0
RGE_Combat_Object::RGE_Combat_Object(RGE_Master_Combat_Object *master, WorldPlayerBase *owner, float x, float y,
                                     float z, int setUp)
    : RGE_Action_Object(master, owner, x, y, z, 0)
{
    if (setUp)
        init(master, owner, x, y, z);
}

// 0x5a7390
RGE_Combat_Object::RGE_Combat_Object(Result *result, Stream *stream, BaseWorld *world, int load)
    : RGE_Action_Object(result, stream, world, 0)
{
    if (*result && load)
        *result = RGE_Combat_Object::load(stream, world);
}

// 0x5a74a0, 0x5a7580 (deleting)
// Exact with the owner's index read first (lever uu).
RGE_Combat_Object::~RGE_Combat_Object()
{
    if (m_id >= 0) {
        int owner = m_owner->m_index;
        g_unitManager->updateObjectVisibility(m_id, owner, (int)m_x, (int)m_y, m_largeObjectRadius, m_master->m_objectClass, m_visibility, 0,
                                   m_seenEntries);
    }
}

// A copy byte by byte (inline: the executable expands it twice), as an
// indexed loop.
static inline void copyBytes(void *to, const void *from, unsigned int size)
{
    char *target = static_cast<char *>(to);
    const char *source = static_cast<const char *>(from);
    for (unsigned int i = 0; i < size; i++)
        target[i] = source[i];
}

// 0x5a7460
BuildingVisibilityList::BuildingVisibilityList(WorldPlayerBase *player)
{
    m_player = player;
    m_count = 0;
    m_capacity = 0;
    m_entries = NULL;
    m_wide = NULL;
    setCapacity(256);
}

// 0x5a7540
BuildingVisibilityList::~BuildingVisibilityList()
{
    setCapacity(0);
}

// 0x5a75b0
void BuildingVisibilityList::addBuilding(RGE_Static_Object *object)
{
    int count = m_count;
    if (m_capacity <= count) {
        setCapacity(m_capacity + 256);
        count = m_count;
    }
    m_entries[count].m_object = object;
    m_entries[m_count].m_x = (int)object->m_x;
    m_entries[m_count].m_y = (int)object->m_y;
    m_entries[m_count].m_visibility = static_cast<RGE_Combat_Object *>(object)->m_visibility;
    m_wide[m_count] = object->m_master->m_radiusX >= 1.0f;
    m_count++;
}

// 0x5a7640
// Exact with the wide case first (the executable's block
// order).
void BuildingVisibilityList::update()
{
    BuildingVisibilityEntry *entry = m_entries;
    for (int i = 0; i < m_count; i++, entry++) {
        int y = entry->m_y;
        int x = entry->m_x;
        unsigned int visibility;
        if (m_wide[i] != 0)
            visibility = g_unifiedVisMapRows[y][x - 1] | g_unifiedVisMapRows[y - 1][x - 1] | g_unifiedVisMapRows[y][x]
                         | g_unifiedVisMapRows[y - 1][x];
        else
            visibility = g_unifiedVisMapRows[y][x];
        visibility &= 0x1ff01ff;
        if (visibility != entry->m_visibility) {
            RGE_Combat_Object *object = static_cast<RGE_Combat_Object *>(entry->m_object);
            g_unitManager->updateObjectVisibility(object->m_id, object->m_owner->m_index, entry->m_x, y, object->m_largeObjectRadius,
                                       object->m_master->m_objectClass, entry->m_visibility, visibility,
                                       object->m_seenEntries);
            entry->m_visibility = visibility;
            object->m_visibility = visibility;
        }
    }
}

// 0x5a7710
// Same 1.000 with the removal inside the search's loop,
// returning from there. The index test is the inlined
// search's, kept.
void BuildingVisibilityList::removeBuilding(RGE_Static_Object *object)
{
    int count = m_count;
    BuildingVisibilityEntry *entries = m_entries;
    for (int index = 0; index < count; index++) {
        if (entries[index].m_object == object) {
            if (index >= 0) {
                m_count = --count;
                if (index < count) {
                    entries[index] = entries[count];
                    m_wide[index] = m_wide[m_count];
                }
            }
            return;
        }
    }
}

// 0x5a7770
// Exact: the copies as indexed loops
// (lever ch), the source addressed by its distance from the target. The old
// arrays go with delete[] as the executable's (compare.py would score free
// alike).
void BuildingVisibilityList::setCapacity(int capacity)
{
    BuildingVisibilityEntry *entries = NULL;
    unsigned char *wide = NULL;
    if (capacity > 0) {
        entries = new BuildingVisibilityEntry[capacity];
        wide = new unsigned char[capacity];
        if (m_count > 0) {
            copyBytes(entries, m_entries, m_count * sizeof(BuildingVisibilityEntry));
            copyBytes(wide, m_wide, m_count);
        }
    }
    if (m_entries != NULL)
        delete[] m_entries;
    if (m_wide != NULL)
        delete[] m_wide;
    m_wide = wide;
    m_capacity = capacity;
    m_entries = entries;
}

// 0x5a7840
// The objects on the tiles round the place (the blast width and 2 more
// each way, within the map), other than itself and the spared one, whose
// area-effect level reaches the blast's, within the blast width of the
// place (from their edges): each one the master's accuracy lets through (a
// random draw) takes its attacks, at its factor against it (slot 68), less
// beyond half the width (none at one and a half widths). The target is
// not used. The distances' absolute values are the compiler's mask (andps)
// of a conditional negation, as in TRIBE_Combat_Object's. 0.983: the map's
// width read early and frame slots, layout only.
unsigned char RGE_Combat_Object::blastDamage(float x, float y, float z, RGE_Static_Object *attacker,
                                             RGE_Static_Object *spared, RGE_Static_Object *target)
{
    RGE_Map *map = m_owner->m_world->m_map;
    float blast = static_cast<RGE_Master_Combat_Object *>(m_master)->m_blastWidth;
    float half = blast / 2.0f;
    float blastSquared = blast * blast;
    if (blast <= 0.0)
        return 0;
    short left = (short)(x - blast) - 2;
    short right = (short)(blast + x) + 2;
    short top = (short)(y - blast) - 2;
    short bottom = (short)(blast + y) + 2;
    left = left < 0 ? 0 : left;
    right = right > (short)((short)map->m_width - 1) + 1 ? (short)map->m_width : right;
    bottom = bottom > (short)((short)map->m_height - 1) + 1 ? (short)map->m_height : bottom;
    top = top < 0 ? 0 : top;
    for (short tileY = top; tileY < bottom; tileY++) {
        for (short tileX = left; tileX < right; tileX++) {
            RGE_Tile *tile = &map->m_tileRows[tileY][tileX];
            if (tile->m_objectCount != 0) {
                for (int i = 0; i < tile->m_objectCount; i++) {
                    RGE_Static_Object *object = tile->m_objectArray[i];
                    if (object != this &&
                        object->m_master->m_areaEffectLevel >=
                            static_cast<RGE_Master_Combat_Object *>(m_master)->m_blastAttackLevel &&
                        object != spared) {
                        float dx = object->m_x - x;
                        float dy = object->m_y - y;
                        dx = dx < 0.0f ? -dx : dx;
                        dy = dy < 0.0f ? -dy : dy;
                        dx = dx > object->m_master->m_radiusX ? dx - object->m_master->m_radiusX : 0.0f;
                        dy = dy > object->m_master->m_radiusY ? dy - object->m_master->m_radiusY : 0.0f;
                        if (dy * dy + dx * dx < blastSquared) {
                            if ((short)(debug_rand(__FILE__, __LINE__) * 100 / 0x7fff) <= // :359
                                static_cast<RGE_Master_Combat_Object *>(m_master)->m_accuracyPercent) {
                                float damage = getAttackFactor(object);
                                float distance = (float)sqrt((double)(dy * dy + dx * dx));
                                if (distance > half)
                                    damage = (half - (distance - half)) / half * damage;
                                RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(m_master);
                                object->takeDamage(master->m_attackCount, master->m_attacks, damage, m_owner, attacker,
                                                 1);
                            }
                        }
                    }
                }
            }
        }
    }
    return 1;
}

// 0x5a7b80
// The missile made is used without a test against NULL, as the executable
// does (slot 211 tests it). 0.978: the clamping of the blast's tiles keeps
// its shorts in other registers. 0.982 with the right and bottom
// caps with the map's bound first (lever ll; the same values).
unsigned char RGE_Combat_Object::launchAttackAtPlace(float x, float y, float z, RGE_Static_Object *attacker)
{
    RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(m_master);
    if (master->m_projectileId >= 0) {
        float c = (float)cos((double)m_facing);
        float s = (float)sin((double)m_facing);
        master = static_cast<RGE_Master_Combat_Object *>(m_master);
        float startX = master->m_graphicDisplacement[1] * c - master->m_graphicDisplacement[0] * s + m_x;
        float startY = master->m_graphicDisplacement[0] * c + master->m_graphicDisplacement[1] * s + m_y;
        float startZ = master->m_graphicDisplacement[2] + m_z;
        float radius = (float)sqrt((double)(master->m_radiusX * master->m_radiusX) +
                                   (double)(master->m_radiusY * master->m_radiusY));
        master = static_cast<RGE_Master_Combat_Object *>(m_master);
        float maxRange = master->m_maxRange + radius + 2.0f;
        RGE_Missile_Object *missile = static_cast<RGE_Missile_Object *>(
            m_owner->m_masterObjects[master->m_projectileId]->make_new_obj(m_owner, startX, startY, startZ));
        if (y >= 0.0f && x >= 0.0f) {
            RGE_Map *map = m_owner->m_world->m_map;
            if ((float)map->m_width > x && (float)map->m_height > y)
                z = (float)map->m_tileRows[(int)y][(int)x].m_height;
        }
        missile->launchAt(attacker, x, y, z, maxRange, m_attackCount, NULL);
        master = static_cast<RGE_Master_Combat_Object *>(m_master);
        if (master->m_maxRange > 1.0f) {
            float blast = master->m_blastWidth;
            if (blast > 0.0f) {
                short left = (short)(x - blast) - 2;
                short right = (short)(blast + x) + 2;
                short top = (short)(y - blast) - 2;
                short bottom = (short)(blast + y) + 2;
                left = left < 0 ? 0 : left;
                RGE_Map *map = m_owner->m_world->m_map;
                if (map->m_width + 1 < right)
                    right = map->m_width + 1;
                top = top < 0 ? 0 : top;
                if (map->m_height + 1 < bottom)
                    bottom = map->m_height + 1;
                for (int tileY = top; tileY < bottom; tileY++) {
                    for (int tileX = left; tileX < right; tileX++) {
                        RGE_Tile *tile = &m_owner->m_world->m_map->m_tileRows[tileY][tileX];
                        if (tile->m_objectCount != 0) {
                            for (int i = 0; i < tile->m_objectCount; i++) {
                                RGE_Static_Object *object = tile->m_objectArray[i];
                                if (object != this &&
                                    object->m_master->m_areaEffectLevel >=
                                        static_cast<RGE_Master_Combat_Object *>(m_master)->m_blastAttackLevel &&
                                    object->m_owner->isComputer() == 1)
                                    object->notify(m_id, object->m_id, 0x20f, m_id, (int)object->m_hitPoints,
                                                     object->m_master->m_hitPoints);
                            }
                        }
                    }
                }
            }
        }
        notify(m_id, m_id, 0x200, 600, -1, 0);
        return 1;
    }
    return 0;
}

// 0x5a7f50
unsigned char RGE_Combat_Object::launchAttackOnObject(RGE_Static_Object *target, RGE_Static_Object *attacker)
{
    if (target == NULL)
        return 0;
    m_attackCount++;
    RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(m_master);
    if (master->m_projectileId >= 0) {
        float c = (float)cos((double)m_facing);
        float s = (float)sin((double)m_facing);
        master = static_cast<RGE_Master_Combat_Object *>(m_master);
        float startX = master->m_graphicDisplacement[1] * c - master->m_graphicDisplacement[0] * s + m_x;
        float startY = master->m_graphicDisplacement[0] * c + master->m_graphicDisplacement[1] * s + m_y;
        float startZ = master->m_graphicDisplacement[2] + m_z;
        float radius = (float)sqrt((double)(master->m_radiusX * master->m_radiusX) +
                                   (double)(master->m_radiusY * master->m_radiusY));
        master = static_cast<RGE_Master_Combat_Object *>(m_master);
        float maxRange = master->m_maxRange + radius + 2.0f;
        RGE_Master_Static_Object *missileMaster = m_owner->m_masterObjects[master->m_projectileId];
        if (missileMaster == NULL)
            return 0;
        RGE_Missile_Object *missile =
            static_cast<RGE_Missile_Object *>(missileMaster->make_new_obj(m_owner, startX, startY, startZ));
        if (missile == NULL)
            return 0;
        missile->launchAt(attacker, target, maxRange, m_attackCount);
        if (m_master->m_id != 0x49 && m_master->m_id != 0x22f)
            notify(m_id, m_id, 0x200, 600, target->m_id, 0);
        if (static_cast<RGE_Master_Combat_Object *>(m_master)->m_maxRange > 1.0f &&
            target->m_owner->isComputer() == 1)
            target->notify(m_id, target->m_id, 0x20f, m_id, (int)target->m_hitPoints, target->m_master->m_hitPoints);
    } else {
        hitTarget(target, attacker, m_x, m_y, m_z, 1.0f);
    }
    g_game->naval_unit_ids.addWarshipFight(attacker, target);
    return 1;
}

// 0x5a83e0
// Slot 94: an attack on a place (the ground). Without `restart` a unit
// already attacking (action 9) or doing action 7 there goes on; else a new
// attack at the place with its master's range, minimum range, missile and
// frame delay replaces its actions, after its slot 205 is told of the new
// action's type at the place; the time of the order is kept (+0x58). 0
// when no attack is made.
// TODO(decomp): the executable compares the action's target x (0x4a58e0)
// with each of x, y and z: kept as it is.
int RGE_Combat_Object::attackGround(float x, float y, float z, int restart)
{
    if (restart == 0 && m_actions->hasActions() == true && m_actions->getAction()->getTargetX() == x &&
        m_actions->getAction()->getTargetX() == y && m_actions->getAction()->getTargetX() == z &&
        (m_actions->getAction()->getActionType() == 9 || m_actions->getAction()->getActionType() == 7))
        return 1;
    RGE_Action *action = new RGE_Action_Attack(
        this, x, y, z, NULL, NULL, NULL, static_cast<RGE_Master_Combat_Object *>(m_master)->m_maxRange,
        static_cast<RGE_Master_Combat_Object *>(m_master)->m_minRange,
        static_cast<RGE_Master_Combat_Object *>(m_master)->m_projectileId,
        static_cast<RGE_Master_Combat_Object *>(m_master)->m_frameDelay);
    if (action == NULL)
        return 0;
    m_actions->removeAll();
    notifyUnitAIOfAction(action->getActionType(), NULL, x, y, z);
    setAction(action);
    m_lastAttackOrDamageTime = g_baseGame->world->m_worldTime;
    return 1;
}

// 0x5a8600
// Slot 32: the damage attacks would do to it: each attack's amount less
// its master's armor of the attack's class (its base armor for a class it
// has none of), times the factor and its terrain's defense bonus (the
// world's table of the master's bonus, by its tile's terrain; 1 for 0),
// the positive ones added; at least 1 with any attack, 0 for none.
// 0.983 with the tile read once into a local (the
// executable keeps it in a register); the rest is the master kept in a
// frame slot (layout only).
float RGE_Combat_Object::calculateDamage(int count, RGE_Armor_Attack *attacks, float factor, WorldPlayerBase *player,
                                  RGE_Static_Object *attacker)
{
    RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(m_master);
    float total = 0.0f;
    float terrainBonus = 1.0f;
    int armorCount = master->m_armorCount;
    RGE_Armor_Attack *armors = master->m_armors;
    RGE_Tile *tile = m_tile;
    if (master->m_defenseTerrainBonus >= 0 && tile != NULL) {
        terrainBonus =
            m_owner->m_world->m_terrainRestrictions[master->m_defenseTerrainBonus][tile->m_terrain].m_value;
        if (terrainBonus == 0.0f)
            terrainBonus = 1.0f;
    }
    float damage = 0.0f;
    if (attacks != NULL) {
        for (int i = 0; i < count; i++) {
            int armor = master->m_baseArmor;
            if (armors != NULL) {
                for (int j = 0; j < armorCount; j++) {
                    if (armors[j].type == attacks[i].type)
                        armor = armors[j].amount;
                }
            }
            float hit = ((float)attacks[i].amount - (float)armor) * factor * terrainBonus;
            if (hit > 0.0) {
                total += hit;
                damage = total;
            }
        }
        if (count > 0)
            damage = 1.0f > total ? 1.0f : total;
    }
    return damage;
}

// 0x5a8720
// Slot 34: whether it is ready to attack (its reload time run out).
char RGE_Combat_Object::isReadyToAttack()
{
    return !(m_attackTimer > 0.0f);
}

// 0x5a8740
// Slot 25: an attacking sprite swapped for the new master's (when it has
// one), then the action object's upgrade.
void RGE_Combat_Object::upgradeTo(RGE_Master_Static_Object *master)
{
    RGE_Master_Combat_Object *newMaster = static_cast<RGE_Master_Combat_Object *>(master);
    if (m_sprite == static_cast<RGE_Master_Combat_Object *>(m_master)->m_attackSprite
        && newMaster->m_attackSprite != NULL)
        new_sprite(newMaster->m_attackSprite);
    RGE_Action_Object::upgradeTo(master);
}

// 0x5a8780
// The number of its action's target, -1 for none.
int RGE_Combat_Object::getActionTargetId()
{
    if (m_actions->hasActions() == true && m_actions->getAction()->getTarget() != NULL)
        return m_actions->getAction()->getTarget()->m_id;
    return -1;
}

// 0x5a81a0
// Slot 95: an attack on an object (its number). Without `restart` a unit
// already attacking it (action 9) or doing action 7 on it goes on; one
// attacking it is given it again (slot 13 of the action). Else a villager
// (class 4) goes back to its plain master (83, or 293 for the task swap
// group other than 1), the time of the order is kept (+0x58) and a new
// attack replaces its actions. 0 when the object does not exist.
int RGE_Combat_Object::attackObject(int targetId, int restart)
{
    RGE_Static_Object *target = m_owner->m_world->getObject(targetId);
    if (target == NULL)
        return 0;
    if (restart == 0 && m_actions->hasActions() == true && m_actions->getAction()->getTarget() == target &&
        (m_actions->getAction()->getActionType() == 9 || m_actions->getAction()->getActionType() == 7))
        return 1;
    if (m_actions->hasActions() == true && m_actions->getAction()->getTarget() == target &&
        m_actions->getAction()->getActionType() == 9) {
        m_actions->getAction()->retarget(target, target->m_x, target->m_y, target->m_z);
        return 1;
    }
    if (m_master->m_objectClass == 4) {
        RGE_Master_Static_Object *villager;
        if (static_cast<RGE_Master_Combat_Object *>(m_master)->m_taskSwapGroup == 1)
            villager = m_owner->m_masterObjects[83];
        else
            villager = m_owner->m_masterObjects[293];
        if (villager != NULL)
            changeMaster(villager);
    }
    m_lastAttackOrDamageTime = g_baseGame->world->m_worldTime;
    RGE_Action *action = new RGE_Action_Attack(
        this, target, NULL, NULL, NULL, static_cast<RGE_Master_Combat_Object *>(m_master)->m_maxRange,
        static_cast<RGE_Master_Combat_Object *>(m_master)->m_minRange,
        static_cast<RGE_Master_Combat_Object *>(m_master)->m_projectileId,
        static_cast<RGE_Master_Combat_Object *>(m_master)->m_frameDelay);
    if (action == NULL)
        return 0;
    m_actions->removeAll();
    setAction(action);
    g_game->naval_unit_ids.addWarshipFight(this, target);
    return 1;
}

// 0x5a87d0
// Slot 80: the x of the place its action heads for, -1 without an action.
float RGE_Combat_Object::getActionTargetX()
{
    if (m_actions->hasActions() == true)
        return m_actions->getAction()->getTargetX();
    return -1.0f;
}

// 0x5a8800
// Slot 81: the y of the place its action heads for, -1 without an action.
float RGE_Combat_Object::getActionTargetY()
{
    if (m_actions->hasActions() == true)
        return m_actions->getAction()->getTargetY();
    return -1.0f;
}

// 0x5a8830
// Slot 82: the height of the place its action heads for, -1 without one.
float RGE_Combat_Object::getActionTargetZ()
{
    if (m_actions->hasActions() == true)
        return m_actions->getAction()->getTargetZ();
    return -1.0f;
}

// 0x5a8860
// Slot 31: damage. Its hit points lose what the attacks do (slot 32); it
// is told it was hit (500) by the attacker (a missile's by the one that
// fired it), and its player told (0x212) unless the attacker is its own
// player's; dying, its player is told who killed it (slot 71). The time of
// the hit is kept (+0x58) and its master's damage sound played (no random
// number drawn, unlike the static object's).
void RGE_Combat_Object::takeDamage(int count, RGE_Armor_Attack *attacks, float factor, WorldPlayerBase *player,
                                 RGE_Static_Object *attacker, int unk)
{
    int pan;
    int volume;
    m_hitPoints = m_hitPoints - calculateDamage(count, attacks, factor, player, attacker);
    int source = -1;
    if (attacker != NULL) {
        int attackerId;
        if (attacker->m_master->m_masterType == 60) {
            source = static_cast<RGE_Missile_Object *>(attacker)->m_firedFromId;
            attackerId = attacker->m_id;
        } else {
            source = attacker->m_id;
            attackerId = source;
        }
        notify(source, m_id, 500, attackerId, (int)m_hitPoints, m_master->m_hitPoints);
        if (attacker->m_owner != m_owner)
            m_owner->notify(m_id, source, 0x212, attacker->m_id, (int)m_hitPoints, m_master->m_hitPoints);
    } else {
        m_owner->notify(m_id, -1, 0x212, -1, (int)m_hitPoints, m_master->m_hitPoints);
    }
    if (m_hitPoints < 1.0) {
        m_hitPoints = 0.0f;
        m_owner->objectAttacked(m_id, source);
    }
    m_lastAttackOrDamageTime = g_baseGame->world->m_worldTime;
    if (m_master->m_damageSound != NULL) {
        if (getSoundPlace(&pan, &volume))
            m_master->m_damageSound->play(1, pan, volume, -1, -1);
    }
}

// 0x5a89c0
// The damage the target's attacks would do to it (its slot 32 with the
// target's master's attacks and the target's factor against it, slot 68).
// Slot 32's result rounded to a float before it is returned (a
// float local, as the executable's fstp/fld; lever bn/dc).
float RGE_Combat_Object::getDamageFrom(RGE_Static_Object *target)
{
    float factor = target->getAttackFactor(this);
    RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(target->m_master);
    float damage;
    damage = calculateDamage(master->m_attackCount, master->m_attacks, factor, target->m_owner, target);
    return damage;
}

// 0x5a8a20
// The sum of its master's attacks' positive amounts.
float RGE_Combat_Object::getTotalAttack()
{
    float total = 0.0f;
    RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(m_master);
    if (master->m_attacks != NULL) {
        for (int i = 0; i < master->m_attackCount; i++) {
            if ((float)master->m_attacks[i].amount > 0.0f)
                total += (float)master->m_attacks[i].amount;
        }
    }
    return total;
}

// 0x5a8a80
unsigned char RGE_Combat_Object::hitTarget(RGE_Static_Object *target, RGE_Static_Object *attacker, float x, float y,
                                           float z, float factor)
{
    if (target == NULL)
        return 0;
    m_lastAttackOrDamageTime = g_baseGame->world->m_worldTime;
    if (static_cast<RGE_Master_Combat_Object *>(m_master)->m_blastWidth > 0.0f) {
        blastDamage(x, y, z, attacker, NULL, target);
        return 1;
    }
    if (m_master->m_id != 0x49 && m_master->m_id != 0x22f)
        notify(m_id, m_id, 0x200, 600, target->m_id, 0);
    if (debug_rand(__FILE__, __LINE__) * 100 / 0x7fff // :554
            <= static_cast<RGE_Master_Combat_Object *>(m_master)->m_accuracyPercent ||
        static_cast<RGE_Master_Combat_Object *>(m_master)->m_projectileId >= 0) {
        float hitFactor = getAttackFactor(target);
        RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(m_master);
        target->takeDamage(master->m_attackCount, master->m_attacks, hitFactor * factor, m_owner, attacker, 1);
    }
    return 1;
}

// 0x5a8bc0
// Slot 107: into an object (its number), to be carried or garrisoned.
// Without `restart` a unit already entering it (action 3) goes on; else
// its master's task for the object (slot 204, any kind) is taken up with a
// new entering that replaces its actions. 0 when the object does not exist
// or no task or action is made.
int RGE_Combat_Object::enterObject(int targetId, int restart)
{
    RGE_Static_Object *target = m_owner->m_world->getObject(targetId);
    if (target == NULL)
        return 0;
    if (restart == 0 && m_actions->hasActions() == true && m_actions->getAction()->getTarget() == target &&
        m_actions->getAction()->getActionType() == 3)
        return 1;
    RGE_Task *task = findTaskFor(target, target->m_x, target->m_y, target->m_z, -1);
    if (task == NULL)
        return 0;
    RGE_Action *action = new RGE_Action_Enter(this, task, target);
    if (action == NULL)
        return 0;
    m_actions->removeAll();
    setAction(action);
    return 1;
}

// 0x5a8d10
// Slot 57: into a carrier as a static object; once in, the players that saw
// it are told it is gone (from the bits at +0x184 to none) and the bits
// cleared.
void RGE_Combat_Object::enterCarrier(RGE_Static_Object *carrier, char force)
{
    RGE_Action_Object::enterCarrier(carrier, force);
    if (m_carrier != NULL && m_id >= 0) {
        g_unitManager->updateObjectVisibility(m_id, m_owner->m_index, (int)m_x, (int)m_y, m_largeObjectRadius, m_master->m_objectClass,
                                   m_visibility, 0, m_seenEntries);
        m_visibility = 0;
    }
}

// 0x5a8d80
// Exploring toward a tile: 1 when it already explores (unless asked to
// start again) or when the exploring under way (action 4) takes the place
// as its new target (slot 13); else every action let go for a new
// exploring there, at its own height; 0 when none is made.
int RGE_Combat_Object::exploreToward(int x, int y, int restart)
{
    if (restart == 0 && m_actions->hasActions() == true && m_actions->getAction()->getActionType() == 4)
        return 1;
    if (m_actions->hasActions() == true && m_actions->getAction()->getActionType() == 4) {
        m_actions->getAction()->retarget(NULL, (float)x, (float)y, m_z);
        return 1;
    }
    RGE_Action *action = new RGE_Action_Explore(this, NULL, (float)x, (float)y, m_z);
    if (action == NULL)
        return 0;
    m_actions->removeAll();
    setAction(action);
    return 1;
}

// 0x5a8ef0
// Slot 101: gathering from an object (its number). Without `restart` a
// unit already gathering (action 5) from it goes on; one gathering
// elsewhere is given the object (slot 13 of the action). Else its
// master's task for the object (slot 204) is taken up with a new
// gathering that replaces its actions. 0 when the object does not exist
// or no task or action is made.
int RGE_Combat_Object::gatherObject(int targetId, int restart)
{
    RGE_Static_Object *target = m_owner->m_world->getObject(targetId);
    if (target == NULL)
        return 0;
    if (restart == 0 && m_actions->hasActions() == true && m_actions->getAction()->getTarget() == target &&
        m_actions->getAction()->getActionType() == 5)
        return 1;
    if (m_actions->hasActions() == true && m_actions->getAction()->getActionType() == 5) {
        m_actions->getAction()->retarget(target, target->m_x, target->m_y, target->m_z);
        return 1;
    }
    RGE_Task *task = findTaskFor(target, target->m_x, target->m_y, target->m_z, -1);
    if (task == NULL)
        return 0;
    RGE_Action *action = new RGE_Action_Gather(this, task, target);
    if (action == NULL)
        return 0;
    m_actions->removeAll();
    setAction(action);
    return 1;
}

// 0x5a9190
// Slot 216: its master's reload time and the one it shows.
void RGE_Combat_Object::getDisplayedReloadTime(float *reloadTime, float *displayed)
{
    RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(m_master);
    *reloadTime = master->m_reloadTime;
    *displayed = master->m_displayedReloadTime;
}

// 0x5a9210
// Slot 214: its attack, the largest of its master's attacks of classes 4
// and 3 (or of any class when none of those is above 0), and the attack it
// shows.
void RGE_Combat_Object::getAttack(short *attack, short *displayed)
{
    *attack = 0;
    if (static_cast<RGE_Master_Combat_Object *>(m_master)->m_attacks != NULL) {
        for (int i = 0; i < static_cast<RGE_Master_Combat_Object *>(m_master)->m_attackCount; i++) {
            RGE_Armor_Attack *entry = &static_cast<RGE_Master_Combat_Object *>(m_master)->m_attacks[i];
            if ((entry->type == 4 || entry->type == 3) && entry->amount > *attack)
                *attack = entry->amount;
        }
    }
    if (*attack == 0 && static_cast<RGE_Master_Combat_Object *>(m_master)->m_attacks != NULL) {
        for (int i = 0; i < static_cast<RGE_Master_Combat_Object *>(m_master)->m_attackCount; i++) {
            if (static_cast<RGE_Master_Combat_Object *>(m_master)->m_attacks[i].amount > *attack)
                *attack = static_cast<RGE_Master_Combat_Object *>(m_master)->m_attacks[i].amount;
        }
    }
    *displayed = static_cast<RGE_Master_Combat_Object *>(m_master)->m_displayedAttack;
}

// 0x5a90a0
// Slot 213: its melee armour (the highest of class 4), else the highest of its
// base armour and all its armours; and the armour it shows.
void RGE_Combat_Object::getMeleeArmor(short *armor, short *displayed)
{
    *armor = -1;
    if (static_cast<RGE_Master_Combat_Object *>(m_master)->m_armors != NULL) {
        for (int i = 0; i < static_cast<RGE_Master_Combat_Object *>(m_master)->m_armorCount; i++) {
            if (static_cast<RGE_Master_Combat_Object *>(m_master)->m_armors[i].type == 4
                && static_cast<RGE_Master_Combat_Object *>(m_master)->m_armors[i].amount > *armor)
                *armor = static_cast<RGE_Master_Combat_Object *>(m_master)->m_armors[i].amount;
        }
    }
    if (*armor == -1) {
        *armor = static_cast<RGE_Master_Combat_Object *>(m_master)->m_baseArmor;
        if (static_cast<RGE_Master_Combat_Object *>(m_master)->m_armors != NULL) {
            for (int i = 0; i < static_cast<RGE_Master_Combat_Object *>(m_master)->m_armorCount; i++) {
                if (static_cast<RGE_Master_Combat_Object *>(m_master)->m_armors[i].amount > *armor)
                    *armor = static_cast<RGE_Master_Combat_Object *>(m_master)->m_armors[i].amount;
            }
        }
    }
    *displayed = static_cast<RGE_Master_Combat_Object *>(m_master)->m_displayedArmor;
}

// 0x5a91b0
unsigned char RGE_Combat_Object::getTileVisibility(WorldPlayerBase *player)
{
    unsigned char seen = player->m_visibleMap->get_visible((int)m_x, (int)m_y);
    if (seen != 0xf && m_multiUnifiedPoints != 0) {
        if (m_visibility & player->m_visibleBits)
            return 0xf;
        seen = (m_visibility & player->m_exploredBits) ? 0x80 : seen;
    }
    return seen;
}

// 0x5a92e0
// Slot 215: its master's range and the one it shows.
void RGE_Combat_Object::getRange(float *range, float *displayed)
{
    RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(m_master);
    *range = master->m_maxRange;
    *displayed = master->m_displayedRange;
}

// 0x5a9300
int RGE_Combat_Object::isInRange(RGE_Static_Object *target, int *tooClose)
{
    float distance = distance_to(target);
    *tooClose = getMinRange() > distance;
    if (getMaxRange() >= distance && *tooClose == 0)
        return 1;
    return 0;
}

// 0x5a9370
// Slot 76: its master's minimum range.
float RGE_Combat_Object::getMinRange()
{
    return static_cast<RGE_Master_Combat_Object *>(m_master)->m_minRange;
}

// 0x5a9380
// Slot 98: a move to an object (its number) within 1 (slot 97).
int RGE_Combat_Object::moveToObject(int target, int unk)
{
    return moveToObjectWithin(target, 1.0f, unk);
}

// 0x5a93a0
// Slot 97: a move to an object (its number) within a range: 0 for no such
// object; 1 at once when, unless `restart`, it is already moving to it.
int RGE_Combat_Object::moveToObjectWithin(int target, float range, int restart)
{
    RGE_Static_Object *object = m_owner->m_world->getObject(target);
    if (object == NULL)
        return 0;
    if (restart == 0 && m_actions->hasActions() == true && m_actions->getAction()->getTarget() == object &&
        m_actions->getAction()->getActionType() == 1)
        return 1;
    RGE_Master_Moving_Object *master = static_cast<RGE_Master_Moving_Object *>(m_master);
    RGE_Sprite *sprite = master->m_runningSprite;
    if (sprite == NULL)
        sprite = master->m_walkingSprite;
    RGE_Action *action = new RGE_Action_Move_To(this, object, range, sprite);
    if (action == NULL)
        return 0;
    m_actions->removeAll();
    setAction(action);
    return 1;
}

// 0x5a94d0
// Moving to a place within a range: nothing new when (unless asked to
// start again) its action already moves to that very place, or when the
// action under way takes the place (its slot 12); else every action let go
// for a move with its master's running sprite (unless walking is asked
// for, or it has none), else its walking one. 1 when it moves there.
int RGE_Combat_Object::moveToPlace(float x, float y, float z, float range, int restart, int walk)
{
    if (restart == 0 && m_actions->hasActions() == true && m_actions->getAction()->getTargetX() == x &&
        m_actions->getAction()->getTargetY() == y && m_actions->getAction()->getTargetZ() == z &&
        m_actions->getAction()->getActionType() == 1)
        return 1;
    if (m_actions->hasActions() == true && m_actions->getAction()->offerTarget(this, x, y, z) == 1)
        return 1;
    RGE_Master_Moving_Object *master = static_cast<RGE_Master_Moving_Object *>(m_master);
    RGE_Sprite *sprite;
    if (walk != 0 || (sprite = master->m_runningSprite) == NULL)
        sprite = master->m_walkingSprite;
    RGE_Action *action = new RGE_Action_Move_To(this, x, y, z, range, sprite);
    if (action == NULL)
        return 0;
    m_actions->removeAll();
    setAction(action);
    return 1;
}

// 0x5a96c0
// A notification (from, to, the message and three values), heeded only
// while it lives (state 2), or message 500 in state 0: its unit AI's (slot
// 5) first; one the unit AI does not take goes to its player (slot 70),
// unless it is message 699.
void RGE_Combat_Object::notify(int from, int to, int message, int value1, int value2, int value3)
{
    if (m_state != 2 && (m_state != 0 || message != 500))
        return;
    if (m_unitAI != NULL && m_unitAI->queueNotify(from, to, message, value1, value2, value3) != 0)
        return;
    if (message != 699)
        m_owner->notify(from, to, message, value1, value2, value3);
}

// 0x5a9730
int RGE_Combat_Object::vfunc_112()
{
    new_sprite(m_master->m_standingSprite);
    return 1;
}

// 0x5a9750
// Its master's reload time.
float RGE_Combat_Object::getReloadTime()
{
    return static_cast<RGE_Master_Combat_Object *>(m_master)->m_reloadTime;
}

// 0x5a9760
// Made again from the pool: not listed as seen by any player, its counts
// and flags cleared, then the action object's; the reload time last.
void RGE_Combat_Object::recycle(RGE_Master_Static_Object *master, WorldPlayerBase *owner, float x, float y, float z)
{
    for (int i = 0; i < 9; i++)
        m_seenEntries[i] = NULL;
    m_multiUnifiedPoints = 0;
    m_largeObjectRadius = 0;
    m_visibility = 0;
    m_formationId = 0;
    m_formationRow = 0;
    m_formationColumn = 0;
    RGE_Action_Object::recycle(master, owner, x, y, z);
    m_attackTimer = 0;
}

// 0x5a9820
// Slot 53: the animated object's, then, for an object of the world (its
// number not below 0), notification 699 to itself (slot 93) from it, with
// its master's class.
void RGE_Combat_Object::removeTargetingObject(RGE_Static_Object *object)
{
    RGE_Animated_Object::removeTargetingObject(object);
    if (object->m_id >= 0)
        notify(object->m_id, m_id, 699, object->m_master->m_objectClass, 0, 0);
}

// 0x5a9860
void RGE_Combat_Object::resetReloadTime()
{
    m_attackTimer = static_cast<RGE_Master_Combat_Object *>(m_master)->m_reloadTime;
}

// 0x5a9870
// Same 0.978: the executable calls the success's constructor kept out of line
// (0x4327c0) where this build inlines it; the writes, their order and
// sizes match.
// The action object's, then its own members: +0x195 to +0x197, its time,
// whether it is taken when seen, +0x188, +0x189 and its attack count.
Result RGE_Combat_Object::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action_Object::save(stream));
    RESULT_CHECK(stream->Write(&m_formationId, 1));
    RESULT_CHECK(stream->Write(&m_formationRow, 1));
    RESULT_CHECK(stream->Write(&m_formationColumn, 1));
    RESULT_CHECK(stream->Write(&m_attackTimer, 4));
    RESULT_CHECK(stream->Write(&m_takenWhenSeen, 1));
    RESULT_CHECK(stream->Write(&m_multiUnifiedPoints, 1));
    RESULT_CHECK(stream->Write(&m_largeObjectRadius, 1));
    RESULT_CHECK(stream->Write(&m_attackCount, 4));
    return Result("", 0);
}

// The checks of the load below: the loop form makes this compiler expand
// the checked result's destructor after each read, as the executable does
// there (0.889 with it; the reverse of lever t).
#define RESULT_CHECK_LOOP(expression)          \
    do {                                       \
        Result checked = (expression);         \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    } while (0)

// 0x5a9c00
// 0.752: the stores, the reads (offsets, sizes, version tests) and their
// order are the executable's; the executable expands the checked results'
// destructors (their shared pointer's release) after most reads (this
// build too, with the checks in the loop form: 0.889; what is
// left is the frame and the failure paths). Tried: a non-const checked
// result, Result("", 0) or Result() at the end, Placeholders.h: no better
// (Result("", 0) kept: with it the save above is exact).
Result RGE_Combat_Object::load(Stream *stream, BaseWorld *world)
{
    m_seenEntries[0] = NULL;
    m_seenEntries[1] = NULL;
    m_seenEntries[2] = NULL;
    m_seenEntries[3] = NULL;
    m_seenEntries[4] = NULL;
    m_seenEntries[5] = NULL;
    m_seenEntries[6] = NULL;
    m_seenEntries[7] = NULL;
    m_seenEntries[8] = NULL;
    m_multiUnifiedPoints = 0;
    m_largeObjectRadius = 0;
    m_visibility = 0;
    RESULT_CHECK_LOOP(RGE_Action_Object::load(stream, world));
    m_type = 50;
    if (g_readVersion >= 9.05f) {
        RESULT_CHECK_LOOP(stream->Read(&m_formationId, 1));
        RESULT_CHECK_LOOP(stream->Read(&m_formationRow, 1));
        RESULT_CHECK_LOOP(stream->Read(&m_formationColumn, 1));
    } else {
        m_formationId = 0;
        m_formationRow = 0;
        m_formationColumn = 0;
    }
    RESULT_CHECK_LOOP(stream->Read(&m_attackTimer, 4));
    if (g_readVersion >= 2.01f)
        RESULT_CHECK_LOOP(stream->Read(&m_takenWhenSeen, 1));
    if (g_readVersion >= 9.09f) {
        RESULT_CHECK_LOOP(stream->Read(&m_multiUnifiedPoints, 1));
        RESULT_CHECK_LOOP(stream->Read(&m_largeObjectRadius, 1));
    }
    if (g_readVersion >= 10.02f)
        RESULT_CHECK_LOOP(stream->Read(&m_attackCount, 4));
    return Result("", 0);
}

// 0x5aa1c0
int RGE_Combat_Object::init(RGE_Master_Combat_Object *master, WorldPlayerBase *owner, float x, float y, float z)
{
    m_seenEntries[0] = NULL;
    m_seenEntries[1] = NULL;
    m_seenEntries[2] = NULL;
    m_seenEntries[3] = NULL;
    m_seenEntries[4] = NULL;
    m_seenEntries[5] = NULL;
    m_seenEntries[6] = NULL;
    m_seenEntries[7] = NULL;
    m_seenEntries[8] = NULL;
    m_multiUnifiedPoints = 0;
    m_largeObjectRadius = 0;
    m_visibility = 0;
    m_formationId = 0;
    m_formationRow = 0;
    m_formationColumn = 0;
    m_attackCount = 0;
    RGE_Action_Object::init(master, owner, x, y, z);
    m_type = 50;
    m_attackTimer = 0;
    m_takenWhenSeen = 0;
    return 1;
}

// 0x5aa2a0
// Slot 45: told to stop: the action object's stop, then its unit AI's
// order dropped (slot 21) and its target forgotten, unless it carries out
// a gather (0x6f) with something held.
void RGE_Combat_Object::stop()
{
    RGE_Action_Object::stop();
    if (m_unitAI != NULL) {
        if (getActionType() != 0x6f || m_heldAmount <= 0.0f || m_heldAttribute == -1) {
            m_unitAI->stopActing(0);
            m_unitAI->clearTarget();
        }
    }
}

// 0x5aa2f0
// Slot 111: its actions removed and, while it is alive (state 2), its
// standing sprite set back; 1.
int RGE_Combat_Object::stopAllActions()
{
    m_actions->removeAll();
    if (m_state == 2)
        new_sprite(m_master->m_standingSprite);
    return 1;
}

// 0x5aa320
float RGE_Combat_Object::new_location(float x, float y, float z)
{
    int oldX = (int)m_x;
    int oldY = (int)m_y;
    float result = RGE_Action_Object::new_location(x, y, z);
    if (m_id >= 0) {
        int newX = (int)m_x;
        int newY = (int)m_y;
        if (newX != oldX || newY != oldY) {
            for (int i = 0; i < 9; i++) {
                UnitManagerEntry *entry = m_seenEntries[i];
                if (entry != NULL) {
                    entry->m_x = (short)newX;
                    entry->m_y = (short)newY;
                }
            }
        }
    }
    return result;
}

// 0x5aa440
// A change of master: the players that see it are told it is gone (from
// the bits at +0x184 to none) under its old master's class, and told again
// (from none to those bits) under the new one's.
void RGE_Combat_Object::changeMaster(RGE_Master_Static_Object *master)
{
    if (m_id >= 0)
        g_unitManager->updateObjectVisibility(m_id, m_owner->m_index, (int)m_x, (int)m_y, m_largeObjectRadius, m_master->m_objectClass,
                                   m_visibility, 0, m_seenEntries);
    RGE_Action_Object::changeMaster(master);
    if (m_id >= 0)
        g_unitManager->updateObjectVisibility(m_id, m_owner->m_index, (int)m_x, (int)m_y, m_largeObjectRadius, m_master->m_objectClass, 0,
                                   m_visibility, m_seenEntries);
}

// 0x5aa4e0
// A move carrying its load to a place: the action it has given the new place
// when that is a transport's, else its actions dropped for a new transport
// (no task) from the place, with no object.
int RGE_Combat_Object::transportTo(float x, float y, float z, int unk)
{
    if (m_actions->hasActions() == true && m_actions->getAction()->getActionType() == 0xc) {
        m_actions->getAction()->retarget(NULL, x, y, z);
        return 1;
    }
    RGE_Action *action = new RGE_Action_Transport(this, NULL, x, y, z);
    if (action == NULL)
        return 0;
    m_actions->removeAll();
    setAction(action);
    action->retarget(this, x, y, z);
    return 1;
}

// 0x5aa640
// Told to put its load down at a place: a transport it has told the place
// where it stands (the arguments are not read there); else its actions
// dropped for a new transport (no task) from where it stands, told the place.
int RGE_Combat_Object::unloadAt(int unk, float x, float y, float z)
{
    if (m_actions->hasActions() == true && m_actions->getAction()->getActionType() == 0xc) {
        m_actions->getAction()->retarget(this, m_x, m_y, m_z);
        return 1;
    }
    RGE_Action *action = new RGE_Action_Transport(this, NULL, m_x, m_y, m_z);
    if (action == NULL)
        return 0;
    m_actions->removeAll();
    setAction(action);
    action->retarget(this, x, y, z);
    return 1;
}

// 0x5aa7a0
// The same for a wall: its actions dropped for a new transport over the wall
// (no task) from where it stands, told the place.
int RGE_Combat_Object::transportOverWall(int unk, float x, float y, float z)
{
    RGE_Action *action = new RGE_Action_TransportOverWall(this, NULL, m_x, m_y, m_z);
    if (action == NULL)
        return 0;
    m_actions->removeAll();
    setAction(action);
    action->retarget(this, x, y, z);
    return 1;
}

// 0x5aa8a0
// The time at +0x190 counted down, the action object's update, then for an
// object on the map: what the players see of it (its tile's bits, with
// those of its footprint's points when it has one; an annex's from its head
// building) and, when that changed, the unit manager told; a Gaia object
// taken when seen goes to the first other player that sees it who is not a
// computer (a sound and a flash for the player the world is seen from,
// unless it is an annex). Last, its unit AI's turn when its player's AI
// has one.
// 0.954: the base's result in a one-element
// array (lever s, +0.003), the seen bits stored through a pointer
// to +0x184, which keeps the compiler from converting the object's place
// once for the whole footprint (the executable converts it again at each
// point and after). This build still joins the two branches' footprint
// loops into one where the executable keeps two (layout only).
unsigned char RGE_Combat_Object::update()
{
    if (m_attackTimer > 0) {
        m_attackTimer -= m_owner->m_world->m_worldTimeDeltaSeconds;
        if (m_attackTimer < 0)
            m_attackTimer = 0;
    }
    unsigned char result[1] = {RGE_Action_Object::update()};
    if (m_id >= 0 && m_tile != NULL) {
        int x;
        int y;
        unsigned int old;
        unsigned int visibility;
        TRIBE_Building_Object *head;
        if (m_master->m_masterType == 80 &&
            (head = static_cast<TRIBE_Building_Object *>(this)->m_headBuilding) != NULL) {
            y = (int)head->m_y;
            old = m_visibility;
            x = (int)head->m_x;
            visibility = g_unifiedVisMapRows[y][x] & 0x1ff01ff;
            m_visibility = visibility;
            if (head->m_multiUnifiedPoints != 0) {
                UMV_Offset_Point *points = m_owner->m_world->m_map->m_umvDataPoints[head->m_multiUnifiedPoints - 1];
                int count = points[0].m_x;
                for (int i = 1; i <= count; i++) {
                    visibility |= g_unifiedVisMapRows[y + points[i].m_y][x + points[i].m_x] & 0x1ff01ff;
                    m_visibility = visibility;
                }
            }
        } else {
            int *seen = &m_visibility;
            old = *seen;
            visibility = g_unifiedVisMapRows[(int)m_y][(int)m_x] & 0x1ff01ff;
            *seen = visibility;
            if (m_multiUnifiedPoints != 0) {
                UMV_Offset_Point *points = m_owner->m_world->m_map->m_umvDataPoints[m_multiUnifiedPoints - 1];
                int count = points[0].m_x;
                for (int i = 1; i <= count; i++) {
                    visibility |= g_unifiedVisMapRows[(int)m_y + points[i].m_y][(int)m_x + points[i].m_x] & 0x1ff01ff;
                    *seen = visibility;
                }
            }
            y = (int)m_y;
            x = (int)m_x;
        }
        if (visibility != old) {
            g_unitManager->updateObjectVisibility(m_id, m_owner->m_index, x, y, m_largeObjectRadius, m_master->m_objectClass, old, visibility,
                                       m_seenEntries);
            if (m_takenWhenSeen) {
                // The first other player who sees it.
                int taker = -1;
                int count = (int)m_owner->m_world->m_players.size();
                for (int i = 1; i < count; i++) {
                    if (i != m_owner->m_index && (visibility & (1 << i)) > 0) {
                        taker = i;
                        break;
                    }
                }
                if (taker >= 0 && m_owner->m_world->m_players[taker]->isComputer() == 0) {
                    WorldPlayer *player = m_owner->m_world->m_players[taker].get();
                    changeOwner(player);
                    if (player == g_baseGame->getViewedPlayer() &&
                        (m_master->m_masterType != 80 ||
                         static_cast<TRIBE_Building_Object *>(this)->m_headBuilding == NULL)) {
                        g_gameSoundEffectsManager->cueSound(0x26, 0, 0);
                        RGE_View *view = reinterpret_cast<RGE_View *>(g_baseGame->getMainView());
                        if (view != NULL)
                            view->flashObject(m_id, 1500, 2, 4);
                    }
                    if (m_takenWhenSeen == 1)
                        m_takenWhenSeen = 0;
                }
            }
        }
    }
    if (m_unitAI != NULL && m_owner->m_world->isPlayerTurn(m_owner->m_index))
        m_unitAI->update(m_owner->m_world->getPlayerTimeDelta(m_owner->m_index));
    return result[0];
}

// 0x5aabd0
// Slot 75: its master's greatest range.
float RGE_Combat_Object::getMaxRange()
{
    return static_cast<RGE_Master_Combat_Object *>(m_master)->m_maxRange;
}
