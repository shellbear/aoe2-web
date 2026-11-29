// act_misl.cpp: RGE_Action_Missile, a missile's flight (rgeactions.h; the
// name is the source anchor's, 0x4ae360). Partly reconstructed: the
// constructors (0x4adee0 from a saved game), the destructor, the save,
// slots 7, 10 and 23 and the aim.

#include "game/ai/actions/rgeactions.h"

#include <math.h>

#include "aspritelist.h"
#include "comb_obj.h"
#include "engine/render/sprite.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/world/worldplayerbase.h"
#include "m_s_obj.h"
#include "masterobject.h"
#include "miss_obj.h"
#include "move_obj.h"
#include "stat_obj.h"
#include "engine/serialize/stream.h"
#include "Decomp/Placeholders.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

static const float PI = 3.1415927f;

// 0x4ade00
RGE_Action_Missile::RGE_Action_Missile(RGE_Static_Object *missile, RGE_Static_Object *attacker,
                                       RGE_Static_Object *target, float x, float y, float z)
    : RGE_Action(missile, 1)
{
    m_targetX = x;
    m_actionType = 8;
    m_targetY = y;
    m_velocityX = 0.0f;
    m_velocityY = 0.0f;
    m_velocityZ = 0.0f;
    m_ballisticVelocity = 0.0f;
    m_ballisticAcceleration = 0.0f;
    m_targetZ = z;
    m_distance = 0.0f;
    m_hitMode = static_cast<RGE_Master_Missile_Object *>(m_object->m_master)->m_hitMode;
    setTarget(target);
    setTarget2(attacker);
    m_overlaps = NULL;
}

// 0x4adee0
RGE_Action_Missile::RGE_Action_Missile(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    if (!*result)
        return;
    m_actionType = 8;
    *result = stream->Read(&m_velocityX, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_velocityY, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_velocityZ, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_ballisticVelocity, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_ballisticAcceleration, 4);
    if (result->failure)
        return;
    m_hitMode = static_cast<RGE_Master_Missile_Object *>(m_object->m_master)->m_hitMode;
    if (g_readVersion >= 10.29) {
        *result = stream->Read(&m_distance, 4);
        if (result->failure)
            return;
    }
    m_overlaps = NULL;
}

// 0x4ae170, 0x4ae1e0 (deleting)
RGE_Action_Missile::~RGE_Action_Missile()
{
    if (m_overlaps != NULL)
        delete m_overlaps;
}

// 0x4ae210
void RGE_Action_Missile::onMadeFirst(unsigned char first)
{
    if (first) {
        if (m_target != NULL || (m_targetX != -1.0f && m_targetY != -1.0f))
            setState(3);
        else
            setState(1);
    } else {
        setState(4);
    }
}

// 0x4ae270
// The draws are the original's lines 0xa1, 0xac and 0xad of act_misl.cpp.
// 0.935 (the accuracy a short local, which the
// executable widens with movzx then movsx): the tests, the draws, the calls
// and the stores are the executable's in its order; it keeps the distance
// and the dispersion in other frame slots (layout only).
void RGE_Action_Missile::getAimPoint(float *x, float *y, float *z)
{
    *x = m_targetX;
    *y = m_targetY;
    *z = m_targetZ;
    if (m_target != NULL)
        *z += m_target->m_master->m_radiusZ / 3.0f;
    float dx = *x - m_object->m_x;
    float dy = *y - m_object->m_y;
    float distance = (float)sqrt(dx * dx + dy * dy);
    RGE_Master_Combat_Object *shooter = static_cast<RGE_Master_Combat_Object *>(
        m_target2 != NULL ? m_target2->m_master : m_object->m_master);
    float dispersion = shooter->m_accuracyDispersion;
    short accuracy = shooter->m_accuracyPercent;
    if (m_target2 != NULL && m_target != NULL && m_target2->m_master->m_objectClass == 0x36
        && m_target->m_master->m_radiusX < 1.0f) {
        short kind = m_target->m_master->m_objectClass;
        if (kind == 0x1b || kind == 0x34 || kind == 3)
            accuracy = 0x50;
    }
    if (accuracy < debug_rand(__FILE__, 0xa1) * 100 / 0x7fff) {
        if (m_hitMode == 0)
            m_hitMode = 1;
        float spread = dispersion * distance;
        int count = static_cast<RGE_Combat_Object *>(m_object)->m_attackCount;
        if (count > 0 && m_object->m_master->m_id != 0x20f && m_object->m_master->m_id == 0x210)
            spread = spread / (float)count;
        spread = spread + 0.0f;
        *x += (float)debug_rand(__FILE__, 0xac) * spread / 32767.0f - spread / 2.0f;
        *y += (float)debug_rand(__FILE__, 0xad) * spread / 32767.0f - spread / 2.0f;
    }
}

// 0x4ae470
// The action's, then the velocity, the ballistic velocity and
// acceleration and the distance left (not the hit mode or the overlaps).
Result RGE_Action_Missile::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(&m_velocityX, 4));
    RESULT_CHECK(stream->Write(&m_velocityY, 4));
    RESULT_CHECK(stream->Write(&m_velocityZ, 4));
    RESULT_CHECK(stream->Write(&m_ballisticVelocity, 4));
    RESULT_CHECK(stream->Write(&m_ballisticAcceleration, 4));
    RESULT_CHECK(stream->Write(&m_distance, 4));
    return Result("", 0);
}

// 0x4ae7a0
void RGE_Action_Missile::setState(unsigned char state)
{
    m_state = state;
    switch (state) {
    case 1:
        m_object->kill();
        break;
    case 3: {
        float x;
        float y;
        float z;
        getAimPoint(&x, &y, &z);
        float dx = x - m_object->m_x;
        float dy = y - m_object->m_y;
        float dz = z - m_object->m_z;
        float range = (float)sqrt(dx * dx + dy * dy + dz * dz);
        m_distance = range;
        float distance = range;
        RGE_Master_Missile_Object *master = static_cast<RGE_Master_Missile_Object *>(m_object->m_master);
        if (master->m_smartMode == 1 && m_target != NULL && m_target->getCurrentSpeed() > 0.0) {
            float speed = m_target->getCurrentSpeed();
            float lead = 1.15f < speed ? 1.15f : speed;
            float leadX = (float)cos(m_target->getFacing()) * lead;
            float leadY = (float)sin(m_target->getFacing()) * lead;
            float closing = range - (float)sqrt((leadX + dx) * (leadX + dx) + (leadY + dy) * (leadY + dy) + dz * dz);
            float missileSpeed = static_cast<RGE_Master_Missile_Object *>(m_object->m_master)->m_speed;
            closing = missileSpeed + closing;
            if (missileSpeed / 2.0f < closing) {
                float scale = range / closing;
                dx = scale * leadX + dx;
                dy = scale * leadY + dy;
                distance = (float)sqrt(dx * dx + dy * dy + dz * dz);
            }
        }
        switch (static_cast<RGE_Master_Missile_Object *>(m_object->m_master)->m_projectileType) {
        case 0:
            m_velocityX = dx / distance;
            m_velocityY = dy / distance;
            m_velocityZ = dz / distance;
            m_object->setFacing((float)atan2(m_velocityY, m_velocityX));
            m_timer = 0.0f;
            break;
        case 1:
        case 2:
            setState(4);
            break;
        case 3:
            m_velocityX = dx;
            m_velocityY = dy;
            m_velocityZ = dz;
            m_object->setFacing((float)atan2(dy, dx));
            break;
        }
        master = static_cast<RGE_Master_Missile_Object *>(m_object->m_master);
        float ratio = master->m_projectileArc;
        float velocity = 0.0f;
        float acceleration;
        if (ratio != 0.0f) {
            float halfTime = master->m_speed > 0.0f ? distance / master->m_speed : 0.0f;
            halfTime = halfTime / 2.0f;
            if (ratio > 0.0f)
                acceleration = -(ratio * distance);
            else
                acceleration = ratio * distance * distance;
            acceleration = acceleration * 2.0f / (halfTime * halfTime);
            velocity = -acceleration * halfTime;
        } else {
            acceleration = 0.0f;
        }
        m_ballisticAcceleration = acceleration;
        m_ballisticVelocity = velocity;
        RGE_Sprite *sprite = m_object->m_sprite;
        if (sprite->m_frameCount > 1 && (sprite->m_sequenceType & 1) == 0) {
            float angle = (float)atan2(static_cast<RGE_Master_Missile_Object *>(m_object->m_master)->m_speed,
                                       (m_velocityZ + velocity) / 2.0f);
            m_object->m_spriteList->setSpriteFrame(
                m_object->m_sprite, (unsigned short)(int)((float)m_object->m_sprite->m_frameCount * angle / PI));
        }
        setState(4);
        break;
    }
    }
}

// 0x4aec10
char RGE_Action_Missile::update()
{
    float delta = m_object->m_owner->m_world->m_worldTimeDeltaSeconds;
    float step = static_cast<RGE_Master_Missile_Object *>(m_object->m_master)->m_speed * delta;
    float moveX = 0.0f;
    float moveY = 0.0f;
    float moveZ = 0.0f;
    float fromX = m_object->m_x;
    float fromY = m_object->m_y;
    float fromZ = m_object->m_z;
    if (m_targetId != -1 && m_object->m_owner->m_world->getObject(m_targetId) == NULL)
        setTarget(NULL);
    if (m_target2Id != -1 && m_object->m_owner->m_world->getObject(m_target2Id) == NULL)
        setTarget2(NULL);
    if (m_target != NULL && m_target->isDead())
        setTarget(NULL);
    if (m_target2 != NULL && m_target2->isDead()) {
        static_cast<RGE_Missile_Object *>(m_object)->takeAttackerMaster(m_target2);
        setTarget2(NULL);
    }
    switch (m_state) {
    case 1:
        return 1;
    case 4:
        break;
    default:
        return 0;
    }
    RGE_Master_Missile_Object *master = static_cast<RGE_Master_Missile_Object *>(m_object->m_master);
    switch (master->m_projectileType) {
    case 0:
        moveX = m_velocityX * step;
        moveY = m_velocityY * step;
        moveZ = m_velocityZ * step;
        m_timer = step + m_timer;
        m_distance = m_distance - step;
        if (m_timer >= static_cast<RGE_Missile_Object *>(m_object)->m_maxRange && m_distance < -2.0f)
            setState(1);
        break;
    case 3:
        moveX = m_velocityX;
        moveY = m_velocityY;
        moveZ = m_velocityZ;
        m_distance = 0.0f;
        break;
    }
    if (static_cast<RGE_Master_Missile_Object *>(m_object->m_master)->m_projectileArc != 0.0f) {
        float velocity = m_ballisticVelocity;
        m_ballisticVelocity = m_ballisticAcceleration * delta + velocity;
        moveZ += (m_ballisticAcceleration * delta / 2.0f + velocity) * delta;
    }
    static_cast<RGE_Moving_Object *>(m_object)->setVelocity(moveX, moveY, moveZ);
    RGE_Sprite *sprite = m_object->m_sprite;
    if (sprite->m_frameCount > 1 && (sprite->m_sequenceType & 1) == 0) {
        float horizontal;
        if (static_cast<RGE_Master_Missile_Object *>(m_object->m_master)->m_projectileType == 0)
            horizontal = step;
        else
            horizontal = (float)sqrt(moveY * moveY + moveX * moveX);
        float angle = (float)atan2(horizontal, moveZ / 2.0f);
        m_object->m_spriteList->setSpriteFrame(
            m_object->m_sprite, (unsigned short)(int)((float)m_object->m_sprite->m_frameCount * angle / PI));
    }
    static_cast<RGE_Missile_Object *>(m_object)->unk_0x19c = m_distance > 0.1f ? 1 : 0;
    char landed = static_cast<RGE_Missile_Object *>(m_object)->fly();
    master = static_cast<RGE_Master_Missile_Object *>(m_object->m_master);
    if (master->m_projectileType <= 2) {
        RGE_Object_Node_List *overlaps = static_cast<RGE_Missile_Object *>(m_object)->findOverlaps(fromX, fromY, fromZ);
        if (overlaps != NULL) {
            for (RGE_Object_Node *node = overlaps->m_first; node != NULL && m_state != 1; node = node->next) {
                if (m_overlaps != NULL) {
                    for (RGE_Object_Node *old = m_overlaps->m_first; old != NULL; old = old->next) {
                        if (old->object == node->object)
                            goto next;
                    }
                }
                switch (m_hitMode) {
                case 0:
                    if (node->object == m_target) {
                        if (m_target2 != NULL)
                            static_cast<RGE_Combat_Object *>(m_target2)->hitTarget(
                                m_target, m_target2, m_object->m_x, m_object->m_y, m_object->m_z, 1.0f);
                        else
                            static_cast<RGE_Combat_Object *>(m_object)->hitTarget(
                                m_target, m_object, m_object->m_x, m_object->m_y, m_object->m_z, 1.0f);
                        if (!static_cast<RGE_Master_Missile_Object *>(m_object->m_master)->m_vanishMode)
                            setState(1);
                    }
                    break;
                case 1: {
                    if (node->object->m_owner == m_object->m_owner || node->object->m_master->m_masterType == 0x3c)
                        break;
                    if (m_object->m_owner->isAlly(WorldPlayerIndexIncludingGaia(node->object->m_owner->m_index)))
                        break;
                    float factor;
                    if (node->object != m_target) {
                        if (node->object->m_owner->m_index == 0 && node->object->m_master->m_masterType > 15)
                            break;
                        if (static_cast<RGE_Master_Missile_Object *>(m_object->m_master)->m_blastAttackLevel
                            > node->object->m_master->m_areaEffectLevel)
                            break;
                        factor = 0.5f;
                    } else {
                        factor = 1.0f;
                    }
                    if (m_target2 != NULL)
                        static_cast<RGE_Combat_Object *>(m_target2)->hitTarget(
                            node->object, m_target2, m_object->m_x, m_object->m_y, m_object->m_z, factor);
                    else
                        static_cast<RGE_Combat_Object *>(m_object)->hitTarget(
                            node->object, m_object, m_object->m_x, m_object->m_y, m_object->m_z, factor);
                    RGE_Master_Missile_Object *missileMaster =
                        static_cast<RGE_Master_Missile_Object *>(m_object->m_master);
                    if (missileMaster->m_vanishMode) {
                        if (missileMaster->m_dyingSprite != NULL)
                            m_object->m_owner->m_world->m_particleSystem->addParticle(missileMaster->m_dyingSprite,
                                                                              m_object->m_x, m_object->m_y,
                                                                              m_object->m_z, m_object->m_frame, 0,
                                                                              -1, -1);
                        if (node->object == NULL || node->object != m_target
                            || static_cast<RGE_Master_Missile_Object *>(m_object->m_master)->m_blastAttackLevel
                                   <= node->object->m_master->m_areaEffectLevel)
                            break;
                    }
                    setState(1);
                    break;
                }
                case 2:
                    if (m_target2 != NULL) {
                        if (node->object == m_target2)
                            break;
                        if (node->object->m_owner != m_object->m_owner && node->object->m_owner->m_index != 0)
                            static_cast<RGE_Combat_Object *>(m_target2)->hitTarget(
                                node->object, m_target2, m_object->m_x, m_object->m_y, m_object->m_z, 1.0f);
                        else
                            static_cast<RGE_Combat_Object *>(m_target2)->blastDamage(
                                m_object->m_x, m_object->m_y, m_object->m_z, m_target2, NULL, NULL);
                    } else {
                        if (node->object->m_owner != m_object->m_owner && node->object->m_owner->m_index != 0)
                            static_cast<RGE_Combat_Object *>(m_object)->hitTarget(
                                node->object, m_object, m_object->m_x, m_object->m_y, m_object->m_z, 1.0f);
                        else
                            static_cast<RGE_Combat_Object *>(m_object)->blastDamage(
                                m_object->m_x, m_object->m_y, m_object->m_z, m_object, NULL, NULL);
                    }
                    if (!static_cast<RGE_Master_Missile_Object *>(m_object->m_master)->m_vanishMode)
                        setState(1);
                    break;
                }
            next:;
            }
            if (m_overlaps != NULL)
                delete m_overlaps;
            m_overlaps = overlaps;
        }
    } else if (master->m_projectileType == 3) {
        RGE_Static_Object *attacker = m_target2 != NULL ? m_target2 : m_object;
        static_cast<RGE_Combat_Object *>(attacker)->hitTarget(m_target, attacker, m_object->m_x, m_object->m_y,
                                                             m_object->m_z, 1.0f);
        setState(1);
    }
    if (landed && m_state != 1) {
        if (m_target != NULL) {
            bool overlapped = false;
            if (m_overlaps != NULL) {
                for (RGE_Object_Node *node = m_overlaps->m_first; node != NULL; node = node->next) {
                    if (node->object == m_target)
                        overlapped = true;
                }
            }
            if (!overlapped) {
                RGE_Master_Missile_Object *missileMaster =
                    static_cast<RGE_Master_Missile_Object *>(m_object->m_master);
                unsigned char hitMode = missileMaster->m_hitMode;
                if (hitMode == 0 || hitMode == 2 || (hitMode == 1 && m_object->m_owner != m_target->m_owner)) {
                    float dx = m_object->m_x - m_target->m_x;
                    float dy = m_object->m_y - m_target->m_y;
                    if (dx < 0.0f)
                        dx = -dx;
                    if (dy < 0.0f)
                        dy = -dy;
                    if (dx < m_target->m_master->m_radiusX + missileMaster->m_radiusX
                        && dy < m_target->m_master->m_radiusY + missileMaster->m_radiusY) {
                        RGE_Static_Object *attacker = m_target2 != NULL ? m_target2 : m_object;
                        static_cast<RGE_Combat_Object *>(attacker)->hitTarget(
                            m_target, attacker, m_object->m_x, m_object->m_y, m_object->m_z, 1.0f);
                        setState(1);
                    }
                }
            }
        }
        if (m_state != 1) {
            RGE_Static_Object *attacker = m_target2 != NULL ? m_target2 : m_object;
            static_cast<RGE_Combat_Object *>(attacker)->blastDamage(m_object->m_x, m_object->m_y, m_object->m_z,
                                                                   attacker, NULL, NULL);
            setState(1);
            m_object->flagForDeletion();
        }
    }
    return 0;
}
