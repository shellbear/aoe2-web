// aidipmd.cpp: the diplomacy AI (aidipmd.h). Partly reconstructed: the
// constructor of a new game, the destructor, the main AI's setter, the
// feelings' accessors, the relations' tests and the choice of an enemy (by
// the strategic numbers too) and of a friend (what the tactical AI's update
// asks), the update (slot 12), the save (slot 15) and the load
// constructor. Not reconstructed yet: the rest.
//
// Not written here (the compiler's):
//   0x4cf980               the deleting destructor
//
// Original path: not known; game/ai/aidipmd.cpp is provisional.

#include "game/ai/aidipmd.h"

#include <stdlib.h>

#include "Decomp/Placeholders.h"

#include "game/ai/taimdmd.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/world/worldplayer.h"
#include "victoryconditions.h"
#include "engine/serialize/stream.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }
#define RESULT_CHECK_ELSE(expression)          \
    {                                          \
        const Result checked = (expression);   \
        if (!checked.failure)                  \
            checked.inspected = true;          \
        else                                   \
            return checked;                    \
    }

// 0x4cf500
// The load: what the save (slot 15) writes.
DiplomacyAIModule::DiplomacyAIModule(int player, Result *result, Stream *stream)
    : AIModule("Diplomacy AI", 1003, player, 0)
{
    m_mainAI = NULL;
    *result = readMarker(stream, "AiMarker2", 12.34f, DAT_00aad31c);
    if (result->failure)
        return;
    for (unsigned int i = 0; i <= 9; i++) {
        *result = stream->Read(&m_dislike[i], 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_like[i], 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_unbounded[i], 1);
        if (result->failure)
            return;
    }
    m_chosenEnemy = -1;
    *result = readMarker(stream, "AiMarker3", 12.34f, DAT_00aad320);
}

// 0x4cf870
DiplomacyAIModule::DiplomacyAIModule(int unused, int player) : AIModule("Diplomacy AI", 1003, player, unused)
{
    m_mainAI = NULL;
    for (unsigned int i = 0; i <= 9; i++) {
        m_dislike[i] = 49;
        m_like[i] = 49;
        m_unbounded[i] = 1;
    }
    m_chosenEnemy = -1;
}

// 0x4cf920, 0x4cf980 (deleting)
DiplomacyAIModule::~DiplomacyAIModule()
{
    m_mainAI = NULL;
}

// 0x4cf9b0 (same 0.887: the tests, the stores and their values match
// setFeeling's in order; the executable keeps `this` in another register
// saved first, and lays the bounded and unbounded tails out in another
// order; two attempts, a layout only)
void DiplomacyAIModule::changeFeeling(int player, int kind, int amount)
{
    if (player <= 0 || player >= (int)m_mainAI->m_worldPlayer->m_world->m_players.size())
        return;
    int value;
    switch (kind) {
    case 0:
        value = amount + m_dislike[player];
        m_dislike[player] = value;
        if (m_unbounded[player] != 0) {
            if (value < 0) {
                m_dislike[player] = 0;
                return;
            }
        } else if (value < 50) {
            m_dislike[player] = 50;
            return;
        }
        if (value > 100)
            m_dislike[player] = 100;
        break;
    case 2:
        value = amount + m_like[player];
        m_like[player] = value;
        if (m_unbounded[player] != 0) {
            if (value < 0) {
                m_like[player] = 0;
                return;
            }
            if (value > 100) {
                m_like[player] = 100;
                return;
            }
        } else {
            if (value < 0) {
                m_like[player] = 0;
                return;
            }
            if (value > 48) {
                m_like[player] = 48;
                return;
            }
        }
        break;
    }
}

// 0x4cfac0
int DiplomacyAIModule::chooseEnemyByNumbers()
{
    return chooseEnemy(m_mainAI->getStrategicNumber(124), m_mainAI->getStrategicNumber(128), m_mainAI->getStrategicNumber(188),
                       m_mainAI->getStrategicNumber(195));
}

// 0x4cfb20
int DiplomacyAIModule::isAlliedBy(int player)
{
    if (player > 0) {
        WorldPlayer *self = m_mainAI->m_worldPlayer;
        if (player < (int)self->m_world->m_players.size()) {
            WorldPlayer *other = self->m_world->m_players[player].get();
            if (other != NULL && other->isAlly(WorldPlayerIndexIncludingGaia(self->m_index)))
                return 1;
        }
    }
    return 0;
}

// 0x4cfb80
int DiplomacyAIModule::isAlly(int player)
{
    WorldPlayer *self = m_mainAI->m_worldPlayer;
    if (player != self->m_index
        && (player <= 0 || player > (int)self->m_world->m_players.size() || self->m_relations[player] != 0))
        return 0;
    return 1;
}

// 0x4cfbd0
int DiplomacyAIModule::isUnbounded(int player)
{
    if (player > 0 && player < (int)m_mainAI->m_worldPlayer->m_world->m_players.size() && m_unbounded[player] == 1)
        return 1;
    return 0;
}

// 0x4cfc20
int DiplomacyAIModule::isEnemy(int player)
{
    if (player > 0) {
        WorldPlayer *self = m_mainAI->m_worldPlayer;
        if (player <= (int)self->m_world->m_players.size() && player != self->m_index
            && self->m_relations[player] == 3)
            return 1;
    }
    return 0;
}

// 0x4cfc70
int DiplomacyAIModule::isNeutral(int player)
{
    if (player > 0) {
        WorldPlayer *self = m_mainAI->m_worldPlayer;
        if (player <= (int)self->m_world->m_players.size() && player != self->m_index
            && self->m_relations[player] == 1)
            return 1;
    }
    return 0;
}

// 0x4cfcc0
int DiplomacyAIModule::chooseEnemy(int keep, int keepPlayer, int raise, int divisor)
{
    int best = -1;
    int bestValue = -1;
    for (int i = 1; i < (int)m_mainAI->m_worldPlayer->m_world->m_players.size(); i++) {
        if (i == m_mainAI->m_worldPlayer->m_index)
            continue;
        WorldPlayer *player = m_mainAI->m_worldPlayer->m_world->m_players[i].get();
        if (player->m_gameStatus == 2 || !player->isPlaying())
            continue;
        if (keep > 0 && keepPlayer == i && isAlly(i) != 0)
            continue;
        if (isAlly(i) == 1 || isNeutral(i) == 1)
            continue;
        // In a regicide game (mode 6), a player with its attribute 14
        // above 0 counts five times.
        int factor = 1;
        bool regicide = g_game->getGameOptions().pointer->mGameMode == 6
                        && g_game->world->m_players[i]->m_attributes[14] > 0.0f;
        if (regicide) {
            factor = 5;
        } else if (m_mainAI->getKnownBuildingCount(i) == 0) {
            continue;
        }
        int score = m_mainAI->m_worldPlayer->m_world->m_players[i]->m_victoryConditions->getScore();
        int value = m_dislike[i];
        if (divisor > 1) {
            if (raise == 1)
                value += score / divisor;
            else
                value -= score / divisor;
        }
        if (i == m_chosenEnemy)
            value += 500 / divisor;
        value *= factor;
        if (value > bestValue) {
            best = i;
            bestValue = value;
        }
    }
    m_chosenEnemy = best;
    return best;
}

// 0x4cfee0
int DiplomacyAIModule::chooseFriend(int keep, int keepPlayer)
{
    int best = -1;
    int bestLike = -1;
    for (int i = 1; i < (int)m_mainAI->m_worldPlayer->m_world->m_players.size(); i++) {
        if (i == m_mainAI->m_worldPlayer->m_index)
            continue;
        WorldPlayer *player = m_mainAI->m_worldPlayer->m_world->m_players[i].get();
        if (player->m_gameStatus == 2 || !player->isPlaying())
            continue;
        if (keep > 0 && keepPlayer == i && isEnemy(i) != 0)
            continue;
        if (m_like[i] > bestLike) {
            best = i;
            bestLike = m_like[i];
        }
    }
    return best;
}

// 0x4cffc0
// Slot 15, the save: a marker, each player's dislike, like and flag in
// turn, a marker. The players counted
// as the executable does, unsigned up to 9. Exact:
// the executable puts the first failure's path last, the other failures
// jumping into it: both marker checks written RESULT_CHECK_ELSE, the
// success in the `if` and the failure in the `else` (ehstates.py showed our
// extra state pair 2, 0 after the first marker).
Result DiplomacyAIModule::save(Stream *stream)
{
    RESULT_CHECK_ELSE(writeMarker(stream, "AiMarker2", DAT_00aad31c));
    for (unsigned int i = 0; i <= 9; i++) {
        RESULT_CHECK(stream->Write(&m_dislike[i], 4));
        RESULT_CHECK(stream->Write(&m_like[i], 4));
        RESULT_CHECK(stream->Write(&m_unbounded[i], 1));
    }
    RESULT_CHECK_ELSE(writeMarker(stream, "AiMarker3", DAT_00aad320));
    return Result();
}

// 0x4d0440
void DiplomacyAIModule::setMainAI(TribeMainDecisionAIModule *mainAI)
{
    m_mainAI = mainAI;
}

// 0x4d0400
void DiplomacyAIModule::setUnbounded(int player, char unbounded)
{
    if (player > 0 && player < (int)m_mainAI->m_worldPlayer->m_world->m_players.size())
        m_unbounded[player] = unbounded;
}

// 0x4d0450
void DiplomacyAIModule::setFeeling(int player, int kind, int value)
{
    if (player <= 0 || player >= (int)m_mainAI->m_worldPlayer->m_world->m_players.size())
        return;
    switch (kind) {
    case 0:
        m_dislike[player] = value;
        if (m_unbounded[player] != 0) {
            if (value < 0) {
                m_dislike[player] = 0;
                return;
            }
        } else if (value < 50) {
            m_dislike[player] = 50;
            return;
        }
        if (value > 100)
            m_dislike[player] = 100;
        break;
    case 2:
        m_like[player] = value;
        if (m_unbounded[player] != 0) {
            if (value < 0) {
                m_like[player] = 0;
                return;
            }
            if (value > 100) {
                m_like[player] = 100;
                return;
            }
        } else {
            if (value < 0) {
                m_like[player] = 0;
                return;
            }
            if (value > 48) {
                m_like[player] = 48;
                return;
            }
        }
        break;
    }
}

// 0x4d0540
// 0.939 (the like's distance kept negated, -|49 - like|, and 100
// added last, as the executable has it): the same loads,
// distances and bound; what is left is the registers (layout only).
int DiplomacyAIModule::getFeeling(int player, int kind)
{
    if (player > 0 && player < (int)m_mainAI->m_worldPlayer->m_world->m_players.size()) {
        switch (kind) {
        case 0:
            return m_dislike[player];
        case 1: {
            int like = m_like[player];
            int dislike = m_dislike[player];
            int negatedLikeDistance = 49 - like < 0 ? 49 - like : like - 49;
            int dislikeDistance = 49 - dislike < 0 ? dislike - 49 : 49 - dislike;
            int ambivalence = negatedLikeDistance - dislikeDistance + 100;
            return ambivalence >= 0 ? ambivalence : 0;
        }
        case 2:
            return m_like[player];
        }
    }
    return -1;
}

// 0x4d05f0
int DiplomacyAIModule::update(int unk)
{
    for (int i = 1; i < (int)m_mainAI->m_worldPlayer->m_world->m_players.size(); i++) {
        if (i == m_mainAI->m_worldPlayer->m_index)
            continue;
        if (isAlly(i) != 0 && isAlliedBy(i) == 0)
            changeFeeling(i, 0, 1);
        if (isAlly(i) == 0 && isAlliedBy(i) != 0)
            changeFeeling(i, 2, 1);
    }
    return 1;
}

// 0x43c7b0 (the linker's one copy of the game's empty functions of two
// arguments)
void DiplomacyAIModule::requestRelation(int player, int relation)
{
}
