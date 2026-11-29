// act_bird.cpp: RGE_Action_Bird (rgeactions.h). Partly reconstructed: the
// constructor, the destructor out of line, slots 7, 10 and 23.

#include "game/ai/actions/rgeactions.h"

#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/world/worldplayerbase.h"
#include "m_s_obj.h"
#include "map.h"
#include "stat_obj.h"
#include "task.h"
#include "Decomp/Placeholders.h"
#include "engine/serialize/stream.h"

// 0x4a8790
RGE_Action_Bird::RGE_Action_Bird(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z)
    : RGE_Action(unit, 1)
{
    m_targetX = x;
    m_targetY = y;
    m_actionType = 10;
    m_task = task;
    m_targetZ = z;
}

// The compiler's in the executable (0x4a5a70 deleting, folded); written out
// of line for the browser's virtual table.
RGE_Action_Bird::~RGE_Action_Bird()
{
}

// 0x4a8820
RGE_Action_Bird::RGE_Action_Bird(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    m_actionType = 0xa;
}

// 0x4a8890
// Made first, the bird is put at 9 above its place; then it looks for
// somewhere to fly (3).
void RGE_Action_Bird::onMadeFirst(unsigned char first)
{
    if (first) {
        RGE_Static_Object *bird = m_object;
        bird->new_location(bird->m_x, bird->m_y, 9.0f);
    }
    setState(3);
}

// 0x4a88e0
// Flying (4) or resting (6) lasts 5 to 15 seconds at random, with the
// task's moving or proceeding sprite (the standing one for none); any
// other state drops the sub-actions.
void RGE_Action_Bird::setState(unsigned char state)
{
    m_state = state;
    RGE_Sprite *sprite;
    switch (state) {
    case 4:
        m_timer = (float)(debug_rand(__FILE__, 0x4b) * 10 / 0x7fff + 5);
        sprite = m_task->m_movingSprite;
        break;
    case 6:
        m_timer = (float)(debug_rand(__FILE__, 0x53) * 10 / 0x7fff + 5);
        sprite = m_task->m_proceedingSprite;
        break;
    default:
        m_subActions->removeAll();
        return;
    }
    if (sprite != NULL)
        m_object->new_sprite(sprite);
    else
        m_object->new_sprite(m_object->m_master->m_standingSprite);
}

// 0x4a89b0
// The timer runs down by the world's time step (compared as doubles). Looking (3): a place drawn
// at random on the map (kept a tile inside it), at the bird's height,
// flown to (a move within the task's range, with the bird's sprite) as the
// only sub-action (4). Flying (4) turns to resting (6) and resting to
// flying when the timer is out; a move done (or failed while flying) looks
// again.
char RGE_Action_Bird::update()
{
    float timer = m_timer;
    if (timer > 0.0) {
        timer = timer - m_object->m_owner->m_world->m_worldTimeDeltaSeconds;
        m_timer = timer;
    }
    switch (m_state) {
    case 1:
        return 1;
    case 3: {
        RGE_Map *map = m_object->m_owner->m_world->m_map;
        m_targetX = (float)(debug_rand(__FILE__, 0x96) * map->m_width / 0x7fff);
        m_targetY = (float)(debug_rand(__FILE__, 0x97) * map->m_height / 0x7fff);
        m_targetZ = m_object->m_z;
        if (m_targetX <= 0.0f)
            m_targetX = 1.0f;
        if ((float)(map->m_width - 1) < m_targetX)
            m_targetX = (float)(map->m_width - 1);
        if (m_targetY <= 0.0f)
            m_targetY = 1.0f;
        if ((float)(map->m_height - 1) < m_targetY)
            m_targetY = (float)(map->m_height - 1);
        RGE_Action *move =
            new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, m_task->m_workRange, m_object->m_sprite);
        if (move == NULL) {
            setState(3);
            return 0;
        }
        m_subActions->addAction(move);
        setState(4);
        return 0;
    }
    case 4: {
        if (timer <= 0.0)
            setState(6);
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 3:
            setState(3);
        }
        return 0;
    }
    case 6:
        if (timer <= 0.0)
            setState(4);
        if (m_subActions->update() == 1)
            setState(3);
        return 0;
    }
    return 0;
}
