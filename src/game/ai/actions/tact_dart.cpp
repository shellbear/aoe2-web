// tact_dart.cpp: TRIBE_Action_Discovery_Artifact (tribeactions.h; the file's
// name is provisional). Reconstructed.

#include "game/ai/actions/tribeactions.h"
#include "map.h"
#include "m_s_obj.h"

#include <stdlib.h>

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

// 0x4b7880
TRIBE_Action_Discovery_Artifact::TRIBE_Action_Discovery_Artifact(RGE_Static_Object *unit, RGE_Task *task, float x,
                                                                 float y, float z)
    : RGE_Action(unit, 1)
{
    m_actionType = 0x6c;
    m_targetX = x;
    m_task = task;
    m_targetY = y;
    m_targetZ = z;
    m_players = (unsigned char *)calloc(m_object->m_owner->m_world->m_players.size(), 1);
}

// 0x4b7930
TRIBE_Action_Discovery_Artifact::TRIBE_Action_Discovery_Artifact(RGE_Static_Object *unit, RGE_Task *task,
                                                                 RGE_Static_Object *target)
    : RGE_Action(unit, 1)
{
    m_actionType = 0x6c;
    m_task = task;
    setTarget(target);
    m_players = (unsigned char *)calloc(m_object->m_owner->m_world->m_players.size(), 1);
}

// The compiler's in the executable (0x4adc20 deleting, folded); written out
// of line for the browser's virtual table. (The players' bytes are not
// freed here.)
TRIBE_Action_Discovery_Artifact::~TRIBE_Action_Discovery_Artifact()
{
}

// 0x4b79d0
// The action's read's result is copied onto itself (a copy, then the
// assignment).
TRIBE_Action_Discovery_Artifact::TRIBE_Action_Discovery_Artifact(Result *result, Stream *stream,
                                                                 RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    *result = Result(*result);
    if (result->failure == NULL) {
        m_actionType = 0x6c;
        m_players = (unsigned char *)calloc(m_object->m_owner->m_world->m_players.size(), 1);
        *result = stream->Read(m_players, m_object->m_owner->m_world->m_players.size());
    }
}

// 0x4b7d50
// The action's, then the byte of each of the world's players.
Result TRIBE_Action_Discovery_Artifact::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(m_players, m_object->m_owner->m_world->m_players.size()));
    return Result();
}

// 0x4b7b80
// Each player that has an object about the discovery, once: for an object
// of another player on the tiles within 1 of the discovery's radii, that
// player marked and given master 0xa2's object (its master 162) at the
// object's place.
void TRIBE_Action_Discovery_Artifact::revealToNearby()
{
    RGE_Static_Object *unit = m_object;
    RGE_Master_Static_Object *master = unit->m_master;
    short left = (short)(int)(unit->m_x - 1.0f - master->m_radiusX);
    short right = (short)(int)(unit->m_x + 1.0f + master->m_radiusX);
    short bottom = (short)(int)(unit->m_y + 1.0f + master->m_radiusY);
    RGE_Map *map = unit->m_owner->m_world->m_map;
    if (left < 0)
        left = 0;
    if (right >= map->m_width)
        right = (short)map->m_width - 1;
    short top = (short)(int)(unit->m_y - 1.0f - master->m_radiusY);
    if (bottom >= map->m_height)
        bottom = (short)map->m_height - 1;
    if (top < 0)
        top = 0;
    for (short y = top; y <= bottom; y++) {
        for (short x = left; x <= right; x++) {
            RGE_Tile *tile = &map->m_tileRows[y][x];
            for (int i = 0; i < tile->m_objectCount; i++) {
                RGE_Static_Object *object = tile->m_objectArray[i];
                WorldPlayerBase *owner = object->m_owner;
                if (owner != m_object->m_owner && m_players[owner->m_index] == 0) {
                    m_players[owner->m_index] = 1;
                    owner->m_masterObjects[0xa2]->make_new_obj(owner, object->m_x, object->m_y, object->m_z);
                }
            }
        }
    }
}

// 0x4b7d30
// Started: at work (6). TRIBE_Action_Pack's slot 7 is this body.
void TRIBE_Action_Discovery_Artifact::onMadeFirst(unsigned char first)
{
    if (first)
        setState(6);
}

// 0x4b7f20
// Waiting (10): 3 s.
void TRIBE_Action_Discovery_Artifact::setState(unsigned char state)
{
    m_state = state;
    if (state == 10)
        m_timer = 3.0f;
}

// 0x4b7f40
// 1: done. At work (6): the look about, then the wait (10). Waiting: the
// timer down, then at work again.
char TRIBE_Action_Discovery_Artifact::update()
{
    switch (m_state) {
    case 10:
        m_timer = m_timer - m_object->m_owner->m_world->m_worldTimeDeltaSeconds;
        if (m_timer <= 0.0) {
            setState(6);
            return 0;
        }
        break;
    case 6:
        revealToNearby();
        setState(10);
        return 0;
    case 1:
        return 1;
    }
    return 0;
}
