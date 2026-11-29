// action.cpp: RGE_Action (action.h). Partly reconstructed: the
// constructors, the destructor, the object (slot 1), the read, the rehook
// and the save (slots 2, 4 and 5), a new list of actions (slot 3), the
// type (slot 6), slots 8 and 9 and the targets (slots 19, 21, 22).

#include "game/ai/actions/action.h"

#include "Decomp/Placeholders.h"

#include <stddef.h>

#include "game/baseworld.h"
#include "game/world/worldplayerbase.h"
#include "masterobject.h"
#include "stat_obj.h"
#include "task.h"
#include "engine/render/sprite.h"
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

// 0x4a45d0
RGE_Action::RGE_Action(RGE_Static_Object *unit, int setUnit) : m_targetId(-1), m_target2Id(-1), m_targetMovedState(0)
{
    if (setUnit != 0)
        setObject(unit);
}

// 0x4a4610
RGE_Action::RGE_Action(Result *result, Stream *stream, RGE_Static_Object *object, int load)
    : m_targetId(-1), m_target2Id(-1), m_targetMovedState(0)
{
    if (load)
        *result = setup(stream, object);
}

// 0x4a4700, 0x4a4760 (deleting)
RGE_Action::~RGE_Action()
{
    setTarget(NULL);
    setTarget2(NULL);
    if (m_subActions != NULL) {
        delete m_subActions;
        m_subActions = NULL;
    }
}

// 0x4a4790
void RGE_Action::changeMaster(RGE_Master_Static_Object *master)
{
    RGE_Task_List *tasks;
    if (m_task != NULL && (tasks = ((RGE_Master_Action_Object *)master)->m_tasks) != NULL) {
        for (int i = tasks->m_count - 1; i >= 0; i--) {
            RGE_Task *task = tasks->m_tasks[i];
            if (task->m_actionType == m_task->m_actionType) {
                if (i < 0)
                    return;
                RGE_Task **found = &tasks->m_tasks[i];
                RGE_Sprite *sprite = m_object->m_sprite;
                RGE_Sprite *taskSprite;
                if ((sprite == (taskSprite = task->m_movingSprite) || sprite == (taskSprite = task->m_proceedingSprite)
                     || sprite == (taskSprite = task->m_workingSprite)
                     || sprite == (taskSprite = task->m_carryingSprite))
                    && taskSprite != NULL) {
                    m_object->new_sprite(taskSprite);
                    task = *found;
                }
                replaceTaskSprites(master, m_task, task);
                m_subActions->replaceTaskSprites(master, m_task, *found);
                m_task = *found;
                return;
            }
        }
        return;
    }
    replaceTaskSprites(master, NULL, NULL);
    m_subActions->replaceTaskSprites(master, NULL, NULL);
}

// 0x4a4860
RGE_Action_List *RGE_Action::createActionList(RGE_Static_Object *object)
{
    return new RGE_Action_List(m_object);
}

// 0x4a4ae0
RGE_Static_Object *RGE_Action::getTarget2()
{
    if (m_target2Id >= 0)
        return m_object->m_owner->m_world->getObject(m_target2Id);
    return NULL;
}

// 0x4a48f0
String RGE_Action::getStateName()
{
    switch (m_state) {
    case 0:
        return String("None");
    case 1:
        return String("Done");
    case 2:
        return String("Wait");
    case 3:
        return String("Search");
    case 4:
        return String("Goto");
    case 5:
        return String("Goto2");
    case 6:
        return String("Work");
    case 7:
        return String("Work2");
    case 8:
        return String("Return");
    case 9:
        return String("Turn");
    case 10:
        return String("Delay");
    case 0xb:
        return String("Move");
    case 0xc:
        return String("Attack");
    case 0xd:
        return String("Failed");
    case 0xe:
        return String("Invalidated");
    case 0xf:
        return String("MoveNoSearch");
    default:
        return "Unknown";
    }
}

// 0x4a4b00
RGE_Static_Object *RGE_Action::getTarget()
{
    if (m_targetId >= 0)
        return m_object->m_owner->m_world->getObject(m_targetId);
    return NULL;
}

// 0x4a4b20
char RGE_Action::updateWhileCarried()
{
    if (m_target != NULL && m_target->m_state >= 7)
        setTarget(NULL);
    if (m_target2 != NULL && m_target2->m_state >= 7)
        setTarget2(NULL);
    return 1;
}

// Slot 9: the same body as slot 8 (the linker kept one, at 0x4a4b20).
char RGE_Action::updateQueued()
{
    if (m_target != NULL && m_target->m_state >= 7)
        setTarget(NULL);
    if (m_target2 != NULL && m_target2->m_state >= 7)
        setTarget2(NULL);
    return 1;
}

// 0x4a4b60
// The targets setup kept as numbers found again in the world (their
// numbers kept again), then the list's actions rehooked.
Result RGE_Action::rehook()
{
    if (m_target != NULL) {
        m_target = m_object->getObject((int)m_target);
        if (m_target == NULL)
            return Result(0, "", 0, "Failed to rehook action object 1");
        m_targetId = m_target->m_id;
    }
    if (m_target2 != NULL) {
        m_target2 = m_object->getObject((int)m_target2);
        if (m_target2 == NULL)
            return Result(0, "", 0, "Failed to rehook action object 2");
        m_target2Id = m_target2->m_id;
    }
    if (m_subActions != NULL)
        RESULT_CHECK(m_subActions->rehook());
    return Result("", 0);
}

// 0x4a4cd0
// The action into a saved game: its type and state, its targets by their
// numbers (-1 for none, twice: the objects' and the kept ones), the place,
// the timer, +0x3d, its task's number, +0x3c, the list of actions and its
// sprite's number (-1 for none).
Result RGE_Action::save(Stream *stream)
{
    RESULT_CHECK(stream->Write(&m_actionType, 2));
    RESULT_CHECK(stream->Write(&m_state, 1));
    int id;
    if (m_target == NULL)
        id = -1;
    else
        id = m_target->m_id;
    RESULT_CHECK(stream->Write(&id, 4));
    if (m_target2 == NULL)
        id = -1;
    else
        id = m_target2->m_id;
    RESULT_CHECK(stream->Write(&id, 4));
    RESULT_CHECK(stream->Write(&m_targetId, 4));
    RESULT_CHECK(stream->Write(&m_target2Id, 4));
    RESULT_CHECK(stream->Write(&m_targetX, 4));
    RESULT_CHECK(stream->Write(&m_targetY, 4));
    RESULT_CHECK(stream->Write(&m_targetZ, 4));
    RESULT_CHECK(stream->Write(&m_timer, 4));
    RESULT_CHECK(stream->Write(&m_targetMovedState, 1));
    short number;
    if (m_task == NULL)
        number = -1;
    else
        number = m_task->m_id;
    RESULT_CHECK(stream->Write(&number, 2));
    RESULT_CHECK(stream->Write(&m_subActionValue, 1));
    RESULT_CHECK(m_subActions->save(stream));
    if (m_sprite == NULL)
        number = -1;
    else
        number = m_sprite->m_id;
    RESULT_CHECK(stream->Write(&number, 2));
    return Result("", 0);
}

// 0x4a5230
void RGE_Action::setSubActionValue(unsigned char value)
{
    m_subActionValue = value;
}

// 0x4a5240
void RGE_Action::setState(unsigned char state)
{
    m_state = state;
}

// 0x4a5250
void RGE_Action::setTarget2(RGE_Static_Object *target)
{
    if (m_target2 != NULL && m_target2 != target) {
        RGE_Static_Object *old = m_object->m_owner->m_world->getObject(m_target2Id);
        if (old != NULL)
            old->removeTargetingObject(m_object);
    }
    if (m_target2 != target) {
        m_target2 = target;
        if (target != NULL) {
            m_target2Id = target->m_id;
            target->addTargetingObject(m_object, m_actionType, 0);
            return;
        }
        m_target2Id = -1;
    }
}

// 0x4a52c0
void RGE_Action::setTarget(RGE_Static_Object *target)
{
    if (m_target != NULL && m_target != target) {
        RGE_Static_Object *old = m_object->m_owner->m_world->getObject(m_targetId);
        if (old != NULL)
            old->removeTargetingObject(m_object);
    }
    if (m_target != target) {
        m_target = target;
        if (target != NULL) {
            m_targetId = target->m_id;
            target->addTargetingObject(m_object, m_actionType, 0);
            return;
        }
        m_targetId = -1;
    }
}

// 0x4a5330
// The action read from a saved game for an object (what save writes after
// the type, which the list read): a new list of actions, the state, the
// targets' numbers (kept where the targets go, 0 for none, until the
// links are made again), the kept numbers, the place, the timer, +0x3d
// (from version 9.92, else 0), the task (by its number in the master's
// list), +0x3c, the list's actions and the sprite.
Result RGE_Action::setup(Stream *stream, RGE_Static_Object *object)
{
    m_actionType = 0;
    m_object = object;
    m_subActions = createActionList(object);
    RESULT_CHECK(stream->Read(&m_state, 1));
    int id;
    RESULT_CHECK(stream->Read(&id, 4));
    if (id == -1)
        id = 0;
    m_target = (RGE_Static_Object *)id;
    RESULT_CHECK(stream->Read(&id, 4));
    if (id == -1)
        id = 0;
    m_target2 = (RGE_Static_Object *)id;
    RESULT_CHECK(stream->Read(&m_targetId, 4));
    RESULT_CHECK(stream->Read(&m_target2Id, 4));
    RESULT_CHECK(stream->Read(&m_targetX, 4));
    RESULT_CHECK(stream->Read(&m_targetY, 4));
    RESULT_CHECK(stream->Read(&m_targetZ, 4));
    RESULT_CHECK(stream->Read(&m_timer, 4));
    if (g_readVersion >= 9.92f)
        RESULT_CHECK(stream->Read(&m_targetMovedState, 1))
    else
        m_targetMovedState = 0;
    short number;
    RESULT_CHECK(stream->Read(&number, 2));
    if (number == -1)
        m_task = NULL;
    else
        m_task = ((RGE_Master_Action_Object *)m_object->m_master)->m_tasks->m_tasks[number];
    RESULT_CHECK(stream->Read(&m_subActionValue, 1));
    RESULT_CHECK(m_subActions->load(stream));
    RESULT_CHECK(stream->Read(&number, 2));
    m_sprite = m_object->getWorldSprite(number);
    return Result("", 0);
}

// 0x4a5880
int RGE_Action::setObject(RGE_Static_Object *object)
{
    m_actionType = 0;
    m_state = 0;
    m_target = NULL;
    m_target2 = NULL;
    m_targetX = 0.0f;
    m_targetY = 0.0f;
    m_targetZ = 0.0f;
    m_timer = 0.0f;
    m_task = NULL;
    m_object = object;
    m_subActions = createActionList(object);
    m_sprite = NULL;
    m_subActionValue = 0;
    m_targetMovedState = 0;
    return 1;
}

// 0x4a58d0
unsigned char RGE_Action::getSubActionValue()
{
    return m_subActionValue;
}

// 0x4a58e0
float RGE_Action::getTargetX()
{
    return m_targetX;
}

// The linker kept one body (0x4a58f0, rmm_base.cpp's) for this and the
// other getters of a float at +0x24.
float RGE_Action::getTargetY()
{
    return m_targetY;
}

// 0x4a5900
float RGE_Action::getTargetZ()
{
    return m_targetZ;
}

// 0x4a5920
// The targets let go once gone (their state 7 or above); then the list's update
// while it holds actions, else whether it is done.
char RGE_Action::update()
{
    if (m_target != NULL && m_target->m_state >= 7)
        setTarget(NULL);
    if (m_target2 != NULL && m_target2->m_state >= 7)
        setTarget2(NULL);
    if (m_subActions->m_list != NULL)
        return m_subActions->update();
    return m_state == 1;
}

// 0x4a5910
short RGE_Action::getActionType()
{
    return m_actionType;
}

// 0x439d50 (the linker's one body for many functions that return 0)
// Slot 11: stopping it: nothing to do here.
int RGE_Action::stop()
{
    return 0;
}

// Slot 7: empty (the linker's one body, 0x43a3d0).
void RGE_Action::onMadeFirst(unsigned char unk)
{
}

// Slots 12 and 13: the linker's one body (0x4773a0) for the empty
// functions of four arguments that return 0.
int RGE_Action::offerTarget(RGE_Static_Object *target, float x, float y, float z)
{
    return 0;
}

int RGE_Action::retarget(RGE_Static_Object *target, float x, float y, float z)
{
    return 0;
}

// Slot 17: the linker's one empty body of three arguments (0x43c7a0).
void RGE_Action::replaceTaskSprites(RGE_Master_Static_Object *master, RGE_Task *oldTask, RGE_Task *newTask)
{
}
