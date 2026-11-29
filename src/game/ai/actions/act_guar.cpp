// act_guar.cpp: RGE_Action_Guard (rgeactions.h; the file's name is
// provisional). Reconstructed.

#include "game/ai/actions/rgeactions.h"
#include "Decomp/Placeholders.h"
#include "engine/serialize/stream.h"
#include "game/ai/unitaimodule.h"
#include "game/baseworld.h"
#include "game/world/worldplayerbase.h"
#include "stat_obj.h"

// 0x4ac710
RGE_Action_Guard::RGE_Action_Guard(RGE_Static_Object *unit, RGE_Static_Object *target) : RGE_Action(unit, 1)
{
    m_actionType = 0xd;
    setTarget(target);
}

// The compiler's in the executable (0x4a5a70 deleting, folded); written out
// of line for the browser's virtual table.
RGE_Action_Guard::~RGE_Action_Guard()
{
}

// 0x4ac780
RGE_Action_Guard::RGE_Action_Guard(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    m_actionType = 0xd;
}

// 0x4ac7f0
// Made first with a target and a unit AI: the AI told to guard it (order
// 0x2bd, range 2, priority 100). Done at once (1): the AI does the guarding.
void RGE_Action_Guard::onMadeFirst(unsigned char first)
{
    if (first && m_object->getUnitAI() != NULL && m_target != NULL) {
        RGE_Static_Object *target = m_target;
        m_object->getUnitAI()->order(m_object->m_owner->m_index, 0x2bd, target->m_id, target->m_owner->m_index, target->m_x,
                                     target->m_y, target->m_z, 2.0f, 0, 0, 100);
    }
    setState(1);
}
