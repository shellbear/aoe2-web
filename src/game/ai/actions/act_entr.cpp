// act_entr.cpp: RGE_Action_Enter (rgeactions.h; the file's name is
// provisional). Reconstructed but slot 5 (folded with the move's): the
// constructor, the destructor, the place to enter at (0x4a8e40), its
// message, the entering (0x4a9180) and slots 7, 10 and 23.

#include "game/ai/actions/rgeactions.h"

#include <math.h>

#include "game/ai/actions/act_list.h"
#include "game/game.h"
#include "game/world/worldplayer.h"
#include "game/world/worldplayerbase.h"
#include "actn_obj.h"
#include "m_s_obj.h"
#include "rgesound.h"
#include "terrain.h"
#include "stat_obj.h"
#include "t_b_obj.h"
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

// 0x4a8c20
RGE_Action_Enter::RGE_Action_Enter(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target)
    : RGE_Action(unit, 1)
{
    m_actionType = 3;
    m_canRetryMove = 1;
    m_task = task;
    if (target != NULL && target->m_master->m_masterType == 80
        && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
        target = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
    setTarget(target);
    findEntrance(&m_targetX, &m_targetY);
}

// 0x4a8cd0
RGE_Action_Enter::RGE_Action_Enter(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    if (*result) {
        m_actionType = 3;
        if (g_readVersion >= 9.92f)
            *result = stream->Read(&m_canRetryMove, 4);
        else
            m_canRetryMove = 1;
    }
}

// 0x4a8dc0, 0x4a8e10 (deleting)
RGE_Action_Enter::~RGE_Action_Enter()
{
}

// 0x4a8e40
int RGE_Action_Enter::findEntrance(float *x, float *y)
{
    if (m_target == NULL)
        return 0;
    if (!m_target->hasRoomFor(m_object) || m_target->getSpeed() <= 0.0f) {
        *x = m_target->m_x;
        *y = m_target->m_y;
        return 0;
    }
    if (m_target->getActionState() == 2 || m_target->getActionState() == 0) {
        if (m_target->hasRoomFor(m_object) == 1) {
            int from[2];
            int to[2];
            int found[2];
            from[0] = (int)m_object->m_x;
            from[1] = (int)m_object->m_y;
            to[0] = (int)m_target->m_x;
            to[1] = (int)m_target->m_y;
            if (m_object->findBeachTileOnLine(from, to, found, 1) == 1) {
                *x = (float)found[0] + 0.5f;
                *y = (float)found[1] + 0.5f;
                return 1;
            }
            if (getTerrainAt(m_object->m_x, m_object->m_y)->isBeach() && m_target->getActionState() != 11
                && m_target->getActionState() != 4 && m_target->getActionState() != 3) {
                *x = (float)floor(m_object->m_x) + 0.5f;
                *y = (float)floor(m_object->m_y) + 0.5f;
                return 1;
            }
            *x = m_target->m_x;
            *y = m_target->m_y;
            return 0;
        }
    }
    short master = m_target->m_master->m_id;
    if (master == 0x1a6 || master == 0x224 || master == 0x23) {
        *x = -1.0f;
        *y = -1.0f;
        return 0;
    }
    if (m_target->getActionState() == 11 || m_target->getActionState() == 4 || m_target->getActionState() == 3) {
        *x = static_cast<RGE_Action_Object *>(m_target)->m_actions->getAction()->getTargetX();
        *y = static_cast<RGE_Action_Object *>(m_target)->m_actions->getAction()->getTargetY();
        return 0;
    }
    *x = m_target->m_x;
    *y = m_target->m_y;
    return 0;
}

// 0x4a90e0
// 0.936: the same tests, messages and arguments in order; the compiler
// merges the pushes of the player's index differently (layout only, two
// attempts; a message to the player, the 0.90 bar).
void RGE_Action_Enter::showCannotEnter()
{
    int message;
    RGE_Master_Static_Object *master = m_target->m_master;
    if (master->m_masterType == 80) {
        message = 0xbf9;
    } else {
        short id = master->m_id;
        if (id != 0x23 && id != 0x224) {
            if (id == 0x451)
                g_game->showPlayerMessage(0xeb1, WorldPlayerIndexIncludingGaia(m_object->m_owner->m_index));
            else
                g_game->showPlayerMessage(0xbfa, WorldPlayerIndexIncludingGaia(m_object->m_owner->m_index));
            return;
        }
        message = 0xbfd;
    }
    g_game->showPlayerMessage(message, WorldPlayerIndexIncludingGaia(m_object->m_owner->m_index));
}

// 0x4a9180
// The unit goes in. A villager (class 4) bringing something to a
// building (class 'P', not of class 0x34 nor master 0x52 or 0x46) drops
// it off first when it is food, wood, stone or gold (0 to 3, 0x38;
// 15 to 17 count as food): the amount rounded, added to its owner's
// attribute as collected, its owner told (slot 17), and the unit made
// empty (slot 35). A building at a fifth of its hit points or below
// does not take it: the message 0xbeb to its owner, and the notice
// 0x1f9 to itself unless +0x3c is set; failed (0xd, 0). Otherwise the
// unit enters (slot 57) unless the target is carried itself; once in, a
// building's sound 408 played where it is heard, a Gaia target taken by
// the unit's owner, the notice 0x1fa unless +0x3c is set, done (1) and,
// for a selected unit when the viewed player selects nothing, the target
// selected (1). Not in: the message that it cannot, no target, failed
// (0xd, 0).
int RGE_Action_Enter::enter()
{
    RGE_Static_Object *unit = m_object;
    if (unit->m_master->m_objectClass == 4) {
        RGE_Master_Static_Object *master = m_target->m_master;
        if (master->m_objectClass != 0x34 && master->m_id != 0x52 && master->m_id != 0x46
            && unit->m_heldAmount > 0.0f && master->m_masterType == 80) {
            short attribute = unit->m_heldAttribute;
            if (attribute == 0xf || attribute == 0x10 || attribute == 0x11) {
                attribute = 0;
            } else if (attribute != 0 && attribute != 1 && attribute != 2 && attribute != 3
                       && attribute != 0x38) {
                goto dropped;
            }
            unit->m_heldAmount = (float)(int)(unit->m_heldAmount + 0.5f);
            m_object->m_owner->setAttribute(attribute, m_object->m_heldAmount, 1);
            m_object->m_owner->resourceDroppedOff(m_object->m_id, attribute, (int)m_object->m_heldAmount);
            m_object->setHeldAttributeAndAmount(-1, 0.0f);
        }
    }
dropped:
    RGE_Static_Object *target = m_target;
    if (target->m_master->m_masterType == 80
        && target->m_hitPoints <= (float)target->m_master->m_hitPoints * 0.2f) {
        g_game->showPlayerMessage(0xbeb, WorldPlayerIndexIncludingGaia(m_object->m_owner->m_index));
        if (!m_subActionValue)
            m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 0x269, 0, 0);
    } else {
        char selected = m_object->m_selectionFlags;
        if (target->m_carrier == NULL)
            m_object->enterCarrier(target, 0);
        if (m_object->m_carrier != NULL) {
            int pan;
            int volume;
            if (m_target->m_master->m_masterType == 80 && m_object->getSoundPlace(&pan, &volume)) {
                RGE_Sound *sound = static_cast<RGE_Sound *>(m_object->m_owner->m_world->m_sounds[408].pointer);
                if (sound != NULL)
                    sound->play(2, pan, volume, -1, -1);
            }
            if (m_target->m_owner->m_index == 0)
                m_target->changeOwner(m_object->m_owner);
            if (!m_subActionValue)
                m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 0x269, 0, 0);
            setState(1);
            if (selected & 1) {
                WorldPlayerBase *viewed = g_game->getViewedPlayer();
                if (viewed->m_selectionCount == 0)
                    viewed->addToSelection(m_target, 1);
            }
            return 1;
        }
        showCannotEnter();
        setTarget(NULL);
    }
    setState(0xd);
    return 0;
}

// 0x4a9410
void RGE_Action_Enter::onMadeFirst(unsigned char unk)
{
    if (m_object->m_carrier != NULL) {
        setState(0xd);
        return;
    }
    if (m_target != NULL && !m_target->hasRoomFor(m_object)) {
        showCannotEnter();
        setState(0xb);
        return;
    }
    setState(4);
}

// 0x4a9460
// The action into a saved game: the action's, then +0x40. The linker kept
// this one body for the saves of the same form (Make, Move_To, and
// TRIBE's Build, Gather, Housing, Unit_Transform).
Result RGE_Action_Enter::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(&m_canRetryMove, 4));
    return Result();
}

// 0x4a9620
// Any state: the moves under way given up. Done or failed (1, 0xd, 0xe):
// standing, and the notice 0x1f9 to itself unless +0x3c is set. Waiting
// (2): a second's wait, standing. Going to the target (4): one that will
// not take the unit, the message and to it again (0xb); one in reach
// (its task's work range, squared) that it enters, done (1); else a move
// to it: to a building itself, to another's entrance (to the target
// itself without one), the target told to stop there or at the unit
// (slot 96) for an entrance found (1, 2). To it again (0xb): a move to
// its entrance. A move not made: failed (0xd).
void RGE_Action_Enter::setState(unsigned char state)
{
    m_subActions->removeAll();
    m_state = state;
    RGE_Action *move;
    switch (state) {
    case 0xb:
        findEntrance(&m_targetX, &m_targetY);
        move = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, 0.0f, m_task->m_movingSprite);
        if (move == NULL)
            break;
        move->setSubActionValue(1);
        move->m_targetMovedState = 2;
        m_subActions->addAction(move);
        return;
    case 4: {
        int building = 0;
        if (m_target != NULL) {
            building = m_target->m_master->m_masterType == 80;
            if (!m_target->hasRoomFor(m_object)) {
                showCannotEnter();
                setState(0xb);
                return;
            }
        }
        if (m_target != NULL
            && m_object->distance_squared_to(m_target) <= m_task->m_workRange * m_task->m_workRange
            && enter()) {
            setState(1);
            return;
        }
        int entrance = 0;
        if (building) {
            move = new RGE_Action_Move_To(m_object, m_target, m_task->m_workRange, m_task->m_movingSprite);
        } else {
            entrance = findEntrance(&m_targetX, &m_targetY);
            if (m_targetX < 0.0f || m_targetY < 0.0f)
                move = new RGE_Action_Move_To(m_object, m_target, 0.0f, m_task->m_movingSprite);
            else
                move = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, 0.0f,
                                              m_task->m_movingSprite);
        }
        if (move == NULL)
            break;
        move->setSubActionValue(1);
        move->m_targetMovedState = 2;
        m_subActions->addAction(move);
        if (!building && m_target != NULL) {
            if (entrance == 1) {
                m_target->moveToPlace(m_targetX, m_targetY, m_target->m_z, 0.0f, 1, 0);
                return;
            }
            if (entrance == 2) {
                m_target->moveToPlace(m_object->m_x, m_object->m_y, m_target->m_z, 0.0f, 1, 0);
                return;
            }
        }
        return;
    }
    case 2:
        m_timer = 1.0f;
        m_object->new_sprite(m_object->m_master->m_standingSprite);
        return;
    case 1:
    case 0xd:
    case 0xe:
        if (m_subActions != NULL)
            m_subActions->removeAll();
        m_object->new_sprite(m_object->m_master->m_standingSprite);
        if (!m_subActionValue)
            m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 0x269, 0, 0);
    default:
        return;
    }
    setState(0xd);
}

// 0x4a9a80
// First, a target gone, past alive (its state 3 or above) or another's
// (not Gaia's) the unit's owner is not allied with: let go, to it again
// (0xb); a second target gone: let go; a target that will not take the
// unit: let go, to it again. Then by state: done (1, 1); waiting (2):
// the wait counted down by the world's turn, then to the target (4);
// going to it (4), the target still there: the move over (1, 2), into
// it (1) when in reach and it enters, else waiting (2); the move failed
// (3): to it once more (4) the first time (+0x40), else waiting (2); its
// target moved (4, 5) or the target gone: let go, to it again (0xb). To
// it again (0xb): the move over or failed (1 to 3), done (1). Failed
// (0xd): 3. Else 0.
char RGE_Action_Enter::update()
{
    if ((m_targetId != -1 && m_object->m_owner->m_world->getObject(m_targetId) == NULL)
        || (m_target != NULL
            && (m_target->m_state >= 3
                || (!m_object->m_owner->isAlly(WorldPlayerIndexIncludingGaia(m_target->m_owner->m_index))
                    && m_target->m_owner->m_index != 0)))) {
        setTarget(NULL);
        setState(0xb);
    }
    if (m_target2Id != -1 && m_object->m_owner->m_world->getObject(m_target2Id) == NULL)
        setTarget2(NULL);
    if (m_target != NULL && !m_target->hasRoomFor(m_object)) {
        setTarget(NULL);
        setState(0xb);
    }
    switch (m_state) {
    case 1:
        return 1;
    case 2:
        m_timer = m_timer - m_object->m_owner->m_world->m_worldTimeDeltaSeconds;
        if (m_timer <= 0.0f)
            setState(4);
        break;
    case 4:
        if (m_target != NULL && !m_target->isDead()) {
            switch ((unsigned char)m_subActions->update()) {
            case 1:
            case 2:
                if (m_object->distance_squared_to(m_target) <= m_task->m_workRange * m_task->m_workRange) {
                    if (enter())
                        setState(1);
                    else
                        setState(2);
                    return 0;
                }
                setState(2);
                return 0;
            case 3:
                if (m_canRetryMove == 1) {
                    m_canRetryMove = 0;
                    setState(4);
                    return 0;
                }
                setState(2);
                return 0;
            case 4:
            case 5:
                break;
            default:
                return 0;
            }
        }
        setTarget(NULL);
        setState(0xb);
        return 0;
    case 0xb:
        switch (m_subActions->update()) {
        case 1:
        case 2:
        case 3:
            setState(1);
        }
        break;
    case 0xd:
        return 3;
    }
    return 0;
}
