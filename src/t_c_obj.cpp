// t_c_obj.cpp: the game's objects that fight (t_c_obj.h).

#include "t_c_obj.h"

#include <math.h>
#include <stddef.h>
#include <stdlib.h>

#include "game/world/worldplayer.h"
#include "game/world/worldplayerbase.h"
#include "game/baseworld.h"
#include "game/world.h"
#include "game/ai/actions/rgeactions.h"
#include "game/ai/actions/tact_list.h"
#include "game/ai/actions/tribeactions.h"
#include "aspritelist.h"
#include "engine/render/sprite.h"
#include "game/settings/gameoptions.h"
#include "m_s_obj.h"
#include "map.h"
#include "miss_obj.h"
#include "game/game.h"
#include "game/ai/taiuaimd.h"
#include "game/ai/unitaimodule.h"
#include "obj_list.h"
#include "t_b_obj.h"
#include "task.h"
#include "techtree.h"
#include "terrain.h"
#include "tmasterobject.h"
#include "engine/serialize/stream.h"
#include "x87.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0x8c2c10
TRIBE_Combat_Object::TRIBE_Combat_Object(Result *result, Stream *stream, BaseWorld *world, int load)
    : RGE_Combat_Object(result, stream, world, 0)
{
    m_decayTimer = 0;
    m_raiderBuildCountdown = 0;
    m_insideGarrisonCount = 0;
    m_townBellLevel = 0;
    m_townBellTargetId = -1;
    m_townBellTargetType = -1;
    m_townBellAction = -1;
    m_townBellTargetId2 = -1;
    m_townBellTargetX = -1.0f;
    m_townBellTargetY = -1.0f;
    unk_0x1c8 = 0;
    m_hasOwnMaster = 0;
    m_projectileCount = 0;
    unk_0x1d0 = 0;
    m_converterCount = 0;
    *result = Result(*result);
    if (!result->failure) {
        unk_0x198[0] = 0;
        unk_0x198[1] = 0;
        unk_0x198[2] = 0;
        if (load) {
            *result = TRIBE_Combat_Object::load(stream, world);
            if (result->failure)
                return;
        }
        if (m_hasOwnMaster && m_master->m_objectClass == 13)
            static_cast<RGE_Master_Animated_Object *>(m_master)->m_speed =
                static_cast<RGE_Master_Animated_Object *>(m_owner->m_masterObjects[m_master->m_id])->m_speed;
    }
}

// 0x8c2e10
TRIBE_Combat_Object::TRIBE_Combat_Object(TRIBE_Master_Combat_Object *master, WorldPlayerBase *owner, float x,
                                         float y, float z, int setUp)
    : RGE_Combat_Object(master, owner, x, y, z, 0)
{
    m_decayTimer = 0;
    m_raiderBuildCountdown = 0;
    m_insideGarrisonCount = 0;
    m_townBellLevel = 0;
    m_townBellTargetId = -1;
    m_townBellTargetType = -1;
    m_townBellAction = -1;
    m_townBellTargetId2 = -1;
    m_townBellTargetX = -1.0f;
    m_townBellTargetY = -1.0f;
    unk_0x1c8 = 0;
    m_hasOwnMaster = 0;
    m_projectileCount = 0;
    unk_0x1d0 = 0;
    m_converterCount = 0;
    unk_0x198[0] = 0;
    unk_0x198[1] = 0;
    unk_0x198[2] = 0;
    if (setUp)
        init(master, owner, x, y, z);
}

// 0x8c2f50, 0x8c2fc0 (deleting)
TRIBE_Combat_Object::~TRIBE_Combat_Object()
{
    releaseOwnMaster();
    countObject(this, -1.0f);
}

// 0x8c2ff0
// While it has a hit point, each of its master's tasks (up to the first
// empty one): action 150 heals the units of masters 0xcf, 0x11a, 0x149,
// 0x14a, 0x22c, 0x3ef and 0x3f1 a hit point every twice the task's work
// value seconds once its owner has technology 0x243; action 151 gives a
// wall or gate (+0x285) the work value of the resource out a second, scaled
// by the attribute the task names.
void TRIBE_Combat_Object::updateTaskEffects()
{
    RGE_Task_List *tasks = static_cast<RGE_Master_Action_Object *>(m_master)->m_tasks;
    if (tasks == NULL)
        return;
    RGE_Task **list = tasks->m_tasks;
    if (list == NULL || 1.0f > m_hitPoints)
        return;
    for (int i = 0; i < tasks->m_count; i++) {
        RGE_Task *task = list[i];
        if (task == NULL)
            return;
        switch (task->m_actionType) {
        case 150: {
            short id = m_master->m_id;
            if ((id == 0x3ef || id == 0x3f1 || id == 0x149 || id == 0x14a || id == 0xcf || id == 0x11a ||
                 id == 0x22c) &&
                static_cast<WorldPlayer *>(m_owner)->m_techTree->getTechState(0x243) == 3) {
                float time = task->m_workValue1 * 2.0f;
                if (time > 0 && (float)m_master->m_hitPoints > m_hitPoints) {
                    m_healTime += m_owner->m_world->m_worldTimeDeltaSeconds;
                    while (m_healTime >= time) {
                        m_healTime -= time;
                        if (RGE_Static_Object::addHitPoints(1.0f) == 1)
                            break;
                    }
                }
            }
            break;
        }
        case 151:
            // TODO(decomp): +0x285 is a building's member, read whatever
            // the object is.
            if (static_cast<TRIBE_Building_Object *>(this)->m_isBuilt == 1) {
                WorldPlayerBase *owner = m_owner;
                float amount = owner->m_attributes[task->m_resourceMultiplier] *
                               (owner->m_world->m_worldTimeDeltaSeconds * task->m_workValue1);
                if (amount > 0 && task->m_resourceOut >= 0)
                    owner->setAttribute(task->m_resourceOut, amount, 1);
            }
            break;
        }
    }
}

// 0x8c3200
// The rate's test is written as the executable makes it: a rate that is not
// a number passes.
// Behaviour: the executable divides and adds on the x87 stack
// (fdivs, fadds, one fstps) at its 53-bit precision, rounding to a float only
// once; X87 makes the browser do the same. In float (two roundings) a town
// center's projectile count drifted by an ulp after many garrisons, (int)
// truncated it one lower and its volley ended a shot early (the 8-player
// recording drifted at turn 35262).
void TRIBE_Combat_Object::addProjectileShare(float *projectiles, float carrierRate)
{
    short objectClass = m_master->m_objectClass;
    if ((objectClass == 0 || objectClass == 0x2c || objectClass == 4 || objectClass == 0x24 || objectClass == 0x17
         || objectClass == 6)
        && !(0.0f >= carrierRate))
        *projectiles = X87(getAttackRate()) / carrierRate + *projectiles;
}

// 0x8c3250
void TRIBE_Combat_Object::addCarriedObject(RGE_Static_Object *object)
{
    if (object->m_master->m_masterType == 70)
        static_cast<TRIBE_Combat_Object *>(object)->addProjectileShare(&m_projectileCount, getAttackRate());
    RGE_Static_Object::addCarriedObject(object);
    RGE_Sprite *garrison = static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_garrisonGraphic;
    if (garrison != NULL && m_carried != NULL && m_carried->m_count == 1) {
        m_spriteList->removeSprite(garrison);
        m_spriteList->addSprite(static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_garrisonGraphic, 0x5a, 0, 0, 0);
    }
}

// 0x8c32d0
void TRIBE_Combat_Object::giveCarriedBonus()
{
    ObjectArray *carried = m_carried;
    if (carried != NULL && static_cast<RGE_Master_Combat_Object *>(m_master)->m_reloadTime > 0.0f) {
        float rate = getAttackRate();
        if (rate > 0.0f) {
            for (int i = 0; i < carried->m_count; i++) {
                if (carried->m_objects[i]->m_master->m_masterType == 70) {
                    static_cast<TRIBE_Combat_Object *>(carried->m_objects[i])->addProjectileShare(&m_projectileCount, rate);
                    carried = m_carried;
                }
            }
        }
    }
}

// 0x8c3350
// The blast of an attack at a place: every object standing on the tiles
// within the master's blast width (and six more) about it, but the spared
// one and itself, of a blast level the master's reaches (levels 0 and 1 by
// the master's level, 2 and above always), not an annex, not an ally's for a
// close-range master, and (for masters 0x23, 0x1a6, 0x224) a building or the
// target only, that is nearer than the width by its outline, is hit when a
// random number is within the master's accuracy: by the master's attacks at
// slot 68's factor, less with the distance (when it shoots projectiles, or
// for masters 0x20f, 0x210, 0x450 on another than the target; a building
// target is hit in full); masters 0xef, 0x22e, 0x46c, 0x46e do half of it to
// others, and 0x28, 0x229 and the class 6 take five hit points off others
// instead. An object left below one hit point is made to hold nothing.
// The distances' absolute values are the compiler's mask (andps) of a
// conditional negation; fabs is a call under /fp:strict. What is left of the
// difference is the map's width read early and frame slots: layout only.
unsigned char TRIBE_Combat_Object::blastDamage(float x, float y, float z, RGE_Static_Object *attacker,
                                               RGE_Static_Object *spared, RGE_Static_Object *target)
{
    RGE_Map *map = m_owner->m_world->m_map;
    float radius = static_cast<RGE_Master_Combat_Object *>(m_master)->m_blastWidth;
    float radiusSquared = radius * radius;
    if (radius <= 0.0f)
        return 0;
    short left = (short)(x - radius) - 6;
    short right = (short)(x + radius) + 6;
    short top = (short)(y - radius) - 6;
    short bottom = (short)(y + radius) + 6;
    if (left < 0)
        left = 0;
    if (right > (short)(map->m_width - 1) + 1)
        right = (short)map->m_width;
    if (bottom > (short)(map->m_height - 1) + 1)
        bottom = (short)map->m_height;
    if (top < 0)
        top = 0;
    for (short row = top; row < bottom; row++) {
        for (short col = left; col < right; col++) {
            for (int i = 0; i < map->m_tileRows[row][col].m_objectCount; i++) {
                RGE_Static_Object *object = map->m_tileRows[row][col].m_objectArray[i];
                if (object == spared || object == this)
                    continue;
                RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(m_master);
                unsigned char level = object->m_master->m_areaEffectLevel;
                if (level < 2 && level < master->m_blastAttackLevel)
                    continue;
                if (object->m_master->m_masterType == 80
                    && static_cast<TRIBE_Building_Object *>(object)->m_headBuilding != NULL)
                    continue;
                if (static_cast<RGE_Master_Combat_Object *>(m_master)->m_maxRange <= 1.0f
                    && m_owner->isAllyOf(object->m_owner))
                    continue;
                short id = m_master->m_id;
                if ((id == 0x23 || id == 0x1a6 || id == 0x224) && object->m_master->m_masterType != 80
                    && object != target)
                    continue;
                float dx = object->m_x - x;
                float dy = object->m_y - y;
                dx = dx < 0.0f ? -dx : dx;
                dy = dy < 0.0f ? -dy : dy;
                float radiusX = object->m_master->m_radiusX;
                float radiusY = object->m_master->m_radiusY;
                float outX = dx > radiusX ? dx - radiusX : 0.0f;
                float outY = dy > radiusY ? dy - radiusY : 0.0f;
                float distanceSquared = outY * outY + outX * outX;
                if (!(radiusSquared > distanceSquared))
                    continue;
                if ((short)(debug_rand(__FILE__, __LINE__) * 100 / 0x7fff) // :3023
                    > static_cast<RGE_Master_Combat_Object *>(m_master)->m_accuracyPercent)
                    continue;
                float factor = getAttackFactor(object);
                master = static_cast<RGE_Master_Combat_Object *>(m_master);
                if (master->m_projectileId >= 0
                    || ((master->m_id == 0x20f || master->m_id == 0x210 || master->m_id == 0x450) && object != target)) {
                    float distance;
                    if (object == target && target->m_master->m_masterType == 80)
                        distance = 0.0f;
                    else
                        distance = (float)sqrt(distanceSquared);
                    factor = (radius - distance) / radius * factor;
                }
                if (object != target) {
                    id = m_master->m_id;
                    if (id == 0xef || id == 0x22e || id == 0x46c || id == 0x46e) {
                        factor = factor * 0.5f;
                    } else if (id == 0x28 || id == 0x229 || m_master->m_objectClass == 6) {
                        object->m_hitPoints = object->m_hitPoints - 5.0f;
                        if (object->m_hitPoints < 1.0f) {
                            object->m_hitPoints = 0.0f;
                            object->setHeldAmount(0.0f, 0, 1);
                        }
                        continue;
                    }
                }
                master = static_cast<RGE_Master_Combat_Object *>(m_master);
                object->takeDamage(master->m_attackCount, master->m_attacks, factor, m_owner, attacker, 1);
                if (object->m_hitPoints < 1.0f)
                    object->setHeldAmount(0.0f, 0, 1);
            }
        }
    }
    return 1;
}

// 0x8c3810
// 0.989 with the volley's cap as a ternary, the executable's
// cmovle (the same value).
unsigned char TRIBE_Combat_Object::launchAttackAtPlace(float x, float y, float z, RGE_Static_Object *attacker)
{
    TRIBE_Master_Combat_Object *master = static_cast<TRIBE_Master_Combat_Object *>(m_master);
    if (master->m_projectileId < 0 &&
        (master->m_secondaryProjectileUnit < 0 || master->m_secondaryProjectileUnit >= m_owner->m_masterObjectCount))
        return 0;
    if (master->m_maxTotalProjectiles != 0) {
        unsigned char shot = m_volleyShot;
        int most = master->m_maxTotalProjectiles;
        int have = (int)m_projectileCount;
        most = have <= most ? have : most;
        int left = most - shot;
        // A ship's volley goes all at once.
        int burst = left;
        if (master->m_objectClass != 0xd) {
            if (master->m_projectileSpawningArea[0] <= 0.0f && master->m_projectileSpawningArea[1] <= 0.0f)
                burst = 1;
            else
                burst = debug_rand(__FILE__, __LINE__) * 2 / 0x7fff + 1; // :1444
        }
        if (burst < left) {
            m_volleyShot += burst;
            m_attackTimer = 0.05f;
        } else {
            burst = left;
            m_volleyShot = 0;
        }
        int count = shot == 0 ? burst - 1 : burst;
        for (int i = 0; i < count; i++) {
            int randomX = debug_rand(__FILE__, __LINE__); // :1470
            master = static_cast<TRIBE_Master_Combat_Object *>(m_master);
            float offsetX = master->m_projectileSpawningArea[0] * (float)randomX / 32767.0f -
                            master->m_projectileSpawningArea[0] / 2.0f;
            int randomY = debug_rand(__FILE__, __LINE__); // :1471
            master = static_cast<TRIBE_Master_Combat_Object *>(m_master);
            float offsetY = master->m_projectileSpawningArea[1] * (float)randomY / 32767.0f -
                            master->m_projectileSpawningArea[1] / 2.0f;
            shootVolleyProjectile(x, y, z, attacker, offsetX, offsetY, 0.0f, NULL);
        }
        if (shot != 0)
            return 0;
    }
    if (static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_projectileId >= 0)
        return RGE_Combat_Object::launchAttackAtPlace(x, y, z, attacker);
    return 0;
}

// 0x8c3a20
// 0.982 with the volley's cap as a ternary (the executable's
// cmovle, the same value).
// 0.977 with the volley's count left held in a one-
// element array (lever ag).
// Besides: the calls, random draws, tests and stores match in order; the
// executable keeps the least of the projectiles with a cmovle where this
// build swaps the operands (cmovg) and holds the first-burst flag in an
// argument's slot (two attempts).
unsigned char TRIBE_Combat_Object::launchAttackOnObject(RGE_Static_Object *target, RGE_Static_Object *attacker)
{
    int count = 0;
    if (target == NULL)
        return 0;
    TRIBE_Master_Combat_Object *master = static_cast<TRIBE_Master_Combat_Object *>(m_master);
    short id = master->m_id;
    if ((id == 0x20f || id == 0x210 || id == 0x450 || id == 0x2c2 || id == 0x1b8) && m_state == 2) {
        m_owner->createObject(0x70, m_x, m_y, m_z, 0);
        kill();
        return 0;
    }
    // Without a projectile of either kind: the combat object's (a melee
    // hit).
    if (master->m_projectileId >= 0 ||
        (master->m_secondaryProjectileUnit >= 0 && master->m_secondaryProjectileUnit < m_owner->m_masterObjectCount)) {
        bool firstBurst;
        if (master->m_maxTotalProjectiles == 0) {
            firstBurst = true;
        } else {
            unsigned char shot = m_volleyShot;
            firstBurst = shot == 0;
            int most = master->m_maxTotalProjectiles;
            int have = (int)m_projectileCount;
            most = have <= most ? have : most;
            int left[1] = {most - shot};
            // A ship's volley goes all at once.
            int burst = left[0];
            if (master->m_objectClass != 0xd) {
                if (master->m_projectileSpawningArea[0] <= 0.0f && master->m_projectileSpawningArea[1] <= 0.0f)
                    burst = 1;
                else
                    burst = debug_rand(__FILE__, __LINE__) * 2 / 0x7fff + 1; // :1538
            }
            if (burst < left[0]) {
                m_volleyShot += burst;
                m_attackTimer = 0.05f;
            } else {
                burst = left[0];
                m_volleyShot = 0;
                if (m_master->m_id == 0x49 || m_master->m_id == 0x22f)
                    notify(m_id, m_id, 0x200, 600, -1, 0);
            }
            count = shot == 0 ? burst - 1 : burst;
        }
        if ((firstBurst && static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_projectileId >= 0) || count > 0) {
            if (target->m_owner->m_index > 0) {
                RGE_Static_Object *object = target->m_owner->createObject(0x70, m_x, m_y, m_z, 0);
                if (object != NULL && m_master->m_objectClass == 0x36)
                    object->m_heldAmount *= 2.0f;
            }
            for (int i = 0; i < count; i++) {
                int randomX = debug_rand(__FILE__, __LINE__); // :1575
                master = static_cast<TRIBE_Master_Combat_Object *>(m_master);
                float offsetX = master->m_projectileSpawningArea[0] * (float)randomX / 32767.0f -
                                master->m_projectileSpawningArea[0] / 2.0f;
                int randomY = debug_rand(__FILE__, __LINE__); // :1576
                master = static_cast<TRIBE_Master_Combat_Object *>(m_master);
                float offsetY = master->m_projectileSpawningArea[1] * (float)randomY / 32767.0f -
                                master->m_projectileSpawningArea[1] / 2.0f;
                shootVolleyProjectile(target->m_x, target->m_y, target->m_master->m_radiusZ / 2.0f + target->m_z,
                                      attacker, offsetX, offsetY, 0.0f, target);
            }
        }
        if (!firstBurst || static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_projectileId < 0)
            return 0;
    }
    return RGE_Combat_Object::launchAttackOnObject(target, attacker);
}

// 0x8c3d60
// Slot 95: an attack on an object (its number). A trebuchet (class 0x36
// unpacked, 0x33 packed) packing or unpacking (actions 0x7c, 0x7d) takes
// no order (0); one with no action: an unpacked one is sent at the target
// (slot 198), and for a computer player a packed one in range of it
// unpacks there (0 either way: the order is not counted); the other
// orders, the combat object's attack. The packing of an unpacked one out
// of range is written but cannot be reached (the class was tested just
// before).
int TRIBE_Combat_Object::attackObject(int targetId, int restart)
{
    if (m_master->m_objectClass == 0x36 || m_master->m_objectClass == 0x33) {
        RGE_Action *current = m_actions->getAction();
        if (current == NULL) {
            RGE_Static_Object *target = m_owner->m_world->getObject(targetId);
            if (target == NULL)
                return 0;
            if (m_master->m_objectClass == 0x36) {
                startTaskFor(target, target->m_x, target->m_y, target->m_z, 1, -1);
                return 1;
            }
            if (m_owner->isComputer()) {
                int tooClose;
                if (isInRange(target, &tooClose) == 0) {
                    if (m_master->m_objectClass == 0x36) {
                        RGE_Action *action = new TRIBE_Action_Pack(this, -1);
                        if (action == NULL)
                            return 0;
                        setAction(action);
                        return 0;
                    }
                } else if (m_master->m_objectClass == 0x33) {
                    RGE_Action *action = new TRIBE_Action_Unpack(this, target, m_x, m_y, -1);
                    if (action == NULL)
                        return 0;
                    setAction(action);
                    return 0;
                }
            }
        } else if (current->m_actionType == 0x7d || current->m_actionType == 0x7c) {
            return 0;
        }
    }
    return RGE_Combat_Object::attackObject(targetId, restart);
}

// 0x8c3f30
int TRIBE_Combat_Object::getCounterAttribute(int index)
{
    switch (index) {
    case 0:
        return 2;
    case 1:
        return 1;
    case 2:
        return 0x38;
    case 3:
        return 3;
    case 4:
        return 0;
    default:
        return -1;
    }
}

// 0x8c3f90
// Building an object (its number): 1 when it already builds it (unless
// asked to start again) or when the building under way (action 0x65) takes
// it as its new target (slot 13); else every action let go for a new
// building of it, made for its master's task for the object (slot 204); 0
// for no object, no task or no action (the shepherd's pattern, 0x8c9ea0).
int TRIBE_Combat_Object::buildObject(int targetId, int restart)
{
    RGE_Static_Object *target = m_owner->m_world->getObject(targetId);
    if (target == NULL)
        return 0;
    if (restart == 0 && m_actions->hasActions() == true && m_actions->getAction()->getTarget() == target &&
        m_actions->getAction()->getActionType() == 0x65)
        return 1;
    if (m_actions->hasActions() == true && m_actions->getAction()->getActionType() == 0x65) {
        m_actions->getAction()->retarget(target, target->m_x, target->m_y, target->m_z);
        return 1;
    }
    RGE_Task *task = findTaskFor(target, target->m_x, target->m_y, target->m_z, -1);
    if (task == NULL)
        return 0;
    RGE_Action *action = new TRIBE_Action_Build(this, task, target);
    if (action == NULL)
        return 0;
    m_actions->removeAll();
    setAction(action);
    return 1;
}

// 0x8c4140
// 1.25 from above (slot 224), 0.75 at a higher target, else 1; twice that
// for a master of special ability 3 with an action of type 0x85.
float TRIBE_Combat_Object::getAttackFactor(RGE_Static_Object *target)
{
    float factor = 1.0f;
    if (attacksFromAbove(target))
        factor = 1.25f;
    else if (target->m_z > m_z)
        factor = 0.75f;
    if (static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_specialAbility == 3 && hasAction133())
        factor = factor * 2.0f;
    return factor;
}

// 0x8c41d0
// Slot 222: for class 40, the frame of its sprite from what it holds: 2
// below 26, 1 below 51, else 0 (when the sprite has that many facets and
// the frame changes).
void TRIBE_Combat_Object::setFrameFromHeldAmount()
{
    if (m_master->m_objectClass == 0x28) {
        unsigned char frame;
        if (m_heldAmount < 26.0f)
            frame = 2;
        else
            frame = m_heldAmount < 51.0f;
        if (frame < m_sprite->m_angleCount && frame != m_frame)
            m_frame = frame;
    }
}

// 0x8c4220
// 0.909: the tests, the loads and the sums follow the executable's in order;
// with an int index this build unrolls the first loop four times (0.83)
// where the executable keeps it whole; with a short one (the count's type)
// it keeps it whole but walks it down with a pointer where the executable
// counts up (three forms tried; layout only). The class 6 case
// tested before the last loop, as the executable places it (order
// 0.871); an int count or a while loop unrolls the first loop again (0.828).
float TRIBE_Combat_Object::getAttackRate()
{
    float total = 0.0f;
    float rate = 0.0f;
    RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(m_master);
    float reloadTime = master->m_reloadTime;
    if ((reloadTime > 0.0f && master->m_maxRange > 1.0f) || master->m_objectClass == 4
        || (master->m_objectClass == 6 && m_owner->m_attributes[194] > 0.0f)) {
        int projectile = static_cast<TRIBE_Master_Combat_Object *>(master)->m_secondaryProjectileUnit;
        if (projectile >= 0 && projectile < m_owner->m_masterObjectCount && master->m_objectClass != 4
            && master->m_objectClass != 6) {
            RGE_Master_Combat_Object *missile =
                static_cast<RGE_Master_Combat_Object *>(m_owner->m_masterObjects[projectile]);
            if (missile->m_attacks != NULL) {
                for (short i = 0; i < missile->m_attackCount; i++) {
                    if (missile->m_attacks[i].type == 3)
                        total += (float)missile->m_attacks[i].amount;
                }
            }
            rate = total / reloadTime;
        } else if (master->m_objectClass == 4) {
            rate = 2.5f;
        } else if (master->m_objectClass == 6) {
            if (m_owner->m_attributes[194] > 0.0f)
                rate = 2.5f;
        } else {
            for (int i = 0; i < master->m_attackCount; i++) {
                short type = master->m_attacks[i].type;
                if (type == 4 || type == 3)
                    total += (float)master->m_attacks[i].amount;
            }
            rate = total / reloadTime;
        }
    }
    return rate;
}

// 0x8c4370
char TRIBE_Combat_Object::blastSparesAllies(RGE_Static_Object *target)
{
    if (target != NULL) {
        short id = m_master->m_id;
        if (id == 0x118 || id == 0x226 || id == 0x24c) {
            float radius = static_cast<RGE_Master_Combat_Object *>(m_master)->m_blastWidth;
            RGE_Map *map = m_owner->m_world->m_map;
            int left = (int)(target->m_x - (radius + 0.5f));
            int top = (int)(target->m_y - (radius + 0.5f));
            if (top < 0)
                top = 0;
            int bottom = (int)(radius + 0.5f + target->m_y);
            int right = (int)(radius + 0.5f + target->m_x);
            if (right >= map->m_width)
                right = map->m_width - 1;
            if (bottom >= map->m_height)
                bottom = map->m_height - 1;
            if (left < 0)
                left = 0;
            for (int x = left; x <= right; x++) {
                for (int y = top; y <= bottom; y++) {
                    RGE_Tile *tile = &map->m_tileRows[y][x];
                    if (tile->m_objectCount != 0) {
                        for (int i = 0; i < tile->m_objectCount; i++) {
                            RGE_Static_Object *object = tile->m_objectArray[i];
                            if (object != this
                                && (object->m_master->m_masterType == 'F' || object->m_master->m_masterType == 'P')
                                && object->m_state < 3 && m_owner->isAllyOf(object->m_owner))
                                return 0;
                        }
                    }
                }
            }
        }
    }
    return 1;
}

// 0x8c4510
int TRIBE_Combat_Object::canHoldMaster(WorldPlayerBase *player, int masterId, int allowAlly)
{
    if (player == NULL)
        return 0;
    if (player != m_owner) {
        if (allowAlly != 1)
            return 0;
        if (m_owner->isAllyOf(player) != true)
            return 0;
        if (!player->isAllyOf(m_owner))
            return 0;
    }
    if (m_state != 2)
        return 0;
    TRIBE_Combat_Object *holder = this;
    RGE_Master_Static_Object *master = m_master;
    if ((master->m_traits & 1) != 0 && player->m_masterObjects[masterId]->m_masterType == 'F') {
        if (static_cast<World *>(m_owner->m_world)
                ->masterHasTask(player->m_index, masterId, 3,
                                (unsigned char)master->m_objectClass)
            != 1)
            return 0;
    } else {
        if (player->m_masterObjects[masterId]->m_masterType != 'F')
            return 0;
        if (master->m_masterType != 'P')
            return 0;
        if (static_cast<TRIBE_Building_Object *>(this)->m_headBuilding != NULL)
            holder = static_cast<TRIBE_Building_Object *>(this)->m_headBuilding;
        if (!(holder->m_hitPoints > holder->m_master->m_hitPoints * 0.2))
            return 0;
        if (!(holder->m_master->m_garrisonCapacity > 0))
            return 0;
        if (static_cast<World *>(m_owner->m_world)
                ->masterHasTask(player->m_index, masterId, 3, 3)
            != 1)
            return 0;
        unsigned char garrisonType = static_cast<TRIBE_Master_Building_Object *>(holder->m_master)->m_garrisonType;
        unsigned int bits;
        switch (player->m_masterObjects[masterId]->m_objectClass) {
        case 0:
        case 6:
        case 0x2c:
        case 0x2d:
        case 0x2e:
        case 0x32:
        case 0x38:
            bits = garrisonType >> 1;
            break;
        case 4:
        case 0x13:
            bits = garrisonType;
            break;
        case 0xc:
        case 0x17:
        case 0x24:
        case 0x2f:
        case 0x39:
            bits = garrisonType >> 2;
            break;
        case 0x12:
        case 0x2a:
        case 0x2b:
            if ((garrisonType & 8) == 0)
                return 0;
            goto hasRoom;
        default:
            return 0;
        }
        if ((bits & 1) != 1)
            return 0;
    }
hasRoom:
    if (holder->hasRoomFor(NULL) != true)
        return 0;
    return 1;
}

// 0x8c46d0
int TRIBE_Combat_Object::canAffordRepair()
{
    int hitPoints = m_master->m_hitPoints;
    return static_cast<WorldPlayer *>(m_owner)->canAfford(m_master->m_id, NULL,
                                                         ((float)hitPoints - m_hitPoints) / (float)hitPoints / 2.0f,
                                                         0, 0, 0) != 0;
}

// 0x8c4720
char TRIBE_Combat_Object::canUseAbility(unsigned char ability, RGE_Static_Object *target)
{
    if (ability != static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_specialAbility)
        return 0;
    if (ability == 3 && target != NULL) {
        float dx = target->m_x - m_x;
        float dy = target->m_y - m_y;
        if (2.0f > (float)sqrt(dy * dy + dx * dx) - m_master->m_radiusX - target->m_master->m_radiusX)
            return 0;
    }
    return 1;
}

// 0x8c47b0
// Slot 220: a unit other than of the classes 0x3a, 1, 0x3c and 0x2a marked
// (+0x1d8) and slot 30 run.
void TRIBE_Combat_Object::removeByOwner()
{
    short objectClass = m_master->m_objectClass;
    if (objectClass != 0x3a && objectClass != 1 && objectClass != 0x3c && objectClass != 0x2a) {
        m_removedByOwner = 1;
        kill();
    }
}

// 0x8c47e0
// Taken over by another player that has its master (the static object's
// change of owner, but the object keeps its master and hit points): its
// entries in the players' lists of what they see moved to the new owner,
// let go as a selection, its held attributes taken back, out of the old
// owner's sight and list and into the new one's, counted for the new owner,
// its own master given the new owner's visibility in the fog (and a
// livestock's (class 0x3a) line of sight), its attributes given; a
// transport (class 0xd) puts what it carries down beside it, then lets go
// of all of it. Its unit AI forgets its notifications and the change is
// told (0x20b).
void TRIBE_Combat_Object::changeOwner(WorldPlayerBase *owner)
{
    if (m_id >= 0) {
        if (m_seenEntries[0] != NULL)
            m_seenEntries[0]->m_player = (unsigned char)owner->m_index;
        if (m_seenEntries[1] != NULL)
            m_seenEntries[1]->m_player = (unsigned char)owner->m_index;
        if (m_seenEntries[2] != NULL)
            m_seenEntries[2]->m_player = (unsigned char)owner->m_index;
        if (m_seenEntries[3] != NULL)
            m_seenEntries[3]->m_player = (unsigned char)owner->m_index;
        if (m_seenEntries[4] != NULL)
            m_seenEntries[4]->m_player = (unsigned char)owner->m_index;
        if (m_seenEntries[5] != NULL)
            m_seenEntries[5]->m_player = (unsigned char)owner->m_index;
        if (m_seenEntries[6] != NULL)
            m_seenEntries[6]->m_player = (unsigned char)owner->m_index;
        if (m_seenEntries[7] != NULL)
            m_seenEntries[7]->m_player = (unsigned char)owner->m_index;
        if (m_seenEntries[8] != NULL)
            m_seenEntries[8]->m_player = (unsigned char)owner->m_index;
    }
    if (owner->m_masterObjects[m_master->m_id] == NULL)
        return;
    if (m_selectionFlags & 1)
        m_owner->removeFromSelection(this);
    takeBackHeldAttributes();
    m_owner->removeObject(this, m_alive, m_doppleganger, m_listEntry);
    m_listEntry = owner->addObject(this, m_alive, m_doppleganger);
    if (m_state == 2)
        unexploreTerrain(m_owner, 0, -1, 0);
    countObject(this, -1.0f);
    m_owner = owner;
    countObject(this, 1.0f);
    if (useOwnMaster()) {
        m_master->m_fogVisibility = owner->m_masterObjects[m_master->m_id]->m_fogVisibility;
        if (m_master->m_objectClass == 0x3a)
            m_master->m_lineOfSight = owner->m_masterObjects[m_master->m_id]->m_lineOfSight;
    }
    if (m_state == 2)
        exploreTerrain(m_owner, 0, -1, 0);
    giveHeldAttributes();
    if (m_master->m_objectClass == 0xd) {
        for (int i = (m_carried == NULL ? 0 : m_carried->m_count) - 1; i >= 0; i--) {
            RGE_Static_Object *object = m_carried->m_objects[i];
            if (object != NULL) {
                float x;
                float y;
                if (!findPlaceNear(-1, &x, &y, object->m_master, object, m_x, m_y, m_master->m_radiusX * 2.0f,
                                   m_master->m_radiusY * 2.0f))
                    break;
                object->setLocation(m_x, m_y, m_z);
                object->leaveCarrier();
                object->new_location(x, y, m_z);
                if (object->getUnitAI() != NULL) {
                    object->getUnitAI()->setState(object->getUnitAI()->m_state);
                    object->getUnitAI()->clearTarget();
                }
            }
        }
        for (int i = (m_carried == NULL ? 0 : m_carried->m_count) - 1; i >= 0; i--) {
            RGE_Static_Object *object = m_carried->m_objects[i];
            if (object != NULL) {
                object->leaveCarrier();
                object->flagForDeletion();
            }
        }
    }
    if (m_unitAI != NULL)
        m_unitAI->clearNotifies(m_owner->m_world->m_worldTime);
    notify(m_id, m_id, 0x20b, owner->m_index, 0, 0);
}

// 0x8c4b70
// Converting an object (its number): the building's pattern (slot 104)
// with the conversion (action 0x68).
int TRIBE_Combat_Object::convertObject(int targetId, int restart)
{
    RGE_Static_Object *target = m_owner->m_world->getObject(targetId);
    if (target == NULL)
        return 0;
    if (restart == 0 && m_actions->hasActions() == true && m_actions->getAction()->getTarget() == target &&
        m_actions->getAction()->getActionType() == 0x68)
        return 1;
    if (m_actions->hasActions() == true && m_actions->getAction()->getActionType() == 0x68) {
        m_actions->getAction()->retarget(target, target->m_x, target->m_y, target->m_z);
        return 1;
    }
    RGE_Task *task = findTaskFor(target, target->m_x, target->m_y, target->m_z, -1);
    if (task == NULL)
        return 0;
    RGE_Action *action = new TRIBE_Action_Convert(this, task, target);
    if (action == NULL)
        return 0;
    m_actions->removeAll();
    setAction(action);
    return 1;
}

// 0x8c4ed0
RGE_Action_List *TRIBE_Combat_Object::createActionList()
{
    return new TRIBE_Action_List(this);
}

// 0x8c4d20
// Slot 25: the master's projectiles' change added to its own; a ship
// (class 13) with its own copy of its master goes back to its owner's
// first. The garrison sprite shown while it carries units swapped for the
// new master's (added while the new master is its master). Then the combat
// object's upgrade, and for that ship a new copy made of the new master,
// its id kept from the old copy's, and each infantry unit and the like it
// carries (classes 6, 0x2d, 0x2e, 0x32, 0x38) giving it 0.05 speed and 10
// to its attacks of class 11 (giveShipCarriedBonus's loop); the old master
// kept when no copy is made.
// 0.957: the executable keeps the ship's flag in the argument's slot (the
// argument stays in a register), this build in a slot of its own.
void TRIBE_Combat_Object::upgradeTo(RGE_Master_Static_Object *master)
{
    TRIBE_Master_Combat_Object *newMaster = static_cast<TRIBE_Master_Combat_Object *>(master);
    int shipCopy = 0;
    m_projectileCount = newMaster->m_totalProjectiles - static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_totalProjectiles
                + m_projectileCount;
    if (m_master->m_objectClass == 13 && m_hasOwnMaster) {
        releaseOwnMaster();
        shipCopy = 1;
    }
    RGE_Sprite *garrison = static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_garrisonGraphic;
    if (garrison != NULL && m_carried != NULL && m_carried->m_count > 0) {
        m_spriteList->removeSprite(garrison);
        RGE_Master_Static_Object *oldMaster = m_master;
        m_master = master;
        m_spriteList->addSprite(newMaster->m_garrisonGraphic, 0x5a, 0, 0, 0);
        m_master = oldMaster;
    }
    RGE_Combat_Object::upgradeTo(master);
    if (shipCopy) {
        RGE_Master_Static_Object *oldMaster = m_master;
        m_master = master;
        if (useOwnMaster()) {
            m_master->m_id = oldMaster->m_id;
            ObjectArray *carried = m_carried;
            if (carried != NULL) {
                for (int i = 0; i < carried->m_count; i++) {
                    switch (carried->m_objects[i]->m_master->m_objectClass) {
                    case 6:
                    case 0x2d:
                    case 0x2e:
                    case 0x32:
                    case 0x38: {
                        RGE_Master_Combat_Object *copy = static_cast<RGE_Master_Combat_Object *>(m_master);
                        copy->m_speed = copy->m_speed + 0.05f;
                        copy = static_cast<RGE_Master_Combat_Object *>(m_master);
                        for (int j = 0; j < copy->m_attackCount; j++) {
                            if (copy->m_attacks[j].type == 11) {
                                copy->m_attacks[j].amount += 10;
                                copy = static_cast<RGE_Master_Combat_Object *>(m_master);
                            }
                        }
                        break;
                    }
                    }
                    carried = m_carried;
                }
            }
        } else
            m_master = oldMaster;
    }
}

// 0x8c4f60
int TRIBE_Combat_Object::useOwnMaster()
{
    if (!m_hasOwnMaster) {
        RGE_Master_Static_Object *copy = m_master->copy();
        if (copy == NULL)
            return 0;
        m_master = copy;
        m_hasOwnMaster = 1;
    }
    return 1;
}

// 0x8c4f90
// Slot 31: damage. Nothing to an object already below one hit point.
// Special ability 1 (with no action, the attacker within 1.2 facets of
// where it faces): two thirds of the damage, and the master's special
// graphic started again or shown (its flags 3). Special ability 2 (alert
// and idle, the attacker in melee, under 0.2 range, and in front): the
// master's attacks hit back first (four times for an attacker of type 70
// with an action 0x85), and none of the damage when that leaves the
// attacker at one hit point or less. Then the combat object's damage;
// dying, its slot 36 unless slot 87 spares it for the attacker's class,
// and a class 0x3a object of a player goes to gaia. A hit takes at least
// one hit point. A unit of a player (not gaia) killed: the players'
// kills and losses (0x14, 0x9a, by player 0x45-0x4c and 0x88-0x8f) and
// its paid cost (0xaa, 0x98, by player 0x6e-0x75) counted.
void TRIBE_Combat_Object::takeDamage(int count, RGE_Armor_Attack *attacks, float factor, WorldPlayerBase *player,
                                   RGE_Static_Object *attacker, int unk)
{
    float cost = 0.0f;
    float hitPointsBefore = m_hitPoints;
    if (hitPointsBefore < 1.0)
        return;
    if (static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_specialAbility == 1 && !m_actions->hasActions()) {
        float facets = facetsToward(attacker, 0.0f, 0.0f);
        if (facets > -1.2 && facets < 1.2) {
            factor = factor * 0.66f;
            int graphic = static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_specialGraphic;
            if (graphic >= 0) {
                RGE_Sprite *sprite = m_owner->m_world->m_sprites[graphic].pointer;
                if (sprite != NULL) {
                    if (!m_spriteList->restartSprite(sprite)) {
                        m_spriteList->addSprite(sprite, 60, 0, 0, m_frame);
                        m_spriteList->setSpriteFlags(sprite, 3);
                    }
                    m_specialGraphicShown = 1;
                }
            }
        }
    }
    if (static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_specialAbility == 2 && m_unitAI != NULL &&
        m_unitAI->isAlertIdle() != 0 && !m_actions->hasActions() &&
        static_cast<RGE_Master_Combat_Object *>(attacker->m_master)->m_maxRange < 0.2f) {
        float facets = facetsToward(attacker, 0.0f, 0.0f);
        if (facets > -1.2 && facets < 1.2) {
            float hit = getAttackFactor(attacker);
            if (attacker->m_master->m_masterType == 70 && static_cast<TRIBE_Combat_Object *>(attacker)->hasAction133())
                hit = hit * 4.0f;
            RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(m_master);
            attacker->takeDamage(master->m_attackCount, master->m_attacks, hit, m_owner, this, 1);
            if (attacker->m_hitPoints <= 1.0)
                factor = 0.0f;
        }
    }
    RGE_Combat_Object::takeDamage(count, attacks, factor, player, attacker, 1);
    if (m_hitPoints < 1.0) {
        if (!vfunc_87(attacker->m_master->m_objectClass))
            setHeldAmount(0.0f, 0, 1);
        if (m_master->m_objectClass == 0x3a && m_owner->m_index != 0)
            changeOwner(m_owner->m_world->m_players[0].get());
    }
    if (hitPointsBefore - m_hitPoints < 1.0)
        m_hitPoints = hitPointsBefore - 1.0f;
    if (m_owner->m_index <= 0 || !(m_hitPoints < 1.0f))
        return;
    player->setAttribute(0x14, 1.0f, 0);
    m_owner->setAttribute(0x9a, 1.0f, 0);
    switch (m_owner->m_index) {
    case 1:
        player->setAttribute(0x45, 1.0f, 0);
        break;
    case 2:
        player->setAttribute(0x46, 1.0f, 0);
        break;
    case 3:
        player->setAttribute(0x47, 1.0f, 0);
        break;
    case 4:
        player->setAttribute(0x48, 1.0f, 0);
        break;
    case 5:
        player->setAttribute(0x49, 1.0f, 0);
        break;
    case 6:
        player->setAttribute(0x4a, 1.0f, 0);
        break;
    case 7:
        player->setAttribute(0x4b, 1.0f, 0);
        break;
    case 8:
        player->setAttribute(0x4c, 1.0f, 0);
        break;
    }
    switch (player->m_index) {
    case 1:
        m_owner->setAttribute(0x88, 1.0f, 0);
        break;
    case 2:
        m_owner->setAttribute(0x89, 1.0f, 0);
        break;
    case 3:
        m_owner->setAttribute(0x8a, 1.0f, 0);
        break;
    case 4:
        m_owner->setAttribute(0x8b, 1.0f, 0);
        break;
    case 5:
        m_owner->setAttribute(0x8c, 1.0f, 0);
        break;
    case 6:
        m_owner->setAttribute(0x8d, 1.0f, 0);
        break;
    case 7:
        m_owner->setAttribute(0x8e, 1.0f, 0);
        break;
    case 8:
        m_owner->setAttribute(0x8f, 1.0f, 0);
        break;
    }
    TRIBE_Master_Combat_Object *master = static_cast<TRIBE_Master_Combat_Object *>(m_master);
    if (master->m_resourceCosts[0].type >= 0 && (char)master->m_resourceCosts[0].paid == 1)
        cost = (float)master->m_resourceCosts[0].amount + 0.0f;
    if (master->m_resourceCosts[1].type >= 0 && (char)master->m_resourceCosts[1].paid == 1)
        cost = cost + (float)master->m_resourceCosts[1].amount;
    if (master->m_resourceCosts[2].type >= 0 && (char)master->m_resourceCosts[2].paid == 1)
        cost = cost + (float)master->m_resourceCosts[2].amount;
    player->setAttribute(0xaa, cost, 0);
    m_owner->setAttribute(0x98, cost, 0);
    switch (m_owner->m_index) {
    case 1:
        player->setAttribute(0x6e, cost, 0);
        break;
    case 2:
        player->setAttribute(0x6f, cost, 0);
        break;
    case 3:
        player->setAttribute(0x70, cost, 0);
        break;
    case 4:
        player->setAttribute(0x71, cost, 0);
        break;
    case 5:
        player->setAttribute(0x72, cost, 0);
        break;
    case 6:
        player->setAttribute(0x73, cost, 0);
        break;
    case 7:
        player->setAttribute(0x74, cost, 0);
        break;
    case 8:
        player->setAttribute(0x75, cost, 0);
        break;
    }
}

// 0x8c5610
// 1.000 with the own kind read through the member, not the
// copy (the same pointer until the member changes), so the compiler keeps
// the copy's test against NULL before deleting it as the executable does.
void TRIBE_Combat_Object::releaseOwnMaster()
{
    if (m_hasOwnMaster) {
        RGE_Master_Static_Object *ownMaster = m_master;
        float share = 0.0f;
        if ((float)m_master->m_hitPoints > 0.0f)
            share = m_hitPoints / (float)m_master->m_hitPoints;
        RGE_Master_Static_Object *master = m_owner->m_masterObjects[m_master->m_id];
        m_master = master;
        m_hasOwnMaster = 0;
        float hitPoints = (float)master->m_hitPoints;
        if ((float)master->m_hitPoints * share < (float)master->m_hitPoints)
            hitPoints = hitPoints * share;
        m_hitPoints = hitPoints;
        if (ownMaster != NULL)
            delete ownMaster;
    }
}

// 0x8c56a0
// Slot 30: the static object's, but not for a class-42 object, nor a
// class-58 one still holding some of its attribute.
void TRIBE_Combat_Object::kill()
{
    short objectClass = m_master->m_objectClass;
    if (objectClass == 0x2a || (objectClass == 0x3a && m_heldAmount > 0.0f))
        return;
    RGE_Static_Object::kill();
}

// 0x8c56d0
unsigned char TRIBE_Combat_Object::hitTarget(RGE_Static_Object *target, RGE_Static_Object *attacker, float x, float y,
                                             float z, float factor)
{
    if (target == NULL)
        return 0;
    if (g_baseGame->instant_work != 0 && (m_master->m_id == 0x7a || m_master->m_id == 0x7b)) {
        notify(m_id, m_id, 0x200, 600, target->m_id, 0);
        target->kill();
        return 1;
    }
    RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(m_master);
    if (master->m_blastWidth > 0.0f && master->m_maxRange < 0.99f) {
        blastDamage(x, y, z, attacker, target, NULL);
        notify(m_id, m_id, 0x200, 600, target->m_id, 0);
        if (debug_rand(__FILE__, __LINE__) * 100 / 0x7fff // :1700
            <= static_cast<RGE_Master_Combat_Object *>(m_master)->m_accuracyPercent) {
            float hitFactor = getAttackFactor(target);
            master = static_cast<RGE_Master_Combat_Object *>(m_master);
            target->takeDamage(master->m_attackCount, master->m_attacks, hitFactor * factor, m_owner, attacker, 1);
        }
        return 1;
    }
    unsigned char result = RGE_Combat_Object::hitTarget(target, attacker, x, y, z, factor);
    if (target->m_hitPoints < 1.0f && m_master->m_id == 0x2a)
        target->setHeldAmount(0.0f, 0, 1);
    return result;
}

// 0x8c58a0
// The command Repair: a unit that is not a repairer (masters 0x9c and
// 0xde) becomes its owner's 0x9c (task swap group 1) or 0xde first (none
// without the master); then its master's repair task (action 0x6a of no
// class): the action carried out keeps the new target when it is that
// task's, else a new action for the task is taken up. The unit AI is told
// the order (0x2ce and the action 0x26a for a repair, -1 else) and the
// target.
void TRIBE_Combat_Object::startRepair(RGE_Static_Object *target)
{
    if (target == this || target == NULL)
        return;
    if (m_master->m_id != 0x9c && m_master->m_id != 0xde) {
        RGE_Master_Static_Object *repairer;
        if (static_cast<RGE_Master_Action_Object *>(m_master)->m_taskSwapGroup == 1)
            repairer = m_owner->m_masterObjects[0x9c];
        else
            repairer = m_owner->m_masterObjects[0xde];
        if (repairer == NULL)
            return;
        changeMaster(repairer);
        if (m_master->m_id != 0x9c && m_master->m_id != 0xde)
            return;
    }
    RGE_Task_List *tasks = static_cast<RGE_Master_Action_Object *>(m_master)->m_tasks;
    if (tasks == NULL)
        return;
    RGE_Task *task = NULL;
    for (int i = 0; i < tasks->m_count; i++) {
        task = tasks->m_tasks[i];
        if (task != NULL) {
            if (task->m_actionType == 0x6a && task->m_objectGroup == -1)
                break;
            task = NULL;
        }
    }
    short actionType;
    RGE_Task *current = m_actions->getTask();
    RGE_Action *action;
    if (current != NULL && task == current && m_actions->retarget(target, target->m_x, target->m_y, target->m_z) != 0)
        actionType = m_actions->getAction()->getActionType();
    else if (task != NULL && (action = m_actions->createAction(task, target, target->m_x, target->m_y, target->m_z)) != NULL) {
        actionType = action->getActionType();
        setAction(action);
    } else
        actionType = 0;
    if (m_unitAI != NULL) {
        m_unitAI->setOrder(actionType != 0x6a ? -1 : 0x2ce, 1);
        m_unitAI->setCurrentAction(actionType != 0x6a ? -1 : 0x26a);
        m_unitAI->setCurrentTarget(target->m_id, target->m_master->m_objectClass, target->m_x, target->m_y, target->m_z);
        m_unitAI->clearNotifiesAfterOrder();
    }
}

// 0x8c5aa0
// The command Special: its master's task for the kind (1: action 0x7a on
// class 3; 2: action 0x87 on class 4; none else). The action carried out
// keeps the new target when it is that task's (for the kind 2, when the
// action carried out is of action 0x87), else a new action for the task is
// taken up; the unit AI is told the order (-1) and the target.
void TRIBE_Combat_Object::doSpecialOrder(RGE_Static_Object *target, unsigned char kind)
{
    if (target == this)
        return;
    RGE_Task_List *tasks = static_cast<RGE_Master_Action_Object *>(m_master)->m_tasks;
    int count = tasks->m_count;
    RGE_Task *task;
    for (int i = 0; i < count; i++) {
        task = tasks->m_tasks[i];
        switch (kind) {
        case 1:
            if (task->m_actionType == 0x7a && task->m_objectGroup == 3)
                goto found;
            break;
        case 2:
            if (task->m_actionType == 0x87 && task->m_objectGroup == 4)
                goto found;
            break;
        }
    }
    return;
found:
    RGE_Task *current;
    if (kind == 2) {
        current = NULL;
        if (m_actions->getAction() != NULL && m_actions->getAction()->m_actionType == 0x87)
            current = task;
    } else
        current = m_actions->getTask();
    RGE_Action *action;
    if (current != NULL && task == current && m_actions->retarget(target, target->m_x, target->m_y, target->m_z) != 0)
        m_actions->getAction()->getActionType();
    else if (task != NULL && (action = m_actions->createAction(task, target, target->m_x, target->m_y, target->m_z)) != NULL) {
        action->getActionType();
        setAction(action);
    }
    if (m_unitAI != NULL) {
        m_unitAI->setOrder(-1, 1);
        m_unitAI->setCurrentAction(-1);
        m_unitAI->setCurrentTarget(target->m_id, target->m_master->m_objectClass, target->m_x, target->m_y, target->m_z);
        m_unitAI->clearNotifiesAfterOrder();
    }
}

// 0x8c5c50
// Slot 57: into a carrier other than the one it is in, as a combat object.
// Once in: a combat carrier (master type 70 or above) counts its load
// (slot 138) at +0x1ac, and a building's sight is told again (its slot 61:
// player, 0, 5, 0). Into a ship (class 13) outside the scenario editor
// (program mode 4), infantry and the like (classes 6, 0x2d, 0x2e, 0x32,
// 0x38) give the ship, with its own master, 0.05 speed and 10 to its
// attacks of class 11.
void TRIBE_Combat_Object::enterCarrier(RGE_Static_Object *carrier, char force)
{
    if (m_carrier == carrier)
        return;
    RGE_Combat_Object::enterCarrier(carrier, force);
    if (m_carrier == carrier && carrier->m_master->m_masterType >= 70)
        static_cast<TRIBE_Combat_Object *>(carrier)->m_insideGarrisonCount += (unsigned char)getCarriedCount();
    if (m_carrier == carrier && carrier->m_master->m_masterType == 80)
        carrier->exploreTerrain(m_owner, 0, 5, 0);
    if (carrier->m_master->m_objectClass == 13 && g_game->prog_mode.pointer->m_mode != 4) {
        switch (m_master->m_objectClass) {
        case 6:
        case 0x2d:
        case 0x2e:
        case 0x32:
        case 0x38:
            if (static_cast<TRIBE_Combat_Object *>(carrier)->useOwnMaster() != 0) {
                RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(carrier->m_master);
                master->m_speed = master->m_speed + 0.05f;
                for (int i = 0; i < master->m_attackCount; i++) {
                    if (master->m_attacks[i].type == 11)
                        master->m_attacks[i].amount += 10;
                }
            }
            break;
        }
    }
}

// 0x8c5d90
void TRIBE_Combat_Object::leaveCarrier()
{
    RGE_Static_Object *carrier = m_carrier;
    if (carrier == NULL)
        return;
    carrier->removeCarriedObject(this);
    if (m_carrier != carrier && carrier->m_master->m_masterType >= 70) {
        unsigned char load = (unsigned char)getCarriedCount();
        TRIBE_Combat_Object *combatCarrier = static_cast<TRIBE_Combat_Object *>(carrier);
        if (load > combatCarrier->m_insideGarrisonCount)
            combatCarrier->m_insideGarrisonCount = 0;
        else
            combatCarrier->m_insideGarrisonCount -= load;
    }
    if (m_carrier != carrier) {
        if (carrier->m_master->m_masterType == 80)
            carrier->unexploreTerrain(m_owner, 0, 5, 0);
        if (m_carrier != carrier)
            m_raiderBuildCountdown = 0;
    }
    TRIBE_Master_Combat_Object *ship = static_cast<TRIBE_Master_Combat_Object *>(carrier->m_master);
    if (ship->m_objectClass == 0xd) {
        switch (m_master->m_objectClass) {
        case 6:
        case 0x2d:
        case 0x2e:
        case 0x32:
        case 0x38:
            if (static_cast<TRIBE_Combat_Object *>(carrier)->hasOwnMaster()) {
                ship->m_speed -= 0.05f;
                for (int i = 0; i < ship->m_attackCount; i++) {
                    if (ship->m_attacks[i].type == 11)
                        ship->m_attacks[i].amount -= 10;
                }
            }
            break;
        }
    }
}

// 0x8c5ed0
// Slot 138: the static object's count of what it carries, plus +0x1ac.
int TRIBE_Combat_Object::getCarriedCount()
{
    return RGE_Static_Object::getCarriedCount() + m_insideGarrisonCount;
}

// 0x8c5ef0
// Slot 213: its melee armour (its master's armour of class 4, else its
// base armour) and the armour it shows.
void TRIBE_Combat_Object::getMeleeArmor(short *armor, short *displayed)
{
    *armor = static_cast<RGE_Master_Combat_Object *>(m_master)->m_baseArmor;
    if (static_cast<RGE_Master_Combat_Object *>(m_master)->m_armors != NULL) {
        for (int i = 0; i < static_cast<RGE_Master_Combat_Object *>(m_master)->m_armorCount; i++) {
            if (static_cast<RGE_Master_Combat_Object *>(m_master)->m_armors[i].type == 4)
                *armor = static_cast<RGE_Master_Combat_Object *>(m_master)->m_armors[i].amount;
        }
    }
    *displayed = static_cast<RGE_Master_Combat_Object *>(m_master)->m_displayedArmor;
}

// 0x8c5f60
int TRIBE_Combat_Object::hasOwnMaster()
{
    return m_hasOwnMaster;
}

// 0x8c5f70
void TRIBE_Combat_Object::getPierceArmor(short *armor, short *displayed)
{
    *armor = -1;
    if (static_cast<RGE_Master_Combat_Object *>(m_master)->m_armors != NULL) {
        for (int i = 0; i < static_cast<RGE_Master_Combat_Object *>(m_master)->m_armorCount; i++) {
            if (static_cast<RGE_Master_Combat_Object *>(m_master)->m_armors[i].type == 3)
                *armor = static_cast<RGE_Master_Combat_Object *>(m_master)->m_armors[i].amount;
        }
    }
    if (*armor == -1)
        *armor = static_cast<RGE_Master_Combat_Object *>(m_master)->m_baseArmor;
    *displayed = static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_displayedPierceArmor;
}

// 0x8c6030
RGE_Static_Object *TRIBE_Combat_Object::getActionTarget2()
{
    RGE_Action *action = m_actions->getAction();
    if (action != NULL)
        return action->getTarget2();
    return NULL;
}

// 0x8c6050
// TRIBE_Action_Hunt's target class stands where RGE_Action_Gather's does,
// and is read through the same load.
int TRIBE_Combat_Object::getActionTargetType()
{
    RGE_Action *action = m_actions->getAction();
    if (action != NULL && (action->getActionType() == 5 || action->getActionType() == 0x6e))
        return static_cast<RGE_Action_Gather *>(action)->m_targetType;
    return -1;
}

// The sides of a gate or wall by its frame (0xab7980, 24 of them): the two
// ranges of the way's angle that count it up (-1 to -1 for none), and the
// offsets of the side's two ends from the way's.
struct GateFacing {
    float angleRanges[4];
    float sideOffsets[4];
};
GateFacing g_gateFacings[24] = {
    {{3.14f, 4.71f, -1.0f, -1.0f}, {1.5f, -1.0f, 1.0f, 1.0f}},
    {{1.58f, 4.7f, -1.0f, -1.0f}, {1.5f, -1.5f, 1.5f, 1.5f}},
    {{1.58f, 4.7f, -1.0f, -1.0f}, {1.5f, -1.5f, 1.5f, 1.5f}},
    {{1.57f, 3.14f, -1.0f, -1.0f}, {1.0f, -1.5f, 1.5f, -1.0f}},
    {{0.01f, 3.13f, -1.0f, -1.0f}, {-1.5f, -1.5f, 1.5f, -1.5f}},
    {{0.01f, 3.13f, -1.0f, -1.0f}, {-1.5f, -1.5f, 1.5f, -1.5f}},
    {{0.0f, 1.57f, -1.0f, -1.0f}, {-1.0f, -1.0f, 1.0f, -1.5f}},
    {{4.72f, 6.28f, 0.0f, 1.56f}, {0.5f, -1.5f, 0.5f, 1.5f}},
    {{4.72f, 6.28f, 0.0f, 1.56f}, {0.5f, -1.5f, 0.5f, 1.5f}},
    {{4.71f, 6.28f, -1.0f, -1.0f}, {-1.0f, -1.0f, 1.0f, 1.0f}},
    {{3.15f, 6.27f, -1.0f, -1.0f}, {-1.5f, -0.5f, 1.5f, -0.5f}},
    {{3.15f, 6.27f, -1.0f, -1.0f}, {-1.5f, -0.5f, 1.5f, -0.5f}},
    {{0.0f, 1.57f, -1.0f, -1.0f}, {1.0f, -1.5f, 0.0f, 1.5f}},
    {{4.71f, 6.28f, -1.0f, -1.0f}, {0.0f, -1.0f, 1.0f, 0.0f}},
    {{3.14f, 4.71f, -1.0f, -1.0f}, {-1.5f, 0.0f, 1.5f, -1.0f}},
    {{1.57f, 3.14f, -1.0f, -1.0f}, {-1.5f, -1.5f, 1.5f, 1.5f}},
    {{0.01f, 3.13f, -1.0f, -1.0f}, {-1.5f, 0.0f, 1.5f, -1.5f}},
    {{0.01f, 3.13f, -1.0f, -1.0f}, {-1.5f, -1.5f, 1.5f, 0.0f}},
    {{1.58f, 4.7f, -1.0f, -1.0f}, {0.0f, -1.5f, 1.5f, 1.5f}},
    {{1.58f, 4.7f, -1.0f, -1.0f}, {1.5f, -1.5f, 0.0f, 1.5f}},
    {{3.15f, 6.27f, -1.0f, -1.0f}, {-1.5f, 0.0f, 1.5f, -1.0f}},
    {{3.15f, 6.27f, -1.0f, -1.0f}, {-1.5f, -1.0f, 1.5f, 0.0f}},
    {{4.72f, 6.28f, 0.0f, 1.56f}, {0.0f, -1.5f, 1.0f, 1.5f}},
    {{4.72f, 6.28f, 0.0f, 1.56f}, {1.0f, -1.5f, 0.0f, 1.5f}},
};

// Whether two segments cross. The linker folded it into its one body for
// functions that return 1 (0x43eb40, written in game/ai/taiscript.cpp):
// every side is taken to cross the way.
static int segmentsCross(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4)
{
    return 1;
}

// 0x8c6090
// Slot 38: hit points added. Buildings, ships, siege and the like
// (classes 0x14-0x16, 2, 0x35) are repaired at a cost: the amount scaled
// by their hit points over their train time, held to the hit points, and
// that share of half their master's cost paid by the owner (2 when it
// cannot be).
unsigned char TRIBE_Combat_Object::addHitPoints(float amount)
{
    TRIBE_Master_Combat_Object *master = static_cast<TRIBE_Master_Combat_Object *>(m_master);
    short objectClass = master->m_objectClass;
    if (objectClass == 0x14 || objectClass == 0x15 || objectClass == 0x16 || objectClass == 2 ||
        objectClass == 0x35) {
        int hitPoints = master->m_hitPoints;
        amount = (float)hitPoints * amount / (float)master->m_trainTime;
        if (m_hitPoints + amount > (float)hitPoints)
            amount = (float)hitPoints - m_hitPoints;
        if (!static_cast<WorldPlayer *>(m_owner)->payMasterCost(master->m_id, amount / (float)(hitPoints * 2), 1))
            return 2;
    }
    return RGE_Combat_Object::addHitPoints(amount);
}

// 0x8c6160
// Slot 37: healing an object (its number; action 0x69). Without `restart`
// a unit healing it already goes on; one healing is given it (slot 13 of
// the action); else its master's task for the object (slot 204) makes a
// new healing in place of its actions. 0 when the object does not exist
// or there is no task.
int TRIBE_Combat_Object::healObject(int targetId, int restart)
{
    RGE_Static_Object *target = m_owner->m_world->getObject(targetId);
    if (target == NULL)
        return 0;
    if (restart == 0 && m_actions->hasActions() == true && m_actions->getAction()->getTarget() == target &&
        m_actions->getAction()->getActionType() == 0x69)
        return 1;
    if (m_actions->hasActions() == true && m_actions->getAction()->getActionType() == 0x69) {
        m_actions->getAction()->retarget(target, target->m_x, target->m_y, target->m_z);
        return 1;
    }
    RGE_Task *task = findTaskFor(target, target->m_x, target->m_y, target->m_z, -1);
    if (task == NULL)
        return 0;
    RGE_Action *action = new TRIBE_Action_Heal(this, task, target);
    if (action == NULL)
        return 0;
    m_actions->removeAll();
    setAction(action);
    return 1;
}

// 0x8c6310
unsigned char TRIBE_Combat_Object::repair(float amount, WorldPlayer *payer, int unk)
{
    short objectClass = m_master->m_objectClass;
    if (objectClass == 0x14 || objectClass == 0x15 || objectClass == 0x16 || objectClass == 2 || objectClass == 0x35 ||
        objectClass == 0xd || objectClass == 0x33 || objectClass == 0x36 || objectClass == 0x37) {
        int hitPoints = m_master->m_hitPoints;
        if (m_hitPoints + amount > (float)hitPoints)
            amount = (float)hitPoints - m_hitPoints;
        if (!payer->payMasterCost(m_master->m_id, amount / (float)(hitPoints * 2), 1))
            return 2;
    }
    return RGE_Static_Object::addHitPoints(amount);
}

// 0x8c63d0
// TODO(decomp): the angle's ranges and the sides' offsets are read as the
// table holds them; what the 24 frames are (a gate's or wall's facings) is
// not settled.
int TRIBE_Combat_Object::countWallCrossing(RGE_Static_Object *target, int tileX, int tileY, float fromX, float fromY,
                                   float toX, float toY, RGE_Map *map, RGE_Static_Object *previous, float *angle,
                                   int *count)
{
    if (tileY < 0 || tileY >= map->m_height || tileX < 0 || tileX >= map->m_width)
        return 0;
    RGE_Tile *row = map->m_tileRows[tileY];
    for (int i = 0; i < row[tileX].m_objectCount; i++) {
        RGE_Static_Object *object = row[tileX].m_objectArray[i];
        if (object->m_master->m_objectClass != 0x22 || object == previous)
            continue;
        previous = object;
        float wayAngle = *angle;
        if (wayAngle == -1.0f) {
            wayAngle = (float)atan2((double)(target->m_y - m_y), (double)(target->m_x - m_x));
            *angle = wayAngle;
            if (wayAngle < 0.0f) {
                wayAngle = wayAngle + 6.2831855f;
                *angle = wayAngle;
            }
        }
        unsigned int frame = object->m_frame;
        if (frame < 24) {
            if (segmentsCross(fromX, fromY, toX, toY, g_gateFacings[frame].sideOffsets[0] + fromX,
                              g_gateFacings[frame].sideOffsets[1] + fromY, g_gateFacings[frame].sideOffsets[2] + toX,
                              g_gateFacings[frame].sideOffsets[3] + toY)) {
                if ((wayAngle >= g_gateFacings[frame].angleRanges[0] && wayAngle <= g_gateFacings[frame].angleRanges[1])
                    || (wayAngle >= g_gateFacings[frame].angleRanges[2]
                        && wayAngle <= g_gateFacings[frame].angleRanges[3])) {
                    ++*count;
                    return 1;
                }
                --*count;
                return 1;
            }
        }
    }
    return 0;
}

// 0x8c65e0
// The way to the target walked in steps of half a tile along its longer
// side; each tile met (once) and, when it does not count, its two sides are
// asked of slot 223 in turn.
// The side tests `!(sizeX > sizeY)`, the executable's setbe (a
// NaN step, from no steps, gives 1 as there; the walk does not run then).
int TRIBE_Combat_Object::attacksFromAbove(RGE_Static_Object *target)
{
    if (m_z > target->m_z)
        return 1;
    float fromX = m_x;
    float toX = target->m_x;
    float fromY = m_y;
    float toY = target->m_y;
    float dx = toX - fromX;
    float dy = toY - fromY;
    if (dx == 0.0f && dy == 0.0f)
        return 0;
    float longer = fabs(dy) > fabs(dx) ? dy : dx;
    int steps = abs((int)longer) * 2;
    float stepX = dx / (float)steps;
    float stepY = dy / (float)steps;
    float sizeX = stepX;
    if (stepX < 0.0f)
        sizeX = -stepX;
    float sizeY = stepY;
    if (stepY < 0.0f)
        sizeY = -stepY;
    int lastX = -999;
    int alongX = sizeX > sizeY;
    int alongY = !(sizeX > sizeY);
    int backY = !(sizeX > sizeY) - 1;
    int backX = (sizeX > sizeY) - 1;
    RGE_Map *map = m_owner->m_world->m_map;
    int count = 0;
    float angle = -1.0f;
    if (steps > 0) {
        int lastY = -999;
        float x = fromX;
        float y = fromY;
        do {
            x += stepX;
            y += stepY;
            int tileX = (int)x;
            int tileY = (int)y;
            if (tileX != lastX || tileY != lastY) {
                lastX = tileX;
                lastY = tileY;
                if (!countWallCrossing(target, tileX, tileY, fromX, fromY, toX, toY, map, NULL, &angle, &count)
                    && !countWallCrossing(target, tileX + backX, tileY + backY, fromX, fromY, toX, toY, map, NULL, &angle,
                                  &count))
                    countWallCrossing(target, tileX + alongY, tileY + alongX, fromX, fromY, toX, toY, map, NULL, &angle,
                              &count);
            }
        } while (--steps);
    }
    int counted = count < 0 ? 0 : (count > 1 ? 1 : count);
    return counted > 0;
}

// 0x8c6920
// Hunting an object (its number): the building's pattern (slot 104) with
// the hunt (action 0x6e).
int TRIBE_Combat_Object::huntObject(int targetId, int restart)
{
    RGE_Static_Object *target = m_owner->m_world->getObject(targetId);
    if (target == NULL)
        return 0;
    if (restart == 0 && m_actions->hasActions() == true && m_actions->getAction()->getTarget() == target &&
        m_actions->getAction()->getActionType() == 0x6e)
        return 1;
    if (m_actions->hasActions() == true && m_actions->getAction()->getActionType() == 0x6e) {
        m_actions->getAction()->retarget(target, target->m_x, target->m_y, target->m_z);
        return 1;
    }
    RGE_Task *task = findTaskFor(target, target->m_x, target->m_y, target->m_z, -1);
    if (task == NULL)
        return 0;
    RGE_Action *action = new TRIBE_Action_Hunt(this, task, target);
    if (action == NULL)
        return 0;
    m_actions->removeAll();
    setAction(action);
    return 1;
}

// 0x8c6ad0
// The object's unit AI made again, by its master's class and number: the
// siege weapons first, then the siege tower, then one per class; the
// classes 5, 7, 8, 0xb, 0xe to 0x10, 0x1d to 0x22 and 0x3a get none.
void TRIBE_Combat_Object::createUnitAI()
{
    if (m_unitAI != NULL) {
        delete m_unitAI;
        m_unitAI = NULL;
    }
    RGE_Master_Static_Object *master = m_master;
    short objectClass = master->m_objectClass;
    if (objectClass == 0x36 || objectClass == 0x33 || master->m_id == 0x23 || master->m_id == 0x1a6
        || master->m_id == 0x224 || master->m_id == 0x118 || master->m_id == 0x226 || master->m_id == 0x24c
        || master->m_id == 0x24 || master->m_id == 0x117 || master->m_id == 0x21e) {
        m_unitAI = new TribeSiegeUnitAIModule(this, 10);
    } else if (master->m_id == 0x451) {
        m_unitAI = new TribeSiegeTowerUnitAIModule(this, 10);
    } else {
        switch (objectClass) {
        case 1:
            m_unitAI = new TribeArtifactUnitAIModule(this, 5);
            break;
        case 4:
            m_unitAI = new TribeCivilianUnitAIModule(this, 10);
            break;
        case 0x12:
        case 0x2b:
        case 0x35:
            m_unitAI = new TribePriestUnitAIModule(this, 10);
            break;
        case 9:
        case 0x3b:
            m_unitAI = new TribeHuntedAnimalUnitAIModule(this, 10);
            break;
        case 10:
            if (master->m_id == 0x30 || master->m_id == 0x336 || master->m_id == 0x3a8 || master->m_id == 0x473)
                m_unitAI = new TribeElephantUnitAIModule(this, 10);
            else
                m_unitAI = new TribeLionUnitAIModule(this, 10);
            break;
        case 0x15:
            m_unitAI = new TribeFishingShipUnitAIModule(this, 10);
            break;
        case 2:
        case 0x13:
            m_unitAI = new TribeTradeShipUnitAIModule(this, 10);
            break;
        case 0x14:
            m_unitAI = new TribeTransportShipUnitAIModule(this, 10);
            break;
        case 3:
        case 0x1b:
        case 0x27:
        case 0x31:
        case 0x33:
        case 0x34:
        case 0x3c:
            if (objectClass == 0x34 || static_cast<TRIBE_Master_Combat_Object *>(master)->m_secondaryProjectileUnit > -1)
                m_unitAI = new TribeTowerUnitAIModule(this, 10);
            else
                m_unitAI = new TribeBuildingUnitAIModule(this, 10);
            break;
        case 5:
        case 7:
        case 8:
        case 0xb:
        case 0xe:
        case 0xf:
        case 0x10:
        case 0x1d:
        case 0x1e:
        case 0x1f:
        case 0x20:
        case 0x21:
        case 0x22:
        case 0x3a:
            break;
        default:
            m_unitAI = new TribeSoldierUnitAIModule(this, 10);
            break;
        }
    }
}

// 0x8c6ff0
char TRIBE_Combat_Object::hasAction133()
{
    return (char)m_actions->hasActionOfType(0x85);
}

// 0x8c7010
// Slot 86: whether a master is one of 0x32, 0x4a3 and 0x2d.
char TRIBE_Combat_Object::vfunc_86(int masterId)
{
    if (masterId != 0x32 && masterId != 0x4a3 && masterId != 0x2d)
        return 0;
    return 1;
}

// 0x8c7040
// Slot 139: one more monk converting it (TRIBE_Action_Convert holds it
// still: no speed while any does). 1.
int TRIBE_Combat_Object::addConverter()
{
    m_converterCount++;
    return 1;
}

// 0x8bcd00 (its code lies among t_b_obj.cpp's: the linker's one body of
// a read of +0x1d4)
// Slot 141: the monks converting it.
int TRIBE_Combat_Object::converterCount()
{
    return m_converterCount;
}

// 0x8c7050
float TRIBE_Combat_Object::getSpeed()
{
    if (m_converterCount > 0)
        return 0.0f;
    return RGE_Combat_Object::getSpeed();
}

// 0x8c7070
// Attribute 102 is its projectiles (+0x1cc); the static object's part
// after.
void TRIBE_Combat_Object::modifyAttribute(float amount, unsigned char attribute)
{
    if (attribute == 102)
        m_projectileCount = amount;
    RGE_Combat_Object::modifyAttribute(amount, attribute);
}

// 0x8c70a0
void TRIBE_Combat_Object::modifyAttributeDelta(float amount, unsigned char attribute)
{
    if (attribute == 102)
        m_projectileCount += amount;
    RGE_Combat_Object::modifyAttributeDelta(amount, attribute);
}

// 0x8c70e0
void TRIBE_Combat_Object::modifyAttributePercent(float amount, unsigned char attribute)
{
    if (attribute == 102)
        m_projectileCount *= amount;
    RGE_Combat_Object::modifyAttributePercent(amount, attribute);
}

// 0x8c7120
void TRIBE_Combat_Object::giveShipCarriedBonus()
{
    if (m_master->m_objectClass == 13 && m_hasOwnMaster) {
        short hitPoints = m_master->m_hitPoints;
        releaseOwnMaster();
        useOwnMaster();
        if (m_hasOwnMaster) {
            float full = (float)hitPoints;
            m_hitPoints = full * m_hitPoints / (float)m_master->m_hitPoints;
            m_master->m_hitPoints = (short)full;
        }
        ObjectArray *carried = m_carried;
        if (carried != NULL) {
            for (int i = 0; i < carried->m_count; i++) {
                switch (carried->m_objects[i]->m_master->m_objectClass) {
                case 6:
                case 0x2d:
                case 0x2e:
                case 0x32:
                case 0x38: {
                    RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(m_master);
                    master->m_speed = master->m_speed + 0.05f;
                    for (int j = 0; j < master->m_attackCount; j++) {
                        if (master->m_attacks[j].type == 11) {
                            master->m_attacks[j].amount += 10;
                            master = static_cast<RGE_Master_Combat_Object *>(m_master);
                        }
                    }
                    break;
                }
                }
                carried = m_carried;
            }
        }
    }
}

// 0x8c7260
bool TRIBE_Combat_Object::hasRoomFor(RGE_Static_Object *object)
{
    int load = 1;
    if (object != NULL)
        load = object->getCarriedCount() + 1;
    return getCarriedCount() + load <= m_master->m_garrisonCapacity;
}

// 0x8c72a0
// Slot 98: for a trebuchet (classes 0x36 and 0x33) not packing or
// unpacking (actions 0x7c, 0x7d), an unpacked one packs up (0); the
// others, the combat object's move.
int TRIBE_Combat_Object::moveToObject(int target, int unk)
{
    if (m_master->m_objectClass == 0x36 || m_master->m_objectClass == 0x33) {
        RGE_Action *current = m_actions->getAction();
        if (current != NULL && (current->m_actionType == 0x7d || current->m_actionType == 0x7c))
            return 0;
        if (m_master->m_objectClass == 0x36) {
            RGE_Action *action = new TRIBE_Action_Pack(this, -1);
            if (action != NULL)
                setAction(action);
            return 0;
        }
    }
    return RGE_Combat_Object::moveToObject(target, unk);
}

// 0x8c7390
// A trebuchet (class 54) told to move packs up first (a new action 0x7c,
// the move not given); packed (class 51) it moves as any combat object.
// Nothing while it packs or unpacks (actions 0x7c and 0x7d). 0 but for the
// combat object's result.
int TRIBE_Combat_Object::moveToPlace(float x, float y, float z, float range, int restart, int walk)
{
    if (m_master->m_objectClass == 0x36 || m_master->m_objectClass == 0x33) {
        RGE_Action *action = m_actions->getAction();
        if (action != NULL && (action->m_actionType == 0x7d || action->m_actionType == 0x7c))
            return 0;
        if (m_master->m_objectClass == 0x36) {
            RGE_Action *pack = new TRIBE_Action_Pack(this, -1);
            if (pack != NULL)
                setAction(pack);
            return 0;
        }
    }
    return RGE_Combat_Object::moveToPlace(x, y, z, range, restart, walk);
}

// 0x8c74b0
// Slot 43: told to move: the town bell's level cleared and its unit AI's
// orders waiting dropped, then the action object's move.
char TRIBE_Combat_Object::moveTo(RGE_Static_Object *target, float x, float y, float z)
{
    m_townBellLevel = 0;
    if (getUnitAI() != NULL)
        getUnitAI()->clearOrderQueue();
    return RGE_Action_Object::moveTo(target, x, y, z);
}

// 0x8c7510
// A new sprite takes the special graphic away when it is shown, and keeps
// the frame the object was on.
void TRIBE_Combat_Object::new_sprite(RGE_Sprite *sprite)
{
    if (m_sprite == sprite)
        return;
    if (m_specialGraphicShown) {
        TRIBE_Master_Combat_Object *master = (TRIBE_Master_Combat_Object *)m_master;
        m_spriteList->removeSprite(m_owner->m_world->m_sprites[master->m_specialGraphic].pointer);
        m_specialGraphicShown = 0;
    }
    unsigned char frame = m_frame;
    RGE_Combat_Object::new_sprite(sprite);
    m_frame = frame;
}

// 0x8c7570
// Once its owner is no longer allied with a player (any relation but 0),
// what the two share is let go: when its carrier is that player's, it gets
// out (a building lets it out; a ship (class 13) puts it on a place by
// itself, the unit's AI going back to its state), and a ship lets out each
// unit of that player it carries, by it or (with no room) where it is.
void TRIBE_Combat_Object::onRelationChanged(int player, unsigned char relation)
{
    RGE_Combat_Object::onRelationChanged(player, relation);
    if (relation == 0)
        return;
    RGE_Static_Object *carrier = m_carrier;
    if (carrier != NULL && carrier->m_owner->m_index == player) {
        RGE_Master_Static_Object *carrierMaster = carrier->m_master;
        if (carrierMaster->m_masterType == 80) {
            static_cast<TRIBE_Building_Object *>(carrier)->ejectObject(this, -1.0f, -1.0f);
        } else if (carrierMaster->m_objectClass == 13) {
            float x;
            float y;
            if (carrier->findPlaceNear(-1, &x, &y, m_master, this, carrier->m_x, carrier->m_y,
                                       carrierMaster->m_radiusX, carrierMaster->m_radiusY)) {
                setLocation(carrier->m_x, carrier->m_y, carrier->m_z);
                leaveCarrier();
                new_location(x, y, carrier->m_z);
                if (getUnitAI() != NULL) {
                    getUnitAI()->setState(getUnitAI()->m_state);
                    getUnitAI()->clearTarget();
                }
            }
        }
        if (m_carrier != NULL) {
            leaveCarrier();
            flagForDeletion();
        }
    }
    if (m_master->m_objectClass == 13) {
        int i = m_carried != NULL ? m_carried->m_count : 0;
        while (--i >= 0) {
            RGE_Static_Object *object = m_carried->m_objects[i];
            if (object->m_owner->m_index == player) {
                float x;
                float y;
                if (findPlaceNear(-1, &x, &y, object->m_master, object, m_x, m_y, m_master->m_radiusX,
                                  m_master->m_radiusY)) {
                    object->setLocation(m_x, m_y, m_z);
                    object->leaveCarrier();
                    object->new_location(x, y, m_z);
                    if (object->getUnitAI() != NULL) {
                        object->getUnitAI()->setState(object->getUnitAI()->m_state);
                        object->getUnitAI()->clearTarget();
                    }
                } else {
                    object->leaveCarrier();
                    object->flagForDeletion();
                }
            }
        }
    }
}

// 0x8c7860
int TRIBE_Combat_Object::getCounterIndex(int attribute)
{
    switch (attribute) {
    case 2:
        return 0;
    case 1:
        return 1;
    case 0x38:
        return 2;
    case 3:
        return 3;
    case 0:
        return 4;
    default:
        return -1;
    }
}

// 0x8c7900
char TRIBE_Combat_Object::charge(RGE_Static_Object *target)
{
    if (static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_specialAbility == 3 && target != NULL) {
        TRIBE_Action_Charge *action = new TRIBE_Action_Charge(this, target);
        m_actions->removeAll();
        m_actions->addAction(action);
    }
    return 0;
}

// 0x8c79b0
char TRIBE_Combat_Object::vfunc_87(int kind)
{
    short objectClass = m_master->m_objectClass;
    if ((objectClass == 9 || objectClass == 10 || objectClass == 0x3a) && kind != 4 && m_master->m_masterType != 60)
        return 0;
    return 1;
}

// 0x8c79f0
// Behaviour: X87 as addProjectileShare (one rounding, as the
// executable's fdivs, fsubrs, fstps).
void TRIBE_Combat_Object::removeProjectileShare(float *projectiles, float carrierRate)
{
    short objectClass = m_master->m_objectClass;
    if ((objectClass == 0 || objectClass == 0x2c || objectClass == 4 || objectClass == 0x24 || objectClass == 0x17
         || objectClass == 6)
        && !(0.0f >= carrierRate))
        *projectiles = *projectiles - X87(getAttackRate()) / carrierRate;
}

// 0x8c7a40
void TRIBE_Combat_Object::removeCarriedObject(RGE_Static_Object *object)
{
    if (object->m_master->m_masterType == 70)
        static_cast<TRIBE_Combat_Object *>(object)->removeProjectileShare(&m_projectileCount, getAttackRate());
    RGE_Sprite *garrison = static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_garrisonGraphic;
    if (garrison != NULL && m_carried != NULL && m_carried->m_count == 1)
        m_spriteList->removeSprite(garrison);
    RGE_Static_Object::removeCarriedObject(object);
    if (m_carried == NULL || m_carried->m_count == 0)
        m_projectileCount = static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_totalProjectiles;
}

// 0x8c7ad0
void TRIBE_Combat_Object::removeCarriedBonus()
{
    ObjectArray *carried = m_carried;
    if (carried != NULL && static_cast<RGE_Master_Combat_Object *>(m_master)->m_reloadTime > 0.0f) {
        float rate = getAttackRate();
        if (rate > 0.0f) {
            for (int i = 0; i < carried->m_count; i++) {
                if (carried->m_objects[i]->m_master->m_masterType == 70) {
                    static_cast<TRIBE_Combat_Object *>(carried->m_objects[i])->removeProjectileShare(&m_projectileCount, rate);
                    carried = m_carried;
                }
            }
        }
    }
}

// 0x8c7b50
// Repairing an object (its number): the building's pattern (slot 104)
// with the repair (action 0x6a), the unit first made the master of its
// task swap group's first or second repairer (its owner's masters 0x9c
// and 0xde), and its task asked for repairing.
int TRIBE_Combat_Object::repairObject(int targetId, int restart)
{
    RGE_Static_Object *target = m_owner->m_world->getObject(targetId);
    if (target == NULL)
        return 0;
    if (restart == 0 && m_actions->hasActions() == true && m_actions->getAction()->getTarget() == target &&
        m_actions->getAction()->getActionType() == 0x6a)
        return 1;
    if (m_actions->hasActions() == true && m_actions->getAction()->getActionType() == 0x6a) {
        m_actions->getAction()->retarget(target, target->m_x, target->m_y, target->m_z);
        return 1;
    }
    RGE_Master_Static_Object *swap;
    if (static_cast<RGE_Master_Action_Object *>(m_master)->m_taskSwapGroup == 1) {
        swap = m_owner->m_masterObjects[0x9c];
        if (swap != NULL)
            changeMaster(swap);
    } else if (static_cast<RGE_Master_Action_Object *>(m_master)->m_taskSwapGroup == 2) {
        swap = m_owner->m_masterObjects[0xde];
        if (swap != NULL)
            changeMaster(swap);
    }
    RGE_Task *task = findTaskFor(target, target->m_x, target->m_y, target->m_z, 0x6a);
    if (task == NULL)
        return 0;
    RGE_Action *action = new TRIBE_Action_Repair(this, task, target);
    if (action == NULL)
        return 0;
    m_actions->removeAll();
    setAction(action);
    return 1;
}

// 0x8c7d40
// An artifact (class 1, but master 0x33a) about to die put down instead:
// on the first tile, in rings out from its own (or its carrier's), neither
// water nor shore where its master may stand (the ring's right column is
// not asked to be explored: kept as the executable has it), or where it is
// when the map has none; then taken out of its carrier and given to Gaia.
// 0.936: the calls, tests and stores match the executable's; its frame
// slots and registers for the ring's sides differ (layout only).
void TRIBE_Combat_Object::dropOnLand()
{
    float fromX;
    float fromY;
    if (m_carrier != NULL) {
        fromX = m_carrier->m_x;
        fromY = m_carrier->m_y;
    } else {
        fromX = m_x;
        fromY = m_y;
    }
    int left = (int)fromX;
    int top = (int)fromY;
    RGE_Map *map = m_owner->m_world->m_map;
    int maxX = map->m_width - 1;
    int maxY = map->m_height - 1;
    int right = left;
    int bottom = top;
    float x;
    float y;
    for (;;) {
        for (int i = left; i <= right; i++) {
            Terrain *terrain = getTerrainAt(i, top);
            if (!terrain->isWater() && !terrain->isShore()) {
                x = (float)i + 0.5f;
                y = (float)top + 0.5f;
                if (m_master->checkPlacement(m_owner, x, y, NULL, 1, 1, 1, 0, 1, 1, NULL, 0) == 0)
                    goto found;
            }
            terrain = getTerrainAt(i, bottom);
            if (!terrain->isWater() && !terrain->isShore()) {
                x = (float)i + 0.5f;
                y = (float)bottom + 0.5f;
                if (m_master->checkPlacement(m_owner, x, y, NULL, 1, 1, 1, 0, 1, 1, NULL, 0) == 0)
                    goto found;
            }
        }
        for (int j = top + 1; j <= bottom - 1; j++) {
            Terrain *terrain = getTerrainAt(left, j);
            if (!terrain->isWater() && !terrain->isShore()) {
                x = (float)left + 0.5f;
                y = (float)j + 0.5f;
                if (m_master->checkPlacement(m_owner, x, y, NULL, 1, 1, 1, 0, 1, 1, NULL, 0) == 0)
                    goto found;
            }
            terrain = getTerrainAt(right, j);
            if (!terrain->isWater() && !terrain->isShore()) {
                x = (float)right + 0.5f;
                y = (float)j + 0.5f;
                if (m_master->checkPlacement(m_owner, x, y, NULL, 0, 1, 1, 0, 1, 1, NULL, 0) == 0)
                    goto found;
            }
        }
        if (left == 0 && right == maxX && top == 0 && bottom == maxY)
            break;
        left = left > 0 ? left - 1 : left;
        top = top > 0 ? top - 1 : top;
        right = right < maxX ? right + 1 : right;
        bottom = bottom < maxY ? bottom + 1 : bottom;
    }
    if (m_carrier != NULL) {
        x = m_carrier->m_x;
        y = m_carrier->m_y;
    } else {
        x = m_x;
        y = m_y;
    }
found:
    if (m_carrier != NULL)
        leaveCarrier();
    new_location(x, y, m_z);
    changeOwner(m_owner->m_world->m_players[0].get());
}

// 0x8c80c0
// Same 0.989: the executable calls the success's constructor kept out of line
// (0x4327c0) where this build inlines it; the writes, their order and
// sizes match.
// The combat object's, then its own members: its volley, whether its
// master is its own copy and that copy, its six counters, the attribute
// it shows, +0x1a8, its converters, +0x1ac, whether it has a unit AI and
// the unit AI's save, the town bell's level and target, its heal time and
// the actions' two counts.
Result TRIBE_Combat_Object::save(Stream *stream)
{
    RESULT_CHECK(RGE_Combat_Object::save(stream));
    RESULT_CHECK(stream->Write(&m_volleyShot, 1));
    RESULT_CHECK(stream->Write(&m_specialGraphicShown, 1));
    RESULT_CHECK(stream->Write(&m_hasOwnMaster, 1));
    if (m_hasOwnMaster != 0)
        RESULT_CHECK(m_master->save(stream));
    for (int i = 0; i < 6; i++)
        RESULT_CHECK(stream->Write(&m_counters[i], 2));
    RESULT_CHECK(stream->Write(&m_decayTimer, 2));
    RESULT_CHECK(stream->Write(&m_raiderBuildCountdown, 4));
    RESULT_CHECK(stream->Write(&m_converterCount, 4));
    RESULT_CHECK(stream->Write(&m_insideGarrisonCount, 1));
    if (m_unitAI != NULL) {
        int hasUnitAI = 1;
        RESULT_CHECK(stream->Write(&hasUnitAI, 4));
        RESULT_CHECK(m_unitAI->save(stream));
    } else {
        int hasUnitAI = 0;
        RESULT_CHECK(stream->Write(&hasUnitAI, 4));
    }
    RESULT_CHECK(stream->Write(&m_townBellLevel, 1));
    RESULT_CHECK(stream->Write(&m_townBellTargetId, 4));
    RESULT_CHECK(stream->Write(&m_townBellTargetX, 4));
    RESULT_CHECK(stream->Write(&m_townBellTargetY, 4));
    RESULT_CHECK(stream->Write(&m_townBellTargetId2, 4));
    RESULT_CHECK(stream->Write(&m_townBellTargetType, 4));
    RESULT_CHECK(stream->Write(&m_townBellAction, 4));
    RESULT_CHECK(stream->Write(&m_healTime, 4));
    RESULT_CHECK(stream->Write(&m_builderCount, 1));
    RESULT_CHECK(stream->Write(&m_healerCount, 1));
    return Result("", 0);
}

// 0x8c8800
unsigned char TRIBE_Combat_Object::rememberBackToWork(unsigned char level)
{
    if (m_townBellLevel != 0) {
        if (level > m_townBellLevel)
            m_townBellLevel = level;
        return 0;
    }
    m_townBellLevel = level;
    RGE_Static_Object *target = getActionTarget();
    if (target == NULL && getUnitAI() != NULL)
        target = m_owner->m_world->getObject(getUnitAI()->getOwnQueuedTarget());
    if (target == NULL) {
        m_townBellTargetId = -1;
        m_townBellTargetX = m_x;
        m_townBellTargetY = m_y;
    } else {
        m_townBellTargetId = target->m_id;
        m_townBellTargetX = target->m_x;
        m_townBellTargetY = target->m_y;
    }
    RGE_Static_Object *target2 = getActionTarget2();
    m_townBellTargetId2 = target2 == NULL ? -1 : target2->m_id;
    m_townBellTargetType = getActionTargetType();
    m_townBellAction = getUnitAI()->getCurrentAction();
    return 1;
}

// 0x8c88f0
// The orders of its own actions for its unit AI (0x277 and 0x2db for the
// types 0x7a, 0x84, 0x87 and 0x88; 0x278 and 0x2dc for herding, 0x95), as
// the action object's slot 205 does for the others; the target is given to
// the unit AI twice.
// TODO(decomp): with no target the place is passed as (x, z, y), as the
// executable builds it (the same in RGE_Action_Object's slot 205).
// Calls, arguments and stores match in order; the rest is which of the
// action and the order stays in a register (two attempts).
void TRIBE_Combat_Object::notifyUnitAIOfAction(int actionType, RGE_Static_Object *target, float x, float y, float z)
{
    if (m_unitAI == NULL)
        return;
    int order;
    int action;
    switch (actionType) {
    case 0x95:
        action = 0x278;
        order = 0x2dc;
        break;
    case 0x7a:
    case 0x84:
    case 0x87:
    case 0x88:
        action = 0x277;
        order = 0x2db;
        break;
    default:
        RGE_Action_Object::notifyUnitAIOfAction(actionType, target, x, y, z);
        return;
    }
    m_unitAI->setOrder(order, 1);
    m_unitAI->setCurrentAction(action);
    int targetId;
    int targetClass;
    if (target != NULL) {
        targetId = target->m_id;
        targetClass = target->m_master->m_objectClass;
    } else {
        targetId = -1;
        targetClass = -1;
    }
    m_unitAI->setCurrentTarget(targetId, targetClass, x, y, z);
    if (target != NULL) {
        m_unitAI->setCurrentTarget(target->m_id, target->m_master->m_objectClass, x, y, z);
        m_unitAI->addOrderHistory(order, action, getPositionVector(), target->m_id, target->getPositionVector());
    } else {
        m_unitAI->setCurrentTarget(-1, -1, x, y, z);
        m_unitAI->addOrderHistory(order, action, getPositionVector(), -1, Vector3(x, z, y));
    }
    m_unitAI->clearNotifiesAfterOrder();
}

// 0x8c8af0
// The state changes (then the combat object's, but for an artifact put
// down instead). Dying (from below 3 to 3 or more): an empty trade cart
// (master 0x80) holding something turns into its owner's master 0xcc
// first; the garrison graphic and the damage sprites taken off, the hit
// points 0; a dying master 0x11e of class 0x2b leaves a Gaia object 0x11d
// where it stood, put down as an artifact (and, in game mode 10, the
// notification 0x99); a ship (class 13) not carried puts the units it
// carries down round it (a quarter tile off at the four corners first,
// then next to it), each told its state again. Going from alive (2) to
// dead (3): the resource costs it paid taken off its owner's
// attributes 0x62 and 0xa4 (0xa5 for a building, not for masters 0x52 and 0x114, and
// only for a building that is not an annex), each kept from going below
// zero. The ship's loop keeps its locals in other frame slots than the
// executable's (layout only).
void TRIBE_Combat_Object::set_object_state(int newState)
{
    unsigned char state = (unsigned char)newState;
    if (m_master->m_id == 0x80 && m_heldAmount > 0.0f && state >= 3 && m_state <= 2)
        changeMaster(m_owner->m_masterObjects[0xcc]);
    if (m_owner->m_world->m_gameState == 0 && state >= 3 && m_state <= 2 && m_master->m_objectClass == 1
        && m_master->m_id != 0x33a) {
        dropOnLand();
        return;
    }
    if (state >= 3) {
        if (m_state <= 2) {
            RGE_Sprite *garrison = static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_garrisonGraphic;
            if (garrison != NULL && m_carried != NULL && m_carried->m_count > 0)
                m_spriteList->removeSprite(garrison);
            if (m_spriteList != NULL) {
                for (int i = 0; i < m_master->m_damageSpriteCount; i++)
                    m_spriteList->removeSprite(m_master->m_damageSprites[i].sprite);
            }
            m_hitPoints = 0.0f;
            if (m_master->m_objectClass == 0x2b && m_master->m_id == 0x11e) {
                TRIBE_Combat_Object *left = static_cast<TRIBE_Combat_Object *>(
                    m_owner->m_world->m_players[0]->createObject(0x11d, m_x, m_y, m_z, 0));
                left->dropOnLand();
                if (g_game->getGameOptions().pointer->mGameMode == 10)
                    g_baseGame->notify(0x99, m_owner->m_index, left->m_id, 0, 0);
            }
            if (m_master->m_objectClass == 0xd && m_carried != NULL && m_carrier == NULL) {
                for (int i = 0; m_carried->m_count > 0; i++) {
                    RGE_Static_Object *object = m_carried->m_objects[0];
                    float x = 0.0f;
                    float y = 0.0f;
                    switch (i) {
                    case 0:
                        x = m_x - 0.25f;
                        y = m_y - 0.25f;
                        break;
                    case 1:
                        x = m_x + 0.25f;
                        y = m_y - 0.25f;
                        break;
                    case 2:
                        x = m_x - 0.25f;
                        y = m_y + 0.25f;
                        break;
                    case 3:
                        x = m_x + 0.25f;
                        y = m_y + 0.25f;
                        break;
                    default:
                        if (!findPlaceNear(-1, &x, &y, object->m_master, object, m_x, m_y, m_master->m_radiusX,
                                           m_master->m_radiusY))
                            goto unloaded;
                        break;
                    }
                    if (x == -1.0f)
                        break;
                    object->setLocation(m_x, m_y, m_z);
                    object->leaveCarrier();
                    object->new_location(x, y, m_z);
                    if (object->getUnitAI() != NULL) {
                        object->getUnitAI()->setState(object->getUnitAI()->m_state);
                        object->getUnitAI()->clearTarget();
                    }
                }
            }
        }
    unloaded:
        if (state == 3 && m_state == 2) {
            TRIBE_Master_Combat_Object *master = static_cast<TRIBE_Master_Combat_Object *>(m_master);
            float total = 0.0f;
            if (master->m_resourceCosts[0].type >= 0 && (char)master->m_resourceCosts[0].paid == 1)
                total = (float)master->m_resourceCosts[0].amount + 0.0f;
            if (master->m_resourceCosts[1].type >= 0 && (char)master->m_resourceCosts[1].paid == 1)
                total = total + (float)master->m_resourceCosts[1].amount;
            if (master->m_resourceCosts[2].type >= 0 && (char)master->m_resourceCosts[2].paid == 1)
                total = total + (float)master->m_resourceCosts[2].amount;
            if (master->m_masterType == 80) {
                if (static_cast<TRIBE_Building_Object *>(this)->m_headBuilding == NULL) {
                    m_owner->setAttribute(0x62, -total, 0);
                    if (m_owner->m_attributes[0x62] < 0.0f)
                        m_owner->setAttributeValue(0x62, 0.0f);
                    if (m_master->m_id != 0x52 && m_master->m_id != 0x114) {
                        m_owner->setAttribute(0xa5, -total, 0);
                        if (m_owner->m_attributes[0xa5] < 0.0f)
                            m_owner->setAttributeValue(0xa5, 0.0f);
                    }
                }
            } else {
                m_owner->setAttribute(0x62, -total, 0);
                if (m_owner->m_attributes[0x62] < 0.0f)
                    m_owner->setAttributeValue(0x62, 0.0f);
                m_owner->setAttribute(0xa4, -total, 0);
                if (m_owner->m_attributes[0xa4] < 0.0f)
                    m_owner->setAttributeValue(0xa4, 0.0f);
            }
        }
    }
    RGE_Combat_Object::set_object_state(state);
}

// 0x8ca050
RGE_Static_Object *TRIBE_Combat_Object::makeDeadObject()
{
    return RGE_Combat_Object::makeDeadObject();
}

// 0x8c9100
Result TRIBE_Combat_Object::load(Stream *stream, BaseWorld *world)
{
    m_unitAI = NULL;
    m_removedByOwner = 0;
    RESULT_CHECK(RGE_Combat_Object::load(stream, world));
    m_type = 70;
    m_projectileCount = static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_totalProjectiles;
    if (g_readVersion >= 9.07f) {
        RESULT_CHECK(stream->Read(&m_volleyShot, 1));
    } else {
        m_volleyShot = 0;
    }
    if (g_readVersion >= 9.25f) {
        RESULT_CHECK(stream->Read(&m_specialGraphicShown, 1));
    } else {
        m_specialGraphicShown = 0;
    }
    RESULT_CHECK(stream->Read(&m_hasOwnMaster, 1));
    if (m_hasOwnMaster) {
        char kind;
        RESULT_CHECK(stream->Read(&kind, 1));
        if (kind == 'F') {
            Result result;
            m_master = new TRIBE_Master_Combat_Object(&result, stream, &m_owner->m_world->m_sprites,
                                                      &m_owner->m_world->m_sounds, 1);
            RESULT_CHECK(result);
        } else if (kind == 'P') {
            Result result;
            m_master = new TRIBE_Master_Building_Object(&result, stream, &m_owner->m_world->m_sprites,
                                                        &m_owner->m_world->m_sounds, 1);
            RESULT_CHECK(result);
        }
    }
    if (g_readVersion >= 9.26f) {
        for (int i = 0; i < 6; i++)
            RESULT_CHECK(stream->Read(&m_counters[i], 2));
    } else {
        if (g_readVersion >= 9.06f) {
            for (int i = 0; i < 5; i++)
                RESULT_CHECK(stream->Read(&m_counters[i], 2));
            m_counters[5] = 0;
        } else {
            unk_0x198[0] = 0;
            unk_0x198[1] = 0;
            unk_0x198[2] = 0;
        }
    }
    if (g_readVersion >= 9.16f) {
        RESULT_CHECK(stream->Read(&m_decayTimer, 2));
    } else {
        m_decayTimer = (short)(m_owner->m_attributes[65] * 1000.0f);
    }
    if (g_readVersion >= 9.61f) {
        RESULT_CHECK(stream->Read(&m_raiderBuildCountdown, 4));
    } else {
        m_raiderBuildCountdown = 0;
    }
    if (g_readVersion >= 9.65f) {
        RESULT_CHECK(stream->Read(&m_converterCount, 4));
    } else {
        m_converterCount = 0;
    }
    if (g_readVersion >= 11.56f) {
        RESULT_CHECK(stream->Read(&m_insideGarrisonCount, 1));
    } else {
        m_insideGarrisonCount = 0;
    }
    int hasUnitAI;
    RESULT_CHECK(stream->Read(&hasUnitAI, 4));
    if (hasUnitAI == 1) {
        createUnitAI();
        if (m_unitAI != NULL)
            RESULT_CHECK(m_unitAI->load(stream));
    }
    if (g_readVersion >= 10.3f) {
        RESULT_CHECK(stream->Read(&m_townBellLevel, 1));
        RESULT_CHECK(stream->Read(&m_townBellTargetId, 4));
        RESULT_CHECK(stream->Read(&m_townBellTargetX, 4));
        RESULT_CHECK(stream->Read(&m_townBellTargetY, 4));
    } else {
        m_townBellLevel = 0;
        m_townBellTargetId = -1;
        m_townBellTargetX = -1.0f;
        m_townBellTargetY = -1.0f;
    }
    if (g_readVersion >= 11.71f) {
        RESULT_CHECK(stream->Read(&m_townBellTargetId2, 4));
        RESULT_CHECK(stream->Read(&m_townBellTargetType, 4));
    } else {
        m_townBellTargetId2 = -1;
        m_townBellTargetType = -1;
    }
    if (g_readVersion >= 11.74f) {
        RESULT_CHECK(stream->Read(&m_townBellAction, 4));
    } else {
        m_townBellAction = -1;
    }
    if (g_readVersion >= 10.42f) {
        RESULT_CHECK(stream->Read(&m_healTime, 4));
    } else {
        m_healTime = 0;
    }
    if (g_readVersion >= 10.46f) {
        RESULT_CHECK(stream->Read(&m_builderCount, 1));
    } else {
        m_builderCount = 0;
    }
    if (g_readVersion >= 11.69f) {
        RESULT_CHECK(stream->Read(&m_healerCount, 1));
    } else {
        m_healerCount = 0;
    }
    return Result("", 0);
}

// 0x8c9c20
// A unit of Gaia that is not one of the classes below, and the masters 0x356
// (and 0x32e of Gaia), get +0x194 set. A building's costs paid at its making
// are added to its owner's attributes 0x62 and 0xa4.
int TRIBE_Combat_Object::init(TRIBE_Master_Combat_Object *master, WorldPlayerBase *owner, float x, float y,
                              float z)
{
    m_unitAI = NULL;
    m_converterCount = 0;
    m_insideGarrisonCount = 0;
    m_removedByOwner = 0;
    m_healTime = 0;
    RGE_Combat_Object::init(master, owner, x, y, z);
    WorldPlayerBase *player = m_owner;
    short objectClass = m_master->m_objectClass;
    if ((player->m_index == 0 && objectClass != 0x28 && objectClass != 0x2a && objectClass != 0x3a &&
         objectClass != 0xe && objectClass != 0xb && objectClass != 1 && objectClass != 0x3c &&
         objectClass != 0x26 && objectClass != 0x29 && objectClass != 9 && objectClass != 0xa &&
         m_master->m_id != 0x33a) ||
        m_master->m_id == 0x356)
        m_takenWhenSeen = 1;
    if (player->m_index == 0 && m_master->m_id == 0x32e)
        m_takenWhenSeen = 1;
    m_type = 0x46;
    m_raiderBuildCountdown = 0;
    createUnitAI();
    m_hasOwnMaster = 0;
    m_projectileCount = static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_totalProjectiles;
    unk_0x1d0 = 0;
    countObject(this, 1.0f);
    if (m_master->m_objectClass == 0x12 || m_master->m_objectClass == 0x35) {
        m_heldAmount = 100.0f;
        m_heldAttribute = 0x22;
    }
    unk_0x198[0] = 0;
    unk_0x198[1] = 0;
    unk_0x198[2] = 0;
    m_townBellLevel = 0;
    m_townBellTargetId = -1;
    m_townBellTargetType = -1;
    m_townBellAction = -1;
    m_townBellTargetId2 = -1;
    m_townBellTargetX = -1.0f;
    m_townBellTargetY = -1.0f;
    m_decayTimer = (short)(int)(m_owner->m_attributes[65] * 1000.0f);
    TRIBE_Master_Combat_Object *tribeMaster = static_cast<TRIBE_Master_Combat_Object *>(m_master);
    if (tribeMaster->m_masterType != 80) {
        int total = 0;
        if (tribeMaster->m_resourceCosts[0].type >= 0 && (char)tribeMaster->m_resourceCosts[0].paid == 1)
            total = tribeMaster->m_resourceCosts[0].amount;
        if (tribeMaster->m_resourceCosts[1].type >= 0 && (char)tribeMaster->m_resourceCosts[1].paid == 1)
            total += tribeMaster->m_resourceCosts[1].amount;
        if (tribeMaster->m_resourceCosts[2].type >= 0 && (char)tribeMaster->m_resourceCosts[2].paid == 1)
            total += tribeMaster->m_resourceCosts[2].amount;
        m_owner->setAttribute(0x62, (float)total, 0);
        m_owner->setAttribute(0xa4, (float)total, 0);
    }
    return 1;
}

// 0x8c9ea0
// Herding an object (its number): 1 when it already herds it (unless asked
// to start again) or when the herding under way (action 0x95) takes it as
// its new target (slot 13); else every action let go for a new herding of
// it, made for its master's task for the object (slot 204); 0 for no
// object, no task or no action.
int TRIBE_Combat_Object::shepherd(int targetId, int restart)
{
    RGE_Static_Object *target = m_owner->m_world->getObject(targetId);
    if (target == NULL)
        return 0;
    if (restart == 0 && m_actions->hasActions() == true && m_actions->getAction()->getTarget() == target &&
        m_actions->getAction()->getActionType() == 0x95)
        return 1;
    if (m_actions->hasActions() == true && m_actions->getAction()->getActionType() == 0x95) {
        m_actions->getAction()->retarget(target, target->m_x, target->m_y, target->m_z);
        return 1;
    }
    RGE_Task *task = findTaskFor(target, target->m_x, target->m_y, target->m_z, -1);
    if (task == NULL)
        return 0;
    RGE_Action *action = new TRIBE_Action_Shepherd(this, task, target);
    if (action == NULL)
        return 0;
    m_actions->removeAll();
    setAction(action);
    return 1;
}

// 0x8ca060
// The town bell stops for the unit: when it had rung (+0x1ad), the unit is
// sent back to what it was doing (rememberBackToWork): to its target when
// it still exists; else to its action's second target, its unit AI given
// its action again and the notification 0x202 (0x261, the target class
// and the second target's number) when both were known; else to the place
// when there was one. The work is ordered through slot 198 (no height,
// flag 1, any kind).
void TRIBE_Combat_Object::backToWork()
{
    if (m_townBellLevel == 0)
        return;
    m_townBellLevel = 0;
    RGE_Static_Object *target;
    if (m_townBellTargetId >= 0 && (target = m_owner->m_world->getObject(m_townBellTargetId)) != NULL) {
        startTaskFor(target, m_townBellTargetX, m_townBellTargetY, 0.0f, 1, -1);
        return;
    }
    if (m_townBellTargetId2 >= 0 && (target = m_owner->m_world->getObject(m_townBellTargetId2)) != NULL) {
        if (m_townBellTargetType > -1 && m_townBellAction > -1) {
            startTaskFor(target, m_townBellTargetX, m_townBellTargetY, 0.0f, 1, -1);
            getUnitAI()->setCurrentAction(m_townBellAction);
            notify(m_id, m_id, 0x202, 0x261, m_townBellTargetType, target->m_id);
            return;
        }
        startTaskFor(target, m_townBellTargetX, m_townBellTargetY, 0.0f, 1, -1);
        return;
    }
    if (m_townBellTargetX > -1.0f && m_townBellTargetY > -1.0f)
        startTaskFor(NULL, m_townBellTargetX, m_townBellTargetY, 0.0f, 1, -1);
}

// 0x8ca1f0
// Trading with an object (its number): the building's pattern (slot 104)
// with the trade (action 0x6f).
int TRIBE_Combat_Object::tradeWithObject(int targetId, int restart)
{
    RGE_Static_Object *target = m_owner->m_world->getObject(targetId);
    if (target == NULL)
        return 0;
    if (restart == 0 && m_actions->hasActions() == true && m_actions->getAction()->getTarget() == target &&
        m_actions->getAction()->getActionType() == 0x6f)
        return 1;
    if (m_actions->hasActions() == true && m_actions->getAction()->getActionType() == 0x6f) {
        m_actions->getAction()->retarget(target, target->m_x, target->m_y, target->m_z);
        return 1;
    }
    RGE_Task *task = findTaskFor(target, target->m_x, target->m_y, target->m_z, -1);
    if (task == NULL)
        return 0;
    RGE_Action *action = new TRIBE_Action_Trade(this, task, target);
    if (action == NULL)
        return 0;
    m_actions->removeAll();
    setAction(action);
    return 1;
}

// 0x8ca3a0
// A change of master: its own copy of its master given up first.
void TRIBE_Combat_Object::changeMaster(RGE_Master_Static_Object *master)
{
    releaseOwnMaster();
    RGE_Combat_Object::changeMaster(master);
}

// 0x8ca3c0
// Its actions dropped, a transformation into the master put first.
void TRIBE_Combat_Object::transformInto(int master)
{
    m_actions->removeAll();
    TRIBE_Action_Unit_Transform *action = new TRIBE_Action_Unit_Transform(this, master);
    if (action != NULL)
        m_actions->addAction(action);
}

// 0x8ca460
// A ship told to unload: each object it carries, the first each time, put
// in a place next to it (within twice its radii) and out of it there; the
// unit AI back in its state before, its target forgotten. With no place
// found the game is told (notice 0x85: the object's player and number) and
// the rest stay in.
void TRIBE_Combat_Object::unloadAllCarried()
{
    if (m_carried != NULL) {
        while (m_carried->m_count > 0) {
            RGE_Static_Object *object = m_carried->m_objects[0];
            float x;
            float y;
            if (!findPlaceNear(-1, &x, &y, object->m_master, object, m_x, m_y, m_master->m_radiusX * 2.0f,
                               m_master->m_radiusY * 2.0f)) {
                g_game->notify(0x85, object->m_owner->m_index, object->m_id, 2, 0);
                return;
            }
            object->setLocation(m_x, m_y, m_z);
            object->leaveCarrier();
            object->new_location(x, y, m_z);
            if (object->getUnitAI() != NULL) {
                object->getUnitAI()->setState(object->getUnitAI()->m_state);
                object->getUnitAI()->clearTarget();
            }
        }
    }
}

// 0x8ca5f0
// Slot 140: one monk fewer converting it; 0 when none did.
int TRIBE_Combat_Object::removeConverter()
{
    if (m_converterCount < 1)
        return 0;
    m_converterCount--;
    return 1;
}

// 0x8ca610
// Before the combat object's update: a monk's faith (class 18; class 53 by
// attribute 83) grows to 100 while it lives; a class 40 object holding
// something loses one of it every attribute 65 seconds (its six counters
// with it); the master's special graphic (special ability 2) is shown while
// its unit AI is idle with no action, and taken away otherwise; a
// demolition unit (masters 0x1b8, 0x20f, 0x210, 0x2c2, 0x450) left with
// less than one hit point but alive blows up where it is (slot 209). After
// it: a hero heals a hit point every 2 seconds, a berserk (0x2b4, 0x2b6) one
// every attribute 96 seconds; then its tasks' effects.
unsigned char TRIBE_Combat_Object::update()
{
    RGE_Master_Static_Object *master = m_master;
    short objectClass = master->m_objectClass;
    if (objectClass == 0x12 && m_state == 2) {
        m_heldAmount = m_owner->m_world->m_worldTimeDeltaSeconds * m_owner->m_attributes[35] + m_heldAmount;
        if (m_heldAmount >= 100.0f)
            m_heldAmount = 100.0f;
        m_heldAttribute = 34;
        objectClass = master->m_objectClass;
    }
    if (objectClass == 0x35 && m_state == 2) {
        m_heldAmount = m_owner->m_attributes[83] * m_owner->m_world->m_worldTimeDeltaSeconds + m_heldAmount;
        if (m_heldAmount >= 100.0f)
            m_heldAmount = 100.0f;
        m_heldAttribute = 34;
        objectClass = master->m_objectClass;
    }
    if (objectClass == 0x28 && m_heldAmount > 0) {
        m_decayTimer -= (short)m_owner->m_world->m_worldTimeDelta;
        if (m_decayTimer <= 0) {
            m_heldAmount -= 1.0f;
            m_counters[0]--;
            m_counters[1]--;
            m_counters[2]--;
            m_counters[3]--;
            m_counters[4]--;
            m_counters[5]--;
            master = m_master;
            m_decayTimer = (short)(int)(m_owner->m_attributes[65] * 1000.0f);
        }
    }
    TRIBE_Master_Combat_Object *combatMaster = static_cast<TRIBE_Master_Combat_Object *>(master);
    if (combatMaster->m_specialAbility == 2 && combatMaster->m_specialGraphic > -1) {
        if (m_unitAI != NULL && m_unitAI->isAlertIdle() != 0 && !m_actions->hasActions()) {
            if (!m_specialGraphicShown) {
                RGE_Sprite *sprite =
                    m_owner->m_world->m_sprites[static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_specialGraphic]
                        .pointer;
                m_spriteList->addSprite(sprite, 60, 0, 0, m_frame);
                m_spriteList->setSpriteFlags(sprite, 2);
                m_specialGraphicShown = 1;
            }
        } else if (m_specialGraphicShown) {
            m_spriteList->removeSprite(
                m_owner->m_world->m_sprites[static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_specialGraphic]
                    .pointer);
            m_specialGraphicShown = 0;
        }
    }
    if (m_hitPoints < 1.0f && m_state == 2) {
        short id = m_master->m_id;
        if (id == 0x20f || id == 0x210 || id == 0x450 || id == 0x2c2 || id == 0x1b8)
            blastDamage(m_x, m_y, m_z, this, NULL, NULL);
    }
    unsigned char result = RGE_Combat_Object::update();
    combatMaster = static_cast<TRIBE_Master_Combat_Object *>(m_master);
    if (combatMaster->m_heroMode && m_hitPoints >= 1.0f && (float)combatMaster->m_hitPoints > m_hitPoints) {
        m_healTime += m_owner->m_world->m_worldTimeDeltaSeconds;
        while (m_healTime >= 2.0f) {
            m_healTime -= 2.0f;
            m_hitPoints += 1.0f;
            if (m_hitPoints >= (float)combatMaster->m_hitPoints) {
                m_hitPoints = (float)combatMaster->m_hitPoints;
                break;
            }
        }
    } else if ((combatMaster->m_id == 0x2b4 || combatMaster->m_id == 0x2b6) && m_hitPoints >= 1.0f &&
               m_owner->m_attributes[96] > 0 && (float)combatMaster->m_hitPoints > m_hitPoints) {
        m_healTime += m_owner->m_world->m_worldTimeDeltaSeconds;
        while (m_healTime >= m_owner->m_attributes[96]) {
            m_healTime -= m_owner->m_attributes[96];
            m_hitPoints += 1.0f;
            if (m_hitPoints >= (float)combatMaster->m_hitPoints) {
                m_hitPoints = (float)combatMaster->m_hitPoints;
                break;
            }
        }
    }
    updateTaskEffects();
    return result;
}

// 0x8caa10
void TRIBE_Combat_Object::countObject(TRIBE_Combat_Object *object, float factor)
{
    switch (object->m_master->m_objectClass) {
    case 0:
    case 6:
    case 0xc:
    case 0xd:
    case 0x12:
    case 0x16:
    case 0x17:
    case 0x18:
    case 0x1a:
    case 0x1c:
    case 0x23:
    case 0x24:
    case 0x2b:
    case 0x2c:
    case 0x2d:
    case 0x2e:
    case 0x2f:
    case 0x32:
    case 0x33:
    case 0x35:
    case 0x36:
    case 0x37:
    case 0x38:
    case 0x39:
        object->m_owner->m_attributes[40] += factor;
        break;
    case 2:
    case 4:
    case 0x13:
    case 0x14:
    case 0x15:
        object->m_owner->m_attributes[37] += factor;
        break;
    }
}

// 0x8caac0
// Slot 88: 1 but for the classes 0x15 and 2.
char TRIBE_Combat_Object::vfunc_88()
{
    short objectClass = m_master->m_objectClass;
    if (objectClass != 0x15 && objectClass != 2)
        return 1;
    return 0;
}

// 0x8caae0
// 0.921 with the facing's cosine and sine held in one-
// element arrays (lever ag); the rest is the frame (layout only).
// Besides: the calls and their arguments match in order; the float work is
// scheduled otherwise (the executable keeps the weapon's height and the
// launch place in argument slots and tests the spread against a zeroed
// register; two attempts). The spread's test in the executable's
// sense (`0 >= spread` skips; a spread that is not a number is divided by,
// as there, where `0 < spread` would skip it): kept for the
// behaviour, though the frame slots move with it.
unsigned char TRIBE_Combat_Object::shootVolleyProjectile(float x, float y, float z, RGE_Static_Object *attacker,
                                                         float offsetX, float offsetY, float offsetZ,
                                                         RGE_Static_Object *target)
{
    float c[1] = {(float)cos((double)m_facing)};
    float s[1] = {(float)sin((double)m_facing)};
    TRIBE_Master_Combat_Object *master = static_cast<TRIBE_Master_Combat_Object *>(m_master);
    float toX = c[0] * offsetY - s[0] * offsetX + x;
    float toY = c[0] * offsetX + s[0] * offsetY + y;
    float toZ = z + offsetZ;
    float weaponX = master->m_graphicDisplacement[0];
    float weaponY = master->m_graphicDisplacement[1];
    float weaponZ = master->m_graphicDisplacement[2];
    float spread = master->m_projectileSpawningArea[2];
    if (!(0.0f >= spread)) {
        weaponX += offsetX / spread;
        weaponY += offsetY / spread;
        weaponZ = master->m_graphicDisplacement[2] + offsetZ / spread;
    }
    float startX = c[0] * weaponY - s[0] * weaponX + m_x;
    float startY = c[0] * weaponX + s[0] * weaponY + m_y;
    float startZ = m_z + weaponZ;
    float radius =
        (float)sqrt((double)(master->m_radiusX * master->m_radiusX) + (double)(master->m_radiusY * master->m_radiusY));
    master = static_cast<TRIBE_Master_Combat_Object *>(m_master);
    float maxRange = master->m_maxRange + radius + 6.0f;
    int secondary = master->m_secondaryProjectileUnit;
    RGE_Missile_Object *missile;
    if (secondary >= 0 && secondary < m_owner->m_masterObjectCount &&
        (missile = static_cast<RGE_Missile_Object *>(
             m_owner->m_masterObjects[secondary]->make_new_obj(m_owner, startX, startY, startZ))) != NULL) {
        attacker = NULL;
    } else {
        missile = static_cast<RGE_Missile_Object *>(
            m_owner->m_masterObjects[static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_projectileId]->make_new_obj(
                m_owner, startX, startY, startZ));
        if (missile == NULL)
            goto told;
    }
    missile->launchAt(attacker, toX, toY, toZ, maxRange, m_attackCount, target);
    missile->m_firedFromId = m_id;
told:
    if (m_master->m_id != 0x49 && m_master->m_id != 0x22f)
        notify(m_id, m_id, 0x200, 600, -1, 0);
    return 1;
}

// 0x8cad80
// Slot 198: work on a target (or at a place). Nothing for a dead object or
// a trebuchet (class 0x36) packing or unpacking (actions 0x7c and 0x7d). A
// computer player's: a trebuchet packs for a place, and for an enemy
// target out of its range packs then aims at it (setTarget); a packed
// trebuchet (class 0x33) unpacks for an enemy in range; an enemy too close
// is told (0x1fe). A unit that charges (ability 3) charges an enemy alive
// far enough (not of class 1). Livestock (0x3a) only goes to a target's
// place; a villager (class 4) sent to its own side's town centre, castle
// or tower (class 0x34, or masters 0x6d, 0x46, 0x52) answers the town bell
// (its level 1), the others leave it. Then the action object's.
void TRIBE_Combat_Object::startTaskFor(RGE_Static_Object *target, float x, float y, float z, int unk, short kind)
{
    if (m_master->m_objectClass == 0x36) {
        RGE_Action *action = m_actions->getAction();
        if (action != NULL && (action->m_actionType == 0x7d || action->m_actionType == 0x7c))
            return;
    }
    if (m_state > 2)
        return;
    int computer = m_owner->isComputer();
    if (target == NULL) {
        if (computer == 1 && m_master->m_objectClass == 0x36) {
            RGE_Action *pack = new TRIBE_Action_Pack(this, -1);
            if (pack != NULL)
                setAction(pack);
            return;
        }
    } else if (computer == 1 && !m_owner->isAllyOf(target->m_owner)) {
        int tooClose;
        int inRange = isInRange(target, &tooClose);
        if (m_master->m_objectClass == 0x36) {
            if (inRange == 0) {
                TRIBE_Action_Pack *pack = new TRIBE_Action_Pack(this, -1);
                if (pack != NULL) {
                    setAction(pack);
                    pack->setTarget(target);
                }
                return;
            }
        } else if (m_master->m_objectClass == 0x33 && inRange != 0) {
            RGE_Action *unpack = new TRIBE_Action_Unpack(this, target, m_x, m_y, -1);
            if (unpack != NULL)
                setAction(unpack);
            return;
        }
        if (tooClose) {
            notify(m_id, m_id, 0x1fe, target->m_id, -1, -1);
            return;
        }
    }
    if (static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_specialAbility == 3 && target != NULL
        && target->m_state < 3 && target->m_owner != m_owner && !m_owner->isAllyOf(target->m_owner)
        && target->m_master->m_objectClass != 1 && canUseAbility(3, target)) {
        charge(target);
        return;
    }
    if (m_master->m_objectClass == 0x3a) {
        if (target != NULL) {
            x = target->m_x;
            y = target->m_y;
            target = NULL;
        }
        m_townBellLevel = 0;
    } else if (target != NULL && m_master->m_objectClass == 4 && m_owner->isAllyOf(target->m_owner)
               && (target->m_master->m_objectClass == 0x34 || target->m_master->m_id == 0x6d
                   || target->m_master->m_id == 0x46 || target->m_master->m_id == 0x52)) {
        rememberBackToWork(1);
    } else {
        m_townBellLevel = 0;
    }
    RGE_Action_Object::startTaskFor(target, x, y, z, unk, kind);
}

// 0x8cb0a0
// What it is doing: its action's number (0 for none), and for training,
// researching, housing, packing and unpacking (0x66, 0x67, 0x7b to 0x7d)
// what it makes and how much is done (-1 and 0 first); 1 for those, else 0.
// Its fourth argument is not read here (TRIBE_Building_Object's override
// writes a byte through it).
int TRIBE_Combat_Object::getCurrentActivity(short *task, short *itemId, short *percent, char *unk3, int unk4)
{
    *itemId = -1;
    *percent = 0;
    RGE_Action *action = m_actions->getAction();
    short type = action != NULL ? action->m_actionType : 0;
    *task = type;
    switch (type) {
    case 0x66:
        ((TRIBE_Action_Make_Obj *)action)->getProgress(itemId, percent, 0, 0);
        return 1;
    case 0x67:
        ((TRIBE_Action_Make_Tech *)action)->getProgress(itemId, percent, 0, 0);
        return 1;
    case 0x7b:
        ((TRIBE_Action_Housing *)action)->getProgress(percent);
        return 1;
    case 0x7c:
        ((TRIBE_Action_Pack *)action)->getProgress(percent);
        return 1;
    case 0x7d:
        ((TRIBE_Action_Unpack *)action)->getProgress(percent);
        return 1;
    }
    return 0;
}
