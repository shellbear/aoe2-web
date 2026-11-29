// act_expl.cpp: RGE_Action_Explore (rgeactions.h; the file's name is
// provisional). Reconstructed but the save (it has none of its own): the
// constructor, the destructor out of line, slots 7, 10, 13 and 23.

#include "game/ai/actions/rgeactions.h"

#include "game/ai/actions/act_list.h"
#include "game/ai/unitaimodule.h"
#include "masterobject.h"
#include "m_s_obj.h"
#include "stat_obj.h"
#include "task.h"
#include "Decomp/Placeholders.h"
#include "engine/serialize/stream.h"
#include "game/baseworld.h"

// 0x4a9cc0
RGE_Action_Explore::RGE_Action_Explore(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z)
    : RGE_Action(unit, 1)
{
    m_targetX = x;
    m_targetY = y;
    m_actionType = 4;
    m_task = task;
    m_targetZ = z;
}

// The compiler's in the executable (0x4a5a70 deleting, folded); written out
// of line for the browser's virtual table.
RGE_Action_Explore::~RGE_Action_Explore()
{
}

// 0x4a9d50
RGE_Action_Explore::RGE_Action_Explore(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    m_actionType = 4;
}

// 0x4a9dc0
// Made (first or not): to the place (0xb), stopped (3) without one.
void RGE_Action_Explore::onMadeFirst(unsigned char first)
{
    if (m_targetX == -1.0f) {
        setState(3);
        return;
    }
    setState(0xb);
}

// 0x4a9df0
// Any state: the moves under way given up. Stopped (3): the unit's notice
// 0x202 to itself (0x25d), then standing as when done (1) or failed (0xd,
// 0xe). Given up (2): standing, the targets and the place let go. To the
// place (0xb): a move (the task's moving sprite, else the master's
// walking one) as the only sub-action, failed (0xd) when none is made.
void RGE_Action_Explore::setState(unsigned char state)
{
    m_subActions->removeAll();
    m_state = state;
    switch (state) {
    case 3:
        m_object->notify(m_object->m_id, m_object->m_id, 0x202, 0x25d, 0, 0);
    case 1:
    case 0xd:
    case 0xe:
        m_object->new_sprite(m_object->m_master->m_standingSprite);
    default:
        return;
    case 2:
        m_object->new_sprite(m_object->m_master->m_standingSprite);
        setTarget(NULL);
        setTarget2(NULL);
        m_targetX = -1.0f;
        m_targetY = -1.0f;
        m_targetZ = -1.0f;
        return;
    case 0xb:
        break;
    }
    RGE_Sprite *sprite;
    if (m_task == NULL || (sprite = m_task->m_movingSprite) == NULL)
        sprite = static_cast<RGE_Master_Moving_Object *>(m_object->m_master)->m_walkingSprite;
    RGE_Action *move = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, 0.0f, sprite);
    if (move == NULL) {
        setState(0xd);
        return;
    }
    move->setSubActionValue(1);
    m_subActions->addAction(move);
}

// 0x4a9fc0
// Done (1). To the place (0xb): stopped (3) when the move is over or
// failed (1, 2, 3, 5), to the place again (0xb) when its target went (4).
// Failed (0xd): the unit's notice 0x1f9 to itself with the action its unit
// AI carries out, then given up (2); 3.
char RGE_Action_Explore::update()
{
    switch (m_state) {
    case 1:
        return 1;
    case 0xb:
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
        case 3:
        case 5:
            setState(3);
            break;
        case 4:
            setTarget(NULL);
            setState(0xb);
            return 0;
        }
        return 0;
    case 0xd: {
        RGE_Static_Object *unit = m_object;
        int id = unit->m_id;
        unit->notify(id, id, 0x1f9, unit->getUnitAI()->getCurrentAction(), 0, 0);
        setState(2);
        return 3;
    }
    }
    return 0;
}

// 0x4aa080
// A new place on the map (not negative): to it (0xb); stopped (3)
// otherwise. 1.
int RGE_Action_Explore::retarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (x >= 0.0f && y >= 0.0f) {
        m_targetX = x;
        m_targetY = y;
        m_targetZ = z;
        setState(0xb);
        return 1;
    }
    setState(3);
    return 1;
}
