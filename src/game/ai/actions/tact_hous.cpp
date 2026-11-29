// tact_hous.cpp: TRIBE_Action_Housing (tribeactions.h; the file's name is
// provisional). Reconstructed.

#include "game/ai/actions/tribeactions.h"
#include "m_s_obj.h"
#include "t_c_obj.h"
#include "masterobject.h"
#include "game/sound/gamesoundeffectsmanager.h"

#include "game/game.h"
#include "game/baseworld.h"
#include "game/world/worldplayerbase.h"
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

// 0x4bcc30
TRIBE_Action_Housing::TRIBE_Action_Housing(RGE_Static_Object *unit, int uniqueId)
    : RGE_Action(unit, 1), m_uniqueId(uniqueId)
{
    m_actionType = 0x7b;
}

// 0x4bcca0
TRIBE_Action_Housing::TRIBE_Action_Housing(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    if (*result) {
        m_actionType = 0x7b;
        *result = stream->Read(&m_uniqueId, 4);
    }
}

// 0x4bcda0, 0x4bce10 (deleting)
TRIBE_Action_Housing::~TRIBE_Action_Housing()
{
    if (m_state == 6 && g_game->world.get()->m_gameState == 0)
        stop();
}

// 0x4bce40
// Started: 50 wood paid (attribute 1) and at work (6); too little, failed
// (0xd).
void TRIBE_Action_Housing::onMadeFirst(unsigned char first)
{
    if (first) {
        float *attributes = m_object->m_owner->m_attributes;
        float wood = attributes[1];
        if (wood < 50.0f) {
            setState(0xd);
            return;
        }
        attributes[1] = wood - 50.0f;
        setState(6);
    }
}

// 0x4bce90
void TRIBE_Action_Housing::getProgress(short *percent)
{
    if (m_state == 1) {
        *percent = 100;
        return;
    }
    float time = m_object->m_owner->m_attributes[62];
    *percent = (short)(int)((time - m_timer) / time * 100.0f);
}

// The linker kept one body for this and the saves of the same form
// (0x4a9460, act_entr.cpp's RGE_Action_Enter::save): the action's, then +0x40.
Result TRIBE_Action_Housing::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(&m_uniqueId, 4));
    return Result();
}

// 0x4bcee0
// At work (6): the timer from the owner's attribute 62.
void TRIBE_Action_Housing::setState(unsigned char state)
{
    m_state = state;
    if (state == 6)
        m_timer = m_object->m_owner->m_attributes[62];
}

// 0x4bcf10
// Stopped: done, the 50 wood back. 1.
int TRIBE_Action_Housing::stop()
{
    setState(1);
    m_object->m_owner->m_attributes[1] = m_object->m_owner->m_attributes[1] + 50.0f;
    return 1;
}

// 0x4bcf40
// 1: done. At work (6): the timer down by the turn and the master's work
// rate (1000 with the game's +0x5d8), by at least half as the hit points
// are missing; over: 5 food more to what it holds (slot 35, attribute 4) and
// its counter (slot 222), the owner told (5 of attribute 4, kept out of the
// resources' totals), done, and the player the world is seen from hears sound
// 0x13. 0xd: done; 3.
char TRIBE_Action_Housing::update()
{
    switch (m_state) {
    case 1:
        return 1;
    case 6: {
        float work;
        if (g_game->instant_work != 0) {
            work = 1000.0f;
        }
        else {
            RGE_Static_Object *unit = m_object;
            int hitPoints = unit->m_master->m_hitPoints;
            work = unit->m_owner->m_world->m_worldTimeDeltaSeconds * static_cast<RGE_Master_Action_Object *>(unit->m_master)->m_workRate;
            if (unit->m_hitPoints < (float)hitPoints) {
                float fraction = unit->m_hitPoints / (float)hitPoints;
                work = work * (0.5f > fraction ? 0.5f : fraction);
            }
        }
        m_timer = m_timer - work;
        if (m_timer <= 0.0f) {
            RGE_Static_Object *unit = m_object;
            float held = 0.0f;
            if (unit->m_heldAttribute == 4)
                held = unit->m_heldAmount;
            unit->setHeldAttributeAndAmount(4, held + 5.0f);
            static_cast<TRIBE_Combat_Object *>(m_object)->setFrameFromHeldAmount();
            m_object->m_owner->setAttribute(4, 5.0f, 0);
            setState(1);
            if (m_object->m_owner->m_world->m_localPlayerIndex == m_object->m_owner->m_index)
                g_gameSoundEffectsManager->cueSound(0x13, 0, 0);
            return 1;
        }
        break;
    }
    case 0xd:
        setState(1);
        return 3;
    }
    return 0;
}
