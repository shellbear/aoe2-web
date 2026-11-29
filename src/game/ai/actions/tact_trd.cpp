// tact_trd.cpp: TRIBE_Action_Trade (tribeactions.h; the file's name is
// provisional). Reconstructed whole.

#include "game/ai/actions/tribeactions.h"

#include <math.h>

#include "game/ai/actions/act_list.h"
#include "game/ai/actions/rgeactions.h"
#include "game/game.h"
#include "game/world/worldplayerbase.h"
#include "map.h"
#include "masterobject.h"
#include "m_s_obj.h"
#include "move_obj.h"
#include "obj_list.h"
#include "rgesound.h"
#include "stat_obj.h"
#include "task.h"
#include "engine/serialize/stream.h"
#include "Decomp/Placeholders.h"
#include "game/baseworld.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0x4c5160
TRIBE_Action_Trade::TRIBE_Action_Trade(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z)
    : RGE_Action(unit, 1)
{
    m_targetX = x;
    m_targetY = y;
    m_actionType = 0x6f;
    m_task = task;
    m_targetZ = z;
    m_fromX = -1.0f;
    m_fromY = -1.0f;
}

// 0x4c5200
TRIBE_Action_Trade::TRIBE_Action_Trade(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target)
    : RGE_Action(unit, 1)
{
    m_actionType = 0x6f;
    m_task = task;
    if (target != NULL && target->m_state == 2) {
        if (target->m_owner == m_object->m_owner) {
            setTarget2(target);
            m_targetX = -1.0f;
            m_targetY = -1.0f;
            m_targetZ = -1.0f;
        }
        else {
            setTarget(target);
            m_targetX = target->m_x;
            m_targetY = target->m_y;
            m_targetZ = target->m_z;
        }
    }
    m_fromX = -1.0f;
    m_fromY = -1.0f;
}

// 0x4c52d0
// The action's read's result is copied onto itself (a copy, then the
// assignment).
TRIBE_Action_Trade::TRIBE_Action_Trade(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    *result = Result(*result);
    if (result->failure)
        return;
    m_actionType = 0x6f;
    if (g_readVersion >= 10.04f) {
        *result = stream->Read(&unk_0x48, 1);
        if (result->failure)
            return;
        *result = stream->Read(&unk_0x4c, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_gold, 4);
        if (result->failure)
            return;
    } else {
        unk_0x48 = -1;
        unk_0x4c = 0;
        m_gold = 0;
    }
    if (g_readVersion >= 10.07f) {
        *result = stream->Read(&m_fromX, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_fromY, 4);
    } else {
        m_fromX = -1.0f;
        m_fromY = -1.0f;
    }
}

// 0x4c5580, 0x4c55e0 (deleting)
TRIBE_Action_Trade::~TRIBE_Action_Trade()
{
    m_object->m_heldAmount = 0.0f;
    m_object->m_heldAttribute = -1;
}

// 0x4c5610
// Made first: to the target (4), else to the second one (8), else given up
// (2). Stopped (3) otherwise.
void TRIBE_Action_Trade::onMadeFirst(unsigned char first)
{
    if (first) {
        if (m_target != NULL) {
            setState(4);
            return;
        }
        if (m_target2 != NULL)
            setState(8);
        else
            setState(2);
        return;
    }
    setState(3);
}

// 0x4c5660
// The task's moving sprite (the carrying one while it holds anything and the
// task has one); for a trade cart (masters 0x80 and 0xcc) of culture 5, the
// world's sprites for that culture.
RGE_Sprite *TRIBE_Action_Trade::getMoveSprite()
{
    RGE_Static_Object *unit = m_object;
    RGE_Sprite *sprite;
    if (unit->m_heldAmount > 0.0f && (sprite = m_task->m_carryingSprite) != NULL) {
        if (unit->m_owner->m_culture == 5 && (unit->m_master->m_id == 0x80 || unit->m_master->m_id == 0xcc))
            return g_game->world->m_sprites[0x1cc6].pointer;
        return sprite;
    }
    if (unit->m_owner->m_culture == 5 && (unit->m_master->m_id == 0x80 || unit->m_master->m_id == 0xcc))
        return g_game->world->m_sprites[0x1cc2].pointer;
    return m_task->m_movingSprite;
}

// 0x4c5710
// As getMoveSprite, standing: the master's standing sprite without a load.
RGE_Sprite *TRIBE_Action_Trade::getIdleSprite()
{
    RGE_Static_Object *unit = m_object;
    RGE_Sprite *sprite;
    if (unit->m_heldAmount > 0.0f && (sprite = m_task->m_carryingSprite) != NULL) {
        if (unit->m_owner->m_culture == 5 && (unit->m_master->m_id == 0x80 || unit->m_master->m_id == 0xcc))
            return g_game->world->m_sprites[0x1cc4].pointer;
        return sprite;
    }
    if (unit->m_owner->m_culture == 5 && (unit->m_master->m_id == 0x80 || unit->m_master->m_id == 0xcc))
        return g_game->world->m_sprites[0x1cc0].pointer;
    return unit->m_master->m_standingSprite;
}

// 0x4c57b0
// A new place or target: its own of the master's first drop site, there (8)
// unless going there already; anything else, to the place (0xb). 1.
int TRIBE_Action_Trade::offerTarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (target == NULL || target->m_owner != m_object->m_owner
        || target->m_master->m_id != static_cast<RGE_Master_Action_Object *>(m_object->m_master)->m_dropSite[0]) {
        m_targetX = x;
        m_targetY = y;
        m_targetZ = z;
        setTarget(NULL);
        setState(0xb);
    }
    else if (target != m_target2 || m_state != 8) {
        setTarget2(target);
        setState(8);
        return 1;
    }
    return 1;
}

// 0x4c5840
// The action's, then +0x48 (its low byte), +0x4c, +0x50, +0x40 and +0x44.
Result TRIBE_Action_Trade::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(&unk_0x48, 1));
    RESULT_CHECK(stream->Write(&unk_0x4c, 4));
    RESULT_CHECK(stream->Write(&m_gold, 4));
    RESULT_CHECK(stream->Write(&m_fromX, 4));
    RESULT_CHECK(stream->Write(&m_fromY, 4));
    return Result("", 0);
}

// 0x4c5b20
// The sub-actions dropped and the state kept, then what it starts. 2: standing,
// the targets and the place let go. 3: the notice 0x202, standing. 4: to the
// target, within the task's range. 6: a target of another player's, moving
// sprite; else let go, to the second (8). 8: to its own of the master's first
// drop site, the nearest found when it has none or another: the notice 0x203
// for none. The first target's place kept as where it came from: what it
// holds becomes the gold its slot 142 gives for that way (attribute 3), and
// without such a place nothing. 0xb: to the place. 100: at the partner: where
// it is kept, the proceeding sprite, the task's sound, a load of 1 gold (3),
// to the second (8). 0x65: at home: with a load, gold by the distance between
// the partner and the home (at least 0.1), its square over the map's width,
// the master's rate and speed, given to the player (attribute 3) and counted
// (attribute 0x65); nothing held. A move not made: failed (0xd).
// The gaps to the site clamped as the executable's maxss(0,
// gap), `gap < 0 ? 0 : gap` (a gap that is not a number kept, not made
// 0): 0.994.
void TRIBE_Action_Trade::setState(unsigned char state)
{
    m_subActions->removeAll();
    m_state = state;
    RGE_Action *move;
    switch (state) {
    case 2:
        m_object->new_sprite(getIdleSprite());
        setTarget(NULL);
        setTarget2(NULL);
        m_targetX = -1.0f;
        m_targetY = -1.0f;
        m_targetZ = -1.0f;
        return;
    case 3: {
        RGE_Static_Object *unit = m_object;
        unit->notify(unit->m_id, unit->m_id, 0x202, 0x267, 0, 0);
        m_object->new_sprite(getIdleSprite());
        return;
    }
    case 4: {
        RGE_Static_Object *target = m_target;
        if (target == NULL) {
            setState(8);
            return;
        }
        m_targetX = target->m_x;
        m_targetY = target->m_y;
        m_targetZ = target->m_z;
        move = new RGE_Action_Move_To(m_object, m_target, m_task->m_workRange, getMoveSprite());
        if (move == NULL) {
            setState(0xd);
            return;
        }
        move->setSubActionValue(1);
        m_subActions->addAction(move);
        return;
    }
    case 6: {
        RGE_Static_Object *target = m_target;
        if (target != NULL && target->m_owner->m_index != m_object->m_owner->m_index) {
            m_object->new_sprite(getMoveSprite());
            return;
        }
        setTarget(NULL);
        setState(8);
        return;
    }
    case 8: {
        RGE_Static_Object *site = m_target2;
        if (site == NULL
            || site->m_master->m_id != static_cast<RGE_Master_Action_Object *>(m_object->m_master)->m_dropSite[0]
            || site->m_owner != m_object->m_owner) {
            RGE_Static_Object *unit = m_object;
            RGE_Master_Action_Object *master = static_cast<RGE_Master_Action_Object *>(unit->m_master);
            if (master->m_dropSite[0] != -1)
                setTarget2(unit->m_owner->m_objects->findObject(master->m_dropSite[0], master->m_dropSite[1], unit->m_x,
                                                                unit->m_y, 1, 2, unit));
            else
                setTarget2(NULL);
        }
        if (m_target2 == NULL) {
            RGE_Static_Object *unit = m_object;
            unit->notify(unit->m_id, unit->m_id, 0x203, 0x267, 0, 0);
            setState(0xd);
            return;
        }
        move = new RGE_Action_Move_To(m_object, m_target2, 0.0f, getMoveSprite());
        if (move == NULL) {
            setState(0xd);
            return;
        }
        move->setSubActionValue(1);
        m_subActions->addAction(move);
        RGE_Static_Object *target = m_target;
        if (target != NULL && (m_fromY < 0.0f || m_fromX < 0.0f)) {
            m_fromY = target->m_y;
            m_fromX = target->m_x;
        }
        if (m_fromY < 0.0f || m_fromX < 0.0f)
            break;
        if (!(m_object->m_heldAmount > 0.0f))
            return;
        RGE_Master_Action_Object *master = static_cast<RGE_Master_Action_Object *>(m_object->m_master);
        m_object->m_heldAmount = m_target2->getTravelCost(m_fromX, m_fromY, master->m_workRate, master->m_speed);
        m_object->m_heldAttribute = 3;
        return;
    }
    case 0xb:
        move = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, 0.0f, getMoveSprite());
        if (move == NULL) {
            setState(0xd);
            return;
        }
        move->setSubActionValue(1);
        m_subActions->addAction(move);
        return;
    case 100:
        m_fromX = m_target->m_x;
        m_fromY = m_target->m_y;
        m_object->new_sprite(m_task->m_proceedingSprite);
        if (m_task->m_gatherSound != NULL)
            m_task->m_gatherSound->play(1, 0, 0, -1, -1);
        m_object->m_heldAttribute = 3;
        m_object->m_heldAmount = 1.0f;
        setState(8);
        return;
    case 0x65: {
        RGE_Static_Object *unit = m_object;
        if (!(unit->m_heldAmount > 0.0f))
            return;
        RGE_Static_Object *target = m_target;
        if (target != NULL && (m_fromY < 0.0f || m_fromX < 0.0f)) {
            m_fromY = target->m_y;
            m_fromX = target->m_x;
        }
        if (m_fromY >= 0.0f && m_fromX >= 0.0f) {
            RGE_Static_Object *site = m_target2;
            float dx = m_fromX - site->m_x;
            float dy = m_fromY - site->m_y;
            if (dx < 0.0f)
                dx = -dx;
            if (dy < 0.0f)
                dy = -dy;
            dx = dx - site->m_master->m_radiusX * 2.0f;
            dy = dy - site->m_master->m_radiusY * 2.0f;
            dx = dx - unit->m_master->m_radiusX * 2.0f;
            dy = dy - unit->m_master->m_radiusY * 2.0f;
            float gapX = dx < 0.0f ? 0.0f : dx;
            float gapY = dy < 0.0f ? 0.0f : dy;
            float distance = (float)sqrt((double)(gapY * gapY + gapX * gapX));
            distance = 0.1f > distance ? 0.1f : distance;
            unit = m_object;
            RGE_Master_Action_Object *master = static_cast<RGE_Master_Action_Object *>(unit->m_master);
            m_gold = distance * 2.0f * master->m_workRate
                     * (distance / (float)unit->m_owner->m_world->m_map->m_width + 0.3f) / master->m_speed;
            unit->m_owner->setAttribute(3, m_gold, 1);
            m_object->m_owner->setAttribute(0x65, m_gold, 0);
        }
        break;
    }
    default:
        return;
    }
    m_object->m_heldAmount = 0.0f;
    m_object->m_heldAttribute = -1;
}

// 0x4c6200
// The targets let go once gone. A target become the player's own: both let
// go, done, the notice 0x1fb unless +0x3c is set; 4. By state: 1 done. 4: after
// a pause again (or to the second, 8); by the move: there, at it (6); failed
// or stopped, half a second of pause; given up, let go, to the second. 6: no
// target, to the second; not near (a quarter), again (4); turned toward it,
// at the partner (100). 8: by the move: there, at home (0x65) or to the second
// again; else the pause, then 8. 0xb: to the place: there, given up; the pause,
// then back to the target (4), else given up. 0x65: back to the target (4),
// else given up. 13 (failed): the notice 0x1f9, given up; 3.
char TRIBE_Action_Trade::update()
{
    if (m_targetId != -1 && m_object->m_owner->m_world->getObject(m_targetId) == NULL)
        setTarget(NULL);
    if (m_target2Id != -1 && m_object->m_owner->m_world->getObject(m_target2Id) == NULL)
        setTarget2(NULL);
    if (m_target != NULL && m_target->m_state >= 7)
        setTarget(NULL);
    if (m_target2 != NULL && m_target2->m_state >= 7)
        setTarget2(NULL);
    RGE_Static_Object *target = m_target;
    if (target != NULL && m_object->m_owner->m_index == target->m_owner->m_index) {
        setTarget(NULL);
        setTarget2(NULL);
        setState(1);
        if (!m_subActionValue) {
            RGE_Static_Object *unit = m_object;
            unit->notify(unit->m_id, unit->m_id, 0x1fb, 0x267, m_targetId, 0);
        }
        return 4;
    }
    switch (m_state) {
    case 1:
        return 1;
    case 4:
        if (m_timer < 0.0) {
            m_timer = m_object->m_owner->m_world->m_worldTimeDeltaSeconds + m_timer;
            if (m_timer > 0.0) {
                m_timer = 0.0f;
                if (target != NULL)
                    setState(4);
                else
                    setState(8);
            }
            return 0;
        }
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
            setState(6);
            return 0;
        case 3:
        case 4:
            m_timer = -0.5f;
            return 0;
        case 5:
            setTarget(NULL);
            setState(8);
            return 0;
        }
        return 0;
    case 6:
        if (target == NULL) {
            setState(8);
            return 0;
        }
        if (!m_object->withinRangeOf(target, 0.25f)) {
            setState(4);
            return 0;
        }
        if (static_cast<RGE_Moving_Object *>(m_object)->turnToward(m_target, 0.0f, 0.0f))
            setState(100);
        return 0;
    case 8:
        if (m_timer < 0.0) {
            m_timer = m_object->m_owner->m_world->m_worldTimeDeltaSeconds + m_timer;
            if (m_timer > 0.0) {
                m_timer = 0.0f;
                setState(8);
            }
            return 0;
        }
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
            if (m_target2 != NULL)
                setState(0x65);
            else
                setState(8);
            return 0;
        case 3:
        case 4:
        case 5:
            m_timer = -0.5f;
            return 0;
        }
        return 0;
    case 0xb:
        if (m_timer < 0.0) {
            m_timer = m_object->m_owner->m_world->m_worldTimeDeltaSeconds + m_timer;
            if (m_timer > 0.0) {
                m_timer = 0.0f;
                if (target != NULL)
                    setState(4);
                else
                    setState(2);
            }
            return 0;
        }
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
        case 5:
            setState(2);
            return 0;
        case 3:
        case 4:
            m_timer = -0.5f;
            return 0;
        }
        return 0;
    case 0xd: {
        RGE_Static_Object *unit = m_object;
        unit->notify(unit->m_id, unit->m_id, 0x1f9, 0x267, 0, 0);
        setState(2);
        return 3;
    }
    case 0x65:
        if (target != NULL)
            setState(4);
        else
            setState(2);
        return 0;
    }
    return 0;
}

// 0x4c65e0
// A new target: none, or not at work (its state not 2), to the place (0xb).
// The same while going to it (4, 6, 7): nothing. Its own of the master's
// first drop site: there (8). Anything else: to it (4). 1.
int TRIBE_Action_Trade::retarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (target == NULL || target->m_state != 2) {
        m_targetX = x;
        m_targetY = y;
        m_targetZ = z;
        setTarget(NULL);
        setState(0xb);
    }
    else if (target != m_target || (m_state != 4 && m_state != 6 && m_state != 7)) {
        if (target->m_owner == m_object->m_owner
            && target->m_master->m_id == static_cast<RGE_Master_Action_Object *>(m_object->m_master)->m_dropSite[0]) {
            setTarget2(target);
            setState(8);
            return 1;
        }
        setTarget(target);
        setState(4);
        return 1;
    }
    return 1;
}

// Slot 11: given up (2); 1 (the linker's one body of this form, 0x4a6200,
// act_tow.cpp).
int TRIBE_Action_Trade::stop()
{
    setState(2);
    return 1;
}
