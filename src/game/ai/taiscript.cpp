// taiscript.cpp: the globals the AI scripts' facts and actions work with
// (taiscript.h).
//
// Original path: not known (provisional). Written: the constructors and the
// destructor of the object that sets them (a saved game's 0x4eca80, the
// file's first; 0x4ed2c0, 0x4ed3a0), the globals
// themselves, the tables of the names (0x4f1f20 to 0x4f7310, with the
// players' names 0x4f5960) and the walls the AI is told of
// (0x4f70a0, 0x4f70f0), the facts' comparison and its helpers (0x4ed520 to
// 0x4ed700, 0x4efb90), the age's time (0x4ed600), the players' sets (0x4ed770
// to 0x4ef080), the other players' counts (0x4efbb0, 0x4efce0), the objects'
// counts (0x4f9f60 to 0x4fa060), the gates' and walls' tests
// (0x4ed3d0, 0x4ed470), the objects under way (0x4efb10) and every fact's function
// (0x4efe50 to 0x4f1ef0, 0x4f94f0 to 0x4f98d0), and the signals', taunts'
// and events' accessors for the game (0x4f9490 to 0x4f94d0).

// game/world.h first, as game/world.cpp does.
#include "game/world.h"
#include "game/ai/taiscript.h"

#include "game/ai/aiexpert.h"
#include "game/dlc/gamedataset.h"
#include "game/game.h"
#include "game/ai/taimdmd.h"
#include "game/baseworld.h"
#include "game/dlc/civilization.h"
#include "game/settings/difficulty.h"
#include "game/settings/gameoptions.h"
#include "game/world/worldplayer.h"
#include "game/ai/taiactns.h"
#include "game/ai/taibldmd.h"
#include "game/ai/taiinfmd.h"
#include "game/ai/taitacmd.h"
#include "m_s_obj.h"
#include "obj_list.h"
#include "playerhistory.h"
#include "t_b_obj.h"
#include "techtree.h"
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

#include <stddef.h>
#include <stdio.h>

float g_aiScriptVersion;
float g_aiScriptVersion2;
World *g_aiWorld;
AIExpert *g_aiExpert;
AITimers *g_aiTimers;
int g_aiSignals[0x100];
int g_aiEvents[0x100];
unsigned char g_aiTaunts[8][0x100];
int g_aiSharedGoals[0x100];
int g_aiDeathMatch;
int g_aiRegicide;
int g_aiMapSize;
int g_aiMapType;
int g_aiResourceLevel;
int g_aiStartingAge;
int g_aiEndingAge;
int g_aiCheatsEnabled;
int g_aiDifficulty;
AIFactCacheEntry g_aiFactCache[11];
// The executable's facts and actions call the base's
// isMasterAvailable (WorldPlayerBase's, 0x74f3b0: a wall's or gate's head
// unit, the master 0x26d), not WorldPlayer's (0x744fc0, which the build
// AI's 0x4eb4fc alone calls): every call here names the base's.
WorldPlayer *g_aiFactPlayer;
TribeBuildAIModule *g_aiFactBuildAI;
TribeInformationAIModule *g_aiFactInformationAI;
TribeTacticalAIModule *g_aiFactTacticalAI;

// 0x4eca80
// The load, next to the save (0x4f9910). The globals are read where they
// are kept; the first failure stops it.
// TODO(decomp): after the timers' load the result is assigned a copy of
// itself, as in the AI modules' loads (aimdmd.cpp).
AIScriptGlobals::AIScriptGlobals(Result *result, Stream *stream, World *world, AIExpert *expert)
{
    if (g_readVersion >= 10.82f) {
        *result = stream->Read(&g_aiScriptVersion2, 4);
        if (result->failure)
            return;
    } else {
        g_aiScriptVersion2 = 0.02f;
    }
    if (g_aiScriptVersion2 >= 0.13f) {
        *result = stream->Read(&g_aiScriptVersion, 4);
        if (result->failure)
            return;
    } else {
        g_aiScriptVersion = g_aiScriptVersion2;
    }
    if (g_aiScriptVersion2 >= 0.14f) {
        *result = stream->Read(&g_aiDeathMatch, 4);
        if (result->failure)
            return;
        *result = stream->Read(&g_aiRegicide, 4);
        if (result->failure)
            return;
        *result = stream->Read(&g_aiMapSize, 4);
        if (result->failure)
            return;
        *result = stream->Read(&g_aiMapType, 4);
        if (result->failure)
            return;
        *result = stream->Read(&g_aiResourceLevel, 4);
        if (result->failure)
            return;
        *result = stream->Read(&g_aiStartingAge, 4);
        if (result->failure)
            return;
        if (g_readVersion >= 12.3f) {
            *result = stream->Read(&g_aiEndingAge, 4);
            if (result->failure)
                return;
        }
        *result = stream->Read(&g_aiCheatsEnabled, 4);
        if (result->failure)
            return;
        *result = stream->Read(&g_aiDifficulty, 4);
        if (result->failure)
            return;
    }
    g_aiWorld = world;
    g_aiExpert = expert;
    if (g_aiScriptVersion2 >= 0.12f) {
        g_aiTimers = new AITimers(result, stream, world);
        *result = Result(*result);
        if (result->failure)
            return;
    } else {
        g_aiTimers = new AITimers(world);
    }
    if (g_aiScriptVersion2 >= 0.09f) {
        for (int i = 0; i < 0x100; i++) {
            *result = stream->Read(&g_aiSharedGoals[i], 4);
            if (result->failure)
                return;
        }
    } else {
        for (int i = 0; i < 0x100; i++)
            g_aiSharedGoals[i] = -1;
    }
    if (g_aiScriptVersion2 >= 0.08f) {
        for (int i = 0; i < 0x100; i++) {
            *result = stream->Read(&g_aiSignals[i], 4);
            if (result->failure)
                return;
        }
        for (int i = 0; i < 0x100; i++) {
            *result = stream->Read(&g_aiEvents[i], 4);
            if (result->failure)
                return;
        }
        for (int player = 0; player < 8; player++) {
            for (int i = 0; i < 0x100; i++) {
                *result = stream->Read(&g_aiTaunts[player][i], 1);
                if (result->failure)
                    return;
            }
        }
    } else {
        for (int i = 0; i < 0x100; i++)
            g_aiSignals[i] = 0;
        for (int i = 0; i < 0x100; i++)
            g_aiEvents[i] = 0;
        for (int i = 0; i < 0x200; i++)
            ((int *)g_aiTaunts)[i] = 0;
    }
}

// 0x4ed2c0
AIScriptGlobals::AIScriptGlobals(World *world, AIExpert *expert)
{
    g_aiScriptVersion = 0.29f;
    g_aiScriptVersion2 = 0.14f;
    g_aiWorld = world;
    g_aiExpert = expert;
    g_aiTimers = new AITimers(world);
    for (int i = 0; i < 0x100; i++)
        g_aiSharedGoals[i] = -1;
    for (int i = 0; i < 0x100; i++)
        g_aiSignals[i] = 0;
    for (int i = 0; i < 0x100; i++)
        g_aiEvents[i] = 0;
    for (int i = 0; i < 0x200; i++)
        ((int *)g_aiTaunts)[i] = 0;
}

// 0x4ed3a0
AIScriptGlobals::~AIScriptGlobals()
{
    if (g_aiTimers != NULL)
        delete g_aiTimers;
}

// 0x4ed3d0
// Whether a gate (487) may be built in a ring of wall (1 or 2): not while
// the nomad lock holds; the gate available and affordable (less the
// escrow with `lessEscrow`), and a place for it in the ring.
int aiCanBuildGate(int ring, int lessEscrow)
{
    int line;
    float x;
    float y;
    if (g_aiFactPlayer->m_cpNomadTcBuildLock == 0 && (unsigned int)(ring - 1) <= 1 && g_aiFactPlayer->WorldPlayerBase::isMasterAvailable(487)
        && g_aiFactPlayer->canAfford(487, NULL, 1.0f, 1, 1, lessEscrow)
        && g_aiFactInformationAI->findGatePlace(ring - 1, &line, &x, &y, 0) != -1)
        return 1;
    return 0;
}

// 0x4ed470
// Whether a wall of a type (72, 117, 155, or the last of the group -399
// available) may be built in a ring (1 or 2): not while the nomad lock
// holds; the type available, a line of the ring to build, and as many of
// the wall as its length (+0x14) affordable (less the escrow with
// `lessEscrow`).
int aiCanBuildWall(int ring, int type, int lessEscrow)
{
    if (g_aiFactPlayer->m_cpNomadTcBuildLock != 0 || (unsigned int)(ring - 1) > 1)
        return 0;
    if (type != 72 && type != 117 && type != 155 && type != -399)
        return 0;
    if (type == -399) {
        type = g_aiFactInformationAI->getLatestOfGroup(-399);
        if (type == -1)
            return 0;
    } else if (!g_aiFactPlayer->WorldPlayerBase::isMasterAvailable(type)) {
        return 0;
    }
    TribeInformationWallLine *line = g_aiFactInformationAI->findWallLineToBuild(ring - 1);
    if (line == NULL)
        return 0;
    return g_aiFactPlayer->canAfford((short)type, NULL, (float)line->m_buildableLength, 1, 1, lessEscrow);
}

// 0x4ed520
int compareAIFactValues(int op, int a, int b, char aIsValue, char bIsValue)
{
    int result = 0;
    if (isAITypedOperator(op)) {
        int kind = aiOperandKind(op);
        op = aiBaseOperator(op);
        if (!aIsValue)
            a = aiOperandValue(kind, a);
        if (!bIsValue)
            b = aiOperandValue(kind, b);
    }
    switch (op) {
    case 0:
        result = a < b;
        break;
    case 1:
        result = a <= b;
        break;
    case 2:
        result = a > b;
        break;
    case 3:
        result = a >= b;
        break;
    case 4:
        result = a == b;
        break;
    case 5:
        result = a != b;
        break;
    }
    return result;
}

// 0x4ed600
// The seconds the player has been in its age: the world's time less the
// time its history marked the age reached (feudal 1, castle 2, imperial
// 3), or the world's time in the dark age.
unsigned int aiAgeTime(WorldPlayer *player)
{
    unsigned int time = (unsigned int)g_aiWorld->m_worldTime / 1000;
    char kind;
    switch ((int)player->m_attributes[6]) {
    case 1:
        kind = 0;
        break;
    case 2:
        kind = 1;
        break;
    case 3:
        kind = 2;
        break;
    default:
        return time;
    }
    PlayerHistoryEvent *event = player->m_history->findEvent(kind);
    if (event != NULL)
        time -= (unsigned int)event->m_time / 1000;
    return time;
}

// 0x4ed670
int aiOperandKind(int op)
{
    switch (op) {
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
        return 1;
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
        return 2;
    }
    return 0;
}

// 0x4ed6c0
int aiOperandValue(int kind, int operand)
{
    switch (kind) {
    case 1:
        return g_aiFactTacticalAI->getStrategicNumber(operand);
    case 2:
        return g_aiFactInformationAI->getGoal(operand - 1);
    }
    return operand;
}

// 0x4ed700
int aiBaseOperator(int op)
{
    switch (op) {
    case 6:
    case 12:
    case 18:
        return 0;
    case 7:
    case 13:
    case 19:
        return 1;
    case 8:
    case 14:
    case 20:
        return 2;
    case 9:
    case 15:
    case 21:
        return 3;
    case 10:
    case 16:
    case 22:
        return 4;
    }
    return 5;
}

// 0x4ed770
// 0.914 to 0.928: the executable's four (0x4ed770 to 0x4ef080) keep a
// stack cookie that this build does not make (no local of theirs has its
// address taken; a TypedIndex loop variable does not bring it either);
// every call, test, store and return is the same in order (layout only).
// What gives a cookie to a frame with no local in it, as measured:
// the address of a local reaching a call that the optimiser removes later
// (a dead branch, `if (0) f(&x)`, or an empty inline variadic such as a
// debugging log given `&x`) keeps it; a by-value TypedIndex, a named index
// copied, a range-for, a lambda, an array the optimiser drops do not. The
// original most likely logged something here that compiled to nothing;
// what is not known, so nothing is added. TypedIndex's
// constructor taking a const reference, and a TypedIndex loop variable
// compared with operator< against a temporary index, bring no cookie
// either. An inline helper taking the index by value or by
// const reference, a named index local, `*&` on the temporary: no cookie.
// Of the executable's callers of getRelation (0x751320), only
// the loops have the cookie (these, the actions' sets, 0x4f0c60); the
// single calls (0x4e6050 to 0x4e6270, 0x4efbb0) do not.
// The address must be one of the function's own locals:
// `if (0) f(&count)` here gives the cookie (0.914 to 0.939, not kept); in
// TypedIndex's constructor from a value (pending.h) neither `if (0)
// f(&value)`, an empty inline taking &value or `this`, a constructor that
// is not constexpr, nor an inline getter returning the count as a TypedIndex
// (its hidden return slot) brings it; an empty variadic there does, with its
// call kept (no inline variadic is expanded).
// A fact of one player asked of a set of players: of any of them (the
// first it holds for is remembered, entries 0 to 10), of every one (1 when
// there is none), of the focus or target player (the strategic numbers
// 251 and 249, when above 0). 0 for another number. The sets of
// computers' and humans' allies, enemies and neutrals ask the actions'
// player, the others the facts' (TODO(decomp): the same player when a
// pass runs, as in the executable).
int aiPlayerSetFact(int players, int (*fact)(int player))
{
    unsigned int count = g_aiWorld->m_players.size();
    switch (players) {
    case -101:
        for (unsigned int i = 1; i < count; i++) {
            if (i != (unsigned int)g_aiFactPlayer->m_index
                && g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 0 && fact(i)) {
                g_aiFactCache[0].m_player = i;
                g_aiFactCache[0].m_rule = g_aiExpert->getCurrentRuleId();
                return 1;
            }
        }
        break;
    case -102:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiWorld->m_players[i]->isComputer() && fact(i)) {
                rememberAIFactPlayer(1, i);
                return 1;
            }
        }
        break;
    case -103:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIComputerAlly(WorldPlayerIndexIncludingGaia(i)) && fact(i)) {
                rememberAIFactPlayer(2, i);
                return 1;
            }
        }
        break;
    case -104:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIComputerEnemy(WorldPlayerIndexIncludingGaia(i)) && fact(i)) {
                rememberAIFactPlayer(3, i);
                return 1;
            }
        }
        break;
    case -105:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIComputerNeutral(WorldPlayerIndexIncludingGaia(i)) && fact(i)) {
                rememberAIFactPlayer(4, i);
                return 1;
            }
        }
        break;
    case -106:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 3 && fact(i)) {
                rememberAIFactPlayer(5, i);
                return 1;
            }
        }
        break;
    case -107:
        for (unsigned int i = 1; i < count; i++) {
            if (!g_aiWorld->m_players[i]->isComputer() && fact(i)) {
                rememberAIFactPlayer(6, i);
                return 1;
            }
        }
        break;
    case -108:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIHumanAlly(WorldPlayerIndexIncludingGaia(i)) && fact(i)) {
                rememberAIFactPlayer(7, i);
                return 1;
            }
        }
        break;
    case -109:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIHumanEnemy(WorldPlayerIndexIncludingGaia(i)) && fact(i)) {
                rememberAIFactPlayer(8, i);
                return 1;
            }
        }
        break;
    case -110:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIHumanNeutral(WorldPlayerIndexIncludingGaia(i)) && fact(i)) {
                rememberAIFactPlayer(9, i);
                return 1;
            }
        }
        break;
    case -111:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 1 && fact(i)) {
                rememberAIFactPlayer(10, i);
                return 1;
            }
        }
        break;
    case -201:
        for (unsigned int i = 1; i < count; i++) {
            if (i != (unsigned int)g_aiFactPlayer->m_index
                && g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 0 && !fact(i))
                return 0;
        }
        return 1;
    case -202:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiWorld->m_players[i]->isComputer() && !fact(i))
                return 0;
        }
        return 1;
    case -203:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 3 && !fact(i))
                return 0;
        }
        return 1;
    case -204:
        for (unsigned int i = 1; i < count; i++) {
            if (!g_aiWorld->m_players[i]->isComputer() && !fact(i))
                return 0;
        }
        return 1;
    case -205:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 1 && !fact(i))
                return 0;
        }
        return 1;
    case -206:
        if (g_aiFactTacticalAI->getStrategicNumber(251) > 0)
            return fact(g_aiFactTacticalAI->getStrategicNumber(251));
        break;
    case -207:
        if (g_aiFactTacticalAI->getStrategicNumber(249) > 0)
            return fact(g_aiFactTacticalAI->getStrategicNumber(249));
        break;
    }
    return 0;
}

// 0x4eded0
// 0.916: the stack cookie of aiPlayerSetFact's note (at its address, 0x4ed770;
// layout only).
// The same of a fact with 1 argument more.
int aiPlayerSetFact1(int players, int (*fact)(int player, int), int argument)
{
    unsigned int count = g_aiWorld->m_players.size();
    switch (players) {
    case -101:
        for (unsigned int i = 1; i < count; i++) {
            if (i != (unsigned int)g_aiFactPlayer->m_index
                && g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 0 && fact(i, argument)) {
                g_aiFactCache[0].m_player = i;
                g_aiFactCache[0].m_rule = g_aiExpert->getCurrentRuleId();
                return 1;
            }
        }
        break;
    case -102:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiWorld->m_players[i]->isComputer() && fact(i, argument)) {
                rememberAIFactPlayer(1, i);
                return 1;
            }
        }
        break;
    case -103:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIComputerAlly(WorldPlayerIndexIncludingGaia(i)) && fact(i, argument)) {
                rememberAIFactPlayer(2, i);
                return 1;
            }
        }
        break;
    case -104:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIComputerEnemy(WorldPlayerIndexIncludingGaia(i)) && fact(i, argument)) {
                rememberAIFactPlayer(3, i);
                return 1;
            }
        }
        break;
    case -105:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIComputerNeutral(WorldPlayerIndexIncludingGaia(i)) && fact(i, argument)) {
                rememberAIFactPlayer(4, i);
                return 1;
            }
        }
        break;
    case -106:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 3 && fact(i, argument)) {
                rememberAIFactPlayer(5, i);
                return 1;
            }
        }
        break;
    case -107:
        for (unsigned int i = 1; i < count; i++) {
            if (!g_aiWorld->m_players[i]->isComputer() && fact(i, argument)) {
                rememberAIFactPlayer(6, i);
                return 1;
            }
        }
        break;
    case -108:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIHumanAlly(WorldPlayerIndexIncludingGaia(i)) && fact(i, argument)) {
                rememberAIFactPlayer(7, i);
                return 1;
            }
        }
        break;
    case -109:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIHumanEnemy(WorldPlayerIndexIncludingGaia(i)) && fact(i, argument)) {
                rememberAIFactPlayer(8, i);
                return 1;
            }
        }
        break;
    case -110:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIHumanNeutral(WorldPlayerIndexIncludingGaia(i)) && fact(i, argument)) {
                rememberAIFactPlayer(9, i);
                return 1;
            }
        }
        break;
    case -111:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 1 && fact(i, argument)) {
                rememberAIFactPlayer(10, i);
                return 1;
            }
        }
        break;
    case -201:
        for (unsigned int i = 1; i < count; i++) {
            if (i != (unsigned int)g_aiFactPlayer->m_index
                && g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 0 && !fact(i, argument))
                return 0;
        }
        return 1;
    case -202:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiWorld->m_players[i]->isComputer() && !fact(i, argument))
                return 0;
        }
        return 1;
    case -203:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 3 && !fact(i, argument))
                return 0;
        }
        return 1;
    case -204:
        for (unsigned int i = 1; i < count; i++) {
            if (!g_aiWorld->m_players[i]->isComputer() && !fact(i, argument))
                return 0;
        }
        return 1;
    case -205:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 1 && !fact(i, argument))
                return 0;
        }
        return 1;
    case -206:
        if (g_aiFactTacticalAI->getStrategicNumber(251) > 0)
            return fact(g_aiFactTacticalAI->getStrategicNumber(251), argument);
        break;
    case -207:
        if (g_aiFactTacticalAI->getStrategicNumber(249) > 0)
            return fact(g_aiFactTacticalAI->getStrategicNumber(249), argument);
        break;
    }
    return 0;
}

// 0x4ee630
// 0.926: the stack cookie of aiPlayerSetFact's note (layout only).
// The same of a fact with 2 arguments more.
int aiPlayerSetFact2(int players, int (*fact)(int player, int, int), int argument1, int argument2)
{
    switch (players) {
    case -101:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (i != (unsigned int)g_aiFactPlayer->m_index
                && g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 0 && fact(i, argument1, argument2)) {
                g_aiFactCache[0].m_player = i;
                g_aiFactCache[0].m_rule = g_aiExpert->getCurrentRuleId();
                return 1;
            }
        }
        break;
    case -102:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (g_aiWorld->m_players[i]->isComputer() && fact(i, argument1, argument2)) {
                rememberAIFactPlayer(1, i);
                return 1;
            }
        }
        break;
    case -103:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (isAIComputerAlly(WorldPlayerIndexIncludingGaia(i)) && fact(i, argument1, argument2)) {
                rememberAIFactPlayer(2, i);
                return 1;
            }
        }
        break;
    case -104:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (isAIComputerEnemy(WorldPlayerIndexIncludingGaia(i)) && fact(i, argument1, argument2)) {
                rememberAIFactPlayer(3, i);
                return 1;
            }
        }
        break;
    case -105:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (isAIComputerNeutral(WorldPlayerIndexIncludingGaia(i)) && fact(i, argument1, argument2)) {
                rememberAIFactPlayer(4, i);
                return 1;
            }
        }
        break;
    case -106:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 3 && fact(i, argument1, argument2)) {
                rememberAIFactPlayer(5, i);
                return 1;
            }
        }
        break;
    case -107:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (!g_aiWorld->m_players[i]->isComputer() && fact(i, argument1, argument2)) {
                rememberAIFactPlayer(6, i);
                return 1;
            }
        }
        break;
    case -108:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (isAIHumanAlly(WorldPlayerIndexIncludingGaia(i)) && fact(i, argument1, argument2)) {
                rememberAIFactPlayer(7, i);
                return 1;
            }
        }
        break;
    case -109:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (isAIHumanEnemy(WorldPlayerIndexIncludingGaia(i)) && fact(i, argument1, argument2)) {
                rememberAIFactPlayer(8, i);
                return 1;
            }
        }
        break;
    case -110:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (isAIHumanNeutral(WorldPlayerIndexIncludingGaia(i)) && fact(i, argument1, argument2)) {
                rememberAIFactPlayer(9, i);
                return 1;
            }
        }
        break;
    case -111:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 1 && fact(i, argument1, argument2)) {
                rememberAIFactPlayer(10, i);
                return 1;
            }
        }
        break;
    case -201:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (i != (unsigned int)g_aiFactPlayer->m_index
                && g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 0 && !fact(i, argument1, argument2))
                return 0;
        }
        return 1;
    case -202:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (g_aiWorld->m_players[i]->isComputer() && !fact(i, argument1, argument2))
                return 0;
        }
        return 1;
    case -203:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 3 && !fact(i, argument1, argument2))
                return 0;
        }
        return 1;
    case -204:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (!g_aiWorld->m_players[i]->isComputer() && !fact(i, argument1, argument2))
                return 0;
        }
        return 1;
    case -205:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 1 && !fact(i, argument1, argument2))
                return 0;
        }
        return 1;
    case -206:
        if (g_aiFactTacticalAI->getStrategicNumber(251) > 0)
            return fact(g_aiFactTacticalAI->getStrategicNumber(251), argument1, argument2);
        break;
    case -207:
        if (g_aiFactTacticalAI->getStrategicNumber(249) > 0)
            return fact(g_aiFactTacticalAI->getStrategicNumber(249), argument1, argument2);
        break;
    }
    return 0;
}

// 0x4ef080
// 0.928: the stack cookie of aiPlayerSetFact's note (layout only).
// The same of a fact with 3 arguments more.
int aiPlayerSetFact3(int players, int (*fact)(int player, int, int, int), int argument1, int argument2, int argument3)
{
    switch (players) {
    case -101:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (i != (unsigned int)g_aiFactPlayer->m_index
                && g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 0 && fact(i, argument1, argument2, argument3)) {
                g_aiFactCache[0].m_player = i;
                g_aiFactCache[0].m_rule = g_aiExpert->getCurrentRuleId();
                return 1;
            }
        }
        break;
    case -102:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (g_aiWorld->m_players[i]->isComputer() && fact(i, argument1, argument2, argument3)) {
                rememberAIFactPlayer(1, i);
                return 1;
            }
        }
        break;
    case -103:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (isAIComputerAlly(WorldPlayerIndexIncludingGaia(i)) && fact(i, argument1, argument2, argument3)) {
                rememberAIFactPlayer(2, i);
                return 1;
            }
        }
        break;
    case -104:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (isAIComputerEnemy(WorldPlayerIndexIncludingGaia(i)) && fact(i, argument1, argument2, argument3)) {
                rememberAIFactPlayer(3, i);
                return 1;
            }
        }
        break;
    case -105:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (isAIComputerNeutral(WorldPlayerIndexIncludingGaia(i)) && fact(i, argument1, argument2, argument3)) {
                rememberAIFactPlayer(4, i);
                return 1;
            }
        }
        break;
    case -106:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 3 && fact(i, argument1, argument2, argument3)) {
                rememberAIFactPlayer(5, i);
                return 1;
            }
        }
        break;
    case -107:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (!g_aiWorld->m_players[i]->isComputer() && fact(i, argument1, argument2, argument3)) {
                rememberAIFactPlayer(6, i);
                return 1;
            }
        }
        break;
    case -108:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (isAIHumanAlly(WorldPlayerIndexIncludingGaia(i)) && fact(i, argument1, argument2, argument3)) {
                rememberAIFactPlayer(7, i);
                return 1;
            }
        }
        break;
    case -109:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (isAIHumanEnemy(WorldPlayerIndexIncludingGaia(i)) && fact(i, argument1, argument2, argument3)) {
                rememberAIFactPlayer(8, i);
                return 1;
            }
        }
        break;
    case -110:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (isAIHumanNeutral(WorldPlayerIndexIncludingGaia(i)) && fact(i, argument1, argument2, argument3)) {
                rememberAIFactPlayer(9, i);
                return 1;
            }
        }
        break;
    case -111:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 1 && fact(i, argument1, argument2, argument3)) {
                rememberAIFactPlayer(10, i);
                return 1;
            }
        }
        break;
    case -201:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (i != (unsigned int)g_aiFactPlayer->m_index
                && g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 0 && !fact(i, argument1, argument2, argument3))
                return 0;
        }
        return 1;
    case -202:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (g_aiWorld->m_players[i]->isComputer() && !fact(i, argument1, argument2, argument3))
                return 0;
        }
        return 1;
    case -203:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 3 && !fact(i, argument1, argument2, argument3))
                return 0;
        }
        return 1;
    case -204:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (!g_aiWorld->m_players[i]->isComputer() && !fact(i, argument1, argument2, argument3))
                return 0;
        }
        return 1;
    case -205:
        for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
            if (g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 1 && !fact(i, argument1, argument2, argument3))
                return 0;
        }
        return 1;
    case -206:
        if (g_aiFactTacticalAI->getStrategicNumber(251) > 0)
            return fact(g_aiFactTacticalAI->getStrategicNumber(251), argument1, argument2, argument3);
        break;
    case -207:
        if (g_aiFactTacticalAI->getStrategicNumber(249) > 0)
            return fact(g_aiFactTacticalAI->getStrategicNumber(249), argument1, argument2, argument3);
        break;
    }
    return 0;
}

// 0x4efb10
// The objects of a type the player has under way: a unit's in the
// queues of its buildings (class 3) that train it first, a building's
// (class 3 or a farm's, 49) as the build AI has placed them.
int aiPendingObjectCount(int type)
{
    short objectClass = g_aiFactPlayer->m_masterObjects[type]->m_objectClass;
    if (objectClass != 3 && objectClass != 49) {
        int count = 0;
        RGE_Player_Object_List *objects = g_aiFactPlayer->m_objects;
        for (int i = 0; i < objects->m_count; i++) {
            TRIBE_Building_Object *building = (TRIBE_Building_Object *)objects->m_list[i];
            if (building->m_master->m_objectClass == 3 && building->m_queueCount > 0 && building->m_trainingQueue->m_master == type)
                count += building->m_queueCount;
        }
        return count;
    }
    return g_aiFactBuildAI->getPlacedCount(type);
}

// 0x4efb90
int isAITypedOperator(int op)
{
    return op >= 6 && op <= 23;
}

// 0x4efbb0
// A player's buildings of a type (or of a group of gates or walls, -399,
// -398) compared: all of them when it is the facts' player, an ally of
// both ways or `cheat` is set, else as many as the information AI knows
// of.
int compareAIPlayerBuildingCount(int player, int type, int op, int value, int cheat)
{
    if (player < (int)g_aiWorld->m_players.size() && player >= 0) {
        WorldPlayer *other = g_aiWorld->m_players[player].get();
        if (other != NULL) {
            int known;
            if (cheat == 0 && player != g_aiFactPlayer->m_index
                && (g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(player)) != 0
                    || other->getRelation(WorldPlayerIndexIncludingGaia(g_aiFactPlayer->m_index)) != 0))
                known = 0;
            else
                known = 1;
            int count;
            if ((unsigned int)(type + 399) <= 1) {
                count = 0;
                for (int t = g_aiFactInformationAI->getGroupFirstType(type); t != -1; t = g_aiFactInformationAI->getGroupNextType(t)) {
                    if (known)
                        count += aiObjectCount(other, t);
                    else
                        count += g_aiFactInformationAI->getKnownMasterCount(player, t);
                }
            } else if (known) {
                count = aiObjectCount(other, type);
            } else {
                count = g_aiFactInformationAI->getKnownMasterCount(player, type);
            }
            return compareAIFactValues(op, count, value, 1, 1);
        }
    }
    return 0;
}

// 0x4efce0
// The same of its finished units of a type (or of a line of units), its
// villagers (83) by their class (4).
int compareAIPlayerUnitCount(int player, int type, int op, int value, int cheat)
{
    if (player >= (int)g_aiWorld->m_players.size() || player < 0)
        return 0;
    WorldPlayer *other = g_aiWorld->m_players[player].get();
    if (other == NULL)
        return 0;
    int known;
    if (cheat == 0 && player != g_aiFactPlayer->m_index
        && (g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(player)) != 0
            || other->getRelation(WorldPlayerIndexIncludingGaia(g_aiFactPlayer->m_index)) != 0))
        known = 0;
    else
        known = 1;
    if (type == 83) {
        if (known)
            return compareAIFactValues(op, other->m_finishedClassCounts[4], value, 1, 1);
        return compareAIFactValues(op, g_aiFactInformationAI->getKnownMasterCount(player, 83), value, 1, 1);
    }
    int count;
    if (type < -244 && type > -300) {
        count = 0;
        for (int t = g_aiFactInformationAI->getGroupFirstType(type); t != -1; t = g_aiFactInformationAI->getGroupNextType(t)) {
            if (known)
                count += aiFinishedObjectCount(other, t);
            else
                count += g_aiFactInformationAI->getKnownMasterCount(player, t);
        }
    } else if (known) {
        count = aiFinishedObjectCount(other, type);
    } else {
        count = g_aiFactInformationAI->getKnownMasterCount(player, type);
    }
    return compareAIFactValues(op, count, value, 1, 1);
}

// 0x4efe50
// The soldiers the tactical AI has for attacking.
int factAttackSoldierCount(int op, int value)
{
    return compareAIFactValues(op, g_aiFactTacticalAI->getGroupKind100MemberCount(), value, 1, 1);
}

// 0x4efe80
// attack-warboat-count: the members of the tactical AI's groups of kind
// 0x66.
int factAttackWarboatCount(int op, int value)
{
    return compareAIFactValues(op, g_aiFactTacticalAI->getGroupKind102MemberCount(), value, 1, 1);
}

// 0x4efeb0
// building-available: a type (or one of a group of gates or walls, -399
// and -398) the player may build.
int factBuildingAvailable(int type)
{
    if ((unsigned int)(type + 399) <= 1)
        return g_aiFactInformationAI->getLatestOfGroup(type) != -1;
    return g_aiFactPlayer->WorldPlayerBase::isMasterAvailable(type);
}

// 0x4efef0
// building-count: the player's finished buildings (the units trained by
// villagers, +0x1a4e).
int factBuildingCount(int op, int value)
{
    return compareAIFactValues(op, g_aiFactPlayer->m_finishedBuildingCount, value, 1, 1);
}

// 0x4eff20
// building-count-total: the finished ones and the others, or the build
// AI's +0x1bcc when that is not below.
int factBuildingCountTotal(int op, int value)
{
    int finished = g_aiFactPlayer->m_finishedBuildingCount;
    int building = g_aiFactPlayer->m_buildingCount - finished;
    building = building > g_aiFactBuildAI->m_placedTotal ? building : g_aiFactBuildAI->m_placedTotal;
    return compareAIFactValues(op, building + finished, value, 1, 1);
}

// 0x4eff60
// The finished buildings of a type: the walls' class (487: the finished
// count of class 39), a group of gates or walls (-399, -398) by its types.
int factBuildingTypeCount(int type, int op, int value)
{
    int count;
    if (type == 487) {
        count = g_aiFactPlayer->m_finishedClassCounts[39];
    } else if ((unsigned int)(type + 399) <= 1) {
        count = 0;
        for (int t = g_aiFactInformationAI->getGroupFirstType(type); t != -1; t = g_aiFactInformationAI->getGroupNextType(t))
            count += aiFinishedObjectCount(g_aiFactPlayer, t);
    } else {
        count = aiFinishedObjectCount(g_aiFactPlayer, type);
    }
    return compareAIFactValues(op, count, value, 1, 1);
}

// 0x4efff0
// 0.940: the calls, tests and sums are the executable's in its order; the
// executable reads the player's global again for each count's call where
// this build keeps it in a register (layout only).
// The same with those not finished yet: of each type the finished ones and
// the others, or the build AI's count of the type when that is not below.
int factBuildingTypeCountTotal(int type, int op, int value)
{
    int count;
    if (type == 487) {
        count = g_aiFactPlayer->m_classCounts[39];
    } else if ((unsigned int)(type + 399) <= 1) {
        count = 0;
        for (int t = g_aiFactInformationAI->getGroupFirstType(type); t != -1; t = g_aiFactInformationAI->getGroupNextType(t)) {
            int finished = aiFinishedObjectCount(g_aiFactPlayer, t);
            int building = aiObjectCount(g_aiFactPlayer, t) - finished;
            if (building <= g_aiFactBuildAI->getPlacedCount(t))
                building = g_aiFactBuildAI->getPlacedCount(t);
            count += finished + building;
        }
    } else {
        count = aiFinishedObjectCount(g_aiFactPlayer, type);
        int building = aiObjectCount(g_aiFactPlayer, type) - count;
        if (building <= g_aiFactBuildAI->getPlacedCount(type))
            building = g_aiFactBuildAI->getPlacedCount(type);
        count += building;
    }
    return compareAIFactValues(op, count, value, 1, 1);
}

// 0x4f0100
// cc-players-building-count: a player's buildings (+0x1a4a) whoever it
// is.
int factCcPlayersBuildingCount(int player, int op, int value)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact2(player, factCcPlayersBuildingCount, op, value);
    if (player < (int)g_aiWorld->m_players.size() && player >= 0) {
        WorldPlayer *other = g_aiWorld->m_players[player].get();
        if (other != NULL)
            return compareAIFactValues(op, other->m_buildingCount, value, 1, 1);
    }
    return 0;
}

// 0x4f0170
int factCcPlayersBuildingTypeCount(int player, int type, int op, int value)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact3(player, factCcPlayersBuildingTypeCount, type, op, value);
    return compareAIPlayerBuildingCount(player, type, op, value, 1);
}

// 0x4f01b0
// cc-players-unit-count: a player's finished units (+0x1a4c) whoever it
// is.
int factCcPlayersUnitCount(int player, int op, int value)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact2(player, factCcPlayersUnitCount, op, value);
    if (player < (int)g_aiWorld->m_players.size() && player >= 0) {
        WorldPlayer *other = g_aiWorld->m_players[player].get();
        if (other != NULL)
            return compareAIFactValues(op, other->m_finishedUnitCount, value, 1, 1);
    }
    return 0;
}

// 0x4f0220
// cc-players-unit-type-count: a player's units counted whoever it is.
int factCcPlayersUnitTypeCount(int player, int type, int op, int value)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact3(player, factCcPlayersUnitTypeCount, type, op, value);
    return compareAIPlayerUnitCount(player, type, op, value, 1);
}

// 0x4f0260
// Whether the player can pay for a building of a type (or the first of a
// group of gates it may build), its pending and escrowed amounts counted.
int factCanAffordBuilding(int type)
{
    if (type < -397 && type > -400) {
        type = g_aiFactInformationAI->getLatestOfGroup(type);
        if (type == -1)
            return 0;
    }
    return g_aiFactPlayer->canAfford((short)type, NULL, 1.0f, 1, 1, 1);
}

// 0x4f02b0
// can-afford-complete-wall: whether the player can pay for the length of
// a ring of wall (1 or 2) left to build in a type of wall (72, 117, 155,
// or the last of the group -399 it may build), its pending and escrowed
// amounts counted.
int factCanAffordCompleteWall(int ring, int type)
{
    unsigned int index = ring - 1;
    if (index <= 1 && (type == 72 || type == 117 || type == 155 || type == -399)) {
        if (type == -399) {
            type = g_aiFactInformationAI->getLatestOfGroup(-399);
            if (type == -1)
                return 0;
        } else if (!g_aiFactPlayer->WorldPlayerBase::isMasterAvailable(type)) {
            return 0;
        }
        return g_aiFactPlayer->canAfford((short)type, NULL, (float)g_aiFactInformationAI->getWallLengthToBuild(index), 1,
                                         1, 1);
    }
    return 0;
}

// 0x4f0350
int factCanAffordResearch(int tech)
{
    return g_aiFactPlayer->canResearch(tech, 0, 1, 1);
}

// 0x4f0370
// can-afford-unit: a unit of a type (or the last of a line of units
// available), its population left out, the pending and escrowed amounts
// counted.
int factCanAffordUnit(int type)
{
    if (type < -244 && type > -300) {
        type = g_aiFactInformationAI->getLatestOfGroup(type);
        if (type == -1)
            return 0;
    }
    return g_aiFactPlayer->canAfford((short)type, NULL, 1.0f, 1, 1, 1);
}

// 0x4f03c0
// Whether a building of a type (or of a group of gates, -398) may be
// placed: not while the player's nomad lock holds (but a town centre),
// nor while 0xadc6f0 is set, nor for a few types (72, 117, 155, the
// walls' 487, the group -399); the type available and affordable (its
// population and the pending and escrowed amounts counted), and none of
// it placed by the build AI already unless the strategic number 242 is 1.
int factCanBuild(int type)
{
    if ((type == 109 || g_aiFactPlayer->m_cpNomadTcBuildLock == 0) && g_aiActionUnk == 0 && type != 72
        && type != 117 && type != 155 && type != 487 && type != -399) {
        if (type < -397 && type > -400) {
            type = g_aiFactInformationAI->getLatestOfGroup(type);
            if (type == -1)
                return 0;
        } else if (!g_aiFactPlayer->WorldPlayerBase::isMasterAvailable(type)) {
            return 0;
        }
        if (g_aiFactPlayer->canAfford((short)type, NULL, 1.0f, 1, 1, 1)) {
            if (g_aiFactTacticalAI->getStrategicNumber(242) == 1 || g_aiFactBuildAI->getPlacedCount(type) <= 0)
                return 1;
        }
    }
    return 0;
}

// 0x4f0490
int factCanBuildGate(int ring)
{
    return aiCanBuildGate(ring, 1);
}

// 0x4f04b0
int factCanBuildGateWithEscrow(int ring)
{
    return aiCanBuildGate(ring, 0);
}

// 0x4f04d0
int factCanBuildWall(int ring, int type)
{
    return aiCanBuildWall(ring, type, 1);
}

// 0x4f04f0
int factCanBuildWallWithEscrow(int ring, int type)
{
    return aiCanBuildWall(ring, type, 0);
}

// 0x4f0510
// can-build-with-escrow: can-build with the escrowed amounts usable.
int factCanBuildWithEscrow(int type)
{
    if ((type == 109 || g_aiFactPlayer->m_cpNomadTcBuildLock == 0) && g_aiActionUnk == 0 && type != 72
        && type != 117 && type != 155 && type != 487 && type != -399) {
        if (type < -397 && type > -400) {
            type = g_aiFactInformationAI->getLatestOfGroup(type);
            if (type == -1)
                return 0;
        } else if (!g_aiFactPlayer->WorldPlayerBase::isMasterAvailable(type)) {
            return 0;
        }
        if (g_aiFactPlayer->canAfford((short)type, NULL, 1.0f, 1, 1, 0)) {
            if (g_aiFactTacticalAI->getStrategicNumber(242) == 1 || g_aiFactBuildAI->getPlacedCount(type) <= 0)
                return 1;
            return 0;
        }
    }
    return 0;
}

// 0x4f05e0
// can-buy-commodity: with a finished market (84), whether 100 of a
// resource can be bought.
int factCanBuyCommodity(int resource)
{
    if (aiFinishedObjectCount(g_aiFactPlayer, 84) < 1)
        return 0;
    int amount = 0;
    return g_aiFactPlayer->canBuyCommodity((unsigned char)resource, &amount, 1, 1);
}

// 0x4f0650
// A technology available to the player, that it can research, and a
// building to research it at.
int factCanResearch(int tech)
{
    if (tech >= 0 && tech < g_aiFactPlayer->m_techTree->m_count && g_aiFactPlayer->m_techTree->m_techs[tech].m_state == 1
        && g_aiFactPlayer->canResearch(tech, 0, 1, 1) && g_aiFactInformationAI->getResearchBuilding(tech) != -1)
        return 1;
    return 0;
}

// 0x4f06b0
// can-research-with-escrow: can-research with the escrowed amounts
// usable.
int factCanResearchWithEscrow(int tech)
{
    if (tech >= 0 && tech < g_aiFactPlayer->m_techTree->m_count && g_aiFactPlayer->m_techTree->m_techs[tech].m_state == 1
        && g_aiFactPlayer->canResearch(tech, 0, 1, 0) && g_aiFactInformationAI->getResearchBuilding(tech) != -1)
        return 1;
    return 0;
}

// 0x4f0710
// can-sell-commodity: with a finished market (84), whether 100 of a
// resource can be sold.
int factCanSellCommodity(int resource)
{
    if (aiFinishedObjectCount(g_aiFactPlayer, 84) < 1)
        return 0;
    return g_aiFactPlayer->canSellCommodity((unsigned char)resource, 1, 1);
}

// 0x4f0750
// can-spy: a finished castle (82) and the gold for the spies.
int factCanSpy()
{
    if (aiFinishedObjectCount(g_aiFactPlayer, 82) >= 1 && g_aiFactPlayer->canAffordSpies(1, 1))
        return 1;
    return 0;
}

// 0x4f0790
// can-spy-with-escrow: can-spy with the escrowed gold usable.
int factCanSpyWithEscrow()
{
    if (aiFinishedObjectCount(g_aiFactPlayer, 82) >= 1 && g_aiFactPlayer->canAffordSpies(1, 0))
        return 1;
    return 0;
}

// 0x4f07d0
// A unit of a type (or of a line of units, its first the player may
// train) available, affordable (its population counted) and with a
// building to train it at.
int factCanTrain(int type)
{
    if (type < -244 && type > -300) {
        type = g_aiFactInformationAI->getLatestOfGroup(type);
        if (type == -1)
            return 0;
    } else if (!g_aiFactPlayer->WorldPlayerBase::isMasterAvailable(type)) {
        return 0;
    }
    if (!g_aiFactPlayer->canAfford((short)type, NULL, 1.0f, 0, 1, 1))
        return 0;
    if (g_aiFactInformationAI->getTrainBuilding(type) == -1)
        return 0;
    return 1;
}

// 0x4f0850
// can-train-with-escrow: can-train with the escrowed amounts usable.
int factCanTrainWithEscrow(int type)
{
    if (type < -244 && type > -300) {
        type = g_aiFactInformationAI->getLatestOfGroup(type);
        if (type == -1)
            return 0;
    } else if (!g_aiFactPlayer->WorldPlayerBase::isMasterAvailable(type)) {
        return 0;
    }
    if (g_aiFactPlayer->canAfford((short)type, NULL, 1.0f, 0, 1, 0) && g_aiFactInformationAI->getTrainBuilding(type) != -1)
        return 1;
    return 0;
}

// 0x4f08d0
int factCheatsEnabled()
{
    return g_aiCheatsEnabled;
}

// 0x4f08e0
int factCivSelected(int civ)
{
    return g_aiFactPlayer->m_civilization.pointer->m_id == civ;
}

// 0x4f0900
int factCivilianPopulation(int op, int value)
{
    return compareAIFactValues(op, getAIFactValue(32, 0), value, 1, 1);
}

// 0x4f0930
int factCommodityBuyingPrice(int resource, int op, int value)
{
    return compareAIFactValues(op, g_aiFactPlayer->getMarketPrice(resource, 1), value, 1, 1);
}

// 0x4f0960
int factCommoditySellingPrice(int resource, int op, int value)
{
    return compareAIFactValues(op, g_aiFactPlayer->getMarketPrice(resource, 2), value, 1, 1);
}

// 0x4f0990
// The ages' constants (101 to 105) as the player's age attribute counts
// them: dark 0, feudal 1, castle 2, imperial 3 (and post-imperial 3).
int factCurrentAge(int op, int age)
{
    switch (age) {
    case 104:
        age = 0;
        break;
    case 101:
        age = 1;
        break;
    case 102:
        age = 2;
        break;
    case 103:
    case 105:
        age = 3;
        break;
    }
    return compareAIFactValues(op, getAIFactValue(19, 0), age, 1, 1);
}

// 0x4f09f0
int factCurrentAgeTime(int op, int value)
{
    return compareAIFactValues(op, aiAgeTime(g_aiFactPlayer), value, 1, 1);
}

// 0x4f0a20
// current-score: the player's score (its victory conditions' +0x1c).
int factCurrentScore(int op, int value)
{
    return compareAIFactValues(op, g_aiFactPlayer->m_victoryConditions->getScore(), value, 1, 1);
}

// 0x4f0a50
int factDeathMatchGame()
{
    return g_aiDeathMatch;
}

// 0x4f0a60
// defend-soldier-count: the soldiers not in the attack groups.
int factDefendSoldierCount(int op, int value)
{
    int soldiers = g_aiFactTacticalAI->getSoldierCount();
    return compareAIFactValues(op, soldiers - g_aiFactTacticalAI->getGroupKind100MemberCount(), value, 1, 1);
}

// 0x4f0aa0
// defend-warboat-count: the warships not in the boats' attack groups.
int factDefendWarboatCount(int op, int value)
{
    int warships = g_aiFactTacticalAI->getWarshipCount();
    return compareAIFactValues(op, warships - g_aiFactTacticalAI->getGroupKind102MemberCount(), value, 1, 1);
}

// 0x4f0ae0
int factDifficulty(int op, int value)
{
    return compareAIFactValues(op, g_aiDifficulty, value, 1, 1);
}

// 0x4f0b00
// doctrine: the information AI's +0x108 (set-doctrine's).
int factDoctrine(int doctrine)
{
    return g_aiFactInformationAI->m_doctrine == doctrine;
}

// 0x4f0b20
// dropsite-min-distance: the nearest distance of a resource (0 food, 1
// wood, 2 stone, 3 gold; 4 to 6 kinds of food, 7 the last kept) to a drop
// site, 0 for another.
int factDropsiteMinDistance(int resource, int op, int value)
{
    int distance = 0;
    switch (resource) {
    case 0:
        distance = g_aiFactInformationAI->m_nearestResourceDistances[0];
        break;
    case 1:
        distance = g_aiFactInformationAI->m_nearestResourceDistances[1];
        break;
    case 2:
        distance = g_aiFactInformationAI->m_nearestResourceDistances[2];
        break;
    case 3:
        distance = g_aiFactInformationAI->m_nearestResourceDistances[3];
        break;
    case 4:
        distance = g_aiFactInformationAI->getNearestFoodDistance(1);
        break;
    case 5:
        distance = g_aiFactInformationAI->getNearestFoodDistance(2);
        break;
    case 6:
        distance = g_aiFactInformationAI->getNearestFoodDistance(0);
        break;
    case 7:
        distance = g_aiFactInformationAI->m_nearestResourceDistances[7];
        break;
    }
    return compareAIFactValues(op, distance, value, 1, 1);
}

// 0x4f0be0
// The ages' constants as the settings count them (dark 2 to imperial 5;
// post-imperial 5 too, where starting-age has 6).
int factEndingAge(int op, int age)
{
    switch (age) {
    case 101:
        age = 3;
        break;
    case 102:
        age = 4;
        break;
    case 103:
    case 105:
        age = 5;
        break;
    case 104:
        age = 2;
        break;
    }
    return compareAIFactValues(op, g_aiEndingAge, age, 1, 1);
}

// 0x4f0c40
// enemy-buildings-in-town: buildings among the town's intruders.
int factEnemyBuildingsInTown()
{
    return g_aiFactInformationAI->m_intruderBuildings.m_count > 0;
}

// 0x4f0c60
// 0.810: the executable keeps a stack cookie this build does not make
// (as aiPlayerSetFact's four; neither a TypedIndex loop variable nor a
// named index passed by value brings it, nor the index made by
// an inline function returning it, nor a TypedIndex constructor that is
// not constexpr) and reloads the facts' player
// before the relation's call where this build has it at the loop's top;
// every call, test and return is the same in order (layout only).
// enemy-captured-relics: a player not allied with the AI's player (by its
// relation) that the information AI marked (+0x2494).
int factEnemyCapturedRelics()
{
    for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
        if (i != (unsigned int)g_aiFactPlayer->m_index && g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(i))
            && g_aiFactInformationAI->m_monkTargetPlayers[i] != 0)
            return 1;
    }
    return 0;
}

// 0x4f0d00
int factEscrowAmount(int resource, int op, int value)
{
    return compareAIFactValues(op, (int)g_aiFactPlayer->getEscrow(resource), value, 1, 1);
}

// 0x4f0d30
// event-detected: whether the scenario's triggers sent an event (0 to
// 255); the kind of event is not looked at.
int factEventDetected(int kind, int event)
{
    if ((unsigned int)event <= 0xff)
        return g_aiEvents[event];
    return 0;
}

// 0x4f0d50
int factFoodAmount(int op, int value)
{
    return compareAIFactValues(op, getAIFactValue(5, 0), value, 1, 1);
}

// 0x4f0d80
int factGameTime(int op, int value)
{
    return compareAIFactValues(op, getAIFactValue(0, 0), value, 1, 1);
}

// 0x4f0db0
// game-type: the game options' mode.
// 0.804 by the size the tables give it, which takes in the function
// after it; its own instructions are the executable's.
int factGameType(int op, int value)
{
    return compareAIFactValues(op, g_game->getGameOptions().pointer->mGameMode, value, 1, 1);
}

// 0x4f0e30
// gate-count: the gates given a ring of wall (1 or 2).
int factGateCount(int ring, int op, int value)
{
    unsigned int index = ring - 1;
    if (index <= 1)
        return compareAIFactValues(op, g_aiFactInformationAI->getGateCount(index), value, 1, 1);
    return 0;
}

// 0x4f0e70
int factGoal(int goal, int value)
{
    return g_aiFactInformationAI->getGoal(goal - 1) == value;
}

// 0x4f0e90
int factGoldAmount(int op, int value)
{
    return compareAIFactValues(op, getAIFactValue(8, 0), value, 1, 1);
}

// 0x4f0ec0
int factHoldKohRuin()
{
    return g_aiFactTacticalAI->isHoldingRuins();
}

// 0x4f0ed0
int factHoldRelics()
{
    return g_aiFactTacticalAI->isHoldingAllRelics();
}

// 0x4f0ee0
int factHousingHeadroom(int op, int value)
{
    return compareAIFactValues(op, getAIFactValue(3, 0), value, 1, 1);
}

// 0x4f0f10
int factIdleFarmCount(int op, int value)
{
    return compareAIFactValues(op, getAIFactValue(4, 0), value, 1, 1);
}

// 0x4f0f40
int factMapSize(int size)
{
    return size == g_aiMapSize;
}

// 0x4f0f60
int factMapType(int type)
{
    return type == g_aiMapType;
}

// 0x4f0f80
int factMilitaryPopulation(int op, int value)
{
    return compareAIFactValues(op, getAIFactValue(31, 0), value, 1, 1);
}

// 0x4f0fb0
// player-computer: whether a computer plays a player.
int factPlayerComputer(int player)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact(player, factPlayerComputer);
    if (player < (int)g_aiWorld->m_players.size() && player >= 0) {
        WorldPlayer *other = g_aiWorld->m_players[player].get();
        if (other != NULL)
            return other->isComputer();
    }
    return 0;
}

// 0x4f1000
// player-human: whether a computer does not play a player.
int factPlayerHuman(int player)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact(player, factPlayerHuman);
    if (player < (int)g_aiWorld->m_players.size() && player >= 0) {
        WorldPlayer *other = g_aiWorld->m_players[player].get();
        if (other != NULL)
            return other->isComputer() == 0;
    }
    return 0;
}

// 0x4f1060
// Whether a player still plays (of a set of players, -207 to -101, as
// aiPlayerSetFact asks this fact of each).
int factPlayerInGame(int player)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact(player, factPlayerInGame);
    if (player < (int)g_aiWorld->m_players.size() && player >= 0 && g_aiWorld->m_players[player].get() != NULL)
        return g_aiWorld->m_players[player]->m_gameStatus == 0;
    return 0;
}

// 0x4f10c0
int factPlayerNumber(int player)
{
    return g_aiFactPlayer->m_index == player;
}

// 0x4f10e0
// player-resigned: a player's +0x36.
int factPlayerResigned(int player)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact(player, factPlayerResigned);
    if (player < (int)g_aiWorld->m_players.size() && player >= 0) {
        WorldPlayer *other = g_aiWorld->m_players[player].get();
        if (other != NULL)
            return other->m_hasResigned;
    }
    return 0;
}

// 0x4f1130
int factPlayerValid(int player)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact(player, factPlayerValid);
    if (player < (int)g_aiWorld->m_players.size() && player >= 0 && g_aiWorld->m_players[player].get() != NULL)
        return 1;
    return 0;
}

// 0x4f1180
// A player's buildings as the information AI counts them.
int factPlayersBuildingCount(int player, int op, int value)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact2(player, factPlayersBuildingCount, op, value);
    if (player < (int)g_aiWorld->m_players.size() && player >= 0 && g_aiWorld->m_players[player].get() != NULL)
        return compareAIFactValues(op, g_aiFactInformationAI->getKnownNonWallBuildingCount(player), value, 1, 1);
    return 0;
}

// 0x4f11f0
int factPlayersBuildingTypeCount(int player, int type, int op, int value)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact3(player, factPlayersBuildingTypeCount, type, op, value);
    return compareAIPlayerBuildingCount(player, type, op, value, 0);
}

// 0x4f1230
int factPlayersCiv(int player, int civ)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact1(player, factPlayersCiv, civ);
    if (player < (int)g_aiWorld->m_players.size() && player >= 0) {
        WorldPlayer *other = g_aiWorld->m_players[player].get();
        if (other != NULL)
            return other->m_civilization.pointer->m_id == civ;
    }
    return 0;
}

// 0x4f1290
// A player's civilians (its attribute 37).
int factPlayersCivilianPopulation(int player, int op, int value)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact2(player, factPlayersCivilianPopulation, op, value);
    if (player < (int)g_aiWorld->m_players.size() && player >= 0) {
        WorldPlayer *other = g_aiWorld->m_players[player].get();
        if (other != NULL)
            return compareAIFactValues(op, (int)other->m_attributes[37], value, 1, 1);
    }
    return 0;
}

// 0x4f1300
// A player's age (the ages' constants as current-age takes them).
int factPlayersCurrentAge(int player, int op, int age)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact2(player, factPlayersCurrentAge, op, age);
    if (player < (int)g_aiWorld->m_players.size() && player >= 0) {
        WorldPlayer *other = g_aiWorld->m_players[player].get();
        if (other != NULL) {
            switch (age) {
            case 101:
                age = 1;
                break;
            case 102:
                age = 2;
                break;
            case 103:
            case 105:
                age = 3;
                break;
            case 104:
                age = 0;
                break;
            }
            return compareAIFactValues(op, (int)other->m_attributes[6], age, 1, 1);
        }
    }
    return 0;
}

// 0x4f13b0
int factPlayersCurrentAgeTime(int player, int op, int value)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact2(player, factPlayersCurrentAgeTime, op, value);
    if (player < (int)g_aiWorld->m_players.size() && player >= 0) {
        WorldPlayer *other = g_aiWorld->m_players[player].get();
        if (other != NULL)
            return compareAIFactValues(op, aiAgeTime(other), value, 1, 1);
    }
    return 0;
}

// 0x4f1420
// A player's military population (its attribute 40).
int factPlayersMilitaryPopulation(int player, int op, int value)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact2(player, factPlayersMilitaryPopulation, op, value);
    if (player < (int)g_aiWorld->m_players.size() && player >= 0) {
        WorldPlayer *other = g_aiWorld->m_players[player].get();
        if (other != NULL)
            return compareAIFactValues(op, (int)other->m_attributes[40], value, 1, 1);
    }
    return 0;
}

// 0x4f1490
// A player's population (its attribute 11).
int factPlayersPopulation(int player, int op, int value)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact2(player, factPlayersPopulation, op, value);
    if (player < (int)g_aiWorld->m_players.size() && player >= 0) {
        WorldPlayer *other = g_aiWorld->m_players[player].get();
        if (other != NULL)
            return compareAIFactValues(op, (int)other->m_attributes[11], value, 1, 1);
    }
    return 0;
}

// 0x4f1500
// players-score: a player's score (its victory conditions' +0x1c).
int factPlayersScore(int player, int op, int value)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact2(player, factPlayersScore, op, value);
    if (player < (int)g_aiWorld->m_players.size() && player >= 0) {
        WorldPlayer *other = g_aiWorld->m_players[player].get();
        if (other != NULL)
            return compareAIFactValues(op, other->m_victoryConditions->getScore(), value, 1, 1);
    }
    return 0;
}

// 0x4f1570
// players-stance: whether a player (another than the AI's) holds the AI's
// player in a stance (its relation with it).
int factPlayersStance(int player, int stance)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact1(player, factPlayersStance, stance);
    if (player != g_aiFactPlayer->m_index && player < (int)g_aiWorld->m_players.size() && player >= 0) {
        WorldPlayer *other = g_aiWorld->m_players[player].get();
        if (other != NULL)
            return other->getRelationWith(g_aiFactPlayer) == stance;
    }
    return 0;
}

// 0x4f15f0
// players-tribute: what a player gave the AI's player of a resource (0
// food to 3 gold) in all, as its information AI keeps it (+0x910 by
// player from 1, as players-tribute-memory reads +0x990).
int factPlayersTribute(int player, int resource, int op, int value)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact3(player, factPlayersTribute, resource, op, value);
    if (player < (int)g_aiWorld->m_players.size() && player >= 0 && g_aiWorld->m_players[player].get() != NULL) {
        int amount = 0;
        switch (resource) {
        case 0:
            amount = g_aiFactInformationAI->m_tributeReceived[player - 1][0];
            break;
        case 1:
            amount = g_aiFactInformationAI->m_tributeReceived[player - 1][1];
            break;
        case 2:
            amount = g_aiFactInformationAI->m_tributeReceived[player - 1][2];
            break;
        case 3:
            amount = g_aiFactInformationAI->m_tributeReceived[player - 1][3];
            break;
        }
        return compareAIFactValues(op, amount, value, 1, 1);
    }
    return 0;
}

// 0x4f16c0
// players-tribute-memory: what a player gave the AI's player of a
// resource (0 food to 3 gold), as its information AI keeps it (+0x990 by
// player from 1; player 0 reads the last of +0x910, as the executable
// does).
int factPlayersTributeMemory(int player, int resource, int op, int value)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact3(player, factPlayersTributeMemory, resource, op, value);
    if (player < (int)g_aiWorld->m_players.size() && player >= 0 && g_aiWorld->m_players[player].get() != NULL) {
        int amount = 0;
        switch (resource) {
        case 0:
            amount = g_aiFactInformationAI->m_tributeMemory[player - 1][0];
            break;
        case 1:
            amount = g_aiFactInformationAI->m_tributeMemory[player - 1][1];
            break;
        case 2:
            amount = g_aiFactInformationAI->m_tributeMemory[player - 1][2];
            break;
        case 3:
            amount = g_aiFactInformationAI->m_tributeMemory[player - 1][3];
            break;
        }
        return compareAIFactValues(op, amount, value, 1, 1);
    }
    return 0;
}

// 0x4f1790
// players-unit-count: a player's units as the information AI counts them.
int factPlayersUnitCount(int player, int op, int value)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact2(player, factPlayersUnitCount, op, value);
    if (player < (int)g_aiWorld->m_players.size() && player >= 0 && g_aiWorld->m_players[player].get() != NULL)
        return compareAIFactValues(op, g_aiFactInformationAI->getKnownUnitCount(player), value, 1, 1);
    return 0;
}

// 0x4f1800
int factPlayersUnitTypeCount(int player, int type, int op, int value)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact3(player, factPlayersUnitTypeCount, type, op, value);
    return compareAIPlayerUnitCount(player, type, op, value, 0);
}

// 0x4f1840
int factPopulation(int op, int value)
{
    return compareAIFactValues(op, getAIFactValue(30, 0), value, 1, 1);
}

// 0x4f1870
int factPopulationCap(int op, int value)
{
    return compareAIFactValues(op, getAIFactValue(1, 0), value, 1, 1);
}

// 0x4f18a0
int factPopulationHeadroom(int op, int value)
{
    return compareAIFactValues(op, getAIFactValue(2, 0), value, 1, 1);
}

// 0x4f18d0
// The random number generate-random-number drew.
int factRandomNumber(int op, int value)
{
    return compareAIFactValues(op, getAIFactValue(33, 0), value, 1, 1);
}

// 0x4f1900
int factRegicideGame()
{
    return g_aiRegicide;
}

// 0x4f1910
int factResearchAvailable(int tech)
{
    if (tech >= 0 && tech < g_aiFactPlayer->m_techTree->m_count)
        return g_aiFactPlayer->m_techTree->m_techs[tech].m_state == 1;
    return 0;
}

// 0x4f1950
int factResearchCompleted(int tech)
{
    if (tech >= 0 && tech < g_aiFactPlayer->m_techTree->m_count)
        return g_aiFactPlayer->m_techTree->m_techs[tech].m_state == 3;
    return 0;
}

// 0x4f1990
// resource-found: food (a berry bush near the town), wood (a forest
// seen), stone and gold near the town.
int factResourceFound(int resource)
{
    switch (resource) {
    case 0:
        return g_aiFactInformationAI->m_bushNearTown;
    case 1:
        return g_aiFactInformationAI->m_forestSeen;
    case 2:
        return g_aiFactInformationAI->m_stoneNearTown;
    case 3:
        return g_aiFactInformationAI->m_goldNearTown;
    }
    return 0;
}

// 0x4f19f0
// shared-goal: a shared goal (1 to 256) of a value.
int factSharedGoal(int goal, int value)
{
    if ((unsigned int)(goal - 1) <= 0xff)
        return g_aiSharedGoals[goal - 1] == value;
    return 0;
}

// 0x4f1a20
int factSheepAndForageTooFar()
{
    return g_aiFactInformationAI->m_noForageNear;
}

// 0x4f1a30
int factSoldierCount(int op, int value)
{
    return compareAIFactValues(op, g_aiFactTacticalAI->getSoldierCount(), value, 1, 1);
}

// 0x4f1a60
// stance-toward: whether the AI's player holds a player in a stance.
int factStanceToward(int player, int stance)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact1(player, factStanceToward, stance);
    if (player >= (int)g_aiWorld->m_players.size())
        return 0;
    return g_aiFactPlayer->getRelation(WorldPlayerIndexIncludingGaia(player)) == stance;
}

// 0x4f1ac0
// The ages' constants as the settings count them (dark 2 to
// post-imperial 6).
int factStartingAge(int op, int age)
{
    switch (age) {
    case 101:
        age = 3;
        break;
    case 102:
        age = 4;
        break;
    case 103:
        age = 5;
        break;
    case 104:
        age = 2;
        break;
    case 105:
        age = 6;
        break;
    }
    return compareAIFactValues(op, g_aiStartingAge, age, 1, 1);
}

// 0x4f1b30
int factStartingResources(int op, int value)
{
    return compareAIFactValues(op, g_aiResourceLevel, value, 1, 1);
}

// 0x4f1b50
int factStoneAmount(int op, int value)
{
    return compareAIFactValues(op, getAIFactValue(7, 0), value, 1, 1);
}

// 0x4f1b80
int factStrategicNumber(int number, int op, int value)
{
    return compareAIFactValues(op, g_aiFactTacticalAI->getStrategicNumber(number), value, 1, 1);
}

// 0x4f1bb0
// Whether a player sent the facts' player a taunt (1 to 256).
int factTauntDetected(int player, int taunt)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact1(player, factTauntDetected, taunt);
    if (player < (int)g_aiWorld->m_players.size() && player >= 0 && g_aiWorld->m_players[player].get() != NULL
        && (unsigned int)(taunt - 1) <= 0xff)
        return (g_aiTaunts[g_aiFactPlayer->m_index - 1][taunt - 1] & (unsigned char)(1 << (player - 1))) != 0;
    return 0;
}

// 0x4f1c40
int factTimerTriggered(int timer)
{
    return g_aiTimers->isTimerTriggered(g_aiFactPlayer->m_index, timer);
}

// 0x4f1c60
int factTownUnderAttack()
{
    return g_aiFactTacticalAI->m_townUnderAttack;
}

// 0x4f1c70
// unit-available: a type (or one of a line of units, -299 to -245) the
// player may train.
int factUnitAvailable(int type)
{
    if ((unsigned int)(type + 299) <= 54)
        return g_aiFactInformationAI->getLatestOfGroup(type) != -1;
    return g_aiFactPlayer->WorldPlayerBase::isMasterAvailable(type);
}

// 0x4f1cb0
// unit-count: the player's finished units (+0x1a4c).
int factUnitCount(int op, int value)
{
    return compareAIFactValues(op, g_aiFactPlayer->m_finishedUnitCount, value, 1, 1);
}

// 0x4f1ce0
// unit-count-total: those and the units in its buildings' queues,
// compared here by the operator's base (its operands never read as
// strategic numbers or goals).
int factUnitCountTotal(int op, int value)
{
    int count = g_aiFactPlayer->m_finishedUnitCount;
    RGE_Player_Object_List *objects = g_aiFactPlayer->m_objects;
    for (int i = 0; i < objects->m_count; i++) {
        TRIBE_Building_Object *building = (TRIBE_Building_Object *)objects->m_list[i];
        if (building->m_master->m_objectClass == 3 && building->m_queueCount > 0)
            count += building->m_queueCount;
    }
    int result = 0;
    if (isAITypedOperator(op))
        op = aiBaseOperator(op);
    switch (op) {
    case 0:
        result = count < value;
        break;
    case 1:
        result = count <= value;
        break;
    case 2:
        result = count > value;
        break;
    case 3:
        result = count >= value;
        break;
    case 4:
        result = count == value;
        break;
    case 5:
        result = count != value;
        break;
    }
    return result;
}

// 0x4f1dc0
int factUnitTypeCount(int type, int op, int value)
{
    return compareAIFactValues(op, getAIFactValue(25, type), value, 1, 1);
}

// 0x4f1df0
int factUnitTypeCountTotal(int type, int op, int value)
{
    return compareAIFactValues(op, getAIFactValue(26, type), value, 1, 1);
}

// 0x4f1e20
// victory-condition: the world's kind of victory (+0x210).
int factVictoryCondition(int condition)
{
    return condition == g_aiWorld->m_victoryType;
}

// 0x4f1e40
int factWallCompletedPercentage(int ring, int op, int value)
{
    unsigned int index = ring - 1;
    if (index <= 1)
        return compareAIFactValues(op, g_aiFactInformationAI->getWallPercentDone(index), value, 1, 1);
    return 0;
}

// 0x4f1e80
// wall-invisible-percentage: the share of a ring of wall (1 or 2) left to
// build.
int factWallInvisiblePercentage(int ring, int op, int value)
{
    unsigned int index = ring - 1;
    if (index <= 1)
        return compareAIFactValues(op, g_aiFactInformationAI->getWallRemainingPercent(index), value, 1, 1);
    return 0;
}

// 0x4f1ec0
int factWarboatCount(int op, int value)
{
    return compareAIFactValues(op, g_aiFactTacticalAI->getWarshipCount(), value, 1, 1);
}

// 0x4f1ef0
int factWoodAmount(int op, int value)
{
    return compareAIFactValues(op, getAIFactValue(6, 0), value, 1, 1);
}

// 0x4f1f20
// The language's logical operators, its constants (the comparisons, the
// players, the maps, the strategic numbers... ) and its facts, each fact of
// a later version of the language only from that version on.
void defineAIScriptLanguage(World *, AIExpert *ai)
{
    ai->defineOperator("not", 0);
    ai->defineOperator("and", 1);
    ai->defineOperator("xor", 2);
    ai->defineOperator("or", 3);
    ai->defineOperator("nor", 4);
    ai->defineOperator("xnor", 5);
    ai->defineOperator("nand", 6);
    ai->defineConstant("less-than", 0);
    ai->defineConstant("less-or-equal", 1);
    ai->defineConstant("greater-than", 2);
    ai->defineConstant("greater-or-equal", 3);
    ai->defineConstant("equal", 4);
    ai->defineConstant("not-equal", 5);
    ai->defineConstant("<", 0);
    ai->defineConstant("<=", 1);
    ai->defineConstant(">", 2);
    ai->defineConstant(">=", 3);
    ai->defineConstant("==", 4);
    ai->defineConstant("!=", 5);
    ai->defineConstant("c:<", 18);
    ai->defineConstant("c:<=", 19);
    ai->defineConstant("c:>", 20);
    ai->defineConstant("c:>=", 21);
    ai->defineConstant("c:==", 22);
    ai->defineConstant("c:!=", 23);
    ai->defineConstant("g:<", 12);
    ai->defineConstant("g:<=", 13);
    ai->defineConstant("g:>", 14);
    ai->defineConstant("g:>=", 15);
    ai->defineConstant("g:==", 16);
    ai->defineConstant("g:!=", 17);
    ai->defineConstant("s:<", 6);
    ai->defineConstant("s:<=", 7);
    ai->defineConstant("s:>", 8);
    ai->defineConstant("s:>=", 9);
    ai->defineConstant("s:==", 10);
    ai->defineConstant("s:!=", 11);
    ai->defineConstant("any-ally", -101);
    ai->defineConstant("any-computer", -102);
    ai->defineConstant("any-computer-ally", -103);
    ai->defineConstant("any-computer-enemy", -104);
    ai->defineConstant("any-computer-neutral", -105);
    ai->defineConstant("any-enemy", -106);
    ai->defineConstant("any-human", -107);
    ai->defineConstant("any-human-ally", -108);
    ai->defineConstant("any-human-enemy", -109);
    ai->defineConstant("any-human-neutral", -110);
    ai->defineConstant("any-neutral", -111);
    ai->defineConstant("every-ally", -201);
    ai->defineConstant("every-computer", -202);
    ai->defineConstant("every-enemy", -203);
    ai->defineConstant("every-human", -204);
    ai->defineConstant("every-neutral", -205);
    ai->defineConstant("this-any-ally", 101);
    ai->defineConstant("this-any-computer", 102);
    ai->defineConstant("this-any-computer-ally", 103);
    ai->defineConstant("this-any-computer-enemy", 104);
    ai->defineConstant("this-any-computer-neutral", 105);
    ai->defineConstant("this-any-enemy", 106);
    ai->defineConstant("this-any-human", 107);
    ai->defineConstant("this-any-human-ally", 108);
    ai->defineConstant("this-any-human-enemy", 109);
    ai->defineConstant("this-any-human-neutral", 110);
    ai->defineConstant("this-any-neutral", 111);
    ai->defineConstant("trigger", 0);
    ai->defineConstant("king-of-the-hill", 6);
    ai->defineConstant("wonder-race", 7);
    ai->defineConstant("defend-the-wonder", 8);
    ai->defineConstant("dark-age", 104);
    ai->defineConstant("feudal-age", 101);
    ai->defineConstant("castle-age", 102);
    ai->defineConstant("imperial-age", 103);
    ai->defineConstant("post-imperial-age", 105);
    ai->defineConstant("food", 0);
    ai->defineConstant("gold", 3);
    ai->defineConstant("stone", 2);
    ai->defineConstant("wood", 1);
    ai->defineConstant("gaia", 0);
    ai->defineConstant("aztec", 15);
    ai->defineConstant("briton", 1);
    ai->defineConstant("byzantine", 7);
    ai->defineConstant("celtic", 13);
    ai->defineConstant("chinese", 6);
    ai->defineConstant("frankish", 2);
    ai->defineConstant("gothic", 3);
    ai->defineConstant("hun", 17);
    ai->defineConstant("japanese", 5);
    ai->defineConstant("korean", 18);
    ai->defineConstant("mayan", 16);
    ai->defineConstant("mongol", 12);
    ai->defineConstant("persian", 8);
    ai->defineConstant("saracen", 9);
    ai->defineConstant("spanish", 14);
    ai->defineConstant("teutonic", 4);
    ai->defineConstant("turkish", 10);
    ai->defineConstant("viking", 11);
    ai->defineConstant("ally", 0);
    ai->defineConstant("neutral", 1);
    ai->defineConstant("enemy", 3);
    ai->defineConstant("archery-range", 87);
    ai->defineConstant("barracks", 12);
    ai->defineConstant("blacksmith", 103);
    ai->defineConstant("bombard-tower", 236);
    ai->defineConstant("castle", 82);
    ai->defineConstant("monastery", 104);
    ai->defineConstant("dock", 45);
    ai->defineConstant("farm", 50);
    ai->defineConstant("fish-trap", 199);
    ai->defineConstant("fortified-wall", 155);
    ai->defineConstant("gate", 487);
    ai->defineConstant("guard-tower", 234);
    ai->defineConstant("house", 70);
    ai->defineConstant("keep", 235);
    ai->defineConstant("lumber-camp", 562);
    ai->defineConstant("market", 84);
    ai->defineConstant("mill", 68);
    ai->defineConstant("mining-camp", 584);
    ai->defineConstant("outpost", 598);
    ai->defineConstant("palisade-wall", 72);
    ai->defineConstant("siege-workshop", 49);
    ai->defineConstant("stable", 101);
    ai->defineConstant("stone-wall", 117);
    ai->defineConstant("town-center", 109);
    ai->defineConstant("university", 209);
    ai->defineConstant("watch-tower", 79);
    ai->defineConstant("wonder", 276);
    ai->defineConstant("feitoria", 1021);
    ai->defineConstant("arbalest", 492);
    ai->defineConstant("archer", 4);
    ai->defineConstant("cavalry-archer", 39);
    ai->defineConstant("crossbowman", 24);
    ai->defineConstant("elite-skirmisher", 6);
    ai->defineConstant("hand-cannoneer", 5);
    ai->defineConstant("heavy-cavalry-archer", 474);
    ai->defineConstant("skirmisher", 7);
    ai->defineConstant("eagle-warrior", 751);
    ai->defineConstant("elite-eagle-warrior", 752);
    ai->defineConstant("champion", 567);
    ai->defineConstant("halberdier", 359);
    ai->defineConstant("long-swordsman", 77);
    ai->defineConstant("man-at-arms", 75);
    ai->defineConstant("militiaman", 74);
    ai->defineConstant("petard", 440);
    ai->defineConstant("pikeman", 358);
    ai->defineConstant("spearman", 93);
    ai->defineConstant("two-handed-swordsman", 473);
    ai->defineConstant("berserk", 692);
    ai->defineConstant("cataphract", 40);
    ai->defineConstant("chu-ko-nu", 73);
    ai->defineConstant("conquistador", 771);
    ai->defineConstant("elite-berserk", 694);
    ai->defineConstant("elite-cataphract", 553);
    ai->defineConstant("elite-chu-ko-nu", 559);
    ai->defineConstant("elite-conquistador", 773);
    ai->defineConstant("elite-huskarl", 555);
    ai->defineConstant("elite-jaguar-man", 726);
    ai->defineConstant("elite-janissary", 557);
    ai->defineConstant("elite-longbowman", 530);
    ai->defineConstant("elite-mameluke", 556);
    ai->defineConstant("elite-mangudai", 561);
    ai->defineConstant("elite-plumed-archer", 765);
    ai->defineConstant("elite-samurai", 560);
    ai->defineConstant("elite-tarkan", 757);
    ai->defineConstant("elite-teutonic-knight", 554);
    ai->defineConstant("elite-throwing-axeman", 531);
    ai->defineConstant("elite-war-elephant", 558);
    ai->defineConstant("elite-war-wagon", 829);
    ai->defineConstant("elite-woad-raider", 534);
    ai->defineConstant("huskarl", 41);
    ai->defineConstant("jaguar-man", 725);
    ai->defineConstant("janissary", 46);
    ai->defineConstant("longbowman", 8);
    ai->defineConstant("mameluke", 282);
    ai->defineConstant("mangudai", 11);
    ai->defineConstant("missionary", 775);
    ai->defineConstant("plumed-archer", 763);
    ai->defineConstant("samurai", 291);
    ai->defineConstant("tarkan", 755);
    ai->defineConstant("teutonic-knight", 25);
    ai->defineConstant("throwing-axeman", 281);
    ai->defineConstant("trebuchet", 331);
    ai->defineConstant("war-elephant", 239);
    ai->defineConstant("war-wagon", 827);
    ai->defineConstant("woad-raider", 232);
    ai->defineConstant("cannon-galleon", 420);
    ai->defineConstant("demolition-ship", 527);
    ai->defineConstant("elite-cannon-galleon", 691);
    ai->defineConstant("elite-longboat", 533);
    ai->defineConstant("elite-turtle-ship", 832);
    ai->defineConstant("fast-fire-ship", 532);
    ai->defineConstant("fire-ship", 529);
    ai->defineConstant("fishing-ship", 13);
    ai->defineConstant("galleon", 442);
    ai->defineConstant("galley", 539);
    ai->defineConstant("heavy-demolition-ship", 528);
    ai->defineConstant("longboat", 250);
    ai->defineConstant("trade-cog", 17);
    ai->defineConstant("transport-ship", 545);
    ai->defineConstant("turtle-ship", 831);
    ai->defineConstant("war-galley", 21);
    ai->defineConstant("demo-raft", 1104);
    ai->defineConstant("fire-galley", 1103);
    ai->defineConstant("trade-cart", 128);
    ai->defineConstant("monk", 125);
    ai->defineConstant("monk-with-relic", 286);
    ai->defineConstant("missionary", 775);
    ai->defineConstant("battering-ram", 35);
    ai->defineConstant("bombard-cannon", 36);
    ai->defineConstant("capped-ram", 422);
    ai->defineConstant("heavy-scorpion", 542);
    ai->defineConstant("mangonel", 280);
    ai->defineConstant("onager", 550);
    ai->defineConstant("scorpion", 279);
    ai->defineConstant("siege-ram", 548);
    ai->defineConstant("siege-onager", 588);
    ai->defineConstant("camel", 329);
    ai->defineConstant("cavalier", 283);
    ai->defineConstant("heavy-camel", 330);
    ai->defineConstant("hussar", 441);
    ai->defineConstant("knight", 38);
    ai->defineConstant("light-cavalry", 546);
    ai->defineConstant("paladin", 569);
    ai->defineConstant("scout-cavalry", 448);
    ai->defineConstant("villager", 83);
    ai->defineConstant("ballista-elephant", 1120);
    ai->defineConstant("elite-ballista-elephant", 1122);
    ai->defineConstant("rattan-archer", 1129);
    ai->defineConstant("elite-rattan-archer", 1131);
    ai->defineConstant("arambai", 1126);
    ai->defineConstant("elite-arambai", 1128);
    ai->defineConstant("battle-elephant", 1132);
    ai->defineConstant("elite-battle-elephant", 1134);
    ai->defineConstant("karambit-warrior", 1123);
    ai->defineConstant("elite-karambit-warrior", 1125);
    ai->defineConstant("imperial-skirmisher", 1155);
    ai->defineConstant("ri-arbalest", 237);
    ai->defineConstant("ri-crossbow", 100);
    ai->defineConstant("ri-elite-skirmisher", 98);
    ai->defineConstant("ri-hand-cannon", 85);
    ai->defineConstant("ri-heavy-cavalry-archer", 218);
    ai->defineConstant("ri-parthian-tactics", 436);
    ai->defineConstant("ri-thumb-ring", 437);
    ai->defineConstant("ri-champion", 264);
    ai->defineConstant("ri-elite-eagle-warrior", 434);
    ai->defineConstant("ri-halberdier", 429);
    ai->defineConstant("ri-long-swordsman", 207);
    ai->defineConstant("ri-man-at-arms", 222);
    ai->defineConstant("ri-pikeman", 197);
    ai->defineConstant("ri-squires", 215);
    ai->defineConstant("ri-tracking", 90);
    ai->defineConstant("ri-two-handed-swordsman", 217);
    ai->defineConstant("ri-blast-furnace", 75);
    ai->defineConstant("ri-bodkin-arrow", 200);
    ai->defineConstant("ri-bracer", 201);
    ai->defineConstant("ri-chain-barding", 82);
    ai->defineConstant("ri-chain-mail", 76);
    ai->defineConstant("ri-fletching", 199);
    ai->defineConstant("ri-forging", 67);
    ai->defineConstant("ri-iron-casting", 68);
    ai->defineConstant("ri-leather-archer-armor", 212);
    ai->defineConstant("ri-padded-archer-armor", 211);
    ai->defineConstant("ri-plate-barding", 80);
    ai->defineConstant("ri-plate-mail", 77);
    ai->defineConstant("ri-ring-archer-armor", 219);
    ai->defineConstant("ri-scale-barding", 81);
    ai->defineConstant("ri-scale-mail", 74);
    ai->defineConstant("ri-conscription", 315);
    ai->defineConstant("ri-hoardings", 379);
    ai->defineConstant("ri-sappers", 321);
    ai->defineConstant("ri-elite-berserk", 398);
    ai->defineConstant("ri-elite-cataphract", 361);
    ai->defineConstant("ri-elite-chu-ko-nu", 362);
    ai->defineConstant("ri-elite-conquistador", 60);
    ai->defineConstant("ri-elite-huskarl", 365);
    ai->defineConstant("ri-elite-jaguar-man", 432);
    ai->defineConstant("ri-elite-janissary", 369);
    ai->defineConstant("ri-elite-longbowman", 360);
    ai->defineConstant("ri-elite-mameluke", 368);
    ai->defineConstant("ri-elite-mangudai", 371);
    ai->defineConstant("ri-elite-plumed-archer", 27);
    ai->defineConstant("ri-elite-samurai", 366);
    ai->defineConstant("ri-elite-tarkan", 2);
    ai->defineConstant("ri-elite-teutonic-knight", 364);
    ai->defineConstant("ri-elite-throwing-axeman", 363);
    ai->defineConstant("ri-elite-turtle-ship", 448);
    ai->defineConstant("ri-elite-war-elephant", 367);
    ai->defineConstant("ri-elite-war-wagon", 450);
    ai->defineConstant("ri-elite-woad-raider", 370);
    ai->defineConstant("ri-cannon-galleon", 37);
    ai->defineConstant("ri-careening", 374);
    ai->defineConstant("ri-deck-guns", 376);
    ai->defineConstant("ri-dry-dock", 375);
    ai->defineConstant("ri-fast-fire-ship", 246);
    ai->defineConstant("ri-galleon", 35);
    ai->defineConstant("ri-heavy-demolition-ship", 244);
    ai->defineConstant("ri-shipwright", 373);
    ai->defineConstant("ri-war-galley", 34);
    ai->defineConstant("ri-elite-longboat", 372);
    ai->defineConstant("ri-bow-saw", 203);
    ai->defineConstant("ri-double-bit-axe", 202);
    ai->defineConstant("ri-two-man-saw", 221);
    ai->defineConstant("ri-banking", 17);
    ai->defineConstant("ri-caravan", 48);
    ai->defineConstant("ri-cartography", 19);
    ai->defineConstant("ri-coinage", 23);
    ai->defineConstant("ri-guilds", 15);
    ai->defineConstant("ri-crop-rotation", 12);
    ai->defineConstant("ri-heavy-plow", 13);
    ai->defineConstant("ri-horse-collar", 14);
    ai->defineConstant("ri-gold-mining", 55);
    ai->defineConstant("ri-gold-shaft-mining", 182);
    ai->defineConstant("ri-stone-mining", 278);
    ai->defineConstant("ri-stone-shaft-mining", 279);
    ai->defineConstant("ri-atonement", 319);
    ai->defineConstant("ri-block-printing", 230);
    ai->defineConstant("ri-faith", 45);
    ai->defineConstant("ri-fervor", 252);
    ai->defineConstant("ri-heresy", 439);
    ai->defineConstant("ri-illumination", 233);
    ai->defineConstant("ri-redemption", 316);
    ai->defineConstant("ri-sanctity", 231);
    ai->defineConstant("ri-theocracy", 438);
    ai->defineConstant("ri-bombard-cannon", 188);
    ai->defineConstant("ri-heavy-scorpion", 239);
    ai->defineConstant("ri-capped-ram", 96);
    ai->defineConstant("ri-onager", 257);
    ai->defineConstant("ri-scorpion", 94);
    ai->defineConstant("ri-siege-onager", 320);
    ai->defineConstant("ri-siege-ram", 255);
    ai->defineConstant("ri-bloodlines", 435);
    ai->defineConstant("ri-cavalier", 209);
    ai->defineConstant("ri-heavy-camel", 236);
    ai->defineConstant("ri-husbandry", 39);
    ai->defineConstant("ri-hussar", 428);
    ai->defineConstant("ri-light-cavalry", 254);
    ai->defineConstant("ri-paladin", 265);
    ai->defineConstant("ri-hand-cart", 249);
    ai->defineConstant("ri-loom", 22);
    ai->defineConstant("ri-town-patrol", 280);
    ai->defineConstant("ri-town-watch", 8);
    ai->defineConstant("ri-wheel-barrow", 213);
    ai->defineConstant("ri-architecture", 51);
    ai->defineConstant("ri-ballistics", 93);
    ai->defineConstant("ri-bombard-tower", 64);
    ai->defineConstant("ri-chemistry", 47);
    ai->defineConstant("ri-fortified-wall", 194);
    ai->defineConstant("ri-guard-tower", 140);
    ai->defineConstant("ri-heated-shot", 380);
    ai->defineConstant("ri-keep", 63);
    ai->defineConstant("ri-masonry", 50);
    ai->defineConstant("ri-murder-holes", 322);
    ai->defineConstant("ri-siege-engineers", 377);
    ai->defineConstant("ri-stonecutting", 54);
    ai->defineConstant("ri-arson", 602);
    ai->defineConstant("ri-arrowslits", 608);
    ai->defineConstant("ri-elite-ballista-elephant", 615);
    ai->defineConstant("ri-elite-rattan-archer", 621);
    ai->defineConstant("ri-elite-arambai", 619);
    ai->defineConstant("ri-elite-battle-elephant", 631);
    ai->defineConstant("ri-elite-karambit-warrior", 617);
    ai->defineConstant("ri-imperial-skirmisher", 655);
    ai->defineConstant("ri-tusk-swords", 622);
    ai->defineConstant("ri-double-crossbow", 623);
    ai->defineConstant("ri-howdah", 626);
    ai->defineConstant("ri-manipur-cavalry", 627);
    ai->defineConstant("ri-thalassocracy", 624);
    ai->defineConstant("ri-forced-levy", 625);
    ai->defineConstant("ri-chatras", 628);
    ai->defineConstant("ri-paper-money", 629);
    ai->defineConstant("stone-wall-line", -399);
    ai->defineConstant("watch-tower-line", -398);
    ai->defineConstant("archer-line", -299);
    ai->defineConstant("cavalry-archer-line", -298);
    ai->defineConstant("skirmisher-line", -297);
    ai->defineConstant("eagle-warrior-line", -266);
    ai->defineConstant("militiaman-line", -296);
    ai->defineConstant("spearman-line", -295);
    ai->defineConstant("demolition-ship-line", -294);
    ai->defineConstant("fire-ship-line", -293);
    ai->defineConstant("galley-line", -292);
    ai->defineConstant("battering-ram-line", -291);
    ai->defineConstant("mangonel-line", -290);
    ai->defineConstant("scorpion-line", -289);
    ai->defineConstant("camel-line", -288);
    ai->defineConstant("knight-line", -287);
    ai->defineConstant("scout-cavalry-line", -286);
    ai->defineConstant("camel-archer-line", -285);
    ai->defineConstant("cannon-galleon-line", -284);
    ai->defineConstant("longboat-line", -283);
    ai->defineConstant("turtle-ship-line", -282);
    ai->defineConstant("berserk-line", -281);
    ai->defineConstant("cataphract-line", -280);
    ai->defineConstant("chu-ko-nu-line", -279);
    ai->defineConstant("conquistador-line", -263);
    ai->defineConstant("huskarl-line", -278);
    ai->defineConstant("jaguar-man-line", -267);
    ai->defineConstant("janissary-line", -277);
    ai->defineConstant("longbowman-line", -276);
    ai->defineConstant("mameluke-line", -275);
    ai->defineConstant("mangudai-line", -274);
    ai->defineConstant("plumed-archer-line", -265);
    ai->defineConstant("samurai-line", -273);
    ai->defineConstant("tarkan-line", -264);
    ai->defineConstant("teutonic-knight-line", -272);
    ai->defineConstant("throwing-axeman-line", -271);
    ai->defineConstant("war-elephant-line", -270);
    ai->defineConstant("war-wagon-line", -269);
    ai->defineConstant("woad-raider-line", -268);
    ai->defineConstant("ballista-elephant-line", -249);
    ai->defineConstant("karambit-warrior-line", -245);
    ai->defineConstant("rattan-archer-line", -248);
    ai->defineConstant("arambai-line", -247);
    ai->defineConstant("battle-elephant-line", -246);
    ai->defineConstant("easiest", 4);
    ai->defineConstant("easy", 3);
    ai->defineConstant("moderate", 2);
    ai->defineConstant("hard", 1);
    ai->defineConstant("hardest", 0);
    ai->defineConstant("tiny", 0);
    ai->defineConstant("small", 1);
    ai->defineConstant("medium", 2);
    ai->defineConstant("normal", 3);
    ai->defineConstant("large", 4);
    ai->defineConstant("giant", 5);
    ai->defineConstant("ludikris", 6);
    ai->defineConstant("arabia", 9);
    ai->defineConstant("archipelago", 10);
    ai->defineConstant("baltic", 11);
    ai->defineConstant("black-forest", 12);
    ai->defineConstant("coastal", 13);
    ai->defineConstant("continental", 14);
    ai->defineConstant("crater-lake", 15);
    ai->defineConstant("fortress", 16);
    ai->defineConstant("gold-rush", 17);
    ai->defineConstant("highland", 18);
    ai->defineConstant("islands", 19);
    ai->defineConstant("mediterranean", 20);
    ai->defineConstant("migration", 21);
    ai->defineConstant("rivers", 22);
    ai->defineConstant("team-islands", 23);
    ai->defineConstant("scandanavia", 25);
    ai->defineConstant("mongolia", 26);
    ai->defineConstant("salt-marsh", 28);
    ai->defineConstant("yucatan", 27);
    ai->defineConstant("arena", 29);
    ai->FUN_004773c0("king-of-the-hill", 30);
    ai->defineConstant("oasis", 31);
    ai->defineConstant("ghost-lake", 32);
    ai->defineConstant("nomad", 33);
    ai->defineConstant("real-world-spain", 49);
    ai->defineConstant("real-world-england", 50);
    ai->defineConstant("real-world-midEast", 51);
    ai->defineConstant("real-world-texas", 52);
    ai->defineConstant("real-world-italy", 53);
    ai->defineConstant("real-world-caribbean", 54);
    ai->defineConstant("real-world-france", 55);
    ai->defineConstant("real-world-jutland", 56);
    ai->defineConstant("real-world-nippon", 57);
    ai->defineConstant("real-world-byzantium", 58);
    ai->defineConstant("custom_map", 59);
    ai->defineConstant("scenario-map", -1);
    ai->defineConstant("low-resources", 1);
    ai->defineConstant("medium-resources", 2);
    ai->defineConstant("high-resources", 3);
    ai->defineConstant("standard", 0);
    ai->defineConstant("conquest", 1);
    ai->defineConstant("time-limit", 2);
    ai->defineConstant("score", 3);
    ai->defineConstant("custom", 4);
    ai->defineConstant("ability-to-dodge-missiles", 0);
    ai->defineConstant("ability-to-maintain-distance", 1);
    ai->defineConstant("sn-percent-civilian-explorers", 0);
    ai->defineConstant("sn-percent-civilian-builders", 1);
    ai->defineConstant("sn-percent-civilian-gatherers", 2);
    ai->defineConstant("sn-cap-civilian-explorers", 3);
    ai->defineConstant("sn-cap-civilian-builders", 4);
    ai->defineConstant("sn-cap-civilian-gatherers", 5);
    ai->defineConstant("sn-minimum-attack-group-size", 16);
    ai->defineConstant("sn-total-number-explorers", 18);
    ai->defineConstant("sn-percent-enemy-sighted-response", 19);
    ai->defineConstant("sn-enemy-sighted-response-distance", 20);
    ai->defineConstant("sn-sentry-distance", 22);
    ai->defineConstant("sn-relic-return-distance", 23);
    ai->defineConstant("sn-minimum-defend-group-size", 25);
    ai->defineConstant("sn-maximum-attack-group-size", 26);
    ai->defineConstant("sn-maximum-defend-group-size", 28);
    ai->defineConstant("sn-minimum-peace-like-level", 29);
    ai->defineConstant("sn-percent-exploration-required", 32);
    ai->defineConstant("sn-zero-priority-distance", 34);
    ai->defineConstant("sn-minimum-civilian-explorers", 35);
    ai->defineConstant("sn-number-attack-groups", 36);
    ai->defineConstant("sn-number-defend-groups", 38);
    ai->defineConstant("sn-attack-group-gather-spacing", 41);
    ai->defineConstant("sn-number-explore-groups", 42);
    ai->defineConstant("sn-minimum-explore-group-size", 43);
    ai->defineConstant("sn-maximum-explore-group-size", 44);
    ai->defineConstant("sn-gold-defend-priority", 50);
    ai->defineConstant("sn-stone-defend-priority", 51);
    ai->defineConstant("sn-forage-defend-priority", 52);
    ai->defineConstant("sn-relic-defend-priority", 55);
    ai->defineConstant("sn-town-defend-priority", 56);
    ai->defineConstant("sn-defense-distance", 57);
    ai->defineConstant("sn-number-boat-attack-groups", 58);
    ai->defineConstant("sn-minimum-boat-attack-group-size", 59);
    ai->defineConstant("sn-maximum-boat-attack-group-size", 60);
    ai->defineConstant("sn-number-boat-explore-groups", 61);
    ai->defineConstant("sn-minimum-boat-explore-group-size", 62);
    ai->defineConstant("sn-maximum-boat-explore-group-size", 63);
    ai->defineConstant("sn-number-boat-defend-groups", 67);
    ai->defineConstant("sn-minimum-boat-defend-group-size", 68);
    ai->defineConstant("sn-maximum-boat-defend-group-size", 69);
    ai->defineConstant("sn-dock-defend-priority", 70);
    ai->defineConstant("sn-sentry-distance-variation", 72);
    ai->defineConstant("sn-minimum-town-size", 73);
    ai->defineConstant("sn-maximum-town-size", 74);
    ai->defineConstant("sn-group-commander-selection-method", 75);
    ai->defineConstant("sn-consecutive-idle-unit-limit", 76);
    ai->defineConstant("sn-target-evaluation-distance", 77);
    ai->defineConstant("sn-target-evaluation-hitpoints", 78);
    ai->defineConstant("sn-target-evaluation-damage-capability", 79);
    ai->defineConstant("sn-target-evaluation-kills", 80);
    ai->defineConstant("sn-target-evaluation-ally-proximity", 81);
    ai->defineConstant("sn-target-evaluation-rof", 82);
    ai->defineConstant("sn-target-evaluation-randomness", 83);
    ai->defineConstant("sn-camp-max-distance", 86);
    ai->defineConstant("sn-mill-max-distance", 87);
    ai->defineConstant("sn-target-evaluation-attack-attempts", 89);
    ai->defineConstant("sn-target-evaluation-range", 90);
    ai->defineConstant("sn-defend-overlap-distance", 92);
    ai->defineConstant("sn-scale-minimum-attack-group-size", 93);
    ai->defineConstant("sn-scale-maximum-attack-group-size", 94);
    ai->defineConstant("sn-attack-group-size-randomness", 98);
    ai->defineConstant("sn-scaling-frequency", 99);
    ai->defineConstant("sn-maximum-gaia-attack-response", 100);
    ai->defineConstant("sn-build-frequency", 101);
    ai->defineConstant("sn-attack-separation-time-randomness", 102);
    ai->defineConstant("sn-attack-intelligence", 103);
    ai->defineConstant("sn-initial-attack-delay", 104);
    ai->defineConstant("sn-save-scenario-information", 105);
    ai->defineConstant("sn-special-attack-type1", 106);
    ai->defineConstant("sn-special-attack-influence1", 109);
    ai->defineConstant("sn-minimum-water-body-size-for-dock", 112);
    ai->defineConstant("sn-number-build-attempts-before-skip", 114);
    ai->defineConstant("sn-max-skips-per-attempt", 115);
    ai->defineConstant("sn-food-gatherer-percentage", 117);
    ai->defineConstant("sn-gold-gatherer-percentage", 118);
    ai->defineConstant("sn-stone-gatherer-percentage", 119);
    ai->defineConstant("sn-wood-gatherer-percentage", 120);
    ai->defineConstant("sn-target-evaluation-continent", 122);
    ai->defineConstant("sn-target-evaluation-siege-weapon", 123);
    ai->defineConstant("sn-group-leader-defense-distance", 131);
    ai->defineConstant("sn-initial-attack-delay-type", 134);
    ai->defineConstant("sn-blot-exploration-map", 135);
    ai->defineConstant("sn-blot-size", 136);
    ai->defineConstant("sn-intelligent-gathering", 142);
    ai->defineConstant("sn-task-ungrouped-soldiers", 143);
    ai->defineConstant("sn-target-evaluation-boat", 144);
    ai->defineConstant("sn-number-enemy-objects-required", 145);
    ai->defineConstant("sn-number-max-skip-cycles", 146);
    ai->defineConstant("sn-retask-gather-amount", 148);
    ai->defineConstant("sn-max-retask-gather-amount", 149);
    ai->defineConstant("sn-max-build-plan-gatherer-percentage", 160);
    ai->defineConstant("sn-food-dropsite-distance", 163);
    ai->defineConstant("sn-wood-dropsite-distance", 164);
    ai->defineConstant("sn-stone-dropsite-distance", 165);
    ai->defineConstant("sn-gold-dropsite-distance", 166);
    ai->defineConstant("sn-initial-exploration-required", 167);
    ai->defineConstant("sn-random-placement-factor", 168);
    ai->defineConstant("sn-required-forest-tiles", 169);
    ai->defineConstant("sn-attack-diplomacy-impact", 178);
    ai->defineConstant("sn-percent-half-exploration", 179);
    ai->defineConstant("sn-target-evaluation-time-kill-ratio", 184);
    ai->defineConstant("sn-target-evaluation-in-progress", 185);
    ai->defineConstant("sn-attack-winning-player", 188);
    ai->defineConstant("sn-coop-share-information", 194);
    ai->defineConstant("sn-attack-winning-player-factor", 195);
    ai->defineConstant("sn-coop-share-attacking", 196);
    ai->defineConstant("sn-coop-share-attacking-interval", 197);
    ai->defineConstant("sn-percentage-explore-exterminators", 200);
    ai->defineConstant("sn-track-player-history", 201);
    ai->defineConstant("sn-minimum-dropsite-buffer", 202);
    ai->defineConstant("sn-use-by-type-max-gathering", 203);
    ai->defineConstant("sn-minimum-boar-hunt-group-size", 204);
    ai->defineConstant("sn-minimum-amount-for-trading", 216);
    ai->defineConstant("sn-easiest-reaction-percentage", 218);
    ai->defineConstant("sn-easier-reaction-percentage", 219);
    ai->defineConstant("sn-hits-before-alliance-change", 221);
    ai->defineConstant("sn-allow-civilian-defense", 225);
    ai->defineConstant("sn-number-forward-builders", 226);
    ai->defineConstant("sn-percent-attack-soldiers", 227);
    ai->defineConstant("sn-percent-attack-boats", 228);
    ai->defineConstant("sn-do-not-scale-for-difficulty-level", 229);
    ai->defineConstant("sn-group-form-distance", 230);
    ai->defineConstant("sn-ignore-attack-group-under-attack", 231);
    ai->defineConstant("sn-gather-defense-units", 232);
    ai->defineConstant("sn-maximum-wood-drop-distance", 233);
    ai->defineConstant("sn-maximum-food-drop-distance", 234);
    ai->defineConstant("sn-maximum-hunt-drop-distance", 235);
    ai->defineConstant("sn-maximum-fish-boat-drop-distance", 236);
    ai->defineConstant("sn-maximum-gold-drop-distance", 237);
    ai->defineConstant("sn-maximum-stone-drop-distance", 238);
    ai->defineConstant("sn-garrison-rams", 240);
    ai->defineConstant("sn-do-not-transport-from-same-zone", 241);
    ai->defineConstant("sn-gather-idle-soldiers-at-center", 239);
    ai->defineConstant("sn-special-attack-type2", 107);
    ai->defineConstant("sn-special-attack-type3", 108);
    ai->defineFact("true", 3, 0, FUN_0043eb40);
    ai->defineFact("false", 3, 0, FUN_00439d50);
    if (g_aiScriptVersion >= 0.21f)
        ai->defineFact("trace-fact", 1, 1, (AIFactFunction) static_cast<int (*)(int)>(FUN_0043eb40));
    if (g_aiScriptVersion >= 0.06f)
        ai->defineFact("attack-soldier-count", 1, 2, (AIFactFunction)factAttackSoldierCount);
    if (g_aiScriptVersion >= 0.06f)
        ai->defineFact("attack-warboat-count", 1, 2, (AIFactFunction)factAttackWarboatCount);
    ai->defineFact("building-available", 1, 1, (AIFactFunction)factBuildingAvailable);
    ai->defineFact("building-count", 1, 2, (AIFactFunction)factBuildingCount);
    ai->defineFact("building-count-total", 1, 2, (AIFactFunction)factBuildingCountTotal);
    ai->defineFact("building-type-count", 1, 3, (AIFactFunction)factBuildingTypeCount);
    ai->defineFact("building-type-count-total", 1, 3, (AIFactFunction)factBuildingTypeCountTotal);
    ai->defineFact("can-afford-building", 1, 1, (AIFactFunction)factCanAffordBuilding);
    if (g_aiScriptVersion >= 0.24f)
        ai->defineFact("can-afford-complete-wall", 1, 2, (AIFactFunction)factCanAffordCompleteWall);
    ai->defineFact("can-afford-research", 1, 1, (AIFactFunction)factCanAffordResearch);
    ai->defineFact("can-afford-unit", 1, 1, (AIFactFunction)factCanAffordUnit);
    ai->defineFact("can-build", 1, 1, (AIFactFunction)factCanBuild);
    if (g_aiScriptVersion >= 0.1f)
        ai->defineFact("can-build-gate", 1, 1, (AIFactFunction)factCanBuildGate);
    if (g_aiScriptVersion >= 0.1f)
        ai->defineFact("can-build-gate-with-escrow", 1, 1, (AIFactFunction)factCanBuildGateWithEscrow);
    if (g_aiScriptVersion >= 0.11f)
        ai->defineFact("can-build-wall", 1, 2, (AIFactFunction)factCanBuildWall);
    if (g_aiScriptVersion >= 0.11f)
        ai->defineFact("can-build-wall-with-escrow", 1, 2, (AIFactFunction)factCanBuildWallWithEscrow);
    ai->defineFact("can-build-with-escrow", 1, 1, (AIFactFunction)factCanBuildWithEscrow);
    ai->defineFact("can-buy-commodity", 1, 1, (AIFactFunction)factCanBuyCommodity);
    ai->defineFact("can-research", 1, 1, (AIFactFunction)factCanResearch);
    ai->defineFact("can-research-with-escrow", 1, 1, (AIFactFunction)factCanResearchWithEscrow);
    ai->defineFact("can-sell-commodity", 1, 1, (AIFactFunction)factCanSellCommodity);
    if (g_aiScriptVersion >= 0.04f)
        ai->defineFact("can-spy", 1, 0, factCanSpy);
    if (g_aiScriptVersion >= 0.04f)
        ai->defineFact("can-spy-with-escrow", 1, 0, factCanSpyWithEscrow);
    ai->defineFact("can-train", 1, 1, (AIFactFunction)factCanTrain);
    ai->defineFact("can-train-with-escrow", 1, 1, (AIFactFunction)factCanTrainWithEscrow);
    if (g_aiScriptVersion >= 0.17f)
        ai->defineFact("cc-players-building-count", 1, 3, (AIFactFunction)factCcPlayersBuildingCount);
    if (g_aiScriptVersion >= 0.17f)
        ai->defineFact("cc-players-building-type-count", 1, 4, (AIFactFunction)factCcPlayersBuildingTypeCount);
    if (g_aiScriptVersion >= 0.17f)
        ai->defineFact("cc-players-unit-count", 1, 3, (AIFactFunction)factCcPlayersUnitCount);
    if (g_aiScriptVersion >= 0.17f)
        ai->defineFact("cc-players-unit-type-count", 1, 4, (AIFactFunction)factCcPlayersUnitTypeCount);
    ai->defineFact("cheats-enabled", 3, 0, factCheatsEnabled);
    ai->defineFact("civ-selected", 1, 1, (AIFactFunction)factCivSelected);
    ai->defineFact("civilian-population", 1, 2, (AIFactFunction)factCivilianPopulation);
    ai->defineFact("commodity-buying-price", 1, 3, (AIFactFunction)factCommodityBuyingPrice);
    ai->defineFact("commodity-selling-price", 1, 3, (AIFactFunction)factCommoditySellingPrice);
    ai->defineFact("current-age", 1, 2, (AIFactFunction)factCurrentAge);
    ai->defineFact("current-age-time", 1, 2, (AIFactFunction)factCurrentAgeTime);
    ai->defineFact("current-score", 1, 2, (AIFactFunction)factCurrentScore);
    if (g_aiScriptVersion >= 0.13f)
        ai->defineFact("death-match-game", 1, 0, factDeathMatchGame);
    if (g_aiScriptVersion >= 0.09f)
        ai->defineFact("defend-soldier-count", 1, 2, (AIFactFunction)factDefendSoldierCount);
    if (g_aiScriptVersion >= 0.09f)
        ai->defineFact("defend-warboat-count", 1, 2, (AIFactFunction)factDefendWarboatCount);
    ai->defineFact("difficulty", 1, 2, (AIFactFunction)factDifficulty);
    ai->defineFact("doctrine", 1, 1, (AIFactFunction)factDoctrine);
    ai->defineFact("dropsite-min-distance", 1, 3, (AIFactFunction)factDropsiteMinDistance);
    if (g_aiScriptVersion >= 0.19f)
        ai->defineFact("enemy-buildings-in-town", 1, 0, factEnemyBuildingsInTown);
    if (g_aiScriptVersion >= 0.25f)
        ai->defineFact("enemy-captured-relics", 1, 0, factEnemyCapturedRelics);
    ai->defineFact("escrow-amount", 1, 3, (AIFactFunction)factEscrowAmount);
    ai->defineFact("event-detected", 1, 2, (AIFactFunction)factEventDetected);
    ai->defineFact("food-amount", 1, 2, (AIFactFunction)factFoodAmount);
    ai->defineFact("game-time", 1, 2, (AIFactFunction)factGameTime);
    if (g_aiScriptVersion >= 0.26f)
        ai->defineFact("gate-count", 1, 3, (AIFactFunction)factGateCount);
    ai->defineFact("goal", 1, 2, (AIFactFunction)factGoal);
    ai->defineFact("gold-amount", 1, 2, (AIFactFunction)factGoldAmount);
    ai->defineFact("housing-headroom", 1, 2, (AIFactFunction)factHousingHeadroom);
    ai->defineFact("idle-farm-count", 1, 2, (AIFactFunction)factIdleFarmCount);
    ai->defineFact("map-size", 1, 1, (AIFactFunction)factMapSize);
    ai->defineFact("map-type", 1, 1, (AIFactFunction)factMapType);
    ai->defineFact("military-population", 1, 2, (AIFactFunction)factMilitaryPopulation);
    ai->defineFact("player-computer", 1, 1, (AIFactFunction)factPlayerComputer);
    ai->defineFact("player-human", 1, 1, (AIFactFunction)factPlayerHuman);
    ai->defineFact("player-in-game", 1, 1, (AIFactFunction)factPlayerInGame);
    ai->defineFact("player-number", 1, 1, (AIFactFunction)factPlayerNumber);
    ai->defineFact("player-resigned", 1, 1, (AIFactFunction)factPlayerResigned);
    ai->defineFact("player-valid", 1, 1, (AIFactFunction)factPlayerValid);
    ai->defineFact("players-achievements", 1, 4, (AIFactFunction) static_cast<int (*)(int, int, int, int)>(FUN_00439d50));
    ai->defineFact("players-building-count", 1, 3, (AIFactFunction)factPlayersBuildingCount);
    ai->defineFact("players-building-type-count", 1, 4, (AIFactFunction)factPlayersBuildingTypeCount);
    ai->defineFact("players-civ", 1, 2, (AIFactFunction)factPlayersCiv);
    if (g_aiScriptVersion >= 0.04f)
        ai->defineFact("players-civilian-population", 1, 3, (AIFactFunction)factPlayersCivilianPopulation);
    ai->defineFact("players-current-age", 1, 3, (AIFactFunction)factPlayersCurrentAge);
    ai->defineFact("players-current-age-time", 1, 3, (AIFactFunction)factPlayersCurrentAgeTime);
    if (g_aiScriptVersion >= 0.04f)
        ai->defineFact("players-military-population", 1, 3, (AIFactFunction)factPlayersMilitaryPopulation);
    ai->defineFact("players-population", 1, 3, (AIFactFunction)factPlayersPopulation);
    ai->defineFact("players-score", 1, 3, (AIFactFunction)factPlayersScore);
    ai->defineFact("players-stance", 1, 2, (AIFactFunction)factPlayersStance);
    ai->defineFact("players-tribute", 1, 4, (AIFactFunction)factPlayersTribute);
    ai->defineFact("players-tribute-memory", 1, 4, (AIFactFunction)factPlayersTributeMemory);
    ai->defineFact("players-unit-count", 1, 3, (AIFactFunction)factPlayersUnitCount);
    ai->defineFact("players-unit-type-count", 1, 4, (AIFactFunction)factPlayersUnitTypeCount);
    ai->defineFact("population", 1, 2, (AIFactFunction)factPopulation);
    ai->defineFact("population-cap", 1, 2, (AIFactFunction)factPopulationCap);
    ai->defineFact("population-headroom", 1, 2, (AIFactFunction)factPopulationHeadroom);
    ai->defineFact("random-number", 1, 2, (AIFactFunction)factRandomNumber);
    if (g_aiScriptVersion >= 0.13f)
        ai->defineFact("regicide-game", 1, 0, factRegicideGame);
    ai->defineFact("research-available", 1, 1, (AIFactFunction)factResearchAvailable);
    if (g_aiScriptVersion >= 0.05f)
        ai->defineFact("research-completed", 1, 1, (AIFactFunction)factResearchCompleted);
    if (g_aiScriptVersion >= 0.14f)
        ai->defineFact("resource-found", 1, 1, (AIFactFunction)factResourceFound);
    if (g_aiScriptVersion >= 0.09f)
        ai->defineFact("shared-goal", 1, 2, (AIFactFunction)factSharedGoal);
    if (g_aiScriptVersion >= 0.15f)
        ai->defineFact("sheep-and-forage-too-far", 1, 0, factSheepAndForageTooFar);
    if (g_aiScriptVersion >= 0.06f)
        ai->defineFact("soldier-count", 1, 2, (AIFactFunction)factSoldierCount);
    ai->defineFact("stance-toward", 1, 2, (AIFactFunction)factStanceToward);
    ai->defineFact("starting-age", 1, 2, (AIFactFunction)factStartingAge);
    ai->defineFact("ending-age", 1, 2, (AIFactFunction)factEndingAge);
    ai->defineFact("starting-resources", 1, 2, (AIFactFunction)factStartingResources);
    ai->defineFact("stone-amount", 1, 2, (AIFactFunction)factStoneAmount);
    ai->defineFact("strategic-number", 1, 3, (AIFactFunction)factStrategicNumber);
    if (g_aiScriptVersion >= 0.08f)
        ai->defineFact("taunt-detected", 1, 2, (AIFactFunction)factTauntDetected);
    ai->defineFact("timer-triggered", 1, 1, (AIFactFunction)factTimerTriggered);
    if (g_aiScriptVersion >= 0.16f)
        ai->defineFact("town-under-attack", 1, 0, factTownUnderAttack);
    ai->defineFact("unit-available", 1, 1, (AIFactFunction)factUnitAvailable);
    ai->defineFact("unit-count", 1, 2, (AIFactFunction)factUnitCount);
    ai->defineFact("unit-count-total", 1, 2, (AIFactFunction)factUnitCountTotal);
    ai->defineFact("unit-type-count", 1, 3, (AIFactFunction)factUnitTypeCount);
    ai->defineFact("unit-type-count-total", 1, 3, (AIFactFunction)factUnitTypeCountTotal);
    ai->defineFact("victory-condition", 1, 1, (AIFactFunction)factVictoryCondition);
    if (g_aiScriptVersion >= 0.23f)
        ai->defineFact("wall-completed-percentage", 1, 3, (AIFactFunction)factWallCompletedPercentage);
    if (g_aiScriptVersion >= 0.24f)
        ai->defineFact("wall-invisible-percentage", 1, 3, (AIFactFunction)factWallInvisiblePercentage);
    if (g_aiScriptVersion >= 0.06f)
        ai->defineFact("warboat-count", 1, 2, (AIFactFunction)factWarboatCount);
    ai->defineFact("wood-amount", 1, 2, (AIFactFunction)factWoodAmount);
    if (g_aiScriptVersion >= 0.27f)
        ai->defineFact("game-type", 1, 2, (AIFactFunction)factGameType);
    if (g_aiScriptVersion >= 0.29f)
        ai->defineFact("hold-koh-ruin", 1, 0, factHoldKohRuin);
    if (g_aiScriptVersion >= 0.29f)
        ai->defineFact("hold-relics", 1, 0, factHoldRelics);

}

// 0x4f4f90
void defineAIScriptExpansionNames2(World *, AIExpert *ai)
{
    ai->defineConstant("portuguese", 24);
    ai->defineConstant("ethiopian", 25);
    ai->defineConstant("malian", 26);
    ai->defineConstant("berbers", 27);
    ai->defineConstant("khmer", 28);
    ai->defineConstant("malay", 29);
    ai->defineConstant("burmese", 30);
    ai->defineConstant("vietnamese", 31);
    ai->defineConstant("caravel-line", -254);
    ai->defineConstant("organ-gun-line", -253);
    ai->defineConstant("gbeto-line", -252);
    ai->defineConstant("shotel-line", -251);
    ai->defineConstant("genitour-line", -250);
    ai->defineConstant("caravel", 1004);
    ai->defineConstant("elite-caravel", 1006);
    ai->defineConstant("organ-gun", 1001);
    ai->defineConstant("elite-organ-gun", 1003);
    ai->defineConstant("gbeto", 1013);
    ai->defineConstant("elite-gbeto", 1015);
    ai->defineConstant("shotel", 1016);
    ai->defineConstant("elite-shotel", 1018);
    ai->defineConstant("genitour", 1010);
    ai->defineConstant("elite-genitour", 1012);
    ai->defineConstant("camel-archer", 1007);
    ai->defineConstant("elite-camel-archer", 1009);
    ai->defineConstant("ri-elite-camel-archer", 565);
    ai->defineConstant("ri-elite-organ-gun", 563);
    ai->defineConstant("ri-elite-gbeto", 567);
    ai->defineConstant("ri-elite-shotel", 569);
    ai->defineConstant("ri-carrack", 572);
    ai->defineConstant("ri-arquebus", 573);
    ai->defineConstant("ri-royal-heirs", 574);
    ai->defineConstant("ri-torsion", 575);
    ai->defineConstant("ri-tigui", 576);
    ai->defineConstant("ri-mandekalu", 577);
    ai->defineConstant("ri-expeditions", 578);
    ai->defineConstant("ri-camel-corps", 579);
    ai->defineConstant("ri-elite-caravel", 597);
    ai->defineConstant("ri-elite-genitour", 599);
    ai->defineConstant("kilimanjaro", 83);
    ai->defineConstant("mountain-pass", 84);
    ai->defineConstant("nile-delta", 85);
    ai->defineConstant("serengeti", 86);
    ai->defineConstant("socotra", 87);
    ai->defineConstant("real-world-amazon", 88);
    ai->defineConstant("real-world-china", 89);
    ai->defineConstant("real-world-horn-of-africa", 90);
    ai->defineConstant("real-world-india", 91);
    ai->defineConstant("real-world-madagascar", 92);
    ai->defineConstant("real-world-west-africa", 93);
    ai->defineConstant("real-world-bohemia", 94);
    ai->defineConstant("real-world-earth", 95);
    ai->defineConstant("special-map-canyons", 96);
    ai->defineConstant("special-map-archipelago", 97);
    ai->defineConstant("special-map-enemy-islands", 98);
    ai->defineConstant("special-map-far-out", 99);
    ai->defineConstant("special-map-front-line", 100);
    ai->defineConstant("special-map-inner-circle", 101);
    ai->defineConstant("special-map-motherland", 102);
    ai->defineConstant("special-map-open-plains", 103);
    ai->defineConstant("special-map-ring-of-water", 104);
    ai->defineConstant("special-map-snake-pit", 105);
    ai->defineConstant("special-map-the-eye", 106);
    ai->defineConstant("special-map-jungle-islands", 117);
    ai->defineConstant("special-map-holy-line", 118);
    ai->defineConstant("special-map-border-stones", 119);
    ai->defineConstant("special-map-yin-yang", 120);
    ai->defineConstant("special-map-jungle-lanes", 121);

}

// 0x4f53b0
void defineAIScriptExpansionNames1(World *, AIExpert *ai)
{
    ai->defineConstant("italian", 19);
    ai->defineConstant("indian", 20);
    ai->defineConstant("incan", 21);
    ai->defineConstant("magyar", 22);
    ai->defineConstant("slavic", 23);
    ai->defineConstant("capture-the-relic", 10);
    ai->defineConstant("sudden-death", 11);
    ai->defineConstant("ri-chivalry", 493);
    ai->defineConstant("ri-inquisition", 492);
    ai->defineConstant("ri-sipahi", 491);
    ai->defineConstant("ri-madrasah", 490);
    ai->defineConstant("ri-ironclad", 489);
    ai->defineConstant("ri-boiling-oil", 488);
    ai->defineConstant("ri-nomads", 487);
    ai->defineConstant("ri-panokseon", 486);
    ai->defineConstant("ri-yasama", 485);
    ai->defineConstant("ri-renegades", 483);
    ai->defineConstant("ri-atlatl", 460);
    ai->defineConstant("ri-war-wolf", 461);
    ai->defineConstant("ri-greek-fire", 464);
    ai->defineConstant("ri-chieftains", 463);
    ai->defineConstant("ri-great-wall", 462);
    ai->defineConstant("ri-stronghold", 482);
    ai->defineConstant("ri-orthodoxy", 512);
    ai->defineConstant("ri-druzhina", 513);
    ai->defineConstant("ri-elite-boyar", 504);
    ai->defineConstant("ri-andean-sling", 516);
    ai->defineConstant("ri-couriers", 517);
    ai->defineConstant("ri-elite-kamayuk", 509);
    ai->defineConstant("ri-sultans", 506);
    ai->defineConstant("ri-shatagni", 507);
    ai->defineConstant("ri-imperial-camel", 521);
    ai->defineConstant("ri-elite-elephant-archer", 481);
    ai->defineConstant("ri-mercenaries", 514);
    ai->defineConstant("ri-recurve-bow", 515);
    ai->defineConstant("ri-elite-magyar-huszar", 472);
    ai->defineConstant("ri-silk-road", 499);
    ai->defineConstant("ri-pavise", 494);
    ai->defineConstant("ri-elite-genoese-crossbow", 468);
    ai->defineConstant("ri-revetments", 525);
    ai->defineConstant("ri-eagle-warrior", 384);
    ai->defineConstant("ri-gillnets", 65);
    ai->defineConstant("ri-hunting-dogs", 526);
    ai->defineConstant("imperial-camel", 207);
    ai->defineConstant("slinger", 185);
    ai->defineConstant("condottiero", 882);
    ai->defineConstant("kamayuk", 879);
    ai->defineConstant("elite-kamayuk", 881);
    ai->defineConstant("elephant-archer", 873);
    ai->defineConstant("elite-elephant-archer", 875);
    ai->defineConstant("genoese-crossbowman", 866);
    ai->defineConstant("elite-genoese-crossbowman", 868);
    ai->defineConstant("magyar-huszar", 869);
    ai->defineConstant("elite-magyar-huszar", 871);
    ai->defineConstant("boyar", 876);
    ai->defineConstant("elite-boyar", 878);
    ai->defineConstant("heavy-eagle-warrior", 753);
    ai->defineConstant("genoese-crossbowman-line", -262);
    ai->defineConstant("elephant-archer-line", -261);
    ai->defineConstant("boyar-line", -260);
    ai->defineConstant("magyar-huszar-line", -259);
    ai->defineConstant("kamayuk-line", -258);
    ai->defineConstant("stable-tarkan", 886);
    ai->defineConstant("stable-elite-tarkan", 887);
    ai->defineConstant("forage-food", 907);
    ai->defineConstant("deer-food", 909);
    ai->defineConstant("boar-food", 5);
    ai->defineConstant("fish-food", 933);
    ai->defineConstant("farm-food", 949);
    ai->defineConstant("sheep-food", 958);
    ai->defineConstant("threat-time", 41);
    ai->defineConstant("threat-player", 42);
    ai->defineConstant("threat-source", 43);
    ai->defineConstant("threat-target", 44);
    ai->defineConstant("acropolis", 67);
    ai->defineConstant("budapest", 68);
    ai->defineConstant("cenotes", 69);
    ai->defineConstant("cityoflakes", 70);
    ai->defineConstant("goldenpit", 71);
    ai->defineConstant("hideout", 72);
    ai->defineConstant("hillfort", 73);
    ai->defineConstant("lombardia", 74);
    ai->defineConstant("steppe", 75);
    ai->defineConstant("valley", 76);
    ai->defineConstant("megarandom", 77);
    ai->defineConstant("hamburger", 78);
    ai->defineConstant("ctr-random", 79);
    ai->defineConstant("ctr-monsoon", 80);
    ai->defineConstant("ctr-pyramid-descent", 81);
    ai->defineConstant("ctr-spiral", 82);

}

// 0x4f5960
// The calls, their arguments, the tests and the stores are the
// executable's, in its order (the switches' cases in its order: the
// civilizations by name, the difficulties easiest first). The rest of the
// difference (same 0.915) is the registers and frame slots of the unique
// units' five locals and of the player loops, and cheats-enabled's byte read
// through a register.
// 0.936 with the unique unit declared at the top of the
// players' loop body (declup2; constant-initialised, no earlier use in the body).
// Declup first: uniqueUnitUpgrade declared last of the four (order 0.924).
void defineAIScriptPlayerNames(int globalsOnly, int indicesGiven, int *expertIndices)
{
    g_aiDeathMatch = g_game->getGameOptions().pointer->mGameMode == 2;
    g_aiRegicide = g_game->getGameOptions().pointer->mGameMode == 1;
    g_aiMapSize = g_game->getGameOptions().pointer->mMapSize;
    g_aiMapType = g_game->getGameOptions().pointer->getMapType();
    g_aiResourceLevel = g_game->getGameOptions().pointer->mResourceLevel;
    g_aiStartingAge = g_game->getGameOptions().pointer->mStartingAge;
    g_aiEndingAge = g_game->getGameOptions().pointer->mEndingAge;
    g_aiCheatsEnabled = g_game->getGameOptions().pointer->mCheatsEnabled;
    g_aiDifficulty = g_game->getGameOptions().pointer->getDifficulty().pointer->m_id;
    if (g_aiStartingAge == 0)
        g_aiStartingAge = 2;
    if (g_aiEndingAge == 0)
        g_aiEndingAge = 5;
    if (g_aiResourceLevel == 0)
        g_aiResourceLevel = 1;
    if (globalsOnly != 0)
        return;

    // Each player's own constants: its number, its civilization, and its
    // civilization's unique unit, its upgrades and research.
    for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
        int uniqueUnit = 0;
        WorldPlayer *player = g_aiWorld->m_players[i].get();
        if (player == NULL)
            continue;
        int index;
        if (indicesGiven != 0) {
            index = expertIndices[i];
            if (index == -1)
                continue;
        } else {
            if (player->isComputer() == 0 || player->m_ai == NULL)
                continue;
            index = player->m_ai->m_strategyAI.m_expertPlayer;
        }
        g_aiExpert->definePlayerConstant(index, "my-player-number", player->m_index);
        g_aiExpert->definePlayerConstant(index, "my-civ", player->m_civilization.pointer->m_id);
        int uniqueUnitLine = 0;
        int eliteUniqueUnit = 0;
        int uniqueResearch = 0;
        int uniqueUnitUpgrade = 0;
        switch (player->m_civilization.pointer->m_id) {
        case 15:
            uniqueUnit = 725;
            uniqueUnitLine = -267;
            uniqueUnitUpgrade = 432;
            uniqueResearch = 24;
            eliteUniqueUnit = 726;
            break;
        case 1:
            uniqueUnit = 8;
            uniqueUnitLine = -276;
            uniqueUnitUpgrade = 360;
            uniqueResearch = 3;
            eliteUniqueUnit = 530;
            break;
        case 7:
            uniqueUnit = 40;
            uniqueUnitLine = -280;
            uniqueUnitUpgrade = 361;
            uniqueResearch = 61;
            eliteUniqueUnit = 553;
            break;
        case 13:
            uniqueUnit = 232;
            uniqueUnitLine = -268;
            uniqueUnitUpgrade = 370;
            uniqueResearch = 5;
            eliteUniqueUnit = 534;
            break;
        case 6:
            uniqueUnit = 73;
            uniqueUnitLine = -279;
            uniqueUnitUpgrade = 362;
            uniqueResearch = 52;
            eliteUniqueUnit = 559;
            break;
        case 2:
            uniqueUnit = 281;
            uniqueUnitLine = -271;
            uniqueUnitUpgrade = 363;
            uniqueResearch = 83;
            eliteUniqueUnit = 531;
            break;
        case 3:
            uniqueUnit = 41;
            uniqueUnitLine = -278;
            uniqueUnitUpgrade = 365;
            uniqueResearch = 16;
            eliteUniqueUnit = 555;
            break;
        case 17:
            uniqueUnit = 755;
            uniqueUnitLine = -264;
            uniqueUnitUpgrade = 2;
            uniqueResearch = 21;
            eliteUniqueUnit = 757;
            break;
        case 5:
            uniqueUnit = 291;
            uniqueUnitLine = -273;
            uniqueUnitUpgrade = 366;
            uniqueResearch = 59;
            eliteUniqueUnit = 560;
            break;
        case 18:
            uniqueUnit = 827;
            uniqueUnitLine = -269;
            uniqueUnitUpgrade = 450;
            uniqueResearch = 445;
            eliteUniqueUnit = 829;
            break;
        case 16:
            uniqueUnit = 763;
            uniqueUnitLine = -265;
            uniqueUnitUpgrade = 27;
            uniqueResearch = 4;
            eliteUniqueUnit = 765;
            break;
        case 12:
            uniqueUnit = 11;
            uniqueUnitLine = -274;
            uniqueUnitUpgrade = 371;
            uniqueResearch = 6;
            eliteUniqueUnit = 561;
            break;
        case 8:
            uniqueUnit = 239;
            uniqueUnitLine = -270;
            uniqueUnitUpgrade = 367;
            uniqueResearch = 7;
            eliteUniqueUnit = 558;
            break;
        case 9:
            uniqueUnit = 282;
            uniqueUnitLine = -275;
            uniqueUnitUpgrade = 368;
            uniqueResearch = 9;
            eliteUniqueUnit = 556;
            break;
        case 14:
            uniqueUnit = 771;
            uniqueUnitLine = -263;
            uniqueUnitUpgrade = 60;
            uniqueResearch = 440;
            eliteUniqueUnit = 773;
            break;
        case 4:
            uniqueUnit = 25;
            uniqueUnitLine = -272;
            uniqueUnitUpgrade = 364;
            uniqueResearch = 11;
            eliteUniqueUnit = 554;
            break;
        case 10:
            uniqueUnit = 46;
            uniqueUnitLine = -277;
            uniqueUnitUpgrade = 369;
            uniqueResearch = 10;
            eliteUniqueUnit = 557;
            break;
        case 11:
            uniqueUnit = 692;
            uniqueUnitLine = -281;
            uniqueUnitUpgrade = 398;
            uniqueResearch = 49;
            eliteUniqueUnit = 694;
            break;
        case 19:
            uniqueUnit = 866;
            uniqueUnitLine = -262;
            uniqueUnitUpgrade = 468;
            uniqueResearch = 494;
            eliteUniqueUnit = 868;
            break;
        case 20:
            uniqueUnit = 873;
            uniqueUnitLine = -261;
            uniqueUnitUpgrade = 481;
            uniqueResearch = 506;
            eliteUniqueUnit = 875;
            break;
        case 21:
            uniqueUnit = 879;
            uniqueUnitLine = -258;
            uniqueUnitUpgrade = 509;
            uniqueResearch = 516;
            eliteUniqueUnit = 881;
            break;
        case 22:
            uniqueUnit = 869;
            uniqueUnitLine = -259;
            uniqueUnitUpgrade = 472;
            uniqueResearch = 514;
            eliteUniqueUnit = 871;
            break;
        case 23:
            uniqueUnit = 876;
            uniqueUnitLine = -260;
            uniqueUnitUpgrade = 504;
            uniqueResearch = 512;
            eliteUniqueUnit = 878;
            break;
        case 24:
            uniqueUnit = 1001;
            uniqueUnitLine = -253;
            uniqueUnitUpgrade = 563;
            uniqueResearch = 572;
            eliteUniqueUnit = 1003;
            break;
        case 25:
            uniqueUnit = 1016;
            uniqueUnitLine = -251;
            uniqueUnitUpgrade = 569;
            uniqueResearch = 574;
            eliteUniqueUnit = 1018;
            break;
        case 26:
            uniqueUnit = 1013;
            uniqueUnitLine = -252;
            uniqueUnitUpgrade = 567;
            uniqueResearch = 576;
            eliteUniqueUnit = 1015;
            break;
        case 27:
            uniqueUnit = 1007;
            uniqueUnitLine = -285;
            uniqueUnitUpgrade = 565;
            uniqueResearch = 578;
            eliteUniqueUnit = 1009;
            break;
        case 28:
            uniqueUnit = 1120;
            uniqueUnitLine = -249;
            uniqueUnitUpgrade = 615;
            uniqueResearch = 623;
            eliteUniqueUnit = 1122;
            break;
        case 29:
            uniqueUnit = 1123;
            uniqueUnitLine = -245;
            uniqueUnitUpgrade = 617;
            uniqueResearch = 625;
            eliteUniqueUnit = 1125;
            break;
        case 30:
            uniqueUnit = 1126;
            uniqueUnitLine = -247;
            uniqueUnitUpgrade = 619;
            uniqueResearch = 627;
            eliteUniqueUnit = 1128;
            break;
        case 31:
            uniqueUnit = 1129;
            uniqueUnitLine = -248;
            uniqueUnitUpgrade = 621;
            uniqueResearch = 629;
            eliteUniqueUnit = 1131;
            break;
        }
        g_aiExpert->definePlayerConstant(index, "my-unique-unit", uniqueUnit);
        g_aiExpert->definePlayerConstant(index, "my-unique-unit-upgrade", uniqueUnitUpgrade);
        g_aiExpert->definePlayerConstant(index, "my-elite-unique-unit", eliteUniqueUnit);
        g_aiExpert->definePlayerConstant(index, "my-unique-unit-line", uniqueUnitLine);
        g_aiExpert->definePlayerConstant(index, "my-unique-research", uniqueResearch);
    }

    // The game's symbols.
    if (g_aiDeathMatch != 0)
        g_aiExpert->defineSymbol("DEATH-MATCH");
    if (g_aiRegicide != 0)
        g_aiExpert->defineSymbol("REGICIDE");
    if (g_game->getGameOptions().pointer->mGameMode == 7)
        g_aiExpert->defineSymbol("WONDER-RACE");
    if (g_game->getGameOptions().pointer->mGameMode == 8)
        g_aiExpert->defineSymbol("DEFEND-WONDER");
    if (g_game->getGameOptions().pointer->mGameMode == 6)
        g_aiExpert->defineSymbol("KING-OF-THE-HILL");
    if (g_game->getGameOptions().pointer->mGameMode == 3)
        g_aiExpert->defineSymbol("UP-SCENARIO-GAME");
    if (g_game->getGameOptions().pointer->mGameMode == 9)
        g_aiExpert->defineSymbol("TURBO-RANDOM-MAP");
    if (g_game->getGameOptions().pointer->mGameMode == 10)
        g_aiExpert->defineSymbol("CAPTURE-THE-RELIC");
    if (g_game->getGameOptions().pointer->mGameMode == 11)
        g_aiExpert->defineSymbol("SUDDEN-DEATH");
    if (g_game->getGameOptions().pointer->mFullTechTreeEnabled)
        g_aiExpert->defineSymbol("ALL-TECHS-ENABLED");
    if (g_game->getGameOptions().pointer->mVictory.m_type == 11)
        g_aiExpert->defineSymbol("LAST-MAN-STANDING");

    // Each player's civilization's symbol.
    for (unsigned int i = 1; i < g_aiWorld->m_players.size(); i++) {
        WorldPlayer *player = g_aiWorld->m_players[i].get();
        if (player == NULL)
            continue;
        int index;
        if (indicesGiven != 0) {
            index = expertIndices[i];
            if (index == -1)
                continue;
        } else {
            if (player->isComputer() == 0 || player->m_ai == NULL)
                continue;
            index = player->m_ai->m_strategyAI.m_expertPlayer;
        }
        switch (player->m_civilization.pointer->m_id) {
        case 0:
            g_aiExpert->definePlayerSymbol(index, "GAIA");
            break;
        case 15:
            g_aiExpert->definePlayerSymbol(index, "AZTEC-CIV");
            break;
        case 1:
            g_aiExpert->definePlayerSymbol(index, "BRITON-CIV");
            break;
        case 7:
            g_aiExpert->definePlayerSymbol(index, "BYZANTINE-CIV");
            break;
        case 13:
            g_aiExpert->definePlayerSymbol(index, "CELTIC-CIV");
            break;
        case 6:
            g_aiExpert->definePlayerSymbol(index, "CHINESE-CIV");
            break;
        case 2:
            g_aiExpert->definePlayerSymbol(index, "FRANKISH-CIV");
            break;
        case 3:
            g_aiExpert->definePlayerSymbol(index, "GOTHIC-CIV");
            break;
        case 17:
            g_aiExpert->definePlayerSymbol(index, "HUN-CIV");
            break;
        case 5:
            g_aiExpert->definePlayerSymbol(index, "JAPANESE-CIV");
            break;
        case 18:
            g_aiExpert->definePlayerSymbol(index, "KOREAN-CIV");
            break;
        case 16:
            g_aiExpert->definePlayerSymbol(index, "MAYAN-CIV");
            break;
        case 12:
            g_aiExpert->definePlayerSymbol(index, "MONGOL-CIV");
            break;
        case 8:
            g_aiExpert->definePlayerSymbol(index, "PERSIAN-CIV");
            break;
        case 9:
            g_aiExpert->definePlayerSymbol(index, "SARACEN-CIV");
            break;
        case 14:
            g_aiExpert->definePlayerSymbol(index, "SPANISH-CIV");
            break;
        case 4:
            g_aiExpert->definePlayerSymbol(index, "TEUTONIC-CIV");
            break;
        case 10:
            g_aiExpert->definePlayerSymbol(index, "TURKISH-CIV");
            break;
        case 11:
            g_aiExpert->definePlayerSymbol(index, "VIKING-CIV");
            break;
        case 19:
            g_aiExpert->definePlayerSymbol(index, "ITALIAN-CIV");
            break;
        case 20:
            g_aiExpert->definePlayerSymbol(index, "INDIAN-CIV");
            break;
        case 21:
            g_aiExpert->definePlayerSymbol(index, "INCAN-CIV");
            break;
        case 22:
            g_aiExpert->definePlayerSymbol(index, "MAGYAR-CIV");
            break;
        case 23:
            g_aiExpert->definePlayerSymbol(index, "SLAVIC-CIV");
            break;
        case 24:
            g_aiExpert->definePlayerSymbol(index, "PORTUGUESE-CIV");
            break;
        case 25:
            g_aiExpert->definePlayerSymbol(index, "ETHIOPIAN-CIV");
            break;
        case 26:
            g_aiExpert->definePlayerSymbol(index, "MALIAN-CIV");
            break;
        case 27:
            g_aiExpert->definePlayerSymbol(index, "BERBERS-CIV");
            break;
        case 28:
            g_aiExpert->definePlayerSymbol(index, "KHMER-CIV");
            break;
        case 29:
            g_aiExpert->definePlayerSymbol(index, "MALAY-CIV");
            break;
        case 30:
            g_aiExpert->definePlayerSymbol(index, "BURMESE-CIV");
            break;
        case 31:
            g_aiExpert->definePlayerSymbol(index, "VIETNAMESE-CIV");
            break;
        }
    }

    // The map's size and kind, the victory, the ages, the difficulty.
    switch (g_aiMapSize) {
    case 0:
        g_aiExpert->defineSymbol("TINY-MAP");
        break;
    case 1:
        g_aiExpert->defineSymbol("SMALL-MAP");
        break;
    case 2:
        g_aiExpert->defineSymbol("MEDIUM-MAP");
        break;
    case 3:
        g_aiExpert->defineSymbol("NORMAL-MAP");
        break;
    case 4:
        g_aiExpert->defineSymbol("LARGE-MAP");
        break;
    case 5:
        g_aiExpert->defineSymbol("GIANT-MAP");
        break;
    case 6:
        g_aiExpert->defineSymbol("LUDIKRIS-MAP");
        break;
    }
    switch (g_aiMapType) {
    case 9:
        g_aiExpert->defineSymbol("ARABIA-MAP");
        break;
    case 10:
        g_aiExpert->defineSymbol("ARCHIPELAGO-MAP");
        break;
    case 11:
        g_aiExpert->defineSymbol("BALTIC-MAP");
        break;
    case 12:
        g_aiExpert->defineSymbol("BLACK-FOREST-MAP");
        break;
    case 13:
    case 63:
        g_aiExpert->defineSymbol("COASTAL-MAP");
        break;
    case 14:
        g_aiExpert->defineSymbol("CONTINENTAL-MAP");
        break;
    case 15:
        g_aiExpert->defineSymbol("CRATER-LAKE-MAP");
        break;
    case 16:
        g_aiExpert->defineSymbol("FORTRESS-MAP");
        break;
    case 17:
        g_aiExpert->defineSymbol("GOLD-RUSH-MAP");
        break;
    case 18:
        g_aiExpert->defineSymbol("HIGHLAND-MAP");
        break;
    case 19:
        g_aiExpert->defineSymbol("ISLANDS-MAP");
        break;
    case 20:
        g_aiExpert->defineSymbol("MEDITERRANEAN-MAP");
        break;
    case 21:
        g_aiExpert->defineSymbol("MIGRATION-MAP");
        break;
    case 22:
        g_aiExpert->defineSymbol("RIVERS-MAP");
        break;
    case 23:
        g_aiExpert->defineSymbol("TEAM-ISLANDS-MAP");
        break;
    case 25:
        g_aiExpert->defineSymbol("SCANDANAVIA-MAP");
        break;
    case 26:
        g_aiExpert->defineSymbol("MONGOLIA-MAP");
        break;
    case 28:
        g_aiExpert->defineSymbol("SALT-MARSH-MAP");
        break;
    case 27:
        g_aiExpert->defineSymbol("YUCATAN-MAP");
        break;
    case 29:
        g_aiExpert->defineSymbol("ARENA-MAP");
        break;
    case 31:
        g_aiExpert->defineSymbol("OASIS-MAP");
        break;
    case 32:
        g_aiExpert->defineSymbol("GHOST-LAKE-MAP");
        break;
    case 33:
        g_aiExpert->defineSymbol("NOMAD-MAP");
        break;
    case 49:
        g_aiExpert->defineSymbol("REAL-WORLD-SPAIN-MAP");
        break;
    case 50:
        g_aiExpert->defineSymbol("REAL-WORLD-ENGLAND-MAP");
        break;
    case 51:
        g_aiExpert->defineSymbol("REAL-WORLD-MIDEAST-MAP");
        break;
    case 52:
        g_aiExpert->defineSymbol("REAL-WORLD-TEXAS-MAP");
        break;
    case 53:
        g_aiExpert->defineSymbol("REAL-WORLD-ITALY-MAP");
        break;
    case 54:
        g_aiExpert->defineSymbol("REAL-WORLD-CARIBBEAN-MAP");
        break;
    case 55:
        g_aiExpert->defineSymbol("REAL-WORLD-FRANCE-MAP");
        break;
    case 56:
        g_aiExpert->defineSymbol("REAL-WORLD-JUTLAND-MAP");
        break;
    case 57:
        g_aiExpert->defineSymbol("REAL-WORLD-NIPPON-MAP");
        break;
    case 58:
        g_aiExpert->defineSymbol("REAL-WORLD-BYZANTIUM-MAP");
        break;
    case 59:
        g_aiExpert->defineSymbol("CUSTOM-MAP");
        break;
    case 67:
        g_aiExpert->defineSymbol("ACROPOLIS-MAP");
        break;
    case 68:
        g_aiExpert->defineSymbol("BUDAPEST-MAP");
        break;
    case 69:
        g_aiExpert->defineSymbol("CENOTES-MAP");
        break;
    case 70:
        g_aiExpert->defineSymbol("CITYOFLAKES-MAP");
        break;
    case 71:
        g_aiExpert->defineSymbol("GOLDENPIT-MAP");
        break;
    case 72:
        g_aiExpert->defineSymbol("HIDEOUT-MAP");
        break;
    case 73:
        g_aiExpert->defineSymbol("HILLFORT-MAP");
        break;
    case 74:
        g_aiExpert->defineSymbol("LOMBARDIA-MAP");
        break;
    case 75:
        g_aiExpert->defineSymbol("NOMAD-MAP");
        g_aiExpert->defineSymbol("STEPPE-MAP");
        break;
    case 76:
        g_aiExpert->defineSymbol("VALLEY-MAP");
        break;
    case 77:
        g_aiExpert->defineSymbol("MEGARANDOM-MAP");
        break;
    case 78:
        g_aiExpert->defineSymbol("HAMBURGER-MAP");
        break;
    case 79:
        g_aiExpert->defineSymbol("CTR_RANDOM-MAP");
        break;
    case 80:
        g_aiExpert->defineSymbol("CTR_MONSOON-MAP");
        break;
    case 81:
        g_aiExpert->defineSymbol("CTR_PYRAMID-DESCENT-MAP");
        break;
    case 82:
        g_aiExpert->defineSymbol("CTR_SPIRAL-MAP");
        break;
    case 83:
        g_aiExpert->defineSymbol("KILIMANJARO-MAP");
        break;
    case 84:
        g_aiExpert->defineSymbol("MOUNTAIN-PASS-MAP");
        break;
    case 85:
        g_aiExpert->defineSymbol("NILE-DELTA-MAP");
        break;
    case 86:
        g_aiExpert->defineSymbol("SERENGETI-MAP");
        break;
    case 87:
        g_aiExpert->defineSymbol("SOCOTRO-MAP");
        break;
    case 88:
        g_aiExpert->defineSymbol("REAL-WORLD-AMAZON-MAP");
        break;
    case 89:
        g_aiExpert->defineSymbol("REAL-WORLD-CHINA-MAP");
        break;
    case 90:
        g_aiExpert->defineSymbol("REAL-WORLD-HORN-OF-AFRICA-MAP");
        break;
    case 91:
        g_aiExpert->defineSymbol("REAL-WORLD-INDIA-MAP");
        break;
    case 92:
        g_aiExpert->defineSymbol("REAL-WORLD-MADAGASCAR-MAP");
        break;
    case 93:
        g_aiExpert->defineSymbol("REAL-WORLD-WEST-AFRICA-MAP");
        break;
    case 94:
        g_aiExpert->defineSymbol("REAL-WORLD-BOHEMIA-MAP");
        break;
    case 95:
        g_aiExpert->defineSymbol("REAL-WORLD-WORLD-MAP");
        break;
    case 96:
        g_aiExpert->defineSymbol("CANYONS-SPECIAL-MAP");
        break;
    case 97:
        g_aiExpert->defineSymbol("ENEMY-ARCHIPELAGO-SPECIAL-MAP");
        break;
    case 98:
        g_aiExpert->defineSymbol("ENEMY-ISLANDS-SPECIAL-MAP");
        break;
    case 99:
        g_aiExpert->defineSymbol("FAR-OUT-SPECIAL-MAP");
        break;
    case 100:
        g_aiExpert->defineSymbol("FRONT-LINE-SPECIAL-MAP");
        break;
    case 101:
        g_aiExpert->defineSymbol("INNER-CIRCLE-SPECIAL-MAP");
        break;
    case 102:
        g_aiExpert->defineSymbol("MOTHERLAND-SPECIAL-MAP");
        break;
    case 103:
        g_aiExpert->defineSymbol("OPEN-PLAINS-SPECIAL-MAP");
        break;
    case 104:
        g_aiExpert->defineSymbol("RING-OF-WATER-SPECIAL-MAP");
        break;
    case 105:
        g_aiExpert->defineSymbol("SNAKE-PIT-SPECIAL-MAP");
        break;
    case 106:
        g_aiExpert->defineSymbol("THE-EYE-SPECIAL-MAP");
        break;
    case 111:
        g_aiExpert->defineSymbol("REAL-WORLD-PHILIPPINES-MAP");
        break;
    case 110:
        g_aiExpert->defineSymbol("REAL-WORLD-MALACCA-MAP");
        break;
    case 109:
        g_aiExpert->defineSymbol("REAL-WORLD-INDONESIA-MAP");
        break;
    case 107:
        g_aiExpert->defineSymbol("REAL-WORLD-AUSTRALIA-MAP");
        break;
    case 117:
        g_aiExpert->defineSymbol("JUNGLE-ISLANDS-SPECIAL-MAP");
        break;
    case 118:
        g_aiExpert->defineSymbol("HOLY-LINE-SPECIAL-MAP");
        break;
    case 119:
        g_aiExpert->defineSymbol("BORDER-STONES-SPECIAL-MAP");
        break;
    case 120:
        g_aiExpert->defineSymbol("YIN-YANG-SPECIAL-MAP");
        break;
    case 121:
        g_aiExpert->defineSymbol("JUNGLE-LANES-SPECIAL-MAP");
        break;
    case 112:
        g_aiExpert->defineSymbol("BOG-ISLANDS-MAP");
        break;
    case 113:
        g_aiExpert->defineSymbol("MANGROVE-JUNGLE-MAP");
        break;
    case 114:
        g_aiExpert->defineSymbol("PACIFIC-ISLANDS-MAP");
        break;
    case 115:
        g_aiExpert->defineSymbol("SANDBANK-MAP");
        break;
    case 116:
        g_aiExpert->defineSymbol("WATER-NOMAD-MAP");
        break;
    default:
        g_aiExpert->defineSymbol("SCENARIO-MAP");
        break;
    }
    switch (g_aiWorld->m_victoryType) {
    case 0:
        g_aiExpert->defineSymbol("VICTORY-STANDARD");
        break;
    case 1:
        g_aiExpert->defineSymbol("VICTORY-CONQUEST");
        break;
    case 2:
        g_aiExpert->defineSymbol("VICTORY-TIME-LIMIT");
        break;
    case 3:
        g_aiExpert->defineSymbol("VICTORY-SCORE");
        break;
    case 4:
        g_aiExpert->defineSymbol("VICTORY-CUSTOM");
        break;
    }
    switch (g_aiStartingAge) {
    case 2:
        g_aiExpert->defineSymbol("DARK-AGE-START");
        break;
    case 3:
        g_aiExpert->defineSymbol("FEUDAL-AGE-START");
        break;
    case 4:
        g_aiExpert->defineSymbol("CASTLE-AGE-START");
        break;
    case 5:
        g_aiExpert->defineSymbol("IMPERIAL-AGE-START");
        break;
    case 6:
        g_aiExpert->defineSymbol("POST-IMPERIAL-AGE-START");
        break;
    }
    switch (g_aiEndingAge) {
    case 2:
        g_aiExpert->defineSymbol("DARK-AGE-END");
        break;
    case 3:
        g_aiExpert->defineSymbol("FEUDAL-AGE-END");
        break;
    case 4:
        g_aiExpert->defineSymbol("CASTLE-AGE-END");
        break;
    case 5:
        g_aiExpert->defineSymbol("IMPERIAL-AGE-END");
        break;
    }
    switch (g_aiDifficulty) {
    case 4:
        g_aiExpert->defineSymbol("DIFFICULTY-EASIEST");
        break;
    case 3:
        g_aiExpert->defineSymbol("DIFFICULTY-EASY");
        break;
    case 2:
        g_aiExpert->defineSymbol("DIFFICULTY-MODERATE");
        break;
    case 1:
        g_aiExpert->defineSymbol("DIFFICULTY-HARD");
        break;
    case 0:
        g_aiExpert->defineSymbol("DIFFICULTY-HARDEST");
        break;
    }

    int populationCap = g_game->getGameOptions().pointer->mPopulationLimit;
    char text[256];
    sprintf_s(text, "POPULATION-CAP-%d", populationCap);
    g_aiExpert->defineSymbol(text);
    switch (g_aiResourceLevel) {
    case 1:
        g_aiExpert->defineSymbol("LOW-RESOURCES-START");
        break;
    case 2:
        g_aiExpert->defineSymbol("MEDIUM-RESOURCES-START");
        break;
    case 3:
        g_aiExpert->defineSymbol("HIGH-RESOURCES-START");
        break;
    }
    if (g_game->getGameOptions().pointer->mSpeedLocked)
        g_aiExpert->defineSymbol("GAME-SPEED-LOCKED");
    if (g_game->getGameOptions().pointer->mTeamsLocked)
        g_aiExpert->defineSymbol("TEAMS-LOCKED");
    g_randomMapInfo.definePocketPositions(g_aiWorld, g_aiExpert);
}

// 0x4f70a0
void findAIWalls()
{
    TerrainRegionMap *map = g_aiWorld->m_regionMaps->findFor(g_aiWorld->m_players[0]->m_masterObjects[0x53]);
    findAIWallRing(map, 0, 10, 20, 2, 2);
    findAIWallRing(map, 1, 18, 30, 3, 3);
}

// 0x4f70f0
// Same 0.978: the array of the players done is
// cleared by a loop, which the compiler turns into the executable's two SSE
// stores; cleared by `= {0}`, the compiler's memset takes its address and
// /sdl's strict check gives the frame a stack cookie the executable lacks.
// The wall's count is tested `>= 1` (cmp 1, jl) apart from the loop's own
// test. What is left is the frame's slots. The calls, tests and stores are
// the executable's, in its order. The first attempt has its own case
// besides the default (the compiler merged the two blocks): the
// executable's table of six from 0.
void findAIWallRing(TerrainRegionMap *map, int ring, int inner, int outer, int step, int shift)
{
    int done = 0;
    int finished[8];
    for (int i = 0; i < 8; i++)
        finished[i] = 0;
    for (int attempt = 0; attempt < 6; attempt++) {
        int from;
        int to;
        switch (attempt) {
        case 0:
            from = inner;
            to = outer;
            break;
        case 1:
            from = inner + step;
            to = outer + step;
            break;
        case 2:
            from = inner + step * 2;
            to = outer + step * 2;
            break;
        case 3:
            from = inner + shift;
            to = outer - shift;
            break;
        case 4:
            from = inner + step + shift;
            to = outer - shift + step;
            break;
        case 5:
            from = inner + step * 2 + shift;
            to = step * 2 - shift + outer;
            break;
        default:
            from = inner;
            to = outer;
            break;
        }
        TerrainWall *walls = map->findWalls(from, to, true);
        for (unsigned int i = 0; i < g_aiWorld->m_players.size() - 1; i++) {
            if (finished[i] != 0)
                continue;
            WorldPlayer *player = g_aiWorld->m_players[i + 1].get();
            if (player->isComputer() == 0 || player->m_ai == NULL) {
                done++;
                finished[i] = 1;
                continue;
            }
            TerrainWall *wall = &walls[player->m_index];
            int count = wall->m_count;
            if (count >= 1) {
                TerrainWallSegment *segment = wall->m_segments;
                for (int j = 0; j < count && segment != NULL; j++) {
                    if (segment->m_length > 3 && segment->m_onLand) {
                        player->m_ai->m_informationAI.setWall(ring, wall);
                        done++;
                        finished[i] = 1;
                        break;
                    }
                    segment = segment->m_next;
                }
                segment = wall->m_segments;
                for (int j = 0; j < count && segment != NULL; j++) {
                    TerrainWallSegment *next = segment->m_next;
                    delete segment;
                    segment = next;
                }
                wall->m_segments = NULL;
            }
        }
        // TODO(decomp): the array findWalls makes is freed as one wall
        // (operator delete of 8 bytes), as in the executable.
        delete walls;
        if (done >= (int)g_aiWorld->m_players.size() - 1)
            break;
    }
}

// 0x4f7310
// The two symbols go to the reader of the globals, the rest to the one given
// (the same one).
void defineAIScriptDataNames(World *world, AIExpert *ai)
{
    GameOptions *options = g_game->getGameOptions().pointer;
    if (options->mPopulationLimit > 200)
        g_aiExpert->defineSymbol("POPULATION-CAP-EXTENDED");
    g_aiExpert->defineSymbol(world->m_dlcOptions.pointer->m_dataSet.pointer->m_aiGame);
    ai->defineConstant("game-time", 0);
    ai->defineConstant("population-cap", 1);
    ai->defineConstant("population-headroom", 2);
    ai->defineConstant("housing-headroom", 3);
    ai->defineConstant("idle-farm-count", 4);
    ai->defineConstant("food-amount", 5);
    ai->defineConstant("wood-amount", 6);
    ai->defineConstant("stone-amount", 7);
    ai->defineConstant("gold-amount", 8);
    ai->defineConstant("escrow-amount", 9);
    ai->defineConstant("commodity-buying-price", 10);
    ai->defineConstant("commodity-selling-price", 11);
    ai->defineConstant("dropsite-min-distance", 12);
    ai->defineConstant("soldier-count", 13);
    ai->defineConstant("attack-soldier-count", 14);
    ai->defineConstant("defend-soldier-count", 15);
    ai->defineConstant("warboat-count", 16);
    ai->defineConstant("attack-warboat-count", 17);
    ai->defineConstant("defend-warboat-count", 18);
    ai->defineConstant("current-age", 19);
    ai->defineConstant("current-score", 20);
    ai->defineConstant("civilization", 21);
    ai->defineConstant("player-number", 22);
    ai->defineConstant("player-in-game", 23);
    ai->defineConstant("unit-count", 24);
    ai->defineConstant("unit-type-count", 25);
    ai->defineConstant("unit-type-count-total", 26);
    ai->defineConstant("building-count", 27);
    ai->defineConstant("building-type-count", 28);
    ai->defineConstant("building-type-count-total", 29);
    ai->defineConstant("population", 30);
    ai->defineConstant("military-population", 31);
    ai->defineConstant("civilian-population", 32);
    ai->defineConstant("random-number", 33);
    ai->defineConstant("resource-amount", 34);
    ai->defineConstant("player-distance", 35);
    ai->defineConstant("allied-goal", 36);
    ai->defineConstant("allied-sn", 37);
    ai->defineConstant("resource-percent", 38);
    ai->defineConstant("enemy-buildings-in-town", 39);
    ai->defineConstant("enemy-units-in-town", 40);
    ai->defineConstant("enemy-villagers-in-town", 41);
    ai->defineConstant("players-in-game", 42);
    ai->defineConstant("defender-count", 43);
    ai->defineConstant("building-type-in-town", 44);
    ai->defineConstant("unit-type-in-town", 45);
    ai->defineConstant("villager-type-in-town", 46);
    ai->defineConstant("gaia-type-count", 47);
    ai->defineConstant("gaia-type-count-total", 48);
    ai->defineConstant("cc-gaia-type-count", 49);
    ai->defineConstant("town-center-foundation", 621);
    ai->defineConstant("flare", 274);
    ai->defineConstant("villager-class", 904);
    ai->defineConstant("building-class", 903);
    ai->defineConstant("ocean-fish-class", 905);
    ai->defineConstant("shore-fish-class", 933);
    ai->defineConstant("farm-class", 949);
    ai->defineConstant("tower-class", 952);
    ai->defineConstant("wall-class", 927);
    ai->defineConstant("gate-class", 939);
    ai->defineConstant("king-class", 959);
    ai->defineConstant("livestock-class", 958);
    ai->defineConstant("infantry-class", 906);
    ai->defineConstant("archery-class", 900);
    ai->defineConstant("archery-cannon-class", 944);
    ai->defineConstant("cavalry-class", 912);
    ai->defineConstant("cavalry-archer-class", 936);
    ai->defineConstant("cavalry-cannon-class", 923);
    ai->defineConstant("monastery-class", 918);
    ai->defineConstant("siege-weapon-class", 913);
    ai->defineConstant("scorpion-class", 955);
    ai->defineConstant("packed-trebuchet-class", 951);
    ai->defineConstant("unpacked-trebuchet-class", 954);
    ai->defineConstant("petard-class", 935);
    ai->defineConstant("warship-class", 922);
    ai->defineConstant("all-units-class", -1);
    ai->defineConstant("research-unavailable", 0);
    ai->defineConstant("research-available", 1);
    ai->defineConstant("research-pending", 2);
    ai->defineConstant("research-complete", 3);
    ai->defineConstant("timer-disabled", 0);
    ai->defineConstant("timer-triggered", 1);
    ai->defineConstant("timer-running", 2);
    ai->defineConstant("group-type-land-attack", 100);
    ai->defineConstant("group-type-land-explore", 101);
    ai->defineConstant("group-type-land-trade", 109);
    ai->defineConstant("group-type-water-attack", 102);
    ai->defineConstant("group-type-water-explore", 103);
    ai->defineConstant("group-type-water-trade", 106);
    ai->defineConstant("group-type-transport-ship", 104);
    ai->defineConstant("group-type-fishing-ship", 105);
    ai->defineConstant("group-type-forward-builder", 107);
    ai->defineConstant("group-type-monk", 108);
    ai->defineConstant("idle-type-villager", 0);
    ai->defineConstant("idle-type-trade-cart", 1);
    ai->defineConstant("idle-type-fishing-ship", 2);
    ai->defineConstant("idle-type-trade-cog", 3);
    ai->defineConstant("stance-aggressive", 0);
    ai->defineConstant("stance-defensive", 1);
    ai->defineConstant("stance-stand-ground", 2);
    ai->defineConstant("stance-no-attack", 3);
    ai->defineConstant("focus-player", -206);
    ai->defineConstant("target-player", -207);
    ai->defineConstant("amount-food", 0);
    ai->defineConstant("amount-wood", 1);
    ai->defineConstant("amount-stone", 2);
    ai->defineConstant("amount-gold", 3);
    ai->defineConstant("amount-population-cap", 4);
    ai->defineConstant("amount-religion", 5);
    ai->defineConstant("amount-current-age", 6);
    ai->defineConstant("amount-relics", 7);
    ai->defineConstant("amount-trade-bonus", 8);
    ai->defineConstant("amount-trade-goods", 9);
    ai->defineConstant("amount-trade-production", 10);
    ai->defineConstant("amount-population", 11);
    ai->defineConstant("amount-decay", 12);
    ai->defineConstant("amount-discovery", 13);
    ai->defineConstant("amount-ruins", 14);
    ai->defineConstant("amount-meat", 15);
    ai->defineConstant("amount-berries", 16);
    ai->defineConstant("amount-fish", 17);
    ai->defineConstant("amount-kills", 20);
    ai->defineConstant("amount-research-count", 21);
    ai->defineConstant("amount-exploration", 22);
    ai->defineConstant("amount-convert-priest", 23);
    ai->defineConstant("amount-convert-building", 24);
    ai->defineConstant("amount-building-limit", 30);
    ai->defineConstant("amount-food-limit", 31);
    ai->defineConstant("amount-unit-limit", 32);
    ai->defineConstant("amount-maintenance", 33);
    ai->defineConstant("amount-faith", 34);
    ai->defineConstant("amount-faith-recharge-rate", 35);
    ai->defineConstant("amount-farm-food", 36);
    ai->defineConstant("amount-civilian-population", 37);
    ai->defineConstant("amount-all-techs-achieved", 38);
    ai->defineConstant("amount-military-population", 39);
    ai->defineConstant("amount-conversions", 40);
    ai->defineConstant("amount-wonder", 41);
    ai->defineConstant("amount-razings", 42);
    ai->defineConstant("amount-kill-ratio", 43);
    ai->defineConstant("amount-player-killed", 44);
    ai->defineConstant("amount-tribute-inefficiency", 45);
    ai->defineConstant("amount-gold-bonus", 46);
    ai->defineConstant("amount-town-center-unavailable", 47);
    ai->defineConstant("amount-gold-counter", 48);
    ai->defineConstant("amount-writing", 49);
    ai->defineConstant("amount-monasteries", 52);
    ai->defineConstant("amount-tribute", 53);
    ai->defineConstant("amount-hold-ruins", 54);
    ai->defineConstant("amount-hold-relics", 55);
    ai->defineConstant("amount-ore", 56);
    ai->defineConstant("amount-captured-unit", 57);
    ai->defineConstant("amount-trade-good-quality", 58);
    ai->defineConstant("amount-trade-market-level", 59);
    ai->defineConstant("amount-formations", 60);
    ai->defineConstant("amount-building-housing-rate", 61);
    ai->defineConstant("amount-gather-tax-rate", 62);
    ai->defineConstant("amount-gather-accumulator", 63);
    ai->defineConstant("amount-salvage-decay-rate", 64);
    ai->defineConstant("amount-allow-formations", 65);
    ai->defineConstant("amount-can-convert", 66);
    ai->defineConstant("amount-player1-kills", 69);
    ai->defineConstant("amount-player2-kills", 70);
    ai->defineConstant("amount-player3-kills", 71);
    ai->defineConstant("amount-player4-kills", 72);
    ai->defineConstant("amount-player5-kills", 73);
    ai->defineConstant("amount-player6-kills", 74);
    ai->defineConstant("amount-player7-kills", 75);
    ai->defineConstant("amount-player8-kills", 76);
    ai->defineConstant("amount-convert-resistance", 77);
    ai->defineConstant("amount-trade-vig-rate", 78);
    ai->defineConstant("amount-stone-bonus", 79);
    ai->defineConstant("amount-queued-count", 80);
    ai->defineConstant("amount-training-count", 81);
    ai->defineConstant("amount-raider", 82);
    ai->defineConstant("amount-boarding-recharge-rate", 83);
    ai->defineConstant("amount-starting-villagers", 84);
    ai->defineConstant("amount-research-cost-mod", 85);
    ai->defineConstant("amount-research-time-mod", 86);
    ai->defineConstant("amount-convert-boats", 87);
    ai->defineConstant("amount-fish-trap-food", 88);
    ai->defineConstant("amount-heal-rate-modifier", 89);
    ai->defineConstant("amount-heal-range", 90);
    ai->defineConstant("amount-starting-food", 91);
    ai->defineConstant("amount-starting-wood", 92);
    ai->defineConstant("amount-starting-stone", 93);
    ai->defineConstant("amount-starting-gold", 94);
    ai->defineConstant("amount-raider-ability", 95);
    ai->defineConstant("amount-berserker-heal-timer", 96);
    ai->defineConstant("amount-dominant-sheep-control", 97);
    ai->defineConstant("amount-object-cost-summation", 98);
    ai->defineConstant("amount-research-cost-summation", 99);
    ai->defineConstant("amount-relic-income-summation", 100);
    ai->defineConstant("amount-trade-income-summation", 101);
    ai->defineConstant("amount-player1-tribute", 102);
    ai->defineConstant("amount-player2-tribute", 103);
    ai->defineConstant("amount-player3-tribute", 104);
    ai->defineConstant("amount-player4-tribute", 105);
    ai->defineConstant("amount-player5-tribute", 106);
    ai->defineConstant("amount-player6-tribute", 107);
    ai->defineConstant("amount-player7-tribute", 108);
    ai->defineConstant("amount-player8-tribute", 109);
    ai->defineConstant("amount-player1-kill-value", 110);
    ai->defineConstant("amount-player3-kill-value", 111);
    ai->defineConstant("amount-player4-kill-value", 112);
    ai->defineConstant("amount-player5-kill-value", 113);
    ai->defineConstant("amount-player2-kill-value", 114);
    ai->defineConstant("amount-player6-kill-value", 115);
    ai->defineConstant("amount-player7-kill-value", 116);
    ai->defineConstant("amount-player8-kill-value", 117);
    ai->defineConstant("amount-player1-razings", 118);
    ai->defineConstant("amount-player2-razings", 119);
    ai->defineConstant("amount-player3-razings", 120);
    ai->defineConstant("amount-player4-razings", 121);
    ai->defineConstant("amount-player5-razings", 122);
    ai->defineConstant("amount-player6-razings", 123);
    ai->defineConstant("amount-player7-razings", 124);
    ai->defineConstant("amount-player8-razings", 125);
    ai->defineConstant("amount-player1-razing-value", 126);
    ai->defineConstant("amount-player2-razing-value", 127);
    ai->defineConstant("amount-player3-razing-value", 128);
    ai->defineConstant("amount-player4-razing-value", 129);
    ai->defineConstant("amount-player5-razing-value", 130);
    ai->defineConstant("amount-player6-razing-value", 131);
    ai->defineConstant("amount-player7-razing-value", 132);
    ai->defineConstant("amount-player8-razing-value", 133);
    ai->defineConstant("amount-castle", 134);
    ai->defineConstant("amount-kills-by-player1", 136);
    ai->defineConstant("amount-kills-by-player2", 137);
    ai->defineConstant("amount-kills-by-player3", 138);
    ai->defineConstant("amount-kills-by-player4", 139);
    ai->defineConstant("amount-kills-by-player5", 140);
    ai->defineConstant("amount-kills-by-player6", 141);
    ai->defineConstant("amount-kills-by-player7", 142);
    ai->defineConstant("amount-kills-by-player8", 143);
    ai->defineConstant("amount-razings-by-player1", 144);
    ai->defineConstant("amount-razings-by-player2", 145);
    ai->defineConstant("amount-razings-by-player3", 146);
    ai->defineConstant("amount-razings-by-player4", 147);
    ai->defineConstant("amount-razings-by-player5", 148);
    ai->defineConstant("amount-razings-by-player6", 149);
    ai->defineConstant("amount-razings-by-player7", 150);
    ai->defineConstant("amount-razings-by-player8", 151);
    ai->defineConstant("amount-value-killed-by-others", 152);
    ai->defineConstant("amount-value-razed-by-others", 153);
    ai->defineConstant("amount-killed-by-others", 154);
    ai->defineConstant("amount-razed-by-others", 155);
    ai->defineConstant("amount-tribute-from-player1", 156);
    ai->defineConstant("amount-tribute-from-player3", 157);
    ai->defineConstant("amount-tribute-from-player4", 158);
    ai->defineConstant("amount-tribute-from-player5", 159);
    ai->defineConstant("amount-tribute-from-player2", 160);
    ai->defineConstant("amount-tribute-from-player6", 161);
    ai->defineConstant("amount-tribute-from-player7", 162);
    ai->defineConstant("amount-tribute-from-player8", 163);
    ai->defineConstant("amount-value-current-units", 164);
    ai->defineConstant("amount-value-current-buildings", 165);
    ai->defineConstant("amount-food-total", 166);
    ai->defineConstant("amount-wood-total", 167);
    ai->defineConstant("amount-stone-total", 168);
    ai->defineConstant("amount-gold-total", 169);
    ai->defineConstant("amount-total-value-of-kills", 170);
    ai->defineConstant("amount-total-tribute-received", 171);
    ai->defineConstant("amount-total-value-of-razings", 172);
    ai->defineConstant("amount-total-castles-built", 173);
    ai->defineConstant("amount-total-wonders-built", 174);
    ai->defineConstant("amount-tribute-score", 175);
    ai->defineConstant("amount-convert-min-adj", 176);
    ai->defineConstant("amount-convert-max-adj", 177);
    ai->defineConstant("amount-convert-resist-min-adj", 178);
    ai->defineConstant("amount-convert-resist-max-adj", 179);
    ai->defineConstant("amount-convert-building-min", 180);
    ai->defineConstant("amount-convert-building-max", 181);
    ai->defineConstant("amount-convert-building-chance", 182);
    ai->defineConstant("amount-spies", 183);
    ai->defineConstant("amount-value-wonders-castles", 184);
    ai->defineConstant("amount-food-score", 185);
    ai->defineConstant("amount-wood-score", 186);
    ai->defineConstant("amount-stone-score", 187);
    ai->defineConstant("amount-gold-score", 188);
    ai->defineConstant("amount-wood-bonus", 189);
    ai->defineConstant("amount-food-bonus", 190);
    ai->defineConstant("amount-relic-rate", 191);
    ai->defineConstant("amount-heresy", 192);
    ai->defineConstant("amount-theocracy", 193);
    ai->defineConstant("amount-crenellations", 194);
    ai->defineConstant("amount-construction-rate-mod", 195);
    ai->defineConstant("amount-hun-wonder-bonus", 196);
    ai->defineConstant("amount-spies-discount", 197);
    ai->FUN_004773c0("amount-houses", 51);
    ai->FUN_004773c0("amount-hit-points-killed", 68);
    ai->FUN_004773c0("amount-hit-points-razings", 135);
    ai->defineConstant("projectile-town-center", 0);
    ai->defineConstant("projectile-castle", 1);
    ai->defineConstant("projectile-watch-tower", 2);
    ai->defineConstant("projectile-bombard-tower", 3);
    ai->defineConstant("projectile-ship", 4);
    ai->defineConstant("projectile-siege", 5);
    ai->defineConstant("projectile-fortification", 6);
    ai->defineConstant("projectile-any", 7);
    ai->defineConstant("with-escrow", 0);
    ai->defineConstant("without-escrow", 1);
    ai->defineConstant("place-normal", 0);
    ai->defineConstant("place-forward", 1);
    ai->defineConstant("place-control", 2);
    ai->defineConstant("place-point", 3);
    ai->defineConstant("priority-offense", 0);
    ai->defineConstant("priority-defense", 1);
    ai->defineConstant("position-center", 0);
    ai->defineConstant("position-opposite", 1);
    ai->defineConstant("position-corner", 2);
    ai->defineConstant("position-enemy", 3);
    ai->defineConstant("position-border", 4);
    ai->defineConstant("position-mirror", 5);
    ai->defineConstant("position-flank", 6);
    ai->defineConstant("position-zero", 7);
    ai->defineConstant("position-map-size", 8);
    ai->defineConstant("position-self", 9);
    ai->defineConstant("position-target", 10);
    ai->defineConstant("position-focus", 11);
    ai->defineConstant("position-object", 12);
    ai->defineConstant("position-point", 13);
    ai->defineConstant("search-local", 1);
    ai->defineConstant("search-remote", 2);
    ai->defineConstant("action-default", 0);
    ai->defineConstant("action-move", 1);
    ai->defineConstant("action-patrol", 2);
    ai->defineConstant("action-guard", 3);
    ai->defineConstant("action-follow", 4);
    ai->defineConstant("action-stop", 5);
    ai->defineConstant("action-ground", 6);
    ai->defineConstant("action-garrison", 7);
    ai->defineConstant("action-delete", 8);
    ai->defineConstant("formation-line", 2);
    ai->defineConstant("formation-box", 4);
    ai->defineConstant("formation-stagger", 7);
    ai->defineConstant("formation-flank", 8);
    ai->defineConstant("cmdid-flag", 0);
    ai->defineConstant("cmdid-livestock-gaia", 1);
    ai->defineConstant("cmdid-civilian-building", 2);
    ai->defineConstant("cmdid-villager", 3);
    ai->defineConstant("cmdid-military", 4);
    ai->defineConstant("cmdid-trade", 5);
    ai->defineConstant("cmdid-monk", 6);
    ai->defineConstant("cmdid-transport", 7);
    ai->defineConstant("cmdid-relic", 8);
    ai->defineConstant("cmdid-unknown", 9);
    ai->defineConstant("cmdid-military-building", 10);
    ai->defineConstant("actionid-attack", 600);
    ai->defineConstant("actionid-defend", 601);
    ai->defineConstant("actionid-build", 602);
    ai->defineConstant("actionid-heal", 603);
    ai->defineConstant("actionid-convert", 604);
    ai->defineConstant("actionid-explore", 605);
    ai->defineConstant("actionid-stop", 606);
    ai->defineConstant("actionid-runaway", 607);
    ai->defineConstant("actionid-retreat", 608);
    ai->defineConstant("actionid-gather", 609);
    ai->defineConstant("actionid-move", 610);
    ai->defineConstant("actionid-patrol", 611);
    ai->defineConstant("actionid-follow", 612);
    ai->defineConstant("actionid-hunt", 613);
    ai->defineConstant("actionid-transport", 614);
    ai->defineConstant("actionid-trade", 615);
    ai->defineConstant("actionid-evade", 616);
    ai->defineConstant("actionid-enter", 617);
    ai->defineConstant("actionid-repair", 618);
    ai->defineConstant("actionid-train", 619);
    ai->defineConstant("actionid-research", 620);
    ai->defineConstant("actionid-unload", 621);
    ai->defineConstant("orderid-attack", 700);
    ai->defineConstant("orderid-defend", 701);
    ai->defineConstant("orderid-build", 702);
    ai->defineConstant("orderid-heal", 703);
    ai->defineConstant("orderid-convert", 704);
    ai->defineConstant("orderid-explore", 705);
    ai->defineConstant("orderid-stop", 706);
    ai->defineConstant("orderid-runaway", 707);
    ai->defineConstant("orderid-retreat", 708);
    ai->defineConstant("orderid-gather", 709);
    ai->defineConstant("orderid-move", 710);
    ai->defineConstant("orderid-patrol", 711);
    ai->defineConstant("orderid-follow", 712);
    ai->defineConstant("orderid-hunt", 713);
    ai->defineConstant("orderid-transport", 714);
    ai->defineConstant("orderid-trade", 715);
    ai->defineConstant("orderid-evade", 716);
    ai->defineConstant("orderid-enter", 717);
    ai->defineConstant("orderid-repair", 718);
    ai->defineConstant("orderid-train", 719);
    ai->defineConstant("orderid-research", 720);
    ai->defineConstant("orderid-unload", 721);
    ai->defineConstant("off-mainland", 0);
    ai->defineConstant("on-mainland", 1);
    ai->defineConstant("object-data-id", 0);
    ai->defineConstant("object-data-type", 1);
    ai->defineConstant("object-data-class", 2);
    ai->defineConstant("object-data-category", 3);
    ai->defineConstant("object-data-cmdid", 4);
    ai->defineConstant("object-data-action", 5);
    ai->defineConstant("object-data-order", 6);
    ai->defineConstant("object-data-target", 7);
    ai->defineConstant("object-data-point-x", 8);
    ai->defineConstant("object-data-point-y", 9);
    ai->defineConstant("object-data-hitpoints", 10);
    ai->defineConstant("object-data-maxhp", 11);
    ai->defineConstant("object-data-range", 12);
    ai->defineConstant("object-data-speed", 13);
    ai->defineConstant("object-data-dropsite", 14);
    ai->defineConstant("object-data-resource", 15);
    ai->defineConstant("object-data-carry", 16);
    ai->defineConstant("object-data-garrisoned", 17);
    ai->defineConstant("object-data-garrison-count", 18);
    ai->defineConstant("object-data-status", 19);
    ai->defineConstant("terrain-grass", 0);
    ai->defineConstant("terrain-grass2", 12);
    ai->defineConstant("terrain-grass3", 9);
    ai->defineConstant("terrain-grass-snow", 34);
    ai->defineConstant("terrain-grass-old", 16);
    ai->defineConstant("terrain-water", 1);
    ai->defineConstant("terrain-water-deep", 22);
    ai->defineConstant("terrain-water-medium", 23);
    ai->defineConstant("terrain-water-bridge", 28);
    ai->defineConstant("terrain-water-old", 15);
    ai->defineConstant("terrain-water-beach", 2);
    ai->defineConstant("terrain-shallows", 4);
    ai->defineConstant("terrain-ice", 26);
    ai->defineConstant("terrain-ice2", 35);
    ai->defineConstant("terrain-ice-beach", 37);
    ai->defineConstant("terrain-desert", 14);
    ai->defineConstant("terrain-dirt", 6);
    ai->defineConstant("terrain-dirt2", 11);
    ai->defineConstant("terrain-dirt3", 3);
    ai->defineConstant("terrain-dirt-snow", 33);
    ai->defineConstant("terrain-farm", 7);
    ai->defineConstant("terrain-farm1", 29);
    ai->defineConstant("terrain-farm2", 30);
    ai->defineConstant("terrain-farm3", 31);
    ai->defineConstant("terrain-farm-dead", 8);
    ai->defineConstant("terrain-forest", 10);
    ai->defineConstant("terrain-forest-bamboo", 18);
    ai->defineConstant("terrain-forest-jungle", 17);
    ai->defineConstant("terrain-forest-oak", 20);
    ai->defineConstant("terrain-forest-palm", 13);
    ai->defineConstant("terrain-forest-pine", 19);
    ai->defineConstant("terrain-forest-snow", 21);
    ai->defineConstant("terrain-foundation", 27);
    ai->defineConstant("terrain-foundation-snow", 36);
    ai->defineConstant("terrain-koh", 40);
    ai->defineConstant("terrain-leaves", 5);
    ai->defineConstant("terrain-road", 24);
    ai->defineConstant("terrain-road-broken", 25);
    ai->defineConstant("terrain-road-snow", 38);
    ai->defineConstant("terrain-road-fungus", 39);
    ai->defineConstant("terrain-snow", 32);
    ai->defineConstant("terrain-unknown", 41);
    ai->defineConstant("sort-targets", 0);
    ai->defineConstant("sort-random", 1);
    ai->defineConstant("sort-distance", 2);
    ai->defineConstant("sort-hitpoints", 3);
    ai->defineConstant("sort-range", 4);
    ai->defineConstant("find-attacker", 0);
    ai->defineConstant("find-random", 1);
    ai->defineConstant("find-closest", 2);
    ai->defineConstant("find-ordered", 3);
    ai->defineConstant("scout-center", 0);
    ai->defineConstant("scout-opposite", 1);
    ai->defineConstant("scout-corner", 2);
    ai->defineConstant("scout-enemy", 3);
    ai->defineConstant("scout-border", 4);
    ai->defineConstant("scout-mirror", 5);
    ai->defineConstant("scout-flank", 6);
    ai->defineConstant("ally", 0);
    ai->defineConstant("neutral", 1);
    ai->defineConstant("enemy", 3);
    ai->defineConstant("any", 2);
    ai->defineConstant("hunting", 4);
    ai->defineConstant("boar-hunting", 5);
    ai->defineConstant("deer-hunting", 6);
    ai->defineConstant("live-boar", 7);
    ai->defineConstant("monk-set", -256);
    ai->defineConstant("trebuchet-set", -257);
    ai->defineConstant("huskarl-set", -278);
    ai->defineConstant("tarkan-set", -264);
    ai->defineConstant("villager-hunter", -255);
    ai->defineConstant("sn-enable-new-building-system", 242);
    ai->defineConstant("sn-percent-building-cancellation", 243);
    ai->defineConstant("sn-enable-boar-hunting", 244);
    ai->defineConstant("sn-minimum-number-hunters", 245);
    ai->defineConstant("sn-object-repair-level", 246);
    ai->defineConstant("sn-enable-patrol-attack", 247);
    ai->defineConstant("sn-dropsite-separation-distance", 248);
    ai->defineConstant("sn-target-player-number", 249);
    ai->defineConstant("sn-safe-town-size", 250);
    ai->defineConstant("sn-focus-player-number", 251);
    ai->defineConstant("sn-minimum-boar-lure-group-size", 252);
    ai->defineConstant("sn-preferred-mill-placement", 253);
    ai->defineConstant("sn-enable-offensive-priority", 254);
    ai->defineConstant("sn-building-targeting-mode", 255);
    ai->defineConstant("sn-home-exploration-time", 256);
    ai->defineConstant("sn-number-civilian-militia", 257);
    ai->defineConstant("sn-allow-civilian-offense", 258);
    ai->defineConstant("sn-preferred-trade-distance", 259);
    ai->defineConstant("sn-lumber-camp-max-distance", 260);
    ai->defineConstant("sn-mining-camp-max-distance", 261);
    ai->defineConstant("sn-wall-targeting-mode", 262);
    ai->defineConstant("sn-livestock-to-town-center", 263);
    ai->defineConstant("sn-enable-training-queue", 264);
    ai->defineConstant("sn-ignore-tower-elevation", 265);
    ai->defineConstant("sn-town-center-placement", 266);
    ai->defineConstant("sn-disable-tower-priority", 267);
    ai->defineConstant("sn-placement-zone-size", 268);
    ai->defineConstant("sn-placement-fail-delta", 269);
    ai->defineConstant("sn-placement-to-center", 270);
    ai->defineConstant("sn-disable-attack-groups", 271);
    ai->defineConstant("sn-allow-adjacent-dropsites", 272);
    ai->defineConstant("sn-defer-dropsite-update", 273);
    ai->defineConstant("sn-maximum-garrison-fill", 274);
    ai->defineConstant("sn-number-garrison-units", 275);
    ai->defineConstant("sn-filter-under-attack", 276);
    ai->defineConstant("sn-disable-defend-groups", 277);
    ai->defineConstant("sn-dock-placement-mode", 278);
    ai->defineConstant("sn-dock-proximity-factor", 279);
    ai->defineConstant("sn-dock-avoidance-factor", 280);
    ai->defineConstant("sn-dock-training-filter", 281);
    ai->defineConstant("sn-free-siege-targeting", 282);
    ai->defineConstant("sn-warship-targeting-mode", 283);
    ai->defineConstant("sn-disable-sighted-response-cap", 284);
    ai->defineConstant("sn-disable-builder-assistance", 285);
    ai->defineConstant("sn-local-targeting-mode", 286);
    ai->defineConstant("sn-livestock-defend-priority", 287);
    ai->defineConstant("sn-number-tasked-units", 288);
    ai->defineConstant("sn-minimum-tasked-units", 289);
    ai->defineConstant("sn-maximum-tasked-units", 290);
    ai->defineConstant("sn-ttkfactor-scalar", 291);
    ai->defineFact("up-allied-goal", 1, 4, (AIFactFunction)factUpAlliedGoal);
    ai->defineFact("up-allied-resource-amount", 1, 4, (AIFactFunction)factUpAlliedResourceAmount);
    ai->defineFact("up-allied-resource-percent", 1, 4, (AIFactFunction)factUpAlliedResourcePercent);
    ai->defineFact("up-allied-sn", 1, 4, (AIFactFunction)factUpAlliedSn);
    ai->defineFact("up-compare-goal", 1, 3, (AIFactFunction)factUpCompareGoal);
    ai->defineFact("up-compare-const", 1, 3, (AIFactFunction)factUpCompareConst);
    ai->defineFact("up-pending-objects", 1, 4, (AIFactFunction)factUpPendingObjects);
    ai->defineFact("up-remaining-boar-amount", 1, 2, (AIFactFunction)factUpRemainingBoarAmount);
    ai->defineFact("up-research-status", 1, 4, (AIFactFunction)factUpResearchStatus);
    ai->defineFact("up-timer-status", 1, 3, (AIFactFunction)factUpTimerStatus);
    ai->defineFact("up-can-build", 1, 3, (AIFactFunction)factUpCanBuild);

}

// 0x43eb40 (the linker's one body for functions that return 1)
int FUN_0043eb40()
{
    return 1;
}

// 0x439d50 (the linker's one body for functions that return 0)
int FUN_00439d50()
{
    return 0;
}

// 0x43eb40, 0x439d50 again: the facts trace-fact and players-achievements,
// with the arguments they are called with.
int FUN_0043eb40(int)
{
    return 1;
}

int FUN_00439d50(int, int, int, int)
{
    return 0;
}

// 0x4f9430
void setAIFactPlayer(WorldPlayer *player)
{
    g_aiFactPlayer = player;
    TribeMainDecisionAIModule *ai = player->m_ai;
    g_aiFactBuildAI = &ai->m_buildAI;
    g_aiFactInformationAI = &ai->m_informationAI;
    g_aiFactTacticalAI = &ai->m_tacticalAI;
    for (int i = 0; i < 11; i++) {
        g_aiFactCache[i].m_player = -1;
        g_aiFactCache[i].m_rule = -1;
    }
}

// 0x4f9490
int getAISignal(int signal)
{
    return g_aiSignals[signal];
}

// 0x4f94a0
void sendAITaunt(int from, int to, int taunt)
{
    if ((unsigned int)(taunt - 1) <= 0xff)
        g_aiTaunts[to - 1][taunt - 1] |= 1 << (from - 1);
}

// 0x4f94d0
void sendAIEvent(int event)
{
    g_aiEvents[event] = 1;
}

// 0x4f94f0
// up-allied-goal: a goal of an ally's AI (a computer's) compared.
int factUpAlliedGoal(int player, int goal, int op, int value)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact3(player, factUpAlliedGoal, goal, op, value);
    if (player > 0 && player < (int)g_aiWorld->m_players.size()) {
        WorldPlayer *ally = g_aiWorld->m_players[player].get();
        if (ally != NULL && ally->m_ai != NULL)
            return compareAIFactValues(op, aiPlayerOperandValue(2, goal, ally), value, 1, 1);
    }
    return 0;
}

// 0x4f9570
// up-allied-resource-amount: a player's attribute (below 196).
// 0.935: the calls, tests and pushes are the executable's in its order;
// the executable loads the attribute's argument into a register on entry
// (and pushes it from there for the players' set) where this build reads
// it from the stack at each use (layout only).
int factUpAlliedResourceAmount(int player, int resource, int op, int value)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact3(player, factUpAlliedResourceAmount, resource, op, value);
    unsigned int attribute = resource;
    if (player > 0 && player < (int)g_aiWorld->m_players.size()) {
        WorldPlayer *other = g_aiWorld->m_players[player].get();
        if (other != NULL && attribute <= 195)
            return compareAIFactValues(op, (int)other->m_attributes[attribute], value, 1, 1);
    }
    return 0;
}

// 0x4f95f0
// up-allied-resource-percent: a player's attribute (below 196) times 100.
// 0.938: as up-allied-resource-amount's (0x4f9570), the executable loads
// the attribute's argument into a saved register on entry where this
// build reads it from the stack at each use (the copy taken before the
// players' set too: no change); calls, tests and pushes are the same in
// order (layout only).
int factUpAlliedResourcePercent(int player, int resource, int op, int value)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact3(player, factUpAlliedResourcePercent, resource, op, value);
    unsigned int attribute = resource;
    if (player > 0 && player < (int)g_aiWorld->m_players.size()) {
        WorldPlayer *other = g_aiWorld->m_players[player].get();
        if (other != NULL && attribute <= 195)
            return compareAIFactValues(op, (int)(other->m_attributes[attribute] * 100.0f), value, 1, 1);
    }
    return 0;
}

// 0x4f9680
// up-allied-sn: a strategic number of an ally's AI (a computer's) compared.
int factUpAlliedSn(int player, int number, int op, int value)
{
    if (player >= -207 && player <= -101)
        return aiPlayerSetFact3(player, factUpAlliedSn, number, op, value);
    if (player > 0 && player < (int)g_aiWorld->m_players.size()) {
        WorldPlayer *ally = g_aiWorld->m_players[player].get();
        if (ally != NULL && ally->m_ai != NULL)
            return compareAIFactValues(op, aiPlayerOperandValue(1, number, ally), value, 1, 1);
    }
    return 0;
}

// 0x4f9700
// up-can-build: can-build of a type (an operand of a kind), its
// with-escrow form when a goal is given and is 0.
int factUpCanBuild(int escrowGoal, int kind, int type)
{
    type = aiActionOperandValue(kind, type);
    if (escrowGoal == 0 || aiActionOperandValue(2, escrowGoal) != 0)
        return factCanBuild(type);
    return factCanBuildWithEscrow(type);
}

// 0x4f9750
// up-compare-const: a value compared with a second taken by the
// operator's kind.
int factUpCompareConst(int a, int op, int value)
{
    return compareAIFactValues(op, aiActionOperandValue(0, a), value, 1, 0);
}

// 0x4f9780
// The UserPatch's comparisons take their second value by the operator's
// kind (c:, s: or g:).
int factUpCompareGoal(int goal, int op, int value)
{
    return compareAIFactValues(op, aiActionOperandValue(2, goal), value, 1, 0);
}

// 0x4f97b0
// up-pending-objects: the objects of a type (an operand of a kind; or of
// a group of types, -299 to -245, -399 and -398) under way.
int factUpPendingObjects(int kind, int type, int op, int value)
{
    type = aiActionOperandValue(kind, type);
    if ((unsigned int)(type + 299) > 54 && (unsigned int)(type + 399) > 1)
        return compareAIFactValues(op, aiPendingObjectCount(type), value, 0, 1);
    int count = 0;
    for (int t = g_aiFactInformationAI->getGroupFirstType(type); t != -1; t = g_aiFactInformationAI->getGroupNextType(t))
        count += aiPendingObjectCount(t);
    return compareAIFactValues(op, count, value, 0, 1);
}

// 0x4f9850
// up-remaining-boar-amount: false without a boar being hunted.
int factUpRemainingBoarAmount(int op, int value)
{
    int amount = g_aiFactInformationAI->getRemainingBoarAmount();
    if (amount != -1 && compareAIFactValues(op, amount, value, 1, 1))
        return 1;
    return 0;
}

// 0x4f9890
// up-research-status: a technology's state (an operand of a kind; 0 for
// one out of range).
int factUpResearchStatus(int kind, int tech, int op, int value)
{
    unsigned char status = g_aiFactPlayer->getTechState((short)aiActionOperandValue(kind, tech));
    if (status == 0xff)
        status = 0;
    return compareAIFactValues(op, status, value, 0, 1);
}

// 0x4f98d0
int factUpTimerStatus(int timer, int op, int value)
{
    int state = g_aiTimers->getTimerState(g_aiFactPlayer->m_index, timer);
    return compareAIFactValues(op, state, value, 1, 0);
}

// 0x4f9910
// The scripts' globals into a saved game: the two versions (the second
// first), the game's settings, the timers, the shared goals, the signals,
// the events and the taunts (a byte at a time).
Result AIScriptGlobals::save(Stream *outfile)
{
    RESULT_CHECK(outfile->Write(&g_aiScriptVersion2, 4));
    RESULT_CHECK(outfile->Write(&g_aiScriptVersion, 4));
    RESULT_CHECK(outfile->Write(&g_aiDeathMatch, 4));
    RESULT_CHECK(outfile->Write(&g_aiRegicide, 4));
    RESULT_CHECK(outfile->Write(&g_aiMapSize, 4));
    RESULT_CHECK(outfile->Write(&g_aiMapType, 4));
    RESULT_CHECK(outfile->Write(&g_aiResourceLevel, 4));
    RESULT_CHECK(outfile->Write(&g_aiStartingAge, 4));
    RESULT_CHECK(outfile->Write(&g_aiEndingAge, 4));
    RESULT_CHECK(outfile->Write(&g_aiCheatsEnabled, 4));
    RESULT_CHECK(outfile->Write(&g_aiDifficulty, 4));
    RESULT_CHECK(g_aiTimers->save(outfile));
    for (int *goal = g_aiSharedGoals; goal < g_aiSharedGoals + 0x100; goal++)
        RESULT_CHECK(outfile->Write(goal, 4));
    for (int *signal = g_aiSignals; signal < g_aiSignals + 0x100; signal++)
        RESULT_CHECK(outfile->Write(signal, 4));
    for (int *event = g_aiEvents; event < g_aiEvents + 0x100; event++)
        RESULT_CHECK(outfile->Write(event, 4));
    for (unsigned char(*taunts)[0x100] = g_aiTaunts; taunts < g_aiTaunts + 8; taunts++) {
        for (int i = 0; i < 0x100; i++)
            RESULT_CHECK(outfile->Write(&(*taunts)[i], 1));
    }
    return Result("", 0);
}

// 0x4f9f60
short aiFinishedObjectCount(WorldPlayer *player, int type)
{
    if (player != NULL) {
        unsigned short farms = 0;
        if (type == 50)
            farms = aiObjectCount(player, 1187);
        switch (aiObjectTypeKind(type)) {
        case 0:
            return player->m_finishedMasterCounts[type] + farms;
        case 1:
            return player->m_finishedClassCounts[type - 900];
        case 2:
            return player->m_finishedMasterCounts[type];
        }
    }
    return 0;
}

// 0x4f9fe0
short aiObjectCount(WorldPlayer *player, int type)
{
    unsigned short farms = 0;
    if (type == 50)
        farms = aiObjectCount(player, 1187);
    if (player != NULL) {
        switch (aiObjectTypeKind(type)) {
        case 0:
            return player->m_masterCounts[type] + farms;
        case 1:
            return player->m_classCounts[type - 900];
        case 2:
            return player->m_masterCounts[type];
        }
    }
    return 0;
}

// 0x4fa060
int aiObjectTypeKind(int type)
{
    if (type >= 0 && type < 900)
        return 0;
    if (type >= 900 && type < 1000)
        return 1;
    return 2;
}
