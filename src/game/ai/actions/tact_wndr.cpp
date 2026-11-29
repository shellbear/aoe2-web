// tact_wndr.cpp: TRIBE_Action_Wonder (tribeactions.h; the file's name is
// provisional). Reconstructed.

#include "game/ai/actions/tribeactions.h"
#include "obj_list.h"
#include "m_s_obj.h"
#include "t_b_obj.h"

#include "game/baseworld.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/world.h"
#include "game/world/worldplayerbase.h"
#include "stat_obj.h"
#include "engine/serialize/stream.h"
#include "Decomp/Placeholders.h"
#include "game/basegame.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0x4c7990
TRIBE_Action_Wonder::TRIBE_Action_Wonder(RGE_Static_Object *unit) : RGE_Action(unit, 1)
{
    m_actionType = 0x78;
    if (static_cast<World *>(g_game->world.get())->m_victoryType != 0)
        return;
    m_hasWarnedAt1000 = 0;
    m_hasWarnedAt500 = 0;
    m_bonus = 0;
    switch (g_game->getGameOptions().pointer->mMapSize) {
    case 0:
    case 1:
    case 2:
        m_wonderTime = 2000.0f;
        break;
    default:
        m_wonderTime = 3000.0f;
        break;
    case 4:
        m_wonderTime = 3500.0f;
        break;
    case 5:
        m_wonderTime = 4000.0f;
        break;
    case 6:
        m_wonderTime = 5000.0f;
        break;
    }
    float bonus = m_object->m_owner->m_attributes[196];
    if (bonus > 0.0f) {
        m_bonus = 1;
        m_wonderTime = bonus + m_wonderTime;
    }
    if (g_game->getGameOptions().pointer->mGameMode == 8)
        m_wonderTime = m_wonderTime + 500.0f;
    else if (g_game->getGameOptions().pointer->mGameMode == 7)
        m_wonderTime = 1.0f;
    m_timer = m_wonderTime;
}

// 0x4c7b80
// The action's read's result is copied onto itself (a copy, then the
// assignment). A wonder loaded counting down (state 7) gives its owner's
// countdown again.
TRIBE_Action_Wonder::TRIBE_Action_Wonder(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    *result = Result(*result);
    if (result->failure)
        return;
    m_actionType = 0x78;
    m_hasWarnedAt1000 = 0;
    m_hasWarnedAt500 = 0;
    if (g_readVersion >= 9.33f) {
        *result = stream->Read(&m_wonderTime, 4);
        if (result->failure)
            return;
    } else {
        m_wonderTime = 2000.0f;
    }
    if (g_readVersion >= 11.73f) {
        *result = stream->Read(&m_bonus, 1);
        if (result->failure)
            return;
    } else {
        m_bonus = 0;
    }
    if (m_state == 7)
        g_game->setCountdown(WorldPlayerIndexIncludingGaia(m_object->m_owner->m_index), (int)m_timer);
}

// 0x4c7d80, 0x4c8090 (deleting)
// Unless the world's victory is a custom one (+0x210) or the game is over
// (+0x78): the wonder going up (6) hides what it showed from the others
// (their slot 62), one counting down (7) likewise (shown in the game mode
// 8), the owner's countdown cleared, or set again to the time of another
// wonder (master 0x114) of the owner still up (state above 1); the game told
// (0x6e); in the game mode 8 the game ends for the owner's side: the owner
// and its allies lose, the others win.
// 0.920: the same calls, arguments and stores in order; frame slots and where
// the players' count and the world are kept differ (layout only); 0.962
// with the hiding call made in each branch of the game
// mode's test (lever n: the executable pushes 1 or 0 and joins at the call);
// the wonders' search as a while loop: no change; the rest is frame slots
// (the search's flag and index) and the players' index scaled once.
TRIBE_Action_Wonder::~TRIBE_Action_Wonder()
{
    BaseWorld *world = g_game->world.get();
    if (static_cast<World *>(world)->m_victoryType != 0 || world->m_gameState != 0)
        return;
    {
        unsigned int count = (unsigned int)world->m_players.size();
        if (m_state == 6) {
            for (unsigned int i = 1; i < count; i++) {
                if (i != (unsigned int)m_object->m_owner->m_index)
                    m_object->unexploreTerrain(world->m_players[i].get(), 1, -1, 0);
            }
        }
        if (m_state == 7) {
            for (unsigned int i = 1; i < count; i++) {
                if (i != (unsigned int)m_object->m_owner->m_index) {
                    int mode = g_game->getGameOptions().pointer->mGameMode;
                    if (mode == 8)
                        m_object->unexploreTerrain(world->m_players[i].get(), 1, -1, 0);
                    else
                        m_object->unexploreTerrain(world->m_players[i].get(), 0, -1, 0);
                }
            }
            if (static_cast<World *>(g_game->world.get())->m_victoryType == 0) {
                RGE_Static_Object *unit = m_object;
                int another = 0;
                WorldPlayerBase *owner = unit->m_owner;
                int objects = owner->m_objects->m_count;
                RGE_Static_Object **list = owner->m_objects->m_list;
                for (int i = 0; i < objects; i++) {
                    RGE_Static_Object *object = list[i];
                    if (object != unit) {
                        unit = m_object;
                        if (object->m_master->m_id == 0x114 && object->m_state >= 2) {
                            another = 1;
                            break;
                        }
                    }
                }
                g_game->resetCountdown(WorldPlayerIndexIncludingGaia(owner->m_index));
                if (another != 0)
                    g_game->setCountdown(WorldPlayerIndexIncludingGaia(m_object->m_owner->m_index), (int)m_wonderTime);
            }
        }
    }
    g_game->notify(0x6e, m_object->m_owner->m_index, 0, m_object->m_id, 0);
    if (g_game->getGameOptions().pointer->mGameMode == 8) {
        for (int i = 1; i < (int)g_game->world->m_players.size(); i++) {
            int owner = m_object->m_owner->m_index;
            if (i == owner || g_game->world->m_players[i]->isAlly(WorldPlayerIndexIncludingGaia(owner)))
                g_game->world->m_players[i]->lose();
            else
                g_game->world->m_players[i]->win();
        }
    }
}

// 0x4c80c0
void TRIBE_Action_Wonder::onMadeFirst(unsigned char first)
{
    if (first) {
        int mode = g_game->getGameOptions().pointer->mGameMode;
        if (mode == 6 || static_cast<World *>(g_game->world.get())->m_victoryType != 0)
            setState(1);
        else
            setState(2);
    }
}

// 0x4c8160
// The action's, then the wonder's time and the bonus.
Result TRIBE_Action_Wonder::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(&m_wonderTime, 4));
    RESULT_CHECK(stream->Write(&m_bonus, 1));
    return Result("", 0);
}

// 0x4c8380
// Going up (6): shown to the others (their slot 61), the game told (0x6c).
// Counting down (7): hidden again and shown as the game mode 8 says (slots
// 62, 61), the owner's countdown set unless the victory is a custom one, the
// game told (0x6d).
// 1.000 (0.934 with `mode == 8 ? 1 : 0` as one argument,
// sete): each branch makes its own call, which the compiler merges after
// the pushes as the executable does (lever u).
void TRIBE_Action_Wonder::setState(unsigned char state)
{
    m_state = state;
    switch (state) {
    case 7: {
        BaseWorld *world = g_game->world.get();
        int count = (int)world->m_players.size();
        for (int i = 1; i < count; i++) {
            if (i != m_object->m_owner->m_index) {
                m_object->unexploreTerrain(world->m_players[i].get(), 1, -1, 0);
                int mode = g_game->getGameOptions().pointer->mGameMode;
                if (mode == 8)
                    m_object->exploreTerrain(world->m_players[i].get(), 1, -1, 0);
                else
                    m_object->exploreTerrain(world->m_players[i].get(), 0, -1, 0);
            }
        }
        if (static_cast<World *>(g_game->world.get())->m_victoryType == 0)
            g_game->setCountdown(WorldPlayerIndexIncludingGaia(m_object->m_owner->m_index), (int)m_wonderTime);
        g_game->notify(0x6d, m_object->m_owner->m_index, (int)m_wonderTime, m_object->m_id, 0);
        break;
    }
    case 6: {
        BaseWorld *world = g_game->world.get();
        int count = (int)world->m_players.size();
        for (int i = 1; i < count; i++) {
            if (i != m_object->m_owner->m_index)
                m_object->exploreTerrain(world->m_players[i].get(), 1, -1, 0);
        }
        g_game->notify(0x6c, m_object->m_owner->m_index, (int)m_wonderTime, m_object->m_id, 0);
        break;
    }
    }
}

// 0x4c8570
// An owner out of the game (+0x35) makes a built wonder fall (slot 30). 2
// (waiting): done for a custom victory; once solid (+0x255 clear), going up
// (6). 6: built (its state 2), counting down (7). 7: the time down, twice the
// turn; without a custom victory the owner's countdown set; at 0 the owner
// wins, the world's +0x7c 100; under 1000 and under 500 once, the game told
// (0x82, 0x83); once, the owner's attribute 196 added, the countdown set
// anew, the warnings given again above 500 and 1000.
char TRIBE_Action_Wonder::update()
{
    RGE_Static_Object *unit = m_object;
    if (unit->m_owner->m_gameStatus != 0 && unit->m_state > 1)
        unit->kill();
    switch (m_state) {
    case 2:
        if (static_cast<World *>(g_game->world.get())->m_victoryType != 0) {
            setState(1);
            return 0;
        }
        if (static_cast<TRIBE_Building_Object *>(m_object)->m_isNotSolid == 0)
            setState(6);
        break;
    case 6:
        if (m_object->m_state == 2) {
            setState(7);
            return 0;
        }
        break;
    case 7:
        if (m_timer > 0.0f) {
            m_timer = m_timer - m_object->m_owner->m_world->m_worldTimeDeltaSeconds * 2.0f;
            if (m_timer < 0.0f)
                m_timer = 0.0f;
            if (static_cast<World *>(g_game->world.get())->m_victoryType == 0) {
                g_game->setCountdown(WorldPlayerIndexIncludingGaia(m_object->m_owner->m_index), (int)m_timer);
                if (m_timer == 0.0f) {
                    m_object->m_owner->winWithAllies();
                    g_game->world->m_victoryKind = 100;
                    return 0;
                }
                int left = (int)m_timer;
                if (left < 1000 && m_hasWarnedAt1000 == 0) {
                    g_game->notify(0x82, m_object->m_owner->m_index, 1000, m_object->m_id, 0);
                    m_hasWarnedAt1000 = 1;
                }
                if (left < 500 && m_hasWarnedAt500 == 0) {
                    g_game->notify(0x83, m_object->m_owner->m_index, 500, m_object->m_id, 0);
                    m_hasWarnedAt500 = 1;
                }
                float *attributes = m_object->m_owner->m_attributes;
                if (attributes[196] > 0.0f && m_bonus == 0) {
                    m_timer = attributes[196] + m_timer;
                    g_game->resetCountdown(WorldPlayerIndexIncludingGaia(m_object->m_owner->m_index));
                    g_game->setCountdown(WorldPlayerIndexIncludingGaia(m_object->m_owner->m_index), (int)m_timer);
                    if (m_timer > 500.0f)
                        m_hasWarnedAt500 = 0;
                    if (m_timer > 1000.0f)
                        m_hasWarnedAt1000 = 0;
                    m_bonus = 1;
                    return 0;
                }
            }
        }
        break;
    }
    return 0;
}
