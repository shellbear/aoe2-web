// act_gath.cpp: RGE_Action_Gather (rgeactions.h). Reconstructed but the
// save (slot 5, deferred) and the farm's reseeding (0x4aa660): the
// constructors, the destructor out of line, slots 7, 10, 12, 13 and 23,
// the sprites, and whether a master is a farm's (0x4aa9c0).

#include "keptoutofline.h"
#include "game/ai/actions/rgeactions.h"

#include <math.h>

#include "game/ai/actions/act_list.h"
#include "game/ai/unitaimodule.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/world/worldplayer.h"
#include "game/world/worldplayerbase.h"
#include "actn_obj.h"
#include "m_s_obj.h"
#include "map.h"
#include "masterobject.h"
#include "move_obj.h"
#include "obj_list.h"
#include "rgesound.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "t_c_obj.h"
#include "task.h"
#include "terrain.h"
#include "tmasterobject.h"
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

// 0x4aa0d0
RGE_Action_Gather::RGE_Action_Gather(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z)
    : RGE_Action(unit, 1)
{
    m_targetX = x;
    m_targetY = y;
    m_actionType = 5;
    m_task = task;
    m_targetZ = z;
    m_targetType = -1;
    m_farmX = -1.0f;
    m_farmY = -1.0f;
    m_numberStops = 1;
    m_currentStop = 0;
    m_timePerStop = 0.0f;
    m_timeAtCurrentStop = 0.0f;
    m_lastStopX = 0;
    m_lastStopY = 0;
    m_isGathering = 0;
}

// 0x4aa190
// same 0.978: the stop's time is computed with the same operations; the
// compiler schedules the store of +0x4c and the loads of the product
// otherwise.
RGE_Action_Gather::RGE_Action_Gather(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target)
    : RGE_Action(unit, 1)
{
    m_actionType = 5;
    m_targetType = -1;
    m_task = task;
    setTarget(target);
    if (target != NULL) {
        m_targetX = target->m_x;
        m_targetY = target->m_y;
        m_targetZ = target->m_z;
        m_targetType = target->m_master->m_objectClass;
        short id = target->m_master->m_id;
        if (id == 0x32 || id == 0x4a3) {
            m_farmX = m_targetX;
            m_farmY = m_targetY;
        }
    }
    m_numberStops = 1;
    m_currentStop = 0;
    m_timePerStop = 0.0f;
    m_timeAtCurrentStop = 0.0f;
    m_lastStopX = 0;
    m_lastStopY = 0;
    m_isGathering = 0;
    if (m_task != NULL && m_targetType == 0x31) {
        float multiplier = 1.0f;
        m_numberStops = 4;
        m_currentStop = 0;
        if (m_task->m_resourceMultiplier != -1)
            multiplier = m_object->m_owner->m_attributes[m_task->m_resourceMultiplier];
        RGE_Master_Action_Object *master = (RGE_Master_Action_Object *)m_object->m_master;
        m_timeAtCurrentStop = 0.0f;
        m_timePerStop =
            (float)master->m_attributeMaxAmount * multiplier / (master->m_workRate * m_task->m_workValue1) / 4.0f;
    }
}

// 0x4aa600 (deleting)
// The scalar deleting destructor of the compiler's destructor (implicit).
KEPT_OUT_OF_LINE_CALLED(RGE_Action_Gather::~RGE_Action_Gather);

// 0x4aa2f0
RGE_Action_Gather::RGE_Action_Gather(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    if (!*result)
        return;
    m_actionType = 5;
    *result = stream->Read(&m_targetType, 4);
    if (result->failure)
        return;
    if (g_readVersion >= 9.01f) {
        *result = stream->Read(&m_numberStops, 1);
        if (result->failure)
            return;
        *result = stream->Read(&m_currentStop, 1);
        if (result->failure)
            return;
        *result = stream->Read(&m_timePerStop, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_timeAtCurrentStop, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_lastStopX, 1);
        if (result->failure)
            return;
        *result = stream->Read(&m_lastStopY, 1);
        if (result->failure)
            return;
    }
    if (g_readVersion >= 11.57f) {
        *result = stream->Read(&m_farmX, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_farmY, 4);
        if (result->failure)
            return;
    } else {
        m_farmX = -1.0f;
        m_farmY = -1.0f;
    }
    m_isGathering = 0;
    if (m_state == 7 || m_state == 8)
        m_isGathering = 1;
}

// 0x4aa660
int RGE_Action_Gather::reseedFarm()
{
    WorldPlayer *owner = static_cast<WorldPlayer *>(m_object->m_owner);
    if (owner->getFarmQueueCount() < 1 || m_farmX == -1.0f)
        return 0;
    unsigned char terrainId = owner->m_world->m_map->terrainAt((unsigned short)(int)m_farmX,
                                                              (unsigned short)(int)m_farmY);
    Terrain *terrain = g_terrains[terrainId].pointer;
    int master = terrain->isRiceFarm() || terrain->isBog() ? 0x4a3 : 0x32;
    owner = static_cast<WorldPlayer *>(m_object->m_owner);
    TRIBE_Master_Building_Object *farm =
        static_cast<TRIBE_Master_Building_Object *>(owner->m_masterObjects[master]);
    int obstacle;
    if (farm->checkPlacement(owner, m_farmX, m_farmY, &obstacle, 1, 1, 1, 1, 1, 1, NULL, 0))
        return 0;
    RGE_Static_Object *made = farm->make_new_building(m_object->m_owner, m_farmX, m_farmY, 0.0f, -1);
    if (made == NULL)
        return 0;
    static_cast<WorldPlayer *>(m_object->m_owner)->takeQueuedFarm();
    m_object->clearNumbers();
    m_object->interactWith(made, m_farmX, m_farmY, 0.0f);
    return 1;
}

// 0x4aa7e0
// The unit made to hold the task's resource (what it holds kept when both
// are food: 0, 0xf, 0x10, 0x11; nothing otherwise). A farm (class 0x31)
// someone else works too: to the place (11), the target let go. Made
// first with a target: one of its own player's that is (or is an annex of)
// a drop site of the unit's while it holds something: to drop off there
// (8, the target the second one); else to the target (4). Stopped (3)
// otherwise.
// 0.984 with the held amount's call made in
// each branch, nothing kept first (lever u: the executable stores 0 or the
// amount into the argument's slot and shares the call); left: it calls the
// slot through memory where this build loads it into a register.
void RGE_Action_Gather::onMadeFirst(unsigned char first)
{
    short resource = m_task->m_resourceIn;
    RGE_Static_Object *unit;
    bool keep;
    if (resource == 0 || resource == 0x10 || resource == 0x11 || resource == 0xf) {
        unit = m_object;
        short held = unit->m_heldAttribute;
        keep = held == 0 || held == 0x10 || held == 0x11 || held == 0xf;
    }
    else {
        unit = m_object;
        keep = false;
    }
    if (unit->m_heldAttribute != resource) {
        if (!keep)
            unit->setHeldAttributeAndAmount(resource, 0.0f);
        else
            unit->setHeldAttributeAndAmount(resource, unit->m_heldAmount);
    }
    if (m_targetType == 0x31 && m_target != NULL && m_target->m_workerCount > 1) {
        setState(0xb);
        setTarget(NULL);
        return;
    }
    if (first && m_target != NULL) {
        RGE_Static_Object *target = m_target;
        RGE_Static_Object *building = target;
        if (target->m_master->m_masterType == 80 && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
            building = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
        RGE_Static_Object *gatherer = m_object;
        if (target->m_owner == gatherer->m_owner) {
            short master = building->m_master->m_id;
            RGE_Master_Action_Object *gathererMaster = static_cast<RGE_Master_Action_Object *>(gatherer->m_master);
            if ((master == gathererMaster->m_dropSite[0] || master == gathererMaster->m_dropSite[1])
                && gatherer->m_heldAmount > 0.0f) {
                setTarget2(target);
                setTarget(NULL);
                m_targetX = -1.0f;
                m_targetY = -1.0f;
                m_targetZ = -1.0f;
                setState(8);
                return;
            }
        }
        setState(4);
        return;
    }
    setState(3);
}

// 0x4aa940
// The sprite to walk with: the task's carrying one while the unit holds
// some of the task's resource, else the task's moving one.
RGE_Sprite *RGE_Action_Gather::getMoveSprite()
{
    RGE_Task *task = m_task;
    if (task->m_resourceIn != -1 && m_object->m_heldAttribute == task->m_resourceIn
        && (int)m_object->m_heldAmount > 0.0f && task->m_carryingSprite != NULL)
        return task->m_carryingSprite;
    return task->m_movingSprite;
}

// 0x4aa980
// The sprite to stand with: the task's carrying one while the unit holds
// some of the task's resource, else the master's standing one.
RGE_Sprite *RGE_Action_Gather::getIdleSprite()
{
    RGE_Task *task = m_task;
    if (task->m_resourceIn != -1 && task->m_resourceIn == m_object->m_heldAttribute
        && (int)m_object->m_heldAmount > 0.0f && task->m_carryingSprite != NULL)
        return task->m_carryingSprite;
    return m_object->m_master->m_standingSprite;
}

// 0x4aa9c0 (__cdecl; declared in Decomp/Placeholders.h, its callers in
// four files keep the placeholder's name for now)
bool FUN_004aa9c0(int id)
{
    return id == 0x32 || id == 0x4a3;
}

// 0x4aa9e0
// A new target for the gathering under way: one of the unit's own player's
// that is (or is an annex of) one of its drop sites while it holds
// something, to drop off there (8; nothing new when already on the way to
// it); else to the place (0xf), the target let go. 1.
int RGE_Action_Gather::offerTarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (target != NULL) {
        RGE_Static_Object *building = target;
        if (target->m_master->m_masterType == 80 && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
            building = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
        RGE_Static_Object *unit = m_object;
        if (target->m_owner == unit->m_owner) {
            short master = building->m_master->m_id;
            RGE_Master_Action_Object *unitMaster = static_cast<RGE_Master_Action_Object *>(unit->m_master);
            if ((master == unitMaster->m_dropSite[0] || master == unitMaster->m_dropSite[1]) && unit->m_heldAmount > 0.0f) {
                if (target == m_target2 && m_state == 8)
                    return 1;
                setTarget(NULL);
                m_targetX = -1.0f;
                m_targetY = -1.0f;
                m_targetZ = -1.0f;
                setTarget2(target);
                setState(8);
                return 1;
            }
        }
    }
    m_targetX = x;
    m_targetY = y;
    m_targetZ = z;
    setTarget(NULL);
    setState(0xf);
    return 1;
}

// 0x4aaac0
// The action's, then the target's class, the stops and their times, the
// farm tile last walked to and the farm's place.
Result RGE_Action_Gather::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(&m_targetType, 4));
    RESULT_CHECK(stream->Write(&m_numberStops, 1));
    RESULT_CHECK(stream->Write(&m_currentStop, 1));
    RESULT_CHECK(stream->Write(&m_timePerStop, 4));
    RESULT_CHECK(stream->Write(&m_timeAtCurrentStop, 4));
    RESULT_CHECK(stream->Write(&m_lastStopX, 1));
    RESULT_CHECK(stream->Write(&m_lastStopY, 1));
    RESULT_CHECK(stream->Write(&m_farmX, 4));
    RESULT_CHECK(stream->Write(&m_farmY, 4));
    return Result("", 0);
}

// 0x4aaea0
// Any state: the moves under way given up. Done or failed (1, 0xd, 0xe):
// standing. Given up (2): standing, the targets and the place let go.
// Stopped (3) and stopped for good (0xf3): the unit's notice 0x202 to
// itself (0x261) with the target's class and the drop site it would use
// (the second target's, else the nearest built one of its master's drop
// sites, -1 without any), its timer -10 (3) or -1 (0xf3). To the place
// (0xb, 0xf, 0xf2): a move there in the task's range. To the target (4):
// its place kept; a move to it, or (for a farm worked in stops, in a
// single player game) to a tile of it other than the last one, drawn up to
// ten times. Working (6): a farm of another player's (unless the game mode
// is 7 and it is being worked) made the unit's player's, or done (1) when
// its +0x250 is down to 0. Gathering (7): what the unit holds kept or emptied,
// the task's working sprite and its gathering sound. To drop off (8): with
// nothing held, the target let go when it is empty and not a farm the unit
// works again (its slot 86), and stopped (3); else to the second target
// or the nearest drop site (one the unit can reach first), failed (0xd)
// with the notice 0x203 when there is none. A move made is the only
// sub-action; failed (0xd) when none is made.
void RGE_Action_Gather::setState(unsigned char state)
{
    m_subActions->removeAll();
    m_state = state;
    switch (state) {
    case 3: {
        RGE_Static_Object *unit = m_object;
        int dropSite;
        if (m_target2 != NULL)
            dropSite = m_target2->m_id;
        else {
            RGE_Master_Action_Object *master = static_cast<RGE_Master_Action_Object *>(unit->m_master);
            if (master->m_dropSite[0] == -1)
                dropSite = -1;
            else {
                RGE_Static_Object *site = unit->m_owner->m_objects->findObject(
                    master->m_dropSite[0], master->m_dropSite[1], unit->m_x, unit->m_y, 1, 2, unit);
                unit = m_object;
                if (site != NULL) {
                    unit->notify(unit->m_id, unit->m_id, 0x202, 0x261, m_targetType, site->m_id);
                    m_timer = -10.0f;
                    break;
                }
                dropSite = 0;
            }
        }
        unit->notify(unit->m_id, unit->m_id, 0x202, 0x261, m_targetType, dropSite);
        m_timer = -10.0f;
        break;
    }
    case 0xf3: {
        RGE_Static_Object *unit = m_object;
        int dropSite;
        if (m_target2 != NULL)
            dropSite = m_target2->m_id;
        else {
            RGE_Master_Action_Object *master = static_cast<RGE_Master_Action_Object *>(unit->m_master);
            if (master->m_dropSite[0] == -1)
                dropSite = -1;
            else {
                RGE_Static_Object *site = unit->m_owner->m_objects->findObject(
                    master->m_dropSite[0], master->m_dropSite[1], unit->m_x, unit->m_y, 1, 2, unit);
                unit = m_object;
                if (site != NULL) {
                    unit->notify(unit->m_id, unit->m_id, 0x202, 0x261, m_targetType, site->m_id);
                    m_timer = -1.0f;
                    break;
                }
                dropSite = 0;
            }
        }
        unit->notify(unit->m_id, unit->m_id, 0x202, 0x261, m_targetType, dropSite);
        m_timer = -1.0f;
        break;
    }
    case 2:
        m_timer = 0.0f;
        m_object->new_sprite(getIdleSprite());
        setTarget(NULL);
        setTarget2(NULL);
        m_targetX = -1.0f;
        m_targetY = -1.0f;
        m_targetZ = -1.0f;
        return;
    case 0xb:
    case 0xf:
    case 0xf2: {
        m_timer = 0.0f;
        RGE_Action *move = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, m_task->m_workRange,
                                                  getMoveSprite());
        if (move == NULL) {
            setState(0xd);
            return;
        }
        move->setSubActionValue(1);
        m_subActions->addAction(move);
        return;
    }
    case 4: {
        RGE_Static_Object *target = m_target;
        m_timer = 0.0f;
        if (target == NULL) {
            setState(0xd);
            return;
        }
        m_targetX = target->m_x;
        m_targetY = target->m_y;
        m_targetZ = target->m_z;
        RGE_Action *move;
        if (m_numberStops == 1 || g_game->instant_work != 0) {
            move = new RGE_Action_Move_To(m_object, m_target, m_task->m_workRange, getMoveSprite());
        }
        else {
            RGE_Master_Static_Object *master = target->m_master;
            int top = (int)(m_targetY - master->m_radiusY);
            int left = (int)(m_targetX - master->m_radiusX);
            int width = (int)(master->m_radiusX * 2.0f);
            int height = (int)(master->m_radiusY * 2.0f);
            if (width == 0 || height == 0) {
                width = 1;
                height = 1;
            }
            int x = m_lastStopX;
            int y = m_lastStopY;
            for (int tries = 0; tries < 10; tries++) {
                if (x != m_lastStopX || y != m_lastStopY)
                    break;
                x = debug_rand(__FILE__, 0x1d4) % width + left;
                y = debug_rand(__FILE__, 0x1d5) % height + top;
            }
            m_lastStopX = (unsigned char)x;
            m_lastStopY = (unsigned char)y;
            move = new RGE_Action_Move_To(m_object, (float)x, (float)y, m_targetZ, m_task->m_workRange,
                                          getMoveSprite());
        }
        if (move == NULL) {
            setState(0xd);
            return;
        }
        move->setSubActionValue(1);
        m_subActions->addAction(move);
        return;
    }
    case 6: {
        bool capture = m_target != NULL && m_target->m_master->m_objectClass == 0x31
                       && m_target->m_owner != m_object->m_owner
                       && !(g_game->getGameOptions().pointer->mGameMode == 7 && m_target->m_workerCount != 0);
        if (capture) {
            if (static_cast<TRIBE_Building_Object *>(m_target)->m_buildPoints <= 0.0f) {
                setState(1);
                return;
            }
            m_target->changeOwner(m_object->m_owner);
        }
        m_timer = 0.0f;
        m_object->new_sprite(getMoveSprite());
        return;
    }
    case 7: {
        RGE_Task *task = m_task;
        m_isGathering = 1;
        m_timer = 0.0f;
        short resource = task->m_resourceIn;
        RGE_Static_Object *unit;
        bool keep;
        if (resource == 0 || resource == 0x10 || resource == 0x11 || resource == 0xf) {
            unit = m_object;
            short held = unit->m_heldAttribute;
            keep = held == 0 || held == 0x10 || held == 0x11 || held == 0xf;
        }
        else {
            unit = m_object;
            keep = false;
        }
        if (unit->m_heldAttribute != resource && !keep)
            unit->setHeldAttributeAndAmount(resource, 0.0f);
        m_object->new_sprite(m_task->m_proceedingSprite);
        if (m_task->m_gatherSound != NULL) {
            m_task->m_gatherSound->play(1, 0, 0, -1, -1);
            return;
        }
        return;
    }
    case 8: {
        RGE_Static_Object *unit = m_object;
        m_currentStop = 0;
        if (unit->m_heldAmount > 0.0f) {
            if (m_target2 == NULL) {
                if (static_cast<RGE_Master_Action_Object *>(unit->m_master)->m_dropSite[0] != -1) {
                    if (unit->vfunc_88() == 1) {
                        RGE_Static_Object *gatherer = m_object;
                        RGE_Master_Action_Object *master = static_cast<RGE_Master_Action_Object *>(gatherer->m_master);
                        setTarget2(gatherer->m_owner->m_objects->findObject(
                            master->m_dropSite[0], master->m_dropSite[1], gatherer->m_x, gatherer->m_y, 1, 2, gatherer));
                    }
                    if (m_target2 == NULL) {
                        RGE_Static_Object *gatherer = m_object;
                        RGE_Master_Action_Object *master = static_cast<RGE_Master_Action_Object *>(gatherer->m_master);
                        setTarget2(gatherer->m_owner->m_objects->findObject(
                            master->m_dropSite[0], master->m_dropSite[1], gatherer->m_x, gatherer->m_y, 1, 2, NULL));
                    }
                }
                else
                    setTarget2(NULL);
                if (m_target2 == NULL) {
                    RGE_Static_Object *gatherer = m_object;
                    gatherer->notify(gatherer->m_id, gatherer->m_id, 0x203, 0x261, 0, 0);
                    setState(0xd);
                    return;
                }
            }
            RGE_Action *move = new RGE_Action_Move_To(m_object, m_target2, m_task->m_workRange, getMoveSprite());
            if (move == NULL) {
                setState(0xd);
                return;
            }
            move->setSubActionValue(1);
            m_subActions->addAction(move);
            return;
        }
        if (m_target != NULL && m_target->m_heldAmount <= 0.0f && !unit->vfunc_86(m_target->m_master->m_id))
            setTarget(NULL);
        setState(3);
        return;
    }
    case 1:
    case 0xd:
    case 0xe:
        m_timer = 0.0f;
        break;
    default:
        return;
    }
    m_object->new_sprite(getIdleSprite());
}

// 0x4ab7b0
// 0.983, layout only (two attempts): in state 3 the executable
// pushes the second target's id and jumps into the -1 call (one call, its
// tails merged); one call with `m_target2 != NULL ? id : -1` under
// `m_target2 != NULL || drop site == -1`, or the drop site's block first,
// both lay the call after the drop site's (0.980). Same calls and tests.
// The targets let go once gone (a farm's place forgotten when it goes and
// its +0x1d8 is set), then by state: 1 (done): 1. 3 (stopped) tells the
// unit's AI again, every 10 s, the target's class and its drop site. 0xf3
// (stopped for good) waits out its pause, then gives up (2), or to the
// place (0xf2) after gathering. 4 (to the target): without one, to drop off
// (8) while it holds anything, else stopped; a pause waited out (then to it
// again, or to its place for a farm worked in one stop); there, at work
// (6); failed, a computer's unit fails (13), another stands still 3 s;
// stopped, to the place (11). 6: a farm (or master 199) not made yet, or
// worked by others, stops; within reach of the target, gathering (7)
// while it holds anything (or is a farm the unit works again: slot 86),
// else let go (to drop off, then stopped). 7 (gathering): a farm's stops
// walked in turn; each turn the unit's work rate times the task's and the
// time step (all of it under the game's option +0x5d8), times the
// player's multiplier for the resource, taken from the target up to what
// the unit carries (its master's +0x84); full, or the target empty and not
// one to work again, to the drop site (8). 8: after a pause, to a drop
// site again; there (within 1), its sound, a relic's gold counted, the
// resource given to the player (and its AI told: slot 17), nothing held;
// then to the target (4), or the next one the unit's AI finds (slot 16),
// or to the place, or done. 0xb, 0xf, 0xf2 (to the place): done there
// (0xf2: a farm reseeded from the mill's queue, and the game told), or
// failed for a computer's unit. 13 (failed): the AI told (0x1f9), 3.
char RGE_Action_Gather::update()
{
    if (m_targetId != -1 && m_object->m_owner->m_world->getObject(m_targetId) == NULL)
        setTarget(NULL);
    if (m_target2Id != -1 && m_object->m_owner->m_world->getObject(m_target2Id) == NULL)
        setTarget2(NULL);
    RGE_Static_Object *target = m_target;
    if (target != NULL && target->m_state >= 7) {
        short master = target->m_master->m_id;
        if ((master == 0x32 || master == 0x4a3) && static_cast<TRIBE_Combat_Object *>(target)->m_removedByOwner != 0)
            m_farmX = -1.0f;
        setTarget(NULL);
    }
    if (m_target2 != NULL && m_target2->m_state >= 7)
        setTarget2(NULL);
    switch (m_state) {
    case 3: {
        if (!(m_timer < 0.0))
            return 0;
        RGE_Static_Object *unit = m_object;
        m_timer = unit->m_owner->m_world->m_worldTimeDeltaSeconds + m_timer;
        if (!(m_timer > 0.0))
            return 0;
        m_timer = -10.0f;
        if (m_target2 != NULL) {
            unit->notify(unit->m_id, unit->m_id, 0x202, 0x261, m_targetType, m_target2->m_id);
            return 0;
        }
        RGE_Master_Action_Object *master = static_cast<RGE_Master_Action_Object *>(unit->m_master);
        if (master->m_dropSite[0] == -1) {
            unit->notify(unit->m_id, unit->m_id, 0x202, 0x261, m_targetType, -1);
            return 0;
        }
        RGE_Static_Object *site = unit->m_owner->m_objects->findObject(master->m_dropSite[0], master->m_dropSite[1],
                                                                       unit->m_x, unit->m_y, 1, 2, unit);
        unit = m_object;
        if (site != NULL)
            unit->notify(unit->m_id, unit->m_id, 0x202, 0x261, m_targetType, site->m_id);
        else
            unit->notify(unit->m_id, unit->m_id, 0x202, 0x261, m_targetType, 0);
        return 0;
    }
    case 0xf3:
        if (!(m_timer < 0.0))
            return 0;
        m_timer = m_object->m_owner->m_world->m_worldTimeDeltaSeconds + m_timer;
        if (!(m_timer > 0.0))
            return 0;
        if (m_isGathering)
            setState(0xf2);
        else
            setState(2);
        return 0;
    case 0xb:
    case 0xf:
    case 0xf2:
        switch ((unsigned char)m_subActions->update()) {
        case 4:
            setTarget(NULL);
            if (m_state == 0xb)
                setState(0xb);
            else if (m_state == 0xf)
                setState(0xf);
            else
                setState(0xf2);
            return 0;
        case 3:
            if (m_state == 0xf2) {
                if (reseedFarm())
                    return 0;
                if (m_farmX != -1.0f)
                    g_game->notify(0x7f, m_object->m_owner->m_index, m_object->m_id, 0, 0);
            }
            if (m_object->m_owner->isComputer() == 1)
                setState(0xd);
            else if (m_state == 0xb)
                setState(3);
            else
                setState(2);
            return 0;
        case 1:
        case 2:
        case 5:
            if (m_state == 0xf2) {
                if (m_target != NULL && !m_target->isDead()) {
                    setState(6);
                    return 0;
                }
                if (reseedFarm())
                    return 0;
                if (m_farmX != -1.0f)
                    g_game->notify(0x7f, m_object->m_owner->m_index, m_object->m_id, 0, 0);
            }
            if (m_state == 0xb) {
                setState(3);
                return 0;
            }
            break;
        default:
            return 0;
        }
        goto done;
    case 4:
        if (m_target == NULL) {
            if (m_object->m_heldAmount > 0.0f) {
                setState(8);
                return 0;
            }
            goto stopped;
        }
        if (m_timer < 0.0) {
            m_timer = m_object->m_owner->m_world->m_worldTimeDeltaSeconds + m_timer;
            if (m_timer > 0.0f) {
                m_timer = 0.0f;
                if (m_numberStops > 1)
                    setState(4);
                else
                    setState(0xb);
            }
            return 0;
        }
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
            setState(6);
            return 0;
        case 3:
            if (m_object->m_owner->isComputer() == 1) {
                setState(0xd);
                return 0;
            }
            m_timer = -3.0f;
            static_cast<RGE_Moving_Object *>(m_object)->clearCurrentSpeed();
            return 0;
        case 4:
        case 5:
            setTarget(NULL);
            setState(0xb);
            return 0;
        }
        return 0;
    case 6: {
        target = m_target;
        if (target == NULL)
            goto noTarget;
        short master = target->m_master->m_id;
        if (FUN_004aa9c0(master) || master == 199) {
            if (target->m_state < 2) {
                setState(3);
                return 0;
            }
            if (target->m_workerCount > 1)
                goto stoppedForGood;
        }
        if (!static_cast<RGE_Moving_Object *>(m_object)->turnToward(target, 0.0f, 0.0f))
            return 0;
        if (!(0.0f >= m_target->m_heldAmount) || m_object->vfunc_86(m_target->m_master->m_id)) {
            setState(7);
            m_timeAtCurrentStop = 0.0f;
            return 0;
        }
        setTarget(NULL);
        if (m_object->m_heldAmount > 0.0f)
            setState(8);
        goto stopped;
    }
    case 7: {
        target = m_target;
        if (target == NULL)
            goto noTarget;
        if (m_numberStops > 1 && m_currentStop + 1 < m_numberStops && static_cast<BaseGame *>(g_game)->instant_work == 0) {
            m_timeAtCurrentStop = m_object->m_owner->m_world->m_worldTimeDeltaSeconds + m_timeAtCurrentStop;
            if (m_timeAtCurrentStop >= m_timePerStop) {
                m_currentStop++;
                setState(4);
                return 0;
            }
        }
        int unlimited = static_cast<BaseGame *>(g_game)->instant_work;
        RGE_Task *task = m_task;
        RGE_Static_Object *unit = m_object;
        float rate;
        if (unlimited)
            rate = target->m_heldAmount;
        else
            rate = static_cast<RGE_Master_Action_Object *>(unit->m_master)->m_workRate * task->m_workValue1
                   * unit->m_owner->m_world->m_worldTimeDeltaSeconds;
        // The executable's minss(held, rate): a held amount that is not a
        // number takes the rate (behaviour).
        float taken = target->m_heldAmount < rate ? target->m_heldAmount : rate;
        float multiplier;
        if (task->m_resourceMultiplier == -1
            || (multiplier = m_object->m_owner->m_attributes[task->m_resourceMultiplier]) <= 0.0f)
            multiplier = 1.0f;
        unit = m_object;
        float gained = multiplier * taken;
        int capacity = unit->m_master->m_attributeMaxAmount;
        if (unit->m_heldAmount + gained > (float)capacity) {
            if (!unlimited) {
                setState(8);
                return 0;
            }
            float over = unit->m_heldAmount + gained - (float)capacity;
            gained = gained - over;
            taken = taken - over / multiplier;
        }
        m_target->setHeldAmount(-taken, 1, 0);
        float left = m_target->m_heldAmount;
        if (left < 0.1f && left > 0.0f) {
            gained = left + 0.01f + gained;
            m_target->setHeldAmount(0.0f, 0, 0);
        }
        m_object->setHeldAmount(gained, 1, 0);
        left = (float)fabs(m_object->m_heldAmount - (float)capacity);
        if ((float)capacity > m_object->m_heldAmount && left < 0.1f && m_target->m_heldAmount >= left) {
            m_target->setHeldAmount(-left, 1, 0);
            m_object->setHeldAmount(left, 1, 0);
        }
        if (left < 0.1f || (0.0f >= m_target->m_heldAmount && !m_object->vfunc_86(m_target->m_master->m_id))) {
            setState(8);
            return 0;
        }
        return 0;
    }
    case 8: {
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
            break;
        case 3:
        case 4:
        case 5:
            goto wait;
        default:
            return 0;
        }
        if (m_target2 == NULL) {
            setState(8);
            return 0;
        }
        {
            // The distance rounded to a float before the double compare,
            // as the executable stores it (lever bn).
            float distance;
            distance = m_object->distance_squared_to(m_target2);
            if (distance > 1.0)
                goto wait;
        }
        RGE_Task *task = m_task;
        if (task->m_depositSound != NULL) {
            task->m_depositSound->play(1, 0, 0, -1, -1);
            task = m_task;
        }
        short resource = task->m_resourceOut;
        RGE_Static_Object *unit = m_object;
        if (resource == -1)
            resource = unit->m_heldAttribute;
        if (unit->m_heldAttribute == 0x11) {
            static_cast<BaseGame *>(g_game)->naval_unit_ids.addFishingShip(unit);
            unit = m_object;
        }
        unit->m_owner->setAttribute(resource, unit->m_heldAmount, 1);
        unit = m_object;
        unit->m_owner->resourceDroppedOff(unit->m_id, resource, (int)unit->m_heldAmount);
        m_object->setHeldAttributeAndAmount(-1, 0.0f);
        if (m_target != NULL) {
            setTarget2(NULL);
            setState(4);
            return 0;
        }
        if (m_object->getUnitAI() != NULL) {
            int kind;
            if (m_object->getUnitAI()->getCurrentTargetType() != -1)
                kind = m_object->getUnitAI()->getResourceKind(m_object->getUnitAI()->getCurrentTargetType());
            else if (m_object->getUnitAI()->getLastTargetType() != -1)
                kind = m_object->getUnitAI()->getResourceKind(m_object->getUnitAI()->getLastTargetType());
            else
                kind = m_object->getUnitAI()->getResourceKind(m_targetType);
            if (kind != -1) {
                int found = m_object->getUnitAI()->findResource(kind, m_target2 != NULL ? m_target2->m_id : -1, -1, 0);
                if (found != -1) {
                    RGE_Static_Object *next = m_object->m_owner->m_world->getObject(found);
                    if (next != NULL)
                        retarget(next, next->m_x, next->m_y, next->m_z);
                    return 0;
                }
            }
        }
        if (m_targetX != -1.0f && m_targetY != -1.0f) {
            short master = m_object->m_master->m_id;
            if (master == 0x103 || master == 0xd6 || (master == 0xd && m_targetType == 0x31))
                goto stoppedForGood;
            setState(0xb);
            return 0;
        }
        goto done;
    }
    case 1:
        return 1;
    case 0xd: {
        RGE_Static_Object *unit = m_object;
        unit->notify(unit->m_id, unit->m_id, 0x1f9, 0x261, 0, 0);
        if (m_object->m_owner->isComputer() == 1)
            setState(1);
        else
            setState(2);
        return 3;
    }
    }
    return 0;

noTarget:
    if (m_object->m_heldAmount > 0.0f) {
        setState(8);
        return 0;
    }
stopped: {
    short master = m_object->m_master->m_id;
    if (master == 0x103 || master == 0xd6 || (master == 0xd && m_targetType == 0x31))
        goto stoppedForGood;
    setState(3);
    return 0;
}
stoppedForGood:
    setState(0xf3);
    return 0;
done:
    if (m_object->m_owner->isComputer() == 1)
        setState(1);
    else
        setState(2);
    return 0;
wait:
    m_timer = -3.0f;
    static_cast<RGE_Moving_Object *>(m_object)->clearCurrentSpeed();
    return 0;
}

// 0x4ac4a0
// A new target for the gathering under way (nothing new when it is the
// target being worked): none, to the place (0xf). An unfinished building
// of the unit's player's is built (the unit's slots 202 and 198); any
// other building but a farm is refused (0). One of its drop sites while
// it holds something: to drop off there (8). Else the new target, its
// place and class, and a farm's place and four stops; to it (4). 1.
int RGE_Action_Gather::retarget(RGE_Static_Object *target, float x, float y, float z)
{
    m_isGathering = 0;
    if (target == NULL) {
        m_targetX = x;
        m_targetY = y;
        m_targetZ = z;
        setTarget(NULL);
        setState(0xf);
        return 1;
    }
    if (target == m_target
        && (m_state == 4 || m_state == 6 || m_state == 7 || m_state == 0xb || m_state == 0xf))
        return 1;
    RGE_Static_Object *building = target;
    if (target->m_master->m_masterType == 80) {
        if (static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
            building = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
        if (building->m_state < 2) {
            RGE_Static_Object *unit = m_object;
            if (building->m_owner == unit->m_owner) {
                static_cast<RGE_Action_Object *>(unit)->setAction(NULL);
                static_cast<RGE_Action_Object *>(unit)->startTaskFor(building, building->m_x, building->m_y,
                                                                  building->m_z, 1, -1);
                return 1;
            }
        }
        short id = building->m_master->m_id;
        if (id != 0x32 && id != 0x4a3)
            return 0;
    }
    RGE_Static_Object *unit = m_object;
    if (target->m_owner == unit->m_owner) {
        short master = building->m_master->m_id;
        RGE_Master_Action_Object *unitMaster = static_cast<RGE_Master_Action_Object *>(unit->m_master);
        if ((master == unitMaster->m_dropSite[0] || master == unitMaster->m_dropSite[1]) && unit->m_heldAmount > 0.0f) {
            m_timer = 0.0f;
            setTarget(NULL);
            m_targetX = -1.0f;
            m_targetY = -1.0f;
            m_targetZ = -1.0f;
            setTarget2(target);
            setState(8);
            return 1;
        }
    }
    setTarget(target);
    m_targetX = target->m_x;
    m_targetY = target->m_y;
    m_targetZ = target->m_z;
    m_targetType = target->m_master->m_objectClass;
    short id = target->m_master->m_id;
    if (id == 0x32 || id == 0x4a3) {
        RGE_Task *task = m_task;
        m_farmX = m_targetX;
        float multiplier = 1.0f;
        m_farmY = m_targetY;
        m_numberStops = 4;
        m_currentStop = 0;
        if (task->m_resourceMultiplier != -1)
            multiplier = m_object->m_owner->m_attributes[task->m_resourceMultiplier];
        RGE_Master_Action_Object *master = (RGE_Master_Action_Object *)m_object->m_master;
        m_timeAtCurrentStop = 0.0f;
        m_timePerStop =
            (float)master->m_attributeMaxAmount * multiplier / (master->m_workRate * task->m_workValue1) / 4.0f;
    }
    setTarget2(NULL);
    setState(4);
    return 1;
}

// Slot 11: given up (2); 1 (the linker's one body of this form, 0x4a6200,
// act_tow.cpp).
int RGE_Action_Gather::stop()
{
    setState(2);
    return 1;
}
