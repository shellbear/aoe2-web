// tact_list.cpp: TRIBE_Action_List (tact_list.h; the file's name is
// provisional). Partly reconstructed: the constructor, the factories of
// the actions of a saved game and of a task (slots 1 and 2); and the
// update of RGE_Action_List's actions (0x4be2f0), which lies here.

#include "keptoutofline.h"
#include "game/ai/actions/tact_list.h"

#include <stdlib.h>

#include "game/ai/actions/action.h"
#include "game/ai/actions/rgeactions.h"
#include "game/ai/actions/tribeactions.h"
#include "task.h"
#include "Decomp/Placeholders.h"

// 0x4bd070
TRIBE_Action_List::TRIBE_Action_List(RGE_Static_Object *object) : RGE_Action_List(object)
{
}

// 0x4bd0d0 (deleting)
// The scalar deleting destructor of the compiler's destructor (implicit).
KEPT_OUT_OF_LINE_CALLED(TRIBE_Action_List::~TRIBE_Action_List);

// 0x4bd130
// The base list's (0x4acb70) for any other type.
RGE_Action *TRIBE_Action_List::loadAction(Result *result, Stream *stream, short type)
{
    switch (type) {
    case 3:
        return new RGE_Action_Enter(result, stream, m_object);
    case 0xc:
        return new RGE_Action_Transport(result, stream, m_object);
    case 0xe:
        return new RGE_Action_TransportOverWall(result, stream, m_object);
    case 0x65:
        return new TRIBE_Action_Build(result, stream, m_object);
    case 0x66:
        return new TRIBE_Action_Make_Obj(result, stream, m_object);
    case 0x67:
        return new TRIBE_Action_Make_Tech(result, stream, m_object);
    case 0x68:
        return new TRIBE_Action_Convert(result, stream, m_object);
    case 0x69:
        return new TRIBE_Action_Heal(result, stream, m_object);
    case 0x6a:
        return new TRIBE_Action_Repair(result, stream, m_object, 1);
    case 0x6b:
        return new TRIBE_Action_Artifact(result, stream, m_object);
    case 0x6c:
        return new TRIBE_Action_Discovery_Artifact(result, stream, m_object);
    case 0x6e:
        return new TRIBE_Action_Hunt(result, stream, m_object);
    case 0x6f:
        return new TRIBE_Action_Trade(result, stream, m_object);
    case 0x78:
        return new TRIBE_Action_Wonder(result, stream, m_object);
    case 0x79:
        return new TRIBE_Action_Farm(result, stream, m_object);
    case 0x7a:
        return new TRIBE_Action_Gather(result, stream, m_object);
    case 0x7b:
        return new TRIBE_Action_Housing(result, stream, m_object);
    case 0x7c:
        return new TRIBE_Action_Pack(result, stream, m_object);
    case 0x7d:
        return new TRIBE_Action_Unpack(result, stream, m_object);
    case 0x83:
        return new TRIBE_Action_Offboard_Trade(result, stream, m_object);
    case 0x84:
        return new TRIBE_Action_Pickup_Relic(result, stream, m_object);
    case 0x85:
        return new TRIBE_Action_Charge(result, stream, m_object);
    case 0x86:
        return new TRIBE_Action_Unit_Transform(result, stream, m_object);
    case 0x87:
        return new TRIBE_Action_Capture(result, stream, m_object);
    case 0x88:
        return new TRIBE_Action_Deliver_Relic(result, stream, m_object);
    case 0x95:
        return new TRIBE_Action_Shepherd(result, stream, m_object);
    default:
        return RGE_Action_List::loadAction(result, stream, type);
    }
}

// 0x4bd940
// The base list's (0x4ace70) for any other action.
RGE_Action *TRIBE_Action_List::createAction(RGE_Task *task, RGE_Static_Object *target, float x, float y, float z)
{
    switch (task->m_actionType) {
    case 3:
        return new RGE_Action_Enter(m_object, task, target);
    case 0xc:
        return new RGE_Action_Transport(m_object, task, x, y, z);
    case 0xe:
        return new RGE_Action_TransportOverWall(m_object, task, x, y, z);
    case 0x65:
        if (target != NULL)
            return new TRIBE_Action_Build(m_object, task, target);
        return new TRIBE_Action_Build(m_object, task, x, y, z);
    case 0x68:
        if (target != NULL)
            return new TRIBE_Action_Convert(m_object, task, target);
        return new TRIBE_Action_Convert(m_object, task, x, y, z);
    case 0x69:
        if (target != NULL)
            return new TRIBE_Action_Heal(m_object, task, target);
        return new TRIBE_Action_Heal(m_object, task, x, y, z);
    case 0x6a:
        if (target != NULL)
            return new TRIBE_Action_Repair(m_object, task, target);
        return new TRIBE_Action_Repair(m_object, task, x, y, z);
    case 0x6b:
        if (target != NULL)
            return new TRIBE_Action_Artifact(m_object, task, target);
        return new TRIBE_Action_Artifact(m_object, task, x, y, z);
    case 0x6c:
        if (target != NULL)
            return new TRIBE_Action_Discovery_Artifact(m_object, task, target);
        return new TRIBE_Action_Discovery_Artifact(m_object, task, x, y, z);
    case 0x6e:
        if (target != NULL)
            return new TRIBE_Action_Hunt(m_object, task, target);
        return new TRIBE_Action_Hunt(m_object, task, x, y, z);
    case 0x6f:
        if (target != NULL)
            return new TRIBE_Action_Trade(m_object, task, target);
        return new TRIBE_Action_Trade(m_object, task, x, y, z);
    case 0x78:
        return new TRIBE_Action_Wonder(m_object);
    case 0x79:
        return new TRIBE_Action_Farm(m_object, task);
    case 0x7a:
        return new TRIBE_Action_Gather(m_object, task, target);
    case 0x7b:
        return new TRIBE_Action_Housing(m_object, -1);
    case 0x7d:
        return new TRIBE_Action_Unpack(m_object, target, x, y, -1);
    case 0x83:
        return new TRIBE_Action_Offboard_Trade(m_object, task, x, y, z);
    case 0x84:
        return new TRIBE_Action_Pickup_Relic(m_object, task, target);
    case 0x87:
        return new TRIBE_Action_Capture(m_object, target);
    case 0x88:
        return new TRIBE_Action_Deliver_Relic(m_object, task, target);
    case 0x95:
        return new TRIBE_Action_Shepherd(m_object, task, target);
    default:
        return RGE_Action_List::createAction(task, target, x, y, z);
    }
}

// 0x4be2f0
int RGE_Action_List::updateAll()
{
    int count = 0;
    if (m_list == NULL)
        return 0;
    RGE_Action_Node *previous = NULL;
    RGE_Action_Node *node = m_list;
    do {
        char state = node->action->update();
        RGE_Action_Node *next;
        if (state == 1 || state == 3) {
            next = node->next;
            if (previous == NULL)
                m_list = next;
            else
                previous->next = next;
            if (node->action != NULL)
                delete node->action;
            free(node);
        }
        else {
            count++;
            next = node->next;
            previous = node;
        }
        node = next;
    } while (node != NULL);
    return count;
}
