// tact_farm.cpp: TRIBE_Action_Farm (tribeactions.h; the file's name is
// provisional). Reconstructed.

#include "game/ai/actions/tribeactions.h"

#include "game/baseworld.h"
#include "game/world/worldplayerbase.h"
#include "actn_obj.h"
#include "map.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "Decomp/Placeholders.h"
#include "engine/serialize/stream.h"

// 0x4b7fa0
TRIBE_Action_Farm::TRIBE_Action_Farm(RGE_Static_Object *unit, RGE_Task *task) : RGE_Action(unit, 1)
{
    m_actionType = 0x79;
    m_task = task;
}

// The compiler's in the executable (0x4a5a70 deleting, folded); written out
// of line for the browser's virtual table.
TRIBE_Action_Farm::~TRIBE_Action_Farm()
{
}

// 0x4b8010
TRIBE_Action_Farm::TRIBE_Action_Farm(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    m_actionType = 0x79;
}

// 0x4b8080
// Growing (100); a selected farm (bit 0 of +0x3a) taken out of its owner's
// selection and of its groups (+0x158).
void TRIBE_Action_Farm::onMadeFirst(unsigned char first)
{
    setState(100);
    if (m_object->m_selectionFlags & 1) {
        m_object->m_owner->removeFromSelection(m_object);
        static_cast<RGE_Action_Object *>(m_object)->m_selectedGroups = 0;
    }
}

// 0x4b80b0
// Growing (100): the timer from the owner's attribute 36.
void TRIBE_Action_Farm::setState(unsigned char state)
{
    m_state = state;
    if (state == 100)
        m_timer = m_object->m_owner->m_attributes[36];
}

// 0x4b80e0
// The tile's terrain read first. Growing and grown (100, 0x65): with
// nothing left (+0x54 0) to spent (0x66); else 1000 held, and growing's
// timer down, then the grown look (8, or 0x40 on the terrain 0x3f) and on
// (0x65). Spent (0x66, 0x67): food again, growing; the timer down, then
// the spent look (7, or 0x3f on the terrain 0x40) and on (0x67), and from
// 0x67 its slot 30 and done.
char TRIBE_Action_Farm::update()
{
    unsigned char terrain = m_object->m_owner->m_world->m_map->terrainAt((short)(int)m_object->m_y, (short)(int)m_object->m_x);
    switch (m_state) {
    case 1:
        return 1;
    case 100:
    case 0x65:
        if (m_object->m_workerCount == 0) {
            setState(0x66);
        }
        else {
            m_object->setHeldAmount(1000.0f, 0, 0);
            if (m_state == 100) {
                m_timer = m_timer - m_object->m_owner->m_world->m_worldTimeDeltaSeconds;
                if (m_timer <= 0.0f) {
                    static_cast<TRIBE_Building_Object *>(m_object)->setTerrain(terrain == 0x3f ? 0x40 : 8);
                    setState(0x65);
                    return 0;
                }
            }
        }
        break;
    case 0x66:
    case 0x67: {
        RGE_Static_Object *unit = m_object;
        if (unit->m_workerCount > 0) {
            setState(100);
            return 0;
        }
        m_timer = m_timer - unit->m_owner->m_world->m_worldTimeDeltaSeconds;
        if (m_timer <= 0.0f) {
            if (m_state == 0x66) {
                static_cast<TRIBE_Building_Object *>(m_object)->setTerrain(terrain == 0x40 ? 0x3f : 7);
                setState(0x67);
                return 0;
            }
            unit->kill();
            setState(1);
            return 0;
        }
        break;
    }
    }
    return 0;
}
