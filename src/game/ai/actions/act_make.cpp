// act_make.cpp: RGE_Action_Make (rgeactions.h; the file's name is
// provisional). Partly reconstructed: the constructor, the destructor out
// of line, slots 7, 10 and 23; not the save (slot 5).

#include "keptoutofline.h"
#include "game/ai/actions/rgeactions.h"

#include "game/baseworld.h"
#include "game/world/worldplayerbase.h"
#include "masterobject.h"
#include "stat_obj.h"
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

// 0x4adab0
RGE_Action_Make::RGE_Action_Make(RGE_Static_Object *unit, RGE_Task *task) : RGE_Action(unit, 1)
{
    m_actionType = 0x15;
    m_task = task;
    m_workTime = 120.0f;
}

// 0x4adc20 (deleting)
// The scalar deleting destructor of the compiler's destructor (implicit).
KEPT_OUT_OF_LINE_CALLED(RGE_Action_Make::~RGE_Action_Make);

// 0x4adb30
RGE_Action_Make::RGE_Action_Make(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    if (*result) {
        m_actionType = 0x15;
        if (g_readVersion >= 9.41f)
            *result = stream->Read(&m_workTime, 4);
        else
            m_workTime = 120.0f;
    }
}

// 0x4adc80
// Slot 7: the work starts (state 6); the unit holds the task's resource
// (none of it yet) when it holds another.
void RGE_Action_Make::onMadeFirst(unsigned char unk)
{
    setState(6);
    short resource = m_task->m_resourceIn;
    if (resource >= 0 && m_object->m_heldAttribute != resource)
        m_object->setHeldAttributeAndAmount(resource, 0.0f);
}

// 0x4adcc0
// Slot 23: in state 6 the time to work, from the player's attribute 36
// for the resource 0x10, else its attribute 88 (also kept at +0x40).
void RGE_Action_Make::setState(unsigned char state)
{
    m_state = state;
    if (state == 6) {
        float *attributes = m_object->m_owner->m_attributes;
        if (m_task->m_resourceIn == 0x10)
            m_timer = m_workTime = attributes[36];
        else
            m_timer = m_workTime = attributes[88];
    }
}

// 0x4add10
// Slot 10: state 1 is done; in state 6, while there is time left (or none
// was given), the unit makes its master's work rate times the task's times
// the world's time step: into the player's resource (the task's +0x30 set)
// or into what it holds; the time less what it gained. Out of time with
// nothing held, the unit's slot 30.
char RGE_Action_Make::update()
{
    switch (m_state) {
    case 1:
        return 1;
    case 6:
        if (m_timer > 0.0 || m_workTime <= 0.0) {
            RGE_Static_Object *unit = m_object;
            RGE_Task *task = m_task;
            WorldPlayerBase *owner = unit->m_owner;
            float held = unit->m_heldAmount;
            float amount = static_cast<RGE_Master_Action_Object *>(unit->m_master)->m_workRate * task->m_workValue1
                           * owner->m_world->m_worldTimeDeltaSeconds;
            if (task->m_gatherType != 0)
                owner->setAttribute(task->m_resourceIn, amount, 0);
            else
                unit->setHeldAmount(amount, 1, 1);
            m_timer = m_timer - (m_object->m_heldAmount - held);
        } else if (m_object->m_heldAmount <= 0.0) {
            m_object->kill();
            return 0;
        }
        break;
    }
    return 0;
}

// The linker kept one body for this and the saves of the same form
// (0x4a9460, act_entr.cpp's RGE_Action_Enter::save): the action's, then +0x40.
Result RGE_Action_Make::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(&m_workTime, 4));
    return Result();
}
