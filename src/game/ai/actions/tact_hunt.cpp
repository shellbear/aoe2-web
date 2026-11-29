// tact_hunt.cpp: TRIBE_Action_Hunt (tribeactions.h; the file's name is provisional). Partly reconstructed: the constructors, the destructor out of line,
// slots 7, 10, 11, 12 (folded), 13, 21 and 23 and their helpers; not yet the save
// (slot 5).

#include "keptoutofline.h"
#include "game/ai/actions/tribeactions.h"

#include <math.h>

#include "game/ai/actions/act_list.h"
#include "game/ai/actions/rgeactions.h"
#include "game/ai/unitaimodule.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/world/worldplayerbase.h"
#include "map.h"
#include "masterobject.h"
#include "move_obj.h"
#include "obj_list.h"
#include "rgesound.h"
#include "m_s_obj.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "task.h"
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

// 0x4ba510
TRIBE_Action_Hunt::TRIBE_Action_Hunt(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z)
    : RGE_Action(unit, 1)
{
    m_targetX = x;
    m_actionType = 0x6e;
    m_task = task;
    m_targetY = y;
    m_hasLedHerd = 0;
    unk_0x4c = 0;
    m_lastTargetX = -1.0f;
    m_lastTargetY = -1.0f;
    m_herdDropSiteId = -1;
    m_targetZ = z;
    m_targetType = -1;
}

// 0x4ba5d0
TRIBE_Action_Hunt::TRIBE_Action_Hunt(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target)
    : RGE_Action(unit, 1)
{
    m_actionType = 0x6e;
    m_task = task;
    m_hasLedHerd = 0;
    unk_0x4c = 0;
    m_lastTargetX = -1.0f;
    m_lastTargetY = -1.0f;
    m_herdDropSiteId = -1;
    m_targetX = -1.0f;
    m_targetY = -1.0f;
    m_targetZ = -1.0f;
    m_targetType = -1;
    setTarget(target);
    if (target != NULL && target->m_state < 7) {
        m_targetX = target->m_x;
        m_targetY = target->m_y;
        m_targetZ = target->m_z;
        m_targetType = target->m_master->m_objectClass;
    }
}

// 0x4baa20 (deleting)
// The scalar deleting destructor of the compiler's destructor (implicit).
KEPT_OUT_OF_LINE_CALLED(TRIBE_Action_Hunt::~TRIBE_Action_Hunt);

// 0x4ba6b0
// 0.899 after two attempts: the reads, the tests and the stores match in
// order; the executable calls Result's assignment out of line (0x45bac0)
// from the byte read on, where this build still expands it once more, and
// its frame is a slot smaller.
// Lever es (oolgreedy, the assignment through a member
// pointer from each site on): 0.899 at best, none kept.
// The action's read's result is copied onto itself (a copy, then the
// assignment). +0x44 is four bytes from version 10.56 and from 10.31 to
// 10.53, one byte between 10.53 and 10.56.
TRIBE_Action_Hunt::TRIBE_Action_Hunt(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    unsigned char led;
    *result = Result(*result);
    if (result->failure)
        return;
    m_actionType = 0x6e;
    *result = stream->Read(&m_targetType, 4);
    if (result->failure)
        return;
    if (g_readVersion >= 10.56f) {
        *result = stream->Read(&m_hasLedHerd, 4);
        if (result->failure)
            return;
    } else if (g_readVersion >= 10.53f) {
        *result = stream->Read(&led, 1);
        if (result->failure)
            return;
        m_hasLedHerd = led;
    } else if (g_readVersion >= 10.31f) {
        *result = stream->Read(&m_hasLedHerd, 4);
        if (result->failure)
            return;
    } else {
        m_hasLedHerd = 0;
    }
    if (g_readVersion >= 10.53f) {
        *result = stream->Read(&unk_0x4c, 2);
        if (result->failure)
            return;
        *result = stream->Read(&m_lastTargetX, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_lastTargetY, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_herdDropSiteId, 4);
    } else {
        m_lastTargetX = -1.0f;
        unk_0x4c = 0;
        m_lastTargetY = -1.0f;
        m_herdDropSiteId = -1;
    }
}

// A vector's length read straight from a temporary, as the executable reads
// operator-'s result through its address.
static __forceinline float lengthOfOffset(const Vector3 &offset)
{
    return (float)sqrt(offset.x * offset.x + offset.y * offset.y + offset.z * offset.z);
}

// 0x4baa80
// Exact (each distance through lengthOfOffset, which
// reads operator-'s result in place as the executable does).
int TRIBE_Action_Hunt::findNextTarget(float fromPlace, float fromTarget)
{
    if (m_object->getUnitAI() == NULL)
        return 0;
    int kind;
    if (m_object->getUnitAI()->getCurrentTargetType() != -1)
        kind = m_object->getUnitAI()->getResourceKind(m_object->getUnitAI()->getCurrentTargetType());
    else if (m_object->getUnitAI()->getLastTargetType() != -1)
        kind = m_object->getUnitAI()->getResourceKind(m_object->getUnitAI()->getLastTargetType());
    else
        kind = m_object->getUnitAI()->getResourceKind(m_targetType);
    if (kind != 0)
        return 0;
    float distance = -1.0f;
    if (fromPlace > 0.0f) {
        Vector3 place(m_targetX, m_targetZ, m_targetY);
        distance = lengthOfOffset(m_object->getPositionVector() - place);
    }
    if (!(fromPlace < 0.0f) && !(distance < fromPlace))
        return 0;
    RGE_Static_Object *target2 = m_target2;
    int found;
    if (target2 != NULL)
        found = m_object->getUnitAI()->findResource(0, m_target2->m_id, 2, 0);
    else
        found = m_object->getUnitAI()->findResource(0, -1, 2, 0);
    if (found == -1)
        return 0;
    RGE_Static_Object *next = m_object->m_owner->m_world->getObject(found);
    if (next == NULL)
        return 0;
    if (fromTarget > 0.0f) {
        if (lengthOfOffset(m_object->getPositionVector() - next->getPositionVector()) > fromTarget)
            return 0;
    }
    retarget(next, next->m_x, next->m_y, next->m_z);
    return 1;
}

// 0x4bacf0
// The unit made to hold the task's resource (what it holds kept when both
// are food: 0, 0xf, 0x10, 0x11; nothing otherwise). Made first with a
// target: one of its own player's that is (or is an annex of) a drop site
// of the unit's while it holds something: to drop off there (8), the
// target the second one; else to the target (4). Stopped (3) otherwise.
// 0.981 with the held amount's call made in
// each branch, nothing kept first (lever u: the executable stores 0 or the
// amount into the argument's slot and shares the call); left: it calls the
// slot through memory where this build loads it into a register.
void TRIBE_Action_Hunt::onMadeFirst(unsigned char first)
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
    if (first && m_target != NULL) {
        RGE_Static_Object *target = m_target;
        RGE_Static_Object *building = target;
        if (target->m_master->m_masterType == 80 && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
            building = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
        RGE_Static_Object *hunter = m_object;
        if (target->m_owner == hunter->m_owner) {
            short master = building->m_master->m_id;
            RGE_Master_Action_Object *hunterMaster = static_cast<RGE_Master_Action_Object *>(hunter->m_master);
            if ((master == hunterMaster->m_dropSite[0] || master == hunterMaster->m_dropSite[1])
                && hunter->m_heldAmount > 0.0f) {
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

// 0xadaa1c and 0xadaa20: how many animals leadHerd has sent, and their ids.
int g_ledAnimalCount;
int g_ledAnimalIds[16];

// 0x4bae20
void TRIBE_Action_Hunt::leadHerd(RGE_Static_Object *animal, RGE_Static_Object *place)
{
    if (animal == m_target)
        g_ledAnimalCount = 0;
    else
        animal->moveTo(place, place->m_x, place->m_y, place->m_z);
    g_ledAnimalIds[g_ledAnimalCount] = animal->m_id;
    g_ledAnimalCount++;
    if (g_ledAnimalCount >= 16)
        return;
    int right = (int)animal->m_x + 3;
    int left = (int)animal->m_x - 3;
    int top = (int)animal->m_y - 3;
    int bottom = (int)animal->m_y + 3;
    if (top < 0)
        top = 0;
    RGE_Map *map = animal->m_owner->m_world->m_map;
    if (right >= map->m_width)
        right = map->m_width - 1;
    if (bottom >= map->m_height)
        bottom = map->m_height - 1;
    if (left < 0)
        left = 0;
    for (int x = left; x <= right; x++) {
        for (int y = top; y <= bottom; y++) {
            if (m_object->m_owner->m_visibleMap->get_visible(x, y) != 0xf)
                continue;
            RGE_Tile *tile = &map->m_tileRows[y][x];
            for (int i = 0; i < tile->m_objectCount; i++) {
                RGE_Static_Object *other = tile->m_objectArray[i];
                if (other->m_master->m_objectClass != 0x3a || other->m_owner != m_object->m_owner || other->m_state != 2)
                    continue;
                if (other->getActionTarget() != NULL || other->getActionTargetX() != -1.0f)
                    continue;
                int j;
                for (j = 0; j < g_ledAnimalCount; j++) {
                    if (other->m_id == g_ledAnimalIds[j])
                        break;
                }
                if (j < g_ledAnimalCount)
                    continue;
                leadHerd(other, place);
                if (g_ledAnimalCount >= 16)
                    return;
            }
        }
    }
}

// 0x4bb010
RGE_Sprite *TRIBE_Action_Hunt::getMoveSprite()
{
    RGE_Task *task = m_task;
    if (task->m_resourceIn != -1 && task->m_resourceIn == m_object->m_heldAttribute && (int)m_object->m_heldAmount > 0
        && task->m_carryingSprite != NULL)
        return task->m_carryingSprite;
    return task->m_movingSprite;
}

// 0x4bb040
RGE_Sprite *TRIBE_Action_Hunt::getIdleSprite()
{
    RGE_Task *task = m_task;
    if (task->m_resourceIn != -1 && task->m_resourceIn == m_object->m_heldAttribute && (int)m_object->m_heldAmount > 0
        && task->m_carryingSprite != NULL)
        return task->m_carryingSprite;
    return m_object->m_master->m_standingSprite;
}

// 0x4bb080
// The action's, then the target's class, +0x44, +0x4c, +0x50, +0x54
// and the drop site (+0x48) last.
Result TRIBE_Action_Hunt::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(&m_targetType, 4));
    RESULT_CHECK(stream->Write(&m_hasLedHerd, 4));
    RESULT_CHECK(stream->Write(&unk_0x4c, 2));
    RESULT_CHECK(stream->Write(&m_lastTargetX, 4));
    RESULT_CHECK(stream->Write(&m_lastTargetY, 4));
    RESULT_CHECK(stream->Write(&m_herdDropSiteId, 4));
    return Result("", 0);
}

// 0x4bb3b0
// 0.986: two tests in the executable's sense, so a
// value that is not a number goes its way: state 6's first test of the
// drop site's distance, `3.0f * 3.0f >= distance` (it goes on, where
// `!(d > 9)` would stop it), and state 8's of what the target holds,
// `0.0f >= held` (the target kept); state 6's gaps to the
// target clamped as the executable's maxss(0, gap), `gap < 0 ? 0 : gap`
// (a gap that is not a number kept, not made 0).
// The sub-actions dropped and the state kept, then what it starts:
// 1, 13, 14 (done, failed): standing. 2 (given up): standing, the targets
// and the place let go. 3 (stopped): unless the target was a fish (class
// 10), the unit's AI told what it was hunting and where it would drop it
// off (0x202, 0x265), and it waits 10 s standing; a fish: done for a
// computer, given up otherwise. 4: to the target (a herdable animal of its
// own, alive, from 1.5 tiles; anything else alive is attacked, 12). 6: at a
// herdable animal of its own still alive, the drop site to lead it to
// found (kept at +0x48: a computer's town centre or mill, unless its
// livestock goes to town centres only, else a 0x26d; anyone else's town
// centre or mill) and the animal and its herd sent there once when it is
// over 3 and under 30 tiles from it (10); within 3 tiles, attacked (12); a
// dead one out of reach: to it (4); else working. 7: gathering (the
// resource held set, the working sprite, the task's sound). 8: to the
// drop site with what it holds (its master's drop sites, nearest in its
// zone, then anywhere), the AI told when there is none (0x203); nothing
// held: stopped (3), the target let go once empty. 10: a sheep (or a
// turkey, 0x24e) led stands its "herding" sprite; the animal's place kept.
// 11, 15: to the place. 12: attack it.
void TRIBE_Action_Hunt::setState(unsigned char state)
{
    m_subActions->removeAll();
    m_state = state;
    RGE_Action *action;
    switch (state) {
    case 1:
    case 0xd:
    case 0xe:
        m_timer = 0.0f;
        m_object->new_sprite(getIdleSprite());
        return;
    case 2:
        m_object->new_sprite(getIdleSprite());
        setTarget(NULL);
        setTarget2(NULL);
        m_targetX = -1.0f;
        m_targetY = -1.0f;
        m_targetZ = -1.0f;
        m_timer = 0.0f;
        return;
    case 3: {
        int targetType = m_targetType;
        if (targetType == 10)
            break;
        RGE_Static_Object *unit = m_object;
        if (m_target2 != NULL) {
            unit->notify(unit->m_id, unit->m_id, 0x202, 0x265, targetType, m_target2->m_id);
        }
        else {
            RGE_Master_Action_Object *master = static_cast<RGE_Master_Action_Object *>(unit->m_master);
            if (master->m_dropSite[0] == -1) {
                unit->notify(unit->m_id, unit->m_id, 0x202, 0x265, targetType, -1);
            }
            else {
                RGE_Static_Object *site = unit->m_owner->m_objects->findObject(
                    master->m_dropSite[0], master->m_dropSite[1], unit->m_x, unit->m_y, 1, 2, unit);
                unit = m_object;
                if (site != NULL)
                    unit->notify(unit->m_id, unit->m_id, 0x202, 0x265, m_targetType, site->m_id);
                else
                    unit->notify(unit->m_id, unit->m_id, 0x202, 0x265, m_targetType, 0);
            }
        }
        m_object->new_sprite(getIdleSprite());
        m_timer = -10.0f;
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
        float range = m_task->m_workRange;
        if (target->m_state <= 2) {
            if (target->m_master->m_objectClass != 0x3a || target->m_owner != m_object->m_owner) {
                setState(0xc);
                return;
            }
            range = 1.5f;
        }
        action = new RGE_Action_Move_To(m_object, m_target, range, getMoveSprite());
        goto added;
    }
    case 6: {
        RGE_Static_Object *target = m_target;
        if (target != NULL && target->m_master->m_objectClass == 0x3a) {
            if (target->m_state <= 2) {
                if (target->m_owner != m_object->m_owner) {
                    setState(0xc);
                    return;
                }
                RGE_Static_Object *site;
                if (m_herdDropSiteId != -1) {
                    site = m_object->m_owner->m_world->getObject(m_herdDropSiteId);
                }
                else if (m_object->m_owner->isComputer()) {
                    site = m_target->m_owner->m_objects->findObject(
                        0x6d, m_object->m_owner->m_livestockOnlyToTC ? -1 : 0x44, m_target->m_x, m_target->m_y, 1, 2,
                        NULL);
                    if (site == NULL)
                        site = m_target->m_owner->m_objects->findObject(0x26d, -1, m_target->m_x, m_target->m_y, 1, 0,
                                                                         NULL);
                }
                else {
                    site = m_target->m_owner->m_objects->findObject(0x6d, 0x44, m_target->m_x, m_target->m_y, 1, 2,
                                                                     NULL);
                }
                if (site == NULL) {
                    setState(0xc);
                    return;
                }
                m_herdDropSiteId = site->m_id;
                float distance = m_target->distance_squared_to(site);
                if (3.0f * 3.0f >= distance) {
                    setState(0xc);
                    return;
                }
                if (m_hasLedHerd == 0) {
                    if (!(distance > 3.0f * 3.0f) || !(distance < 30.0f * 30.0f)) {
                        setState(0xc);
                        return;
                    }
                    if (m_target->getActionTarget() != NULL || m_target->getActionTargetX() != -1.0f) {
                        m_hasLedHerd = 1;
                    }
                    else {
                        m_target->moveTo(m_object->m_owner->isComputer() ? NULL : site, site->m_x, site->m_y,
                                           site->m_z);
                        if (m_hasLedHerd == 0) {
                            m_hasLedHerd = 1;
                            leadHerd(m_target, site);
                            setState(10);
                            return;
                        }
                    }
                }
                setState(10);
                return;
            }
            RGE_Static_Object *unit = m_object;
            float dx = unit->m_x - target->m_x;
            float dy = unit->m_y - target->m_y;
            if (dx < 0.0f)
                dx = -dx;
            if (dy < 0.0f)
                dy = -dy;
            dx = dx - (target->m_master->m_radiusX + unit->m_master->m_radiusX);
            dy = dy - (target->m_master->m_radiusY + unit->m_master->m_radiusY);
            float gapX = dx < 0.0f ? 0.0f : dx;
            float gapY = dy < 0.0f ? 0.0f : dy;
            if ((float)sqrt((double)(gapY * gapY + gapX * gapX)) > m_task->m_workRange + 0.1f) {
                setState(4);
                return;
            }
        }
        m_timer = 0.0f;
        m_object->new_sprite(getMoveSprite());
        return;
    }
    case 7: {
        m_timer = 0.0f;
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
        if (unit->m_heldAttribute != resource && !keep) {
            unit->setHeldAttributeAndAmount(resource, 0.0f);
            unit = m_object;
        }
        unit->new_sprite(m_task->m_workingSprite);
        if (m_task->m_gatherSound != NULL)
            m_task->m_gatherSound->play(1, 0, 0, -1, -1);
        return;
    }
    case 8: {
        RGE_Static_Object *unit = m_object;
        if (!(unit->m_heldAmount > 0.0f)) {
            if (m_target != NULL && 0.0f >= m_target->m_heldAmount)
                setTarget(NULL);
            setState(3);
            return;
        }
        if (m_target2 == NULL) {
            RGE_Master_Action_Object *master = static_cast<RGE_Master_Action_Object *>(unit->m_master);
            if (master->m_dropSite[0] == -1) {
                setTarget2(NULL);
            }
            else {
                setTarget2(unit->m_owner->m_objects->findObject(master->m_dropSite[0], master->m_dropSite[1],
                                                                unit->m_x, unit->m_y, 1, 2, unit));
                if (m_target2 == NULL) {
                    unit = m_object;
                    master = static_cast<RGE_Master_Action_Object *>(unit->m_master);
                    setTarget2(unit->m_owner->m_objects->findObject(master->m_dropSite[0], master->m_dropSite[1],
                                                                    unit->m_x, unit->m_y, 1, 2, NULL));
                }
            }
            if (m_target2 == NULL) {
                unit = m_object;
                unit->notify(unit->m_id, unit->m_id, 0x203, 0x265, 0, 0);
                break;
            }
        }
        action = new RGE_Action_Move_To(m_object, m_target2, m_task->m_workRange, getMoveSprite());
        goto added;
    }
    case 10: {
        RGE_Static_Object *target = m_target;
        unk_0x4c = 0;
        m_lastTargetX = target->m_x;
        m_lastTargetY = target->m_y;
        static_cast<RGE_Moving_Object *>(m_object)->turnToward(target, 0.0f, 0.0f);
        RGE_Static_Object *unit = m_object;
        short master = unit->m_master->m_id;
        if (master == 0x250)
            unit->new_sprite(unit->m_owner->m_world->m_sprites[0xd6f].pointer);
        else if (master == 0x24e)
            unit->new_sprite(unit->m_owner->m_world->m_sprites[0xd6d].pointer);
        m_timer = -1.0f;
        return;
    }
    case 0xb:
    case 0xf:
        m_timer = 0.0f;
        action = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, m_task->m_workRange,
                                        getMoveSprite());
        goto added;
    case 0xc: {
        m_timer = 0.0f;
        RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(m_object->m_master);
        action = new RGE_Action_Attack(m_object, m_target, getMoveSprite(), m_task->m_proceedingSprite, NULL,
                                       master->m_maxRange, master->m_minRange, master->m_projectileId,
                                       master->m_frameDelay);
        goto added;
    }
    default:
        return;
    }
    // The target a fish (state 3), or no drop site (state 8).
    if (m_object->m_owner->isComputer())
        setState(1);
    else
        setState(2);
    return;
added:
    if (action == NULL) {
        setState(0xd);
        return;
    }
    action->m_targetMovedState = 1;
    action->setSubActionValue(1);
    m_subActions->addAction(action);
}

// 0x4bbe00
// The hunt's numbers (+0x44 to +0x54) cleared with a new target.
void TRIBE_Action_Hunt::setTarget(RGE_Static_Object *target)
{
    RGE_Action::setTarget(target);
    m_hasLedHerd = 0;
    unk_0x4c = 0;
    m_lastTargetX = -1.0f;
    m_lastTargetY = -1.0f;
}

// 0x4bbe30
// Asked to stop: given up (2) for a player not a computer, done (1) for a
// computer's unit. 1.
int TRIBE_Action_Hunt::stop()
{
    if (m_object->m_owner->isComputer() == 0) {
        setState(2);
        return 1;
    }
    setState(1);
    return 1;
}

// 0x4bbe60
// 0.963 (state 2's `isComputer() ? 1 : 2` given a setState
// call per branch, as the executable pushes 1 or 2 before its shared call;
// state 12's target value stored as a float before it
// is doubled, its fstp and mulss 2.0, constscan; five float tests in the executable's
// sense, so a value that is not a number goes its way: the times of states
// 3 and 10 return 0, a target holding one is gathered from (7), the
// player's multiplier stays one, and gathering goes on in state 7):
// the calls, their arguments, the tests and the stores follow the
// executable's in each state; it places the states' blocks and the shared
// setState calls in another order and keeps its floats in another slot
// (layout only).
// The targets let go once gone, then by state: 1 (done) gives up for a
// player not a computer. 3 (stopped) tells the unit's AI again, every 10 s,
// what it hunted and its drop site. 4 (to the target) waits out a pause
// (then to it again, or to the place but for a fish) or follows its move:
// there, at work (6); failed, a computer's unit fails (13), another looks
// for a next target within 8 tiles or stands still 3 s; stopped, the next
// target or the place (11). 6: within reach of the target, gathering (7)
// while it holds anything, else stopped. 7 (gathering): each turn the
// unit's work rate times the task's and the time step (all of it under
// the game's option +0x5d8), times the player's multiplier for the
// resource, taken from the target up to what the unit carries (its
// master's +0x84); full or the target empty, to the drop site (8). 8: after
// a pause, to a drop site again; there, its sound, the resource given to
// the player (and its AI told: slot 17), nothing held; then to the target
// (4), or the next one the unit's AI finds (slot 16), or stopped. 10
// (herding): the animal followed while it moves, near it (1.5 tiles), each
// second. 11, 15: to the place. 12 (attacking): a computer's villager
// bitten by a boar (0x30, 0x336, 0x3a8, 0x473) it hunts runs into its town
// centre when the boar would kill it with two bites, else draws it there;
// then by the attack. 13 (failed): the AI told (0x1f9), 3.
char TRIBE_Action_Hunt::update()
{
    if (m_targetId != -1 && m_object->m_owner->m_world->getObject(m_targetId) == NULL)
        setTarget(NULL);
    if (m_target2Id != -1 && m_object->m_owner->m_world->getObject(m_target2Id) == NULL)
        setTarget2(NULL);
    if (m_target != NULL && m_target->m_state >= 7)
        setTarget(NULL);
    if (m_target2 != NULL && m_target2->m_state >= 7)
        setTarget2(NULL);
    switch (m_state) {
    case 1:
        if (!m_object->m_owner->isComputer())
            setState(2);
        return 1;
    case 3: {
        if (!(m_timer < 0.0))
            return 0;
        RGE_Static_Object *unit = m_object;
        m_timer = unit->m_owner->m_world->m_worldTimeDeltaSeconds + m_timer;
        if (!(m_timer >= 0.0))
            return 0;
        m_timer = -10.0f;
        if (m_target2 != NULL) {
            unit->notify(unit->m_id, unit->m_id, 0x202, 0x265, m_targetType, m_target2->m_id);
            return 0;
        }
        RGE_Master_Action_Object *master = static_cast<RGE_Master_Action_Object *>(unit->m_master);
        if (master->m_dropSite[0] == -1) {
            unit->notify(unit->m_id, unit->m_id, 0x202, 0x265, m_targetType, -1);
            return 0;
        }
        RGE_Static_Object *site = unit->m_owner->m_objects->findObject(master->m_dropSite[0], master->m_dropSite[1],
                                                                       unit->m_x, unit->m_y, 1, 2, unit);
        unit = m_object;
        if (site != NULL)
            unit->notify(unit->m_id, unit->m_id, 0x202, 0x265, m_targetType, site->m_id);
        else
            unit->notify(unit->m_id, unit->m_id, 0x202, 0x265, m_targetType, 0);
        return 0;
    }
    case 4:
        if (m_timer < 0.0) {
            m_timer = m_object->m_owner->m_world->m_worldTimeDeltaSeconds + m_timer;
            if (m_timer > 0.0f) {
                m_timer = 0.0f;
                if (m_targetType == 10)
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
            if (findNextTarget(8.0f, -1.0f))
                return 0;
            m_timer = -3.0f;
            static_cast<RGE_Moving_Object *>(m_object)->clearCurrentSpeed();
            return 0;
        case 4:
        case 5:
            if (findNextTarget(8.0f, -1.0f))
                return 0;
            setTarget(NULL);
            setState(0xb);
            return 0;
        }
        return 0;
    case 6:
        if (m_target == NULL) {
            setState(3);
            return 0;
        }
        if (!static_cast<RGE_Moving_Object *>(m_object)->turnToward(m_target, 0.0f, 0.0f)) {
            setState(3);
            return 0;
        }
        if (!(0.0f >= m_target->m_heldAmount)) {
            setState(7);
            return 0;
        }
        setTarget(NULL);
        setState(3);
        return 0;
    case 7: {
        RGE_Static_Object *target = m_target;
        if (target == NULL) {
            if (m_object->m_heldAmount > 0.0f)
                setState(8);
            else
                setState(3);
            return 0;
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
        if (task->m_resourceMultiplier == -1 ||
            (multiplier = m_object->m_owner->m_attributes[task->m_resourceMultiplier]) <= 0.0f)
            multiplier = 1.0f;
        unit = m_object;
        float gained = multiplier * taken;
        int capacity = unit->m_master->m_attributeMaxAmount;
        if (gained > (float)capacity - unit->m_heldAmount) {
            if (!unlimited) {
                setState(8);
                return 0;
            }
            float over = unit->m_heldAmount + gained - (float)capacity;
            gained = gained - over;
            taken = taken - over / multiplier;
        }
        m_target->setHeldAmount(-taken, 1, 0);
        if (m_target->m_heldAmount < 0.1f) {
            gained = m_target->m_heldAmount + 0.01f + gained;
            m_target->setHeldAmount(0.0f, 0, 0);
        }
        m_object->setHeldAmount(gained, 1, 0);
        float left = (float)fabs(m_object->m_heldAmount - (float)capacity);
        if ((float)capacity > m_object->m_heldAmount && left < 0.1f && m_target->m_heldAmount >= left) {
            m_target->setHeldAmount(-left, 1, 0);
            m_object->setHeldAmount(left, 1, 0);
        }
        if (left < 0.1f || 0.0f >= m_target->m_heldAmount)
            setState(8);
        return 0;
    }
    case 8: {
        if (m_timer < 0.0) {
            m_timer = m_object->m_owner->m_world->m_worldTimeDeltaSeconds + m_timer;
            if (m_timer > 0.0) {
                m_timer = 0.0f;
                setTarget2(NULL);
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
            m_timer = -3.0f;
            static_cast<RGE_Moving_Object *>(m_object)->clearCurrentSpeed();
            return 0;
        default:
            return 0;
        }
        if (m_target2 == NULL) {
            setState(8);
            return 0;
        }
        // The distance rounded to a float before the double compare, as the
        // executable stores it (lever bn).
        float distance;
        distance = m_object->distance_squared_to(m_target2);
        if (distance > 1.0) {
            m_timer = -3.0f;
            static_cast<RGE_Moving_Object *>(m_object)->clearCurrentSpeed();
            return 0;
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
        unit->m_owner->setAttribute(resource, unit->m_heldAmount, 1);
        unit = m_object;
        unit->m_owner->resourceDroppedOff(unit->m_id, resource, (int)unit->m_heldAmount);
        m_object->setHeldAttributeAndAmount(-1, 0.0f);
        if (m_target != NULL) {
            setTarget2(NULL);
            setState(4);
            return 0;
        }
        int kind = -1;
        if (m_object->getUnitAI() != NULL) {
            if (m_object->getUnitAI()->getCurrentTargetType() != -1)
                kind = m_object->getUnitAI()->getResourceKind(m_object->getUnitAI()->getCurrentTargetType());
            else if (m_object->getUnitAI()->getLastTargetType() != -1)
                kind = m_object->getUnitAI()->getResourceKind(m_object->getUnitAI()->getLastTargetType());
            else
                kind = m_object->getUnitAI()->getResourceKind(m_targetType);
            if (kind != -1) {
                int found;
                if (kind == 0) {
                    if (m_target2 != NULL)
                        found = m_object->getUnitAI()->findResource(0, m_target2->m_id, 2, 0);
                    else
                        found = m_object->getUnitAI()->findResource(0, -1, 2, 0);
                }
                else {
                    if (m_target2 != NULL)
                        found = m_object->getUnitAI()->findResource(kind, m_target2->m_id, -1, 0);
                    else
                        found = m_object->getUnitAI()->findResource(kind, -1, -1, 0);
                }
                if (found != -1) {
                    RGE_Static_Object *next = m_object->m_owner->m_world->getObject(found);
                    if (next != NULL)
                        retarget(next, next->m_x, next->m_y, next->m_z);
                    return 0;
                }
            }
        }
        if (m_object->m_owner->isComputer() == 1 && kind != 0)
            setState(1);
        else if (m_targetX == -1.0f || m_targetY == -1.0f) {
            if (m_object->m_owner->isComputer())
                setState(1);
            else
                setState(2);
        } else
            setState(0xb);
        return 0;
    }
    case 10: {
        RGE_Static_Object *target = m_target;
        if (target == NULL) {
            setState(3);
            return 0;
        }
        if (target->getActionTarget() == NULL && m_target->getActionTargetX() == -1.0f) {
            setState(0xc);
            return 0;
        }
        m_timer = m_object->m_owner->m_world->m_worldTimeDeltaSeconds + m_timer;
        if (!(m_timer >= 0.0f))
            return 0;
        target = m_target;
        if (target->m_x == m_lastTargetX && target->m_y == m_lastTargetY) {
            setState(0xc);
            return 0;
        }
        if (m_object->distance_squared_to(target) > 1.5f * 1.5f) {
            setState(4);
            return 0;
        }
        target = m_target;
        m_lastTargetX = target->m_x;
        m_lastTargetY = target->m_y;
        static_cast<RGE_Moving_Object *>(m_object)->turnToward(target, 0.0f, 0.0f);
        m_timer = -1.0f;
        return 0;
    }
    case 0xb:
    case 0xf:
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
        case 5:
            if (m_state == 0xb)
                setState(3);
            else if (m_object->m_owner->isComputer())
                setState(1);
            else
                setState(2);
            return 0;
        case 3:
            if (m_object->m_owner->isComputer() == 1)
                setState(0xd);
            else if (m_state == 0xb)
                setState(3);
            else
                setState(2);
            return 0;
        case 4:
            setTarget(NULL);
            if (m_state == 0xb)
                setState(0xb);
            else
                setState(0xf);
            return 0;
        }
        return 0;
    case 0xc:
        if (m_object != NULL && m_object->m_owner->isComputer() && m_target != NULL) {
            short master = m_target->m_master->m_id;
            if (master == 0x30 || master == 0x336 || master == 0x3a8 || master == 0x473) {
                int type = m_subActions->getAction()->getActionType();
                RGE_Static_Object *unit = m_object;
                RGE_Static_Object *centre = unit->m_owner->m_objects->findObject(0x6d, unit->m_x, unit->m_y, 1, 2, NULL);
                if (type == 9) {
                    unit = m_object;
                    if (m_target->getActionTarget() == unit && unit->distance_squared_to(m_target) < 4.0f && centre != NULL) {
                        RGE_Action *action;
                        // The target's value stored as a float before it is
                        // doubled, as the executable's fstp.
                        float value;
                        value = m_target->getDamageFrom(m_target);
                        if (value * 2.0f >= m_object->m_hitPoints) {
                            action = new RGE_Action_Enter(m_object, m_task, centre);
                        }
                        else {
                            if (!(m_object->distance_squared_to(centre) > 1.0f))
                                goto attacked;
                            m_subActions->removeFirst();
                            action = new RGE_Action_Move_To(m_object, centre->m_x, centre->m_y, centre->m_z, 0.0f,
                                                            NULL);
                        }
                        if (action != NULL)
                            m_subActions->addAction(action);
                    }
                }
                else if (type == 1 && m_target->getActionTarget() != m_object) {
                    m_subActions->removeFirst();
                }
            }
        }
    attacked:
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
            if (m_subActions->getAction() != NULL)
                return 0;
        case 5:
            if (m_target == NULL)
                setState(3);
            else
                setState(4);
            return 0;
        case 3:
            if (findNextTarget(-1.0f, 5.0f))
                return 0;
            setState(3);
            return 0;
        case 4:
            setTarget(NULL);
            setState(0xb);
            return 0;
        }
        return 0;
    case 0xd: {
        RGE_Static_Object *unit = m_object;
        unit->notify(unit->m_id, unit->m_id, 0x1f9, 0x265, 0, 0);
        return 3;
    }
    }
    return 0;
}

// Slot 12: at 0x4aa9e0, folded with RGE_Action_Gather's (act_gath.cpp,
// which is scored there): the same body over the same members.
int TRIBE_Action_Hunt::offerTarget(RGE_Static_Object *target, float x, float y, float z)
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

// 0x4bcb40
// No target: to the place (0xf), the target let go. One of its own
// player's that is a drop site of the unit's while it holds something: to
// drop off there (8, the target the second one). Else to it (4). 1.
int TRIBE_Action_Hunt::retarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (target == NULL) {
        m_targetX = x;
        m_targetY = y;
        m_targetZ = z;
        setTarget(NULL);
        setState(0xf);
        return 1;
    }
    RGE_Static_Object *hunter = m_object;
    if (target->m_owner == hunter->m_owner) {
        short master = target->m_master->m_id;
        RGE_Master_Action_Object *hunterMaster = static_cast<RGE_Master_Action_Object *>(hunter->m_master);
        if ((master == hunterMaster->m_dropSite[0] || master == hunterMaster->m_dropSite[1])
            && hunter->m_heldAmount > 0.0f) {
            setTarget(NULL);
            m_timer = 0.0f;
            m_targetX = -1.0f;
            m_targetY = -1.0f;
            m_targetZ = -1.0f;
            setTarget2(target);
            setState(8);
            return 1;
        }
    }
    setTarget(target);
    setTarget2(NULL);
    setState(4);
    return 1;
}
