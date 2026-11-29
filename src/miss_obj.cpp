// miss_obj.cpp: the missiles (miss_obj.h).

#include "miss_obj.h"

#include <stddef.h>
#include <stdlib.h>

#include "game/ai/actions/act_list.h"
#include "game/ai/actions/rgeactions.h"
#include "game/world/worldplayerbase.h"
#include "map.h"
#include "masterobject.h"
#include "m_s_obj.h"
#include "obstructionmanager.h"
#include "game/baseworld.h"
#include "engine/serialize/stream.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0x89e460
RGE_Missile_Object::RGE_Missile_Object(RGE_Master_Missile_Object *master, WorldPlayerBase *owner, float x, float y,
                                       float z, int setUp)
    : RGE_Combat_Object(master, owner, x, y, z, 0)
{
    if (setUp)
        init(master, owner, x, y, z);
    m_type = 60;
}

// 0x89e520
RGE_Missile_Object::RGE_Missile_Object(Result *result, Stream *stream, BaseWorld *world, int load)
    : RGE_Combat_Object(result, stream, world, 0)
{
    if (*result) {
        if (load)
            *result = RGE_Missile_Object::load(stream, world);
        m_type = 60;
    }
}

// 0x89e5f0, 0x89e650 (deleting)
RGE_Missile_Object::~RGE_Missile_Object()
{
    releaseOwnMaster();
}

// 0x89e680
void RGE_Missile_Object::changeOwner(WorldPlayerBase *owner)
{
    releaseOwnMaster();
    RGE_Action_Object::changeOwner(owner);
}

// 0x89e6a0
// Exact: the attacks' bytes copied by an
// indexed loop (lever ch), the source addressed from the target.
int RGE_Missile_Object::takeAttackerMaster(RGE_Static_Object *attacker)
{
    if (!m_hasOwnMaster) {
        RGE_Master_Static_Object *copy = m_master->copy();
        if (copy == NULL)
            return 0;
        m_master = copy;
        m_hasOwnMaster = 1;
        if (attacker != NULL) {
            RGE_Master_Combat_Object *from = static_cast<RGE_Master_Combat_Object *>(attacker->m_master);
            static_cast<RGE_Master_Combat_Object *>(m_master)->m_attackCount = from->m_attackCount;
            static_cast<RGE_Master_Combat_Object *>(m_master)->m_blastWidth = from->m_blastWidth;
            static_cast<RGE_Master_Combat_Object *>(m_master)->m_blastAttackLevel = from->m_blastAttackLevel;
            static_cast<RGE_Master_Combat_Object *>(m_master)->m_defenseTerrainBonus = from->m_defenseTerrainBonus;
            if (static_cast<RGE_Master_Combat_Object *>(m_master)->m_attacks != NULL)
                free(static_cast<RGE_Master_Combat_Object *>(m_master)->m_attacks);
            // TODO(decomp): with no attacks the freed array stays the
            // copy's, as in the executable.
            if (static_cast<RGE_Master_Combat_Object *>(m_master)->m_attackCount > 0) {
                static_cast<RGE_Master_Combat_Object *>(m_master)->m_attacks = (RGE_Armor_Attack *)calloc(
                    static_cast<RGE_Master_Combat_Object *>(m_master)->m_attackCount, 4);
                char *to = (char *)static_cast<RGE_Master_Combat_Object *>(m_master)->m_attacks;
                char *source = (char *)from->m_attacks;
                unsigned int size = static_cast<RGE_Master_Combat_Object *>(m_master)->m_attackCount << 2;
                for (unsigned int i = 0; i < size; i++)
                    to[i] = source[i];
            }
        }
    }
    return 1;
}

// 0x89e790
// Exact: the id read through the member, not the
// copy, so the compiler keeps the copy's test against NULL before deleting
// it (read through the copy, it knew the copy was not NULL).
void RGE_Missile_Object::releaseOwnMaster()
{
    if (m_hasOwnMaster) {
        RGE_Master_Static_Object *ownMaster = m_master;
        m_master = m_owner->m_masterObjects[m_master->m_id];
        m_hasOwnMaster = 0;
        if (ownMaster != NULL)
            delete ownMaster;
    }
}

// 0x89e7d0
// While +0x19c is set (init sets it) the missile is off the ground at a
// height of -99.9; otherwise its height is a moving object's.
float RGE_Missile_Object::setZ(float z)
{
    if (unk_0x19c) {
        m_onGround = 0;
        return -99.9f;
    }
    return RGE_Combat_Object::setZ(z);
}

// 0x89e810
void RGE_Missile_Object::launchAt(RGE_Static_Object *attacker, float x, float y, float z, float maxRange,
                                  int attackCount, RGE_Static_Object *target)
{
    RGE_Action *action = new RGE_Action_Missile(this, attacker, target, x, y, z);
    if (action != NULL)
        m_actions->addAction(action);
    m_attackCount = attackCount;
    m_maxRange = maxRange;
    if (attacker != NULL)
        m_firedFromId = attacker->m_id;
    else
        m_firedFromId = -1;
}

// 0x89e900
void RGE_Missile_Object::launchAt(RGE_Static_Object *attacker, RGE_Static_Object *target, float maxRange,
                                  int attackCount)
{
    m_attackCount = attackCount;
    RGE_Action *action = new RGE_Action_Missile(this, attacker, target, target->m_x, target->m_y, target->m_z);
    if (action != NULL)
        m_actions->addAction(action);
    m_maxRange = maxRange;
    if (attacker != NULL)
        m_firedFromId = attacker->m_id;
    else
        m_firedFromId = -1;
}

// 0x89e9f0
// 0.987: the list's constructor (inline in its class) is called at its
// one body (0x4515e0) by the executable and inlined here (layout only).
RGE_Object_Node_List *RGE_Missile_Object::findOverlaps(float x, float y, float z)
{
    if (m_master->m_radiusX <= 0.0f || m_master->m_radiusY <= 0.0f)
        return NULL;
    RGE_Object_Node_List *list = new RGE_Object_Node_List;
    Vector3 from(x, z, y);
    Vector3 to(m_x, m_z, m_y);
    findObstructionsBetween(this, &from, &to, NULL, 0, 0, 1.0f);
    for (int i = 0; i < g_foundObstructionCount; i++) {
        RGE_Static_Object *object = g_foundObstructions[i]->m_object;
        if (object != NULL && object->m_carrier == NULL) {
            float height = object->m_z - m_z;
            if (height >= -object->m_master->m_radiusZ && height <= m_master->m_radiusZ)
                list->add(object, 0.0f, 0.0f, 0);
        }
    }
    if (list->m_first == NULL) {
        delete list;
        list = NULL;
    }
    return list;
}

// 0x89eb80
char RGE_Missile_Object::fly()
{
    float x = m_velocityX + m_x;
    float y = m_velocityY + m_y;
    float z = m_velocityZ + m_z;
    if (x < 0.0f || x >= (float)m_owner->m_world->m_map->m_width || y < 0.0f ||
        y >= (float)m_owner->m_world->m_map->m_height)
        kill();
    return new_location(x, y, z) == m_z;
}

// 0x89ec50
// Slot 2: its own copy of its master let go first, then the action
// object's.
void RGE_Missile_Object::destroy()
{
    releaseOwnMaster();
    RGE_Action_Object::destroy();
}

// 0x89ec60
Result RGE_Missile_Object::rehook()
{
    RESULT_CHECK(RGE_Action_Object::rehook());
    return Result("", 0);
}

// 0x89edb0
// Exact: the successes of the file written
// `Result("", 0)`, so the compiler calls the constructor out of line here
// (0x4327c0) as the executable does.
// The combat object's, then how far it may fly, its attacker's number,
// whether its master is its own copy, and that copy.
Result RGE_Missile_Object::save(Stream *stream)
{
    RESULT_CHECK(RGE_Combat_Object::save(stream));
    RESULT_CHECK(stream->Write(&m_maxRange, 4));
    RESULT_CHECK(stream->Write(&m_firedFromId, 4));
    RESULT_CHECK(stream->Write(&m_hasOwnMaster, 1));
    if (m_hasOwnMaster != 0)
        RESULT_CHECK(m_master->save(stream));
    return Result("", 0);
}

// 0x89f040
// 0.920 (the owner's world read at each use, lever
// m): the stores, reads and tests match in order; the gap is where the
// compiler puts the kind byte's checked result (frame slots and block order
// only).
Result RGE_Missile_Object::load(Stream *stream, BaseWorld *world)
{
    unk_0x19c = 1;
    RESULT_CHECK(RGE_Combat_Object::load(stream, world));
    m_type = 60;
    if (g_readVersion > 7.09f) {
        RESULT_CHECK(stream->Read(&m_maxRange, 4));
    } else {
        m_maxRange = static_cast<RGE_Master_Combat_Object *>(m_master)->m_maxRange;
    }
    if (g_readVersion >= 10.37f) {
        RESULT_CHECK(stream->Read(&m_firedFromId, 4));
    } else {
        m_firedFromId = -1;
    }
    if (g_readVersion >= 10.37f) {
        RESULT_CHECK(stream->Read(&m_hasOwnMaster, 1));
        if (m_hasOwnMaster) {
            char kind;
            RESULT_CHECK(stream->Read(&kind, 1));
            Result result;
            m_master = new RGE_Master_Missile_Object(&result, stream, &m_owner->m_world->m_sprites,
                                                     &m_owner->m_world->m_sounds, 1);
            RESULT_CHECK(result);
        }
    } else {
        m_hasOwnMaster = 0;
    }
    return Result("", 0);
}

// 0x89f470
int RGE_Missile_Object::init(RGE_Master_Combat_Object *master, WorldPlayerBase *owner, float x, float y, float z)
{
    unk_0x19c = 1;
    m_firedFromId = -1;
    RGE_Combat_Object::init(master, owner, x, y, z);
    m_type = 60;
    m_hasOwnMaster = 0;
    return 1;
}

// 0x89f4d0
// Slot 9: the combat object's turn.
unsigned char RGE_Missile_Object::update()
{
    return RGE_Combat_Object::update();
}
