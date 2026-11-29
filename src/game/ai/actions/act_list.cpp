// act_list.cpp: RGE_Action_List (act_list.h; the file's name is
// provisional). Partly reconstructed: the constructor, the destructor,
// adding an action, the factories of the actions of a saved game and of a
// task (slots 1 and 2), removing the actions, the load, the rehook and the
// save.

#include "game/ai/actions/act_list.h"

#include <stdlib.h>

#include "game/ai/actions/action.h"
#include "game/ai/actions/rgeactions.h"
#include "game/ai/unitaimodule.h"
#include "masterobject.h"
#include "task.h"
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

// 0x4ac880
RGE_Action_List::RGE_Action_List(RGE_Static_Object *object) : m_object(object), m_list(NULL)
{
}

// 0x4ac8a0, 0x4ac8f0 (deleting)
RGE_Action_List::~RGE_Action_List()
{
    removeAll();
    m_object = NULL;
    m_list = NULL;
}

// 0x4ac920
int RGE_Action_List::offerTarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (m_list != NULL)
        return m_list->action->offerTarget(target, x, y, z);
    return 0;
}

// 0x4ac970
int RGE_Action_List::stopFirstAction()
{
    if (m_list != NULL)
        return m_list->action->stop();
    return 0;
}

// 0x4ac990
int RGE_Action_List::retarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (m_list != NULL)
        return m_list->action->retarget(target, x, y, z);
    return 0;
}

// 0x4ac9e0
void RGE_Action_List::addAction(RGE_Action *action)
{
    if (m_object->m_state > 2) {
        if (action != NULL)
            delete action;
        return;
    }
    RGE_Action_Node *node = static_cast<RGE_Action_Node *>(calloc(1, sizeof(RGE_Action_Node)));
    if (node != NULL) {
        node->action = action;
        node->next = m_list;
        m_list = node;
        action->onMadeFirst(1);
    }
}

// 0x4aca40
void RGE_Action_List::appendAction(RGE_Action *action)
{
    if (m_object->m_state > 2) {
        if (action != NULL)
            delete action;
        return;
    }
    RGE_Action_Node *node = static_cast<RGE_Action_Node *>(calloc(1, sizeof(RGE_Action_Node)));
    if (node != NULL) {
        node->action = action;
        node->next = NULL;
        RGE_Action_Node *last = m_list;
        if (last != NULL) {
            RGE_Action_Node **link;
            do {
                link = &last->next;
                last = *link;
            } while (last != NULL);
            *link = node;
        } else {
            m_list = node;
        }
        action->onMadeFirst(1);
    }
}

// 0x4acb10
void RGE_Action_List::changeMaster(int master)
{
    for (RGE_Action_Node *node = m_list; node != NULL; node = node->next)
        node->action->changeMaster((RGE_Master_Static_Object *)master);
}

// 0x4acb40
void RGE_Action_List::replaceTaskSprites(RGE_Master_Static_Object *master, RGE_Task *oldTask, RGE_Task *newTask)
{
    for (RGE_Action_Node *node = m_list; node != NULL; node = node->next)
        node->action->replaceTaskSprites(master, oldTask, newTask);
}

// 0x4acb70
RGE_Action *RGE_Action_List::loadAction(Result *result, Stream *stream, short type)
{
    switch (type) {
    case 1:
        return new RGE_Action_Move_To(result, stream, m_object);
    case 3:
        return new RGE_Action_Enter(result, stream, m_object);
    case 4:
        return new RGE_Action_Explore(result, stream, m_object);
    case 5:
        return new RGE_Action_Gather(result, stream, m_object);
    case 8:
        return new RGE_Action_Missile(result, stream, m_object);
    case 9:
        return new RGE_Action_Attack(result, stream, m_object);
    case 10:
        return new RGE_Action_Bird(result, stream, m_object);
    case 0xd:
        return new RGE_Action_Guard(result, stream, m_object);
    case 0x15:
        return new RGE_Action_Make(result, stream, m_object);
    }
    return NULL;
}

// 0x4ace70
// An attack tells the unit's AI first (600, and the target or the place);
// the attack takes the task's moving and proceeding sprites, its range,
// and the unit's master's minimum range, missile and frame delay.
// same 0.986: the compiler's placement of the cases' blocks only.
RGE_Action *RGE_Action_List::createAction(RGE_Task *task, RGE_Static_Object *target, float x, float y, float z)
{
    switch (task->m_actionType) {
    case 4:
        return new RGE_Action_Explore(m_object, task, x, y, z);
    case 5:
        if (target != NULL)
            return new RGE_Action_Gather(m_object, task, target);
        return new RGE_Action_Gather(m_object, task, x, y, z);
    case 7:
        if (m_object->getUnitAI() != NULL) {
            m_object->getUnitAI()->setCurrentAction(600);
            if (target != NULL)
                m_object->getUnitAI()->setCurrentTargetAt(target->m_id, target->m_x, target->m_y, target->m_z);
            else
                m_object->getUnitAI()->setCurrentTargetAt(-1, x, y, z);
        }
        if (target != NULL) {
            RGE_Master_Combat_Object *master = (RGE_Master_Combat_Object *)m_object->m_master;
            return new RGE_Action_Attack(m_object, target, task->m_movingSprite, task->m_proceedingSprite, NULL,
                                         task->m_workRange, master->m_minRange, master->m_projectileId,
                                         master->m_frameDelay);
        }
        else {
            RGE_Master_Combat_Object *master = (RGE_Master_Combat_Object *)m_object->m_master;
            return new RGE_Action_Attack(m_object, x, y, z, task->m_movingSprite, task->m_proceedingSprite, NULL,
                                         task->m_workRange, master->m_minRange, master->m_projectileId,
                                         master->m_frameDelay);
        }
    case 10:
        return new RGE_Action_Bird(m_object, task, x, y, z);
    case 0xd:
        return new RGE_Action_Guard(m_object, target);
    case 0x15:
        return new RGE_Action_Make(m_object, task);
    }
    return NULL;
}

// 0x4acac0
void RGE_Action_List::putBack(RGE_Action *action)
{
    if (m_object->m_state > 2) {
        if (action != NULL)
            delete action;
        return;
    }
    RGE_Action_Node *node = static_cast<RGE_Action_Node *>(calloc(1, sizeof(RGE_Action_Node)));
    if (node != NULL) {
        node->action = action;
        node->next = m_list;
        m_list = node;
    }
}

// 0x4ad280
void RGE_Action_List::removeAll()
{
    while (m_list != NULL)
        removeFirst();
}

// 0x4ad2a0
RGE_Action *RGE_Action_List::getByType(int type)
{
    for (RGE_Action_Node *node = m_list; node != NULL; node = node->next) {
        if (node->action->getActionType() == type)
            return node->action;
    }
    return NULL;
}

// 0x4ad2e0
RGE_Action *RGE_Action_List::getAction()
{
    if (m_list != NULL)
        return m_list->action;
    return NULL;
}

// 0x4ad2f0
String RGE_Action_List::vfunc_5()
{
    return "";
}

// 0x4ad360
RGE_Task *RGE_Action_List::getTask()
{
    if (m_list != NULL)
        return m_list->action->m_task;
    return NULL;
}

// 0x4ad370
bool RGE_Action_List::hasActions()
{
    return m_list != NULL;
}

// 0x4ad380
int RGE_Action_List::hasActionOfType(int type)
{
    for (RGE_Action_Node *node = m_list; node != NULL; node = node->next) {
        if (node->action->getActionType() == type)
            return 1;
    }
    return 0;
}

// 0x4ad3c0
// The first action's slot 8, then slot 9 of each one after it; the first
// removed when done (1). Done (1) with none.
char RGE_Action_List::updateWhileCarried()
{
    if (m_list == NULL)
        return 1;
    char state = m_list->action->updateWhileCarried();
    for (RGE_Action_Node *node = m_list->next; node != NULL; node = node->next)
        node->action->updateQueued();
    if (state == 1)
        removeFirst();
    return state;
}

// 0x4ad410
// Exact: the loop is a `do { } while (true)`, which the
// compiler turns around as the executable has it (the type's read at the
// top and at the bottom, sharing its failure's block); a `for (;;)` gave
// 0.817.
// The list emptied; then each action's type (two bytes) and the action of
// that type (slot 1), put last, until a type 0.
Result RGE_Action_List::load(Stream *stream)
{
    if (m_list != NULL)
        removeAll();
    RGE_Action_Node *last = NULL;
    short type;
    do {
        RESULT_CHECK(stream->Read(&type, 2));
        if (type == 0)
            break;
        Result result;
        RGE_Action *action = loadAction(&result, stream, type);
        if (!result)
            return static_cast<const Result &>(result);
        RGE_Action_Node *node = static_cast<RGE_Action_Node *>(calloc(1, sizeof(RGE_Action_Node)));
        node->action = action;
        node->next = NULL;
        if (last != NULL)
            last->next = node;
        else
            m_list = node;
        last = node;
    } while (true);
    return Result();
}

// 0x4ad680
Result RGE_Action_List::rehook()
{
    for (RGE_Action_Node *node = m_list; node != NULL; node = node->next)
        RESULT_CHECK(node->action->rehook());
    return Result();
}

// 0x4ad7f0
void RGE_Action_List::removeFirst()
{
    RGE_Action_Node *node = m_list;
    if (node != NULL) {
        m_list = node->next;
        if (node->action != NULL)
            delete node->action;
        free(node);
        if (m_list != NULL && m_object->m_state < 3)
            m_list->action->onMadeFirst(0);
    }
}


// 0x4ad840
RGE_Action *RGE_Action_List::takeFirst()
{
    RGE_Action_Node *node = m_list;
    if (node == NULL)
        return NULL;
    m_list = node->next;
    RGE_Action *action = node->action;
    free(node);
    if (m_list != NULL && m_object->m_state < 3)
        m_list->action->onMadeFirst(0);
    return action;
}

// 0x4ad880
// What a saved game keeps of the actions: each one's save in turn (its
// slot 5), then a type 0 as the end (an int, two bytes of it).
// Exact: the walk is a `while` loop (a `for` loop gave
// 0.854: the compiler then kept a block letting go of the failed result's
// counted pointer for each check where the executable shares one).
Result RGE_Action_List::save(Stream *stream)
{
    RGE_Action_Node *node = m_list;
    while (node != NULL) {
        RESULT_CHECK(node->action->save(stream));
        node = node->next;
    }
    int end = 0;
    RESULT_CHECK(stream->Write(&end, 2));
    return Result();
}

// 0x4ada60
// The first action's update (slot 10), then slot 9 of each one after it
// while the list still holds one; the first removed when done (1). Done
// (1) with none.
char RGE_Action_List::update()
{
    if (m_list == NULL)
        return 1;
    char state = m_list->action->update();
    if (m_list != NULL) {
        for (RGE_Action_Node *node = m_list->next; node != NULL; node = node->next)
            node->action->updateQueued();
        if (state == 1)
            removeFirst();
    }
    return state;
}
