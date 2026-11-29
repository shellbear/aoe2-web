// actn_obj.cpp: the objects that act (actn_obj.h).

#include "actn_obj.h"

#include <stddef.h>

#include "game/ai/actions/act_list.h"
#include "game/ai/actions/action.h"
#include "game/ai/actions/rgeactions.h"
#include "game/baseworld.h"
#include "game/ai/unitaimodule.h"
#include "game/world/worldplayerbase.h"
#include "group.h"
#include "masterobject.h"
#include "task.h"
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

// 0x4afe50
RGE_Action_Object::RGE_Action_Object(RGE_Master_Action_Object *master, WorldPlayerBase *owner, float x, float y,
                                     float z, int setUp)
    : RGE_Moving_Object(master, owner, x, y, z, 0), unk_0x15c(0)
{
    if (setUp)
        init(master, owner, x, y, z);
}

// 0x4aff20
// Exact with Result's copy constructor inline and no move
// constructor (engine/result.h): the compiler then expands Result's
// assignment and calls the shared pointer's (0x452250), as the executable.
RGE_Action_Object::RGE_Action_Object(Result *result, Stream *stream, BaseWorld *world, int load)
    : RGE_Moving_Object(result, stream, world, 0), unk_0x15c(0)
{
    if (*result && load)
        *result = RGE_Action_Object::load(stream, world);
}

// 0x4b0000, 0x4b0070 (deleting)
RGE_Action_Object::~RGE_Action_Object()
{
    if (m_actions != NULL) {
        delete m_actions;
        m_actions = NULL;
    }
}

// 0x4b00a0
unsigned char RGE_Action_Object::getActionState()
{
    if (m_actions->hasActions() == true)
        return m_actions->getAction()->m_state;
    return 0;
}

// 0x4b00d0
// Slot 150: getActionType (slot 125) with the action list checked first.
int RGE_Action_Object::getActionTypeIfAny()
{
    if (m_actions != NULL) {
        RGE_Action *action = m_actions->getAction();
        if (action != NULL)
            return action->m_actionType;
    }
    return -1;
}

// 0x4b00f0
// Slot 42: the task of its master for the target, or, with a task swap
// group, of the first of its owner's masters of the same class, kind and
// group with one (asked with its own master); the range: for action 0x68
// (on anything but the classes 3 and 0x34, or with its owner's attribute
// 28 above 1) its greatest range (slot 75), else 1 for it, the task's
// work range for the others.
int RGE_Action_Object::getActionTypeFor(RGE_Static_Object *target, float x, float y, float z, float *range)
{
    *range = 0.0f;
    if (target == this || target == NULL)
        return -1;
    RGE_Task *task = static_cast<RGE_Master_Action_Object *>(m_master)->m_tasks->findTask(this, m_master, target, x, y,
                                                                                          z, -1, 0);
    if (task == NULL) {
        if (static_cast<RGE_Master_Action_Object *>(m_master)->m_taskSwapGroup == 0)
            return -1;
        for (int i = 0; i < m_owner->m_masterObjectCount; i++) {
            RGE_Master_Action_Object *other = static_cast<RGE_Master_Action_Object *>(m_owner->m_masterObjects[i]);
            RGE_Master_Action_Object *master = static_cast<RGE_Master_Action_Object *>(m_master);
            if (other != NULL && other->m_objectClass == master->m_objectClass && other->m_masterType == master->m_masterType &&
                other->m_taskSwapGroup == master->m_taskSwapGroup &&
                (task = other->m_tasks->findTask(this, master, target, x, y, z, -1, 0)) != NULL)
                break;
        }
        if (task == NULL)
            return -1;
    }
    float taskRange;
    if (task->m_actionType == 0x68) {
        taskRange = 1.0f;
        if ((target->m_master->m_objectClass != 3 && target->m_master->m_objectClass != 0x34) ||
            !(m_owner->m_attributes[28] <= 1.0f)) {
            *range = getMaxRange();
            return task->m_actionType;
        }
    } else {
        taskRange = task->m_workRange;
    }
    *range = taskRange;
    return task->m_actionType;
}

// 0x4b0280
// Slot 20: slot 45 told, the base's change of owner, then no action set
// (slot 202 with none).
void RGE_Action_Object::changeOwner(WorldPlayerBase *owner)
{
    stop();
    RGE_Static_Object::changeOwner(owner);
    setAction(NULL);
}

// 0x4b02b0
// Slot 25: its actions told of the new master (their slot 6), then the
// moving object's upgrade.
void RGE_Action_Object::upgradeTo(RGE_Master_Static_Object *master)
{
    m_actions->changeMaster((int)master);
    RGE_Moving_Object::upgradeTo(master);
}

// 0x4b02e0
RGE_Action_List *RGE_Action_Object::createActionList()
{
    return new RGE_Action_List(this);
}

// 0x4b03a0
void RGE_Action_Object::flagForDeletion()
{
    m_actions->removeAll();
    RGE_Moving_Object::flagForDeletion();
}

// 0x4b03c0
// Slot 41: told to act on a target (or at a place): its work on it (slot
// 198, no flag, the kind -1), unless the target is itself; +0x155 counted.
void RGE_Action_Object::interactWith(RGE_Static_Object *target, float x, float y, float z)
{
    if (target != this) {
        startTaskFor(target, x, y, z, 0, -1);
        unk_0x155++;
    }
}

// 0x4b0410
// Slot 125: the type of the action it carries out, -1 for none.
int RGE_Action_Object::getActionType()
{
    RGE_Action *action = m_actions->getAction();
    if (action == NULL)
        return -1;
    return action->m_actionType;
}

// 0x4b0470
// Slot 204: its master's task for a target (an object and a place) of a
// kind; with none and a task swap group, the first of its owner's masters
// of the same class, kind and group with a task for it (of any kind)
// becomes its master (slot 24) and gives it; NULL for none.
RGE_Task *RGE_Action_Object::findTaskFor(RGE_Static_Object *target, float x, float y, float z, int kind)
{
    RGE_Task *task = static_cast<RGE_Master_Action_Object *>(m_master)->m_tasks->findTask(this, m_master, target, x,
                                                                                          y, z, kind, 0);
    if (task == NULL && static_cast<RGE_Master_Action_Object *>(m_master)->m_taskSwapGroup != 0) {
        for (int i = 0; i < m_owner->m_masterObjectCount; i++) {
            RGE_Master_Action_Object *other = static_cast<RGE_Master_Action_Object *>(m_owner->m_masterObjects[i]);
            RGE_Master_Action_Object *master = static_cast<RGE_Master_Action_Object *>(m_master);
            if (other != NULL && other->m_objectClass == master->m_objectClass && other->m_masterType == master->m_masterType
                && other->m_taskSwapGroup == master->m_taskSwapGroup
                && (task = other->m_tasks->findTask(this, master, target, x, y, z, -1, 0)) != NULL) {
                changeMaster(other);
                break;
            }
        }
    }
    return task;
}

// 0x4b0590
// Its groups' flags: bit n for the group n (1 to 10) it is in.
unsigned int RGE_Action_Object::getGroups()
{
    return m_selectedGroups;
}

// 0x4b05a0
// Its action's type and state added, 0 without an action.
int RGE_Action_Object::getActionChecksum()
{
    if (m_actions != NULL) {
        RGE_Action *action = m_actions->getAction();
        if (action != NULL)
            return action->m_actionType + action->m_state;
    }
    return 0;
}

// 0x4b05d0
// Slot 51: the master of the kind that would carry out an order on a
// target at a place: its own when it has a task for it (or the target is
// itself, or its master has no task swap group), else the first of its
// owner's masters of the same class, kind and task swap group that has
// one; its own when none has.
RGE_Master_Static_Object *RGE_Action_Object::getMasterForOrder(RGE_Static_Object *target, float x, float y, float z)
{
    if (target == this || static_cast<RGE_Master_Action_Object *>(m_master)->m_taskSwapGroup == 0)
        return m_master;
    if (static_cast<RGE_Master_Action_Object *>(m_master)->m_tasks->findTask(this, m_master, target, x, y, z, -1, 0)
        != NULL)
        return m_master;
    if (static_cast<RGE_Master_Action_Object *>(m_master)->m_taskSwapGroup != 0) {
        for (int i = 0; i < m_owner->m_masterObjectCount; i++) {
            RGE_Master_Action_Object *other = static_cast<RGE_Master_Action_Object *>(m_owner->m_masterObjects[i]);
            RGE_Master_Action_Object *master = static_cast<RGE_Master_Action_Object *>(m_master);
            if (other != NULL && other->m_objectClass == master->m_objectClass && other->m_masterType == master->m_masterType
                && other->m_taskSwapGroup == master->m_taskSwapGroup
                && other->m_tasks->findTask(this, master, target, x, y, z, -1, 0) != NULL)
                return other;
        }
    }
    return m_master;
}

// 0x4b06e0
// The next group it is in after the number `unk` (the lowest above it whose
// flag is set), 0 for none.
int RGE_Action_Object::getNextGroup(int unk)
{
    int number = unk + 1;
    for (int flags = m_selectedGroups >> number; flags != 0; flags >>= 1) {
        if (flags & 1)
            return number;
        number++;
    }
    return 0;
}

// 0x4b0710
int RGE_Action_Object::countGroups()
{
    int count = 0;
    for (int groups = m_selectedGroups; groups > 0; groups >>= 1) {
        if (groups & 1)
            count++;
    }
    return count;
}

// 0x4b0740
RGE_Static_Object *RGE_Action_Object::getActionTarget()
{
    RGE_Action *action = m_actions->getAction();
    if (action != NULL)
        return action->getTarget();
    return NULL;
}

// 0x4b0780
// Whether its actions hold one of a type (0 without a list).
int RGE_Action_Object::hasActionOfType(int type)
{
    if (m_actions != NULL)
        return m_actions->hasActionOfType(type);
    return 0;
}

// 0x4b07a0
// Slot 124: whether it holds an action.
bool RGE_Action_Object::hasAction()
{
    return m_actions->hasActions() ? true : false;
}

// 0x4b07c0
// Slot 90: whether it is free (GameScreen and the diplomacy map blink
// it): for a unit of a group, whether the group's +0x33c is unset (-1);
// else whether it has no action, one in states 0 to 3, 13 or 14, or a
// build (0x6b) with neither a target nor a place (x -1).
char RGE_Action_Object::isIdle()
{
    BUnitGroup *group;
    if (m_unitGroupId != -1 && (group = m_owner->m_world->getUnitGroup(m_unitGroupId)) != NULL) {
        if (group->m_currentCommand == -1)
            return 1;
        return 0;
    }
    RGE_Action *action = m_actions->getAction();
    if (action == NULL)
        return 1;
    unsigned char state = action->m_state;
    if (state == 0 || state == 1 || state == 2 || state == 13 || state == 3 || state == 14)
        return 1;
    if (action->m_actionType != 0x6b || action->getTarget() != NULL || action->getTargetX() != -1.0f)
        return 0;
    return 1;
}

// 0x4b0880
// Slot 43: told to move to a target (not itself) or a place: the action it
// carries out takes the new target when it can (not a computer's action of
// type 0x6e), 1; else a move to it (a new RGE_Action_Move_To, its unit AI
// told) and +0x155 counted, 0.
char RGE_Action_Object::moveTo(RGE_Static_Object *target, float x, float y, float z)
{
    if (target == this)
        return 0;
    if ((m_owner->m_type != 1 || m_actions->hasActions() != true || m_actions->getAction()->m_actionType != 0x6e)
        && m_actions->offerTarget(target, x, y, z) != 0)
        return 1;
    RGE_Action *action;
    if (target != NULL)
        action = new RGE_Action_Move_To(this, target, 0.0f, NULL);
    else
        action = new RGE_Action_Move_To(this, x, y, z, 0.0f, NULL);
    if (action != NULL) {
        notifyUnitAIOfAction(action->getActionType(), target, x, y, z);
        setAction(action);
    }
    unk_0x155++;
    return 0;
}

// 0x4b0a70
// Slot 47: an order acknowledged with its master's command sound.
void RGE_Action_Object::playCommandSound()
{
    m_master->playCommandSound(m_owner);
}

// 0x4b0a80
// Slot 48: a move order acknowledged with its master's move sound.
void RGE_Action_Object::playMoveSound()
{
    m_master->playMoveSound(m_owner);
}

// 0x4b0ac0
void RGE_Action_Object::recycle(RGE_Master_Static_Object *master, WorldPlayerBase *owner, float x, float y, float z)
{
    RGE_Moving_Object::recycle(master, owner, x, y, z);
    m_commandFlag = 0;
}

// 0x4b0b00
// Slot 2: its actions removed, then let go as a static object.
void RGE_Action_Object::destroy()
{
    if (m_actions != NULL)
        m_actions->removeAll();
    RGE_Static_Object::destroy();
}

// 0x4b0b20
Result RGE_Action_Object::rehook()
{
    RESULT_CHECK(RGE_Static_Object::rehook());
    RESULT_CHECK(m_actions->rehook());
    return Result();
}

// 0x4b0cd0
// Same 0.969: the executable calls the success's constructor kept out of line
// (0x4327c0) where this build inlines it; the writes, their order and
// sizes match.
// The moving object's, then +0x154, +0x155, its groups and its actions.
Result RGE_Action_Object::save(Stream *stream)
{
    RESULT_CHECK(RGE_Moving_Object::save(stream));
    RESULT_CHECK(stream->Write(&m_commandFlag, 1));
    RESULT_CHECK(stream->Write(&unk_0x155, 1));
    RESULT_CHECK(stream->Write(&m_selectedGroups, 4));
    RESULT_CHECK(m_actions->save(stream));
    return Result("", 0);
}

// 0x4b0f60
float RGE_Action_Object::getSearchRadius()
{
    return static_cast<RGE_Master_Action_Object *>(m_master)->m_searchRadius;
}

// 0x4b0f70
void RGE_Action_Object::startTaskOfActionType(int actionType)
{
    RGE_Task *task = static_cast<RGE_Master_Action_Object *>(m_master)->getTaskByAction(actionType);
    if (task != NULL && !m_actions->hasActionOfType(actionType)) {
        RGE_Action *action = m_actions->createAction(task, NULL, -1.0f, -1.0f, -1.0f);
        if (action != NULL)
            setAction(action);
    }
}

// 0x4b0fe0
// The order and the action of its unit AI for each type of action, and the
// target (its number and class, or -1) and place it goes to, from where it
// stands.
// TODO(decomp): with no target the place is passed as (x, z, y), as the
// executable builds it (the same in TRIBE_Combat_Object's slot 205).
void RGE_Action_Object::notifyUnitAIOfAction(int actionType, RGE_Static_Object *target, float x, float y, float z)
{
    if (m_unitAI == NULL)
        return;
    int order = -1;
    int action = -1;
    switch (actionType) {
    case 9:
        action = 600;
        order = 700;
        break;
    case 0x65:
        action = 0x25a;
        order = 0x2be;
        break;
    case 3:
        action = 0x269;
        order = 0x2cd;
        break;
    case 4:
        action = 0x25d;
        order = 0x2c1;
        break;
    case 5:
        action = 0x261;
        order = 0x2c5;
        break;
    case 1:
        action = 0x262;
        order = 0x2c6;
        break;
    case 0x6e:
        action = 0x265;
        order = 0x2c9;
        break;
    case 0xc:
        action = 0x266;
        order = 0x2ca;
        break;
    case 0xe:
        action = 700;
        order = 800;
        break;
    case 0x6f:
        action = 0x267;
        order = 0x2cb;
        break;
    case 0x68:
        action = 0x25c;
        order = 0x2c0;
        break;
    case 0x69:
        action = 0x25b;
        order = 0x2bf;
        break;
    case 0x6a:
        action = 0x26a;
        order = 0x2ce;
        break;
    }
    m_unitAI->setOrder(order, 1);
    m_unitAI->setCurrentAction(action);
    if (target != NULL) {
        m_unitAI->setCurrentTarget(target->m_id, target->m_master->m_objectClass, x, y, z);
        m_unitAI->addOrderHistory(order, action, getPositionVector(), target->m_id, target->getPositionVector());
    } else {
        m_unitAI->setCurrentTarget(-1, -1, x, y, z);
        m_unitAI->addOrderHistory(order, action, getPositionVector(), -1, Vector3(x, z, y));
    }
    m_unitAI->clearNotifiesAfterOrder();
}

// 0x4b1260
void RGE_Action_Object::setGroups(int groups)
{
    m_selectedGroups = groups;
}

// 0x4b1270
void RGE_Action_Object::addAction(RGE_Action *action)
{
    if (action != NULL)
        m_actions->addAction(action);
}

// 0x4b1290
void RGE_Action_Object::appendAction(RGE_Action *action)
{
    if (action != NULL)
        m_actions->appendAction(action);
}

// 0x4b12b0
// Its actions all let go, and the action given (when there is one) made
// the only one.
void RGE_Action_Object::setAction(RGE_Action *action)
{
    m_actions->removeAll();
    if (action != NULL)
        m_actions->addAction(action);
}

// 0x4b12e0
// Its master's task of a number taken up, unless its actions hold one of
// the task's type already: the action list's action for the task (no
// target, no place) is the one it carries out.
void RGE_Action_Object::startTaskById(short taskId)
{
    RGE_Task *task = static_cast<RGE_Master_Action_Object *>(m_master)->getTask(taskId);
    if (task != NULL && !m_actions->hasActionOfType(task->m_actionType)) {
        RGE_Action *action = m_actions->createAction(task, NULL, -1.0f, -1.0f, -1.0f);
        if (action != NULL)
            setAction(action);
    }
}

// 0x4b1350
Result RGE_Action_Object::load(Stream *stream, BaseWorld *world)
{
    RESULT_CHECK(RGE_Moving_Object::load(stream, world));
    m_type = 40;
    RESULT_CHECK(stream->Read(&m_commandFlag, 1));
    if (g_readVersion >= 6.5f) {
        RESULT_CHECK(stream->Read(&unk_0x155, 1));
    } else {
        unk_0x155 = 0;
    }
    if (g_readVersion >= 11.9f) {
        RESULT_CHECK(stream->Read(&m_selectedGroups, 4));
    } else if (g_readVersion >= 11.58f) {
        RESULT_CHECK(stream->Read(&m_selectedGroups, 2));
    } else {
        m_selectedGroups = 0;
    }
    m_actions = createActionList();
    RESULT_CHECK(m_actions->load(stream));
    return Result("", 0);
}

// 0x4b1630
int RGE_Action_Object::init(RGE_Master_Action_Object *master, WorldPlayerBase *owner, float x, float y, float z)
{
    RGE_Moving_Object::init(master, owner, x, y, z);
    m_type = 40;
    m_commandFlag = 0;
    m_actions = createActionList();
    unk_0x155 = 0;
    m_selectedGroups = 0;
    return 1;
}

// 0x4b16a0
// Slot 45: told to stop: its actions removed unless the one it carries out
// stops by itself (an attack's slot 11).
void RGE_Action_Object::stop()
{
    if (m_actions->stopFirstAction() == 0)
        m_actions->removeAll();
}

// 0x4b16c0
// A change of master: the moving object's, then its actions all removed.
void RGE_Action_Object::changeMaster(RGE_Master_Static_Object *master)
{
    RGE_Moving_Object::changeMaster(master);
    m_actions->removeAll();
}

// 0x4b16e0
// The moving object's update, then the actions': a dead object's (state 3
// and above) all removed; a live one's first carried out (slot 4: the one
// finished (1) or failed (3) removed), or slot 3 while it is carried; an
// object at state 2 with none takes its master's default task. The
// obstruction manager is told whether it moves last.
unsigned char RGE_Action_Object::update()
{
    unsigned char result = RGE_Moving_Object::update();
    RGE_Action_List *actions = m_actions;
    unsigned char state = m_state;
    if (state > 2) {
        if (actions->m_list != NULL) {
            actions->removeAll();
            updateObstructionFlags();
            return result;
        }
    } else if (actions->m_list == NULL) {
        if (state == 2) {
            short task = static_cast<RGE_Master_Action_Object *>(m_master)->m_defaultTaskId;
            if (task != -1) {
                startTaskById(task);
                updateObstructionFlags();
                return result;
            }
        }
    } else if (m_carrier != NULL) {
        actions->updateWhileCarried();
        updateObstructionFlags();
        return result;
    } else {
        char done = actions->update();
        if (done == 3 || done == 1)
            m_actions->removeFirst();
    }
    updateObstructionFlags();
    return result;
}

// 0x4b1780
// Slot 198: work on a target (an object, not itself, or a place) of a kind
// of action (-1 any): its master's task for it, or, when there is none or
// it is a task of action 7, the task of another master of its owner's of
// the same class, kind and task swap group that has one of another action
// (the object becomes that master, slot 24). The action it carries out
// keeps a new target when it is of that task and takes it; an action of
// type 9 on that very target takes a new place. Else a new action for the
// task is taken up; with none, an object that moves goes there (slot 43).
// The unit AI is told of each action (slot 205); +0x199 of it cleared when
// an action was set.
void RGE_Action_Object::startTaskFor(RGE_Static_Object *target, float x, float y, float z, int unk, short kind)
{
    if (target == this)
        return;
    RGE_Task *task = static_cast<RGE_Master_Action_Object *>(m_master)->m_tasks->findTask(this, m_master, target, x,
                                                                                          y, z, kind, 0);
    RGE_Task *found = task;
    if (task == NULL || task->m_actionType == 7) {
        if (static_cast<RGE_Master_Action_Object *>(m_master)->m_taskSwapGroup != 0) {
            for (int i = 0; i < m_owner->m_masterObjectCount; i++) {
                RGE_Master_Action_Object *other = static_cast<RGE_Master_Action_Object *>(m_owner->m_masterObjects[i]);
                RGE_Master_Action_Object *master = static_cast<RGE_Master_Action_Object *>(m_master);
                if (other != NULL && other->m_objectClass == master->m_objectClass && other->m_masterType == master->m_masterType
                    && other->m_taskSwapGroup == master->m_taskSwapGroup
                    && (found = other->m_tasks->findTask(this, master, target, x, y, z, kind, 0)) != NULL
                    && (task == NULL || task->m_actionType != found->m_actionType)) {
                    changeMaster(other);
                    break;
                }
            }
        }
    }
    if (found == NULL) {
        found = task;
        if (task == NULL && kind != -1)
            return;
    }
    RGE_Task *current = m_actions->getTask();
    int retargeted = 0;
    if (current != NULL && found == current && m_actions->getAction()->m_actionType == current->m_actionType
        && m_actions->retarget(target, x, y, z) != 0) {
        notifyUnitAIOfAction(m_actions->getAction()->getActionType(), target, x, y, z);
        retargeted = 1;
    }
    if (m_actions->hasActions() == true && m_actions->getAction()->getTarget() == target
        && m_actions->getAction()->getActionType() == 9 && m_actions->getAction()->retarget(target, x, y, z) != 0) {
        notifyUnitAIOfAction(m_actions->getAction()->getActionType(), target, x, y, z);
        getUnitAI()->m_isAutoAttack = 0;
        return;
    }
    if (retargeted)
        return;
    if (found != NULL) {
        RGE_Action *action = m_actions->createAction(found, target, x, y, z);
        if (action != NULL) {
            notifyUnitAIOfAction(action->getActionType(), target, x, y, z);
            setAction(action);
            getUnitAI()->m_isAutoAttack = 0;
            return;
        }
    }
    if (static_cast<RGE_Master_Action_Object *>(m_master)->m_speed > 0.0f) {
        notifyUnitAIOfAction(1, target, x, y, z);
        moveTo(target, x, y, z);
    }
}

// 0x4b1b90
// Slot 44: told to work on a target (or at a place): slot 198 with the
// flag 1 and any kind, unless the target is itself; +0x155 counted.
void RGE_Action_Object::workOn(RGE_Static_Object *target, float x, float y, float z)
{
    if (target != this) {
        startTaskFor(target, x, y, z, 1, -1);
        unk_0x155++;
    }
}
