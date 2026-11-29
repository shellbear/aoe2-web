// taiactns.cpp: the actions of the AI scripts (taiactns.h).
//
// Original path: game/ai/taiactns.cpp (source anchors from 0x4e62a0). The
// file runs to 0x4ea45f; the stretch in front of it from about 0x4e3280
// (the fact values 0x4e3e90 and its lambdas, the build helper 0x4e3bd0,
// the UserPatch operators' helpers) reads its globals and is taken as its
// start. Written: the actions' tables (0x4e7a60, 0x4e8100), the fact values
// and the helpers named, the players' sets (0x4e4d00, 0x4e4e30, 0x4e6080 to
// 0x4e62a0, 0x4e5340 and 0x4e5880 with two and three values), the chat's
// recipients (0x4e3d10, 0x4e3dd0, 0x4e4b30), and every action. The
// lambdas of the any- sets' facts that are not reconstructed yet lie at
// their actions' addresses' comments.

// game/world.h first, as game/world.cpp does.
#include "game/world.h"
#include "game/ai/taiactns.h"

#include "Decomp/Placeholders.h"
#include "game/ai/aiexpert.h"
#include "game/ai/ailog.h"
#include "game/ai/taimdmd.h"
#include "game/ai/taiscript.h"
#include "game/world/worldplayer.h"
#include "game/baseworld.h"
#include "game/ai/aitimer.h"
#include "game/ai/taibldmd.h"
#include "game/ai/taiinfmd.h"
#include "game/ai/taitacmd.h"
#include "game/basegame.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/game.h"
#include "game/settings/gameoptionsplayer.h"
#include "engine/strings/strings.h"
#include "engine/core/strformat.h"
#include "engine/localization/localizationmanager.h"
#include "tchat.h"
#include "game/dlc/civilization.h"
#include "m_s_obj.h"
#include "obj_list.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "tcommand.h"
#include "techtree.h"
#include "victoryconditions.h"

#include <float.h>
#include <math.h>

#include <stddef.h>

World *g_aiActionWorld;
AIExpert *g_aiActionExpert;
// The executable's facts and actions call the base's
// isMasterAvailable (WorldPlayerBase's, 0x74f3b0: a wall's or gate's head
// unit, the master 0x26d), not WorldPlayer's (0x744fc0, which the build
// AI's 0x4eb4fc alone calls): every call here names the base's.
WorldPlayer *g_aiActionPlayer;
TribeBuildAIModule *g_aiActionBuildAI;
TribeInformationAIModule *g_aiActionInformationAI;
TribeTacticalAIModule *g_aiActionTacticalAI;
int g_aiActionUnk;
char g_aiChatText[0x100];

// The scripts' sets of players (any-ally -101 ... every-human -204, to
// -207), lines of units (-299 to -245) and of buildings (-399, -398).
inline bool isAIPlayerSet(int player)
{
    return player < -100 && player > -208;
}
inline bool isAIUnitLine(int type)
{
    return type < -244 && type > -300;
}
inline bool isAIBuildingLine(int type)
{
    return type < -397 && type > -400;
}

// The formatting into a buffer the executable inlines, with a size of
// 0x1000 whatever the buffer's (as world.cpp's).
static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, 0x1000, format, 1, arguments);
}

static inline unsigned int formatText(char *buffer, unsigned int size, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, size, format, 1, arguments);
}

// 0x4e3bd0
// build and build-forward: a building of a type (or of a group of gates),
// unless the player's nomad lock holds (but for a town centre) or a
// building was asked for in this pass already (0xadc6f0, set here
// whatever follows), or the type is one of a few (72, 117, 155, the walls'
// 487, the group -399); it must be available and affordable; the build AI
// is given the first type of its group when the type has one.
static void buildObject(int type, int forward)
{
    if (type != 109 && g_aiActionPlayer->m_cpNomadTcBuildLock != 0)
        return;
    if (g_aiActionUnk != 0)
        return;
    g_aiActionUnk = 1;
    if (type == 72 || type == 117 || type == 155 || type == 487 || type == -399)
        return;
    if (type < -397 && type > -400) {
        type = g_aiActionInformationAI->getLatestOfGroup(type);
        if (type == -1)
            return;
    } else if (!g_aiActionPlayer->WorldPlayerBase::isMasterAvailable(type)) {
        return;
    }
    if (!g_aiActionPlayer->canAfford((short)type, NULL, 1.0f, 1, 1, 1))
        return;
    int group = g_aiActionInformationAI->getTypeGroup(type);
    if (group != -1)
        type = g_aiActionInformationAI->getGroupFirstType(group);
    g_aiActionBuildAI->addBuilding(type, forward);
}

// 0x4e3cc0
int aiMathOperandKind(int op)
{
    switch (op) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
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
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
        return 2;
    }
    return 0;
}

// 0x4e3d10
AIChatRecipients getAIAllyChatRecipients()
{
    AIChatRecipients recipients;
    for (unsigned int i = 1; i < 9; i++) {
        WorldPlayerIndexIncludingGaia index = g_game->getWorldPlayerIndex(CommPlayerIndexIncludingGaia(i));
        if (index.m_value == 0 || g_nullWorldPlayerIndex.m_value == index.m_value)
            continue;
        WorldPlayer *player = g_aiActionWorld->m_players[index.m_value].get();
        if (g_aiActionPlayer->getRelation(index) == 0
            && player->getRelation(WorldPlayerIndexIncludingGaia(g_aiActionPlayer->m_index)) == 0
            && g_aiActionPlayer->m_alliedVictory == 1 && player->m_alliedVictory == 1)
            recipients.m_players[i] = true;
    }
    return recipients;
}

// 0x4e3dd0
AIChatRecipients getAIEnemyChatRecipients()
{
    AIChatRecipients recipients;
    for (unsigned int i = 1; i < 9; i++) {
        WorldPlayerIndexIncludingGaia index = g_game->getWorldPlayerIndex(CommPlayerIndexIncludingGaia(i));
        if (index.m_value == 0 || g_nullWorldPlayerIndex.m_value == index.m_value)
            continue;
        WorldPlayer *player = g_aiActionWorld->m_players[index.m_value].get();
        if (g_aiActionPlayer->getRelation(index) == 0 && player->getRelationWith(g_aiActionPlayer) == 0
            && g_aiActionPlayer->m_alliedVictory == 1 && player->m_alliedVictory == 1)
            continue;
        recipients.m_players[i] = true;
    }
    return recipients;
}

// 0x4e3e90, 0x4e3ac0 (lambda), 0x4e38c0 (lambda), 0x4e32a0 (lambda), 0x4e3280 (lambda)
// The last is the compiler's function-pointer copy of the lambda 0x4e3ac0,
// its body expanded in it (0.923, scored against the lambda);
// the other's copy (at 0x4e3280) only calls 0x4e38c0 (0.235: this build
// expands that lambda's 130 instructions in its copy as well; the
// compiler's choice, no source form).
// 0.924: the cases, calls, tests and stores are the executable's in its
// order. The executable tests each range of arguments (a set of players, a
// line of units or of buildings, an attribute's number) with two
// comparisons where this build makes one unsigned range test (two
// attempts: as expressions and through inline helpers; also helpers
// returning early on the first bound gave the same fold, 0.924, and lowered
// the actions using them), and it trims the
// jump table's last empty cases (46 to 49).
// Both call the out-of-line copy of ManagedArray<int>::operator[] (0x4d87d0)
// in the intruders' loops (checked). Lever el: fact 44's bound is read
// once (0.927).
int getAIFactValue(int fact, int parameter)
{
    int value = -1;
    switch (fact) {
    case 0: // game-time, in seconds (the world's time is unsigned)
        return (unsigned int)g_aiActionWorld->m_worldTime / 1000;
    case 1:
        return (int)g_aiActionPlayer->m_attributes[32];
    case 2:
        return (int)(g_aiActionPlayer->m_attributes[32]
                     - (g_aiActionPlayer->m_attributes[11] + g_aiActionPlayer->m_attributes[4]));
    case 3:
        return (int)g_aiActionPlayer->m_attributes[4];
    case 4: // idle-farm-count: the farms less the farmers (259 and 214)
        return aiFinishedObjectCount(g_aiActionPlayer, 50) - aiObjectCount(g_aiActionPlayer, 259)
               - aiObjectCount(g_aiActionPlayer, 214);
    case 5:
        return (int)g_aiActionPlayer->m_attributes[0];
    case 6:
        return (int)g_aiActionPlayer->m_attributes[1];
    case 7:
        return (int)g_aiActionPlayer->m_attributes[2];
    case 8:
        return (int)g_aiActionPlayer->m_attributes[3];
    case 9:
        return (int)g_aiActionPlayer->getEscrow(parameter);
    case 10:
        return g_aiActionPlayer->getMarketPrice(parameter, 1);
    case 11:
        return g_aiActionPlayer->getMarketPrice(parameter, 2);
    case 12: // the nearest distances of the information AI's resources
        if (parameter == 0)
            return g_aiActionInformationAI->m_nearestResourceDistances[0];
        if (parameter == 3)
            return g_aiActionInformationAI->m_nearestResourceDistances[3];
        if (parameter == 2)
            return g_aiActionInformationAI->m_nearestResourceDistances[2];
        if (parameter == 1)
            return g_aiActionInformationAI->m_nearestResourceDistances[1];
        if (parameter == 4)
            return g_aiActionInformationAI->getNearestFoodDistance(1);
        if (parameter == 5)
            return g_aiActionInformationAI->getNearestFoodDistance(2);
        if (parameter == 6)
            return g_aiActionInformationAI->getNearestFoodDistance(0);
        if (parameter == 7)
            return g_aiActionInformationAI->m_nearestResourceDistances[7];
        break;
    case 13:
        return g_aiActionTacticalAI->getSoldierCount();
    case 14:
        return g_aiActionTacticalAI->getGroupKind100MemberCount();
    case 15:
        return g_aiActionTacticalAI->getSoldierCount() - g_aiActionTacticalAI->getGroupKind100MemberCount();
    case 16:
        return aiObjectCount(g_aiActionPlayer, 922);
    case 17:
        return g_aiActionTacticalAI->getGroupKind102MemberCount();
    case 18:
        return g_aiActionTacticalAI->getBoatCount() - g_aiActionTacticalAI->getGroupKind102MemberCount();
    case 19: // the age
        return (int)g_aiActionPlayer->m_attributes[6];
    case 20:
        return g_aiActionPlayer->m_victoryConditions->getScore();
    case 21:
        return g_aiActionPlayer->m_civilization.pointer->m_id;
    case 22:
        return g_aiActionPlayer->m_index;
    case 23: { // whether a player (or every player of a set) still plays
        auto inGame = [](int player, int *result) {
            if (player < (int)g_aiActionWorld->m_players.size() && player >= 0
                && g_aiActionWorld->m_players[player].get() != NULL)
                *result = g_aiActionWorld->m_players[player]->m_gameStatus == 0;
            else
                *result = 0;
        };
        if (isAIPlayerSet(parameter))
            forAIPlayerSet(parameter, inGame, &value);
        else
            inGame(parameter, &value);
        return value;
    }
    case 24:
        return g_aiActionPlayer->m_finishedUnitCount;
    case 25: // unit-type-count: the finished ones (83, the villagers' class 4)
        value = 0;
        if (parameter == 83)
            return g_aiActionPlayer->m_finishedClassCounts[4];
        if (isAIUnitLine(parameter)) {
            for (int type = g_aiActionInformationAI->getGroupFirstType(parameter); type != -1;
                 type = g_aiActionInformationAI->getGroupNextType(type))
                value += aiFinishedObjectCount(g_aiActionPlayer, type);
            return value;
        }
        return aiFinishedObjectCount(g_aiActionPlayer, parameter);
    case 26: // unit-type-count-total: with those in the buildings' queues
        value = 0;
        if (parameter == 83)
            return g_aiActionPlayer->m_finishedClassCounts[4];
        if (isAIUnitLine(parameter)) {
            for (int type = g_aiActionInformationAI->getGroupFirstType(parameter); type != -1;
                 type = g_aiActionInformationAI->getGroupNextType(type)) {
                value += aiFinishedObjectCount(g_aiActionPlayer, type);
                for (int i = 0; i < g_aiActionPlayer->m_objects->m_count; i++) {
                    TRIBE_Building_Object *building = (TRIBE_Building_Object *)g_aiActionPlayer->m_objects->m_list[i];
                    if (building->m_master->m_objectClass == 3 && building->m_queueCount > 0
                        && building->m_trainingQueue->m_master == type)
                        value += building->m_queueCount;
                }
            }
            return value;
        }
        value = aiFinishedObjectCount(g_aiActionPlayer, parameter);
        for (int i = 0; i < g_aiActionPlayer->m_objects->m_count; i++) {
            TRIBE_Building_Object *building = (TRIBE_Building_Object *)g_aiActionPlayer->m_objects->m_list[i];
            if (building->m_master->m_objectClass == 3 && building->m_queueCount > 0
                && building->m_trainingQueue->m_master == parameter)
                value += building->m_queueCount;
        }
        break;
    case 27:
        return aiObjectCount(g_aiActionPlayer, 903);
    case 28: // building-type-count
        if (parameter == 487)
            return g_aiActionPlayer->m_finishedClassCounts[39];
        if (isAIBuildingLine(parameter)) {
            value = 0;
            for (int type = g_aiActionInformationAI->getGroupFirstType(parameter); type != -1;
                 type = g_aiActionInformationAI->getGroupNextType(type))
                value += aiFinishedObjectCount(g_aiActionPlayer, type);
            return value;
        }
        return aiFinishedObjectCount(g_aiActionPlayer, parameter);
    case 29: { // building-type-count-total
        if (parameter == 487)
            return g_aiActionPlayer->m_classCounts[39];
        if (isAIBuildingLine(parameter)) {
            value = 0;
            for (int type = g_aiActionInformationAI->getGroupFirstType(parameter); type != -1;
                 type = g_aiActionInformationAI->getGroupNextType(type)) {
                int finished = aiFinishedObjectCount(g_aiActionPlayer, type);
                int building = aiObjectCount(g_aiActionPlayer, type) - finished;
                if (building <= g_aiActionBuildAI->getPlacedCount(type))
                    building = g_aiActionBuildAI->getPlacedCount(type);
                value += building + finished;
            }
            return value;
        }
        int count = aiFinishedObjectCount(g_aiActionPlayer, parameter);
        int building = aiObjectCount(g_aiActionPlayer, parameter) - count;
        if (building <= g_aiActionBuildAI->getPlacedCount(parameter))
            building = g_aiActionBuildAI->getPlacedCount(parameter);
        return count + building;
    }
    case 30: // population
        return (int)g_aiActionPlayer->m_attributes[11];
    case 31:
        return (int)g_aiActionPlayer->m_attributes[40];
    case 32:
        return (int)g_aiActionPlayer->m_attributes[37];
    case 33: // the script's random number
        return g_aiActionInformationAI->m_randomNumber;
    case 34: // an attribute
        if (parameter >= 0 && parameter < 198)
            return (int)g_aiActionPlayer->m_attributes[parameter];
        break;
    case 35: { // the distance to the nearest other player's town centre
        // TODO(decomp): the player given is not used, and the nearest
        // distance is kept as the x distance's twice over, as in the
        // executable.
        auto nearestTown = [](int, int *result) {
            int x = g_aiActionPlayer->getTownCenterX();
            int y = g_aiActionPlayer->getTownCenterY();
            float nearest = FLT_MAX;
            bool found = false;
            for (std::vector<std::shared_ptr<WorldPlayer>>::iterator it = g_aiActionWorld->m_players.begin();
                 it != g_aiActionWorld->m_players.end(); ++it) {
                WorldPlayer *other = it->get();
                if (other == g_aiActionPlayer)
                    continue;
                RGE_Static_Object *town = other->m_objects->findByGroup(3, (float)x, (float)y, 0, 2, NULL);
                if (town != NULL && nearest > sqrt(pow(x - town->m_x, 2.0f) + pow(y - town->m_y, 2.0f))) {
                    nearest = sqrt(pow(x - town->m_x, 2.0f) + pow(x - town->m_x, 2.0f));
                    found = true;
                }
            }
            if (found)
                *result = (int)nearest;
            else
                *result = -1;
        };
        if (isAIPlayerSet(parameter))
            forAIPlayerSet(parameter, nearestTown, &value);
        else
            nearestTown(parameter, &value);
        return value;
    }
    case 38: // an attribute as a percentage
        if (parameter >= 0 && parameter < 198)
            return (int)(g_aiActionPlayer->m_attributes[parameter] * 100.0f);
        break;
    case 39:
        return g_aiActionInformationAI->m_intruderBuildings.m_count > 0;
    case 40:
        return g_aiActionInformationAI->m_intruderUnits.m_count > 0;
    case 41:
        return g_aiActionInformationAI->m_intruderCivilians.m_count > 0;
    case 42: // the world's players
        return g_aiActionWorld->m_players.size();
    case 43:
        return g_aiActionTacticalAI->getStrategicNumber(38);
    case 44: // of the enemy buildings in the town, those of a master
        if (g_aiActionPlayer->m_ai != NULL) {
            value = 0;
            for (int i = 0, iCount = g_aiActionInformationAI->m_intruderBuildings.m_count; i < iCount; i++) {
                RGE_Static_Object *object = g_aiActionWorld->getObject(g_aiActionInformationAI->m_intruderBuildings[i]);
                if (object->m_master->m_id == parameter)
                    value++;
            }
        }
        break;
    case 45: // of the enemy units in the town, those whose master 0x504780 gives
        if (g_aiActionPlayer->m_ai != NULL && parameter != -1) {
            value = 0;
            for (int i = 0; i < g_aiActionInformationAI->m_intruderUnits.m_count; i++) {
                RGE_Static_Object *object = g_aiActionWorld->getObject(g_aiActionInformationAI->m_intruderUnits[i]);
                if (g_aiActionInformationAI->getTypeGroup(object->m_master->m_id) == parameter)
                    value++;
            }
        }
        break;
    case 36:
    case 37:
    case 46:
    case 47:
    case 48:
    case 49:
        break;
    }
    return value;
}

// 0x4e4b30
// 0.935: the executable tests the player in its argument's slot each
// time (registers only).
AIChatRecipients getAIPlayerChatRecipients(WorldPlayerIndexIncludingGaia player)
{
    AIChatRecipients recipients;
    for (unsigned int i = 1; i < 9; i++) {
        if (player.m_value != 0) {
            WorldPlayerIndexIncludingGaia index = g_game->getWorldPlayerIndex(CommPlayerIndexIncludingGaia(i));
            if (player == index)
                recipients.m_players[i] = true;
        }
    }
    return recipients;
}

// 0x4e4ba0
int aiMathBaseOperator(int op)
{
    switch (op) {
    case 0:
    case 12:
    case 24:
        return 1;
    case 1:
    case 13:
    case 25:
        return 2;
    case 2:
    case 14:
    case 26:
        return 3;
    case 3:
    case 15:
    case 27:
        return 4;
    case 4:
    case 16:
    case 28:
        return 5;
    case 5:
    case 17:
    case 29:
        return 6;
    case 6:
    case 18:
    case 30:
        return 7;
    case 7:
    case 19:
    case 31:
        return 8;
    case 8:
    case 20:
    case 32:
        return 9;
    case 9:
    case 21:
    case 33:
        return 10;
    case 10:
    case 22:
    case 34:
        return 11;
    case 11:
    case 23:
    case 35:
        return 12;
    }
    return 0;
}

// 0x4e4c70
int aiActionOperandValue(int kind, int operand)
{
    switch (kind) {
    case 1:
        return g_aiActionTacticalAI->getStrategicNumber(operand);
    case 2:
        return g_aiActionInformationAI->getGoal(operand - 1);
    }
    return operand;
}

// 0x4e4cb0
// Another kind falls off the end with no value, as in the executable (its
// callers pass 1 and 2 only).
int aiPlayerOperandValue(int kind, int operand, WorldPlayer *player)
{
    switch (kind) {
    case 1:
        return player->m_ai->m_tacticalAI.getStrategicNumber(operand);
    case 2:
        return player->m_ai->m_informationAI.getGoal(operand - 1);
    }
}

// 0x4e4d00
// The player a set's fact held for (this-any-ally 101 to this-any-neutral
// 111: the entries 0 to 10), while the rule that asked runs; else -1.
int getAIRememberedPlayer(int which)
{
    int entry;
    switch (which) {
    case 101:
        entry = 0;
        break;
    case 102:
        entry = 1;
        break;
    case 103:
        entry = 2;
        break;
    case 104:
        entry = 3;
        break;
    case 105:
        entry = 4;
        break;
    case 106:
        entry = 5;
        break;
    case 107:
        entry = 6;
        break;
    case 108:
        entry = 7;
        break;
    case 109:
        entry = 8;
        break;
    case 110:
        entry = 9;
        break;
    case 111:
        entry = 10;
        break;
    default:
        return -1;
    }
    if (g_aiFactCache[entry].m_rule != -1 && g_aiFactCache[entry].m_rule == g_aiActionExpert->getCurrentRuleId())
        return g_aiFactCache[entry].m_player;
    return -1;
}

// 0x4e4e30
// 0.912: as the players' sets of the facts (taiscript.cpp's 0x4ed770), the
// executable keeps a stack cookie this build does not make; the calls,
// tests and their order are the same (one call to the function shared by
// the any- cases there, a call in each here: layout only; a shared call
// after the switch scores lower). The levers tried there (its
// note) bring no cookie here either.
// An action's function called for the players of a set: the first of an
// any- set, each of an every- set, the focus or target player (the
// strategic numbers 251 and 249, whatever they are).
void forAIPlayerSet(int players, void (*function)(int player, int *value), int *value)
{
    unsigned int count = g_aiActionWorld->m_players.size();
    switch (players) {
    case -101:
        for (unsigned int i = 1; i < count; i++) {
            if (i != (unsigned int)g_aiActionPlayer->m_index && g_aiActionPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 0) {
                function(i, value);
                return;
            }
        }
        break;
    case -102:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiActionWorld->m_players[i]->isComputer()) {
                function(i, value);
                return;
            }
        }
        break;
    case -103:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIComputerAlly(WorldPlayerIndexIncludingGaia(i))) {
                function(i, value);
                return;
            }
        }
        break;
    case -104:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIComputerEnemy(WorldPlayerIndexIncludingGaia(i))) {
                function(i, value);
                return;
            }
        }
        break;
    case -105:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIComputerNeutral(WorldPlayerIndexIncludingGaia(i))) {
                function(i, value);
                return;
            }
        }
        break;
    case -106:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiActionPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 3) {
                function(i, value);
                return;
            }
        }
        break;
    case -107:
        for (unsigned int i = 1; i < count; i++) {
            if (!g_aiActionWorld->m_players[i]->isComputer()) {
                function(i, value);
                return;
            }
        }
        break;
    case -108:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIHumanAlly(WorldPlayerIndexIncludingGaia(i))) {
                function(i, value);
                return;
            }
        }
        break;
    case -109:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIHumanEnemy(WorldPlayerIndexIncludingGaia(i))) {
                function(i, value);
                return;
            }
        }
        break;
    case -110:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIHumanNeutral(WorldPlayerIndexIncludingGaia(i))) {
                function(i, value);
                return;
            }
        }
        break;
    case -111:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiActionPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 1) {
                function(i, value);
                return;
            }
        }
        break;
    case -201:
        for (unsigned int i = 1; i < count; i++) {
            if (i != (unsigned int)g_aiActionPlayer->m_index && g_aiActionPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 0)
                function(i, value);
        }
        break;
    case -202:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiActionWorld->m_players[i]->isComputer())
                function(i, value);
        }
        break;
    case -203:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiActionPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 3)
                function(i, value);
        }
        break;
    case -204:
        for (unsigned int i = 1; i < count; i++) {
            if (!g_aiActionWorld->m_players[i]->isComputer())
                function(i, value);
        }
        break;
    case -205:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiActionPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 1)
                function(i, value);
        }
        break;
    case -206:
        function(g_aiActionTacticalAI->getStrategicNumber(251), value);
        break;
    case -207:
        function(g_aiActionTacticalAI->getStrategicNumber(249), value);
        break;
    }
}

// 0x4e5340
// 0.915: as forAIPlayerSet's note: the executable keeps a stack cookie this
// build does not make and shares one call for the any- sets; the calls, tests
// and their order are the same (layout only).
// As forAIPlayerSet (0x4e4e30), with two values (tribute-to-player's).
void forAIPlayerSet2(int players, void (*function)(int player, int value1, int value2), int value1, int value2)
{
    unsigned int count = g_aiActionWorld->m_players.size();
    switch (players) {
    case -101:
        for (unsigned int i = 1; i < count; i++) {
            if (i != (unsigned int)g_aiActionPlayer->m_index && g_aiActionPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 0) {
                function(i, value1, value2);
                return;
            }
        }
        break;
    case -102:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiActionWorld->m_players[i]->isComputer()) {
                function(i, value1, value2);
                return;
            }
        }
        break;
    case -103:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIComputerAlly(WorldPlayerIndexIncludingGaia(i))) {
                function(i, value1, value2);
                return;
            }
        }
        break;
    case -104:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIComputerEnemy(WorldPlayerIndexIncludingGaia(i))) {
                function(i, value1, value2);
                return;
            }
        }
        break;
    case -105:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIComputerNeutral(WorldPlayerIndexIncludingGaia(i))) {
                function(i, value1, value2);
                return;
            }
        }
        break;
    case -106:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiActionPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 3) {
                function(i, value1, value2);
                return;
            }
        }
        break;
    case -107:
        for (unsigned int i = 1; i < count; i++) {
            if (!g_aiActionWorld->m_players[i]->isComputer()) {
                function(i, value1, value2);
                return;
            }
        }
        break;
    case -108:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIHumanAlly(WorldPlayerIndexIncludingGaia(i))) {
                function(i, value1, value2);
                return;
            }
        }
        break;
    case -109:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIHumanEnemy(WorldPlayerIndexIncludingGaia(i))) {
                function(i, value1, value2);
                return;
            }
        }
        break;
    case -110:
        for (unsigned int i = 1; i < count; i++) {
            if (isAIHumanNeutral(WorldPlayerIndexIncludingGaia(i))) {
                function(i, value1, value2);
                return;
            }
        }
        break;
    case -111:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiActionPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 1) {
                function(i, value1, value2);
                return;
            }
        }
        break;
    case -201:
        for (unsigned int i = 1; i < count; i++) {
            if (i != (unsigned int)g_aiActionPlayer->m_index && g_aiActionPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 0)
                function(i, value1, value2);
        }
        break;
    case -202:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiActionWorld->m_players[i]->isComputer())
                function(i, value1, value2);
        }
        break;
    case -203:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiActionPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 3)
                function(i, value1, value2);
        }
        break;
    case -204:
        for (unsigned int i = 1; i < count; i++) {
            if (!g_aiActionWorld->m_players[i]->isComputer())
                function(i, value1, value2);
        }
        break;
    case -205:
        for (unsigned int i = 1; i < count; i++) {
            if (g_aiActionPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 1)
                function(i, value1, value2);
        }
        break;
    case -206:
        function(g_aiActionTacticalAI->getStrategicNumber(251), value1, value2);
        break;
    case -207:
        function(g_aiActionTacticalAI->getStrategicNumber(249), value1, value2);
        break;
    }
}

// 0x4e5880
// As forAIPlayerSet (0x4e4e30), with three values.
// 0.926: as there, the calls, tests and their order are the same; the
// executable shares one call for the any- sets (layout only).
void forAIPlayerSet3(int players, void (*function)(int player, int value1, int value2, int value3), int value1,
                     int value2, int value3)
{
    switch (players) {
    case -101:
        for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
            if (i != (unsigned int)g_aiActionPlayer->m_index && g_aiActionPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 0) {
                function(i, value1, value2, value3);
                return;
            }
        }
        break;
    case -102:
        for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
            if (g_aiActionWorld->m_players[i]->isComputer()) {
                function(i, value1, value2, value3);
                return;
            }
        }
        break;
    case -103:
        for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
            if (isAIComputerAlly(WorldPlayerIndexIncludingGaia(i))) {
                function(i, value1, value2, value3);
                return;
            }
        }
        break;
    case -104:
        for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
            if (isAIComputerEnemy(WorldPlayerIndexIncludingGaia(i))) {
                function(i, value1, value2, value3);
                return;
            }
        }
        break;
    case -105:
        for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
            if (isAIComputerNeutral(WorldPlayerIndexIncludingGaia(i))) {
                function(i, value1, value2, value3);
                return;
            }
        }
        break;
    case -106:
        for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
            if (g_aiActionPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 3) {
                function(i, value1, value2, value3);
                return;
            }
        }
        break;
    case -107:
        for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
            if (!g_aiActionWorld->m_players[i]->isComputer()) {
                function(i, value1, value2, value3);
                return;
            }
        }
        break;
    case -108:
        for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
            if (isAIHumanAlly(WorldPlayerIndexIncludingGaia(i))) {
                function(i, value1, value2, value3);
                return;
            }
        }
        break;
    case -109:
        for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
            if (isAIHumanEnemy(WorldPlayerIndexIncludingGaia(i))) {
                function(i, value1, value2, value3);
                return;
            }
        }
        break;
    case -110:
        for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
            if (isAIHumanNeutral(WorldPlayerIndexIncludingGaia(i))) {
                function(i, value1, value2, value3);
                return;
            }
        }
        break;
    case -111:
        for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
            if (g_aiActionPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 1) {
                function(i, value1, value2, value3);
                return;
            }
        }
        break;
    case -201:
        for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
            if (i != (unsigned int)g_aiActionPlayer->m_index && g_aiActionPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 0)
                function(i, value1, value2, value3);
        }
        break;
    case -202:
        for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
            if (g_aiActionWorld->m_players[i]->isComputer())
                function(i, value1, value2, value3);
        }
        break;
    case -203:
        for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
            if (g_aiActionPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 3)
                function(i, value1, value2, value3);
        }
        break;
    case -204:
        for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
            if (!g_aiActionWorld->m_players[i]->isComputer())
                function(i, value1, value2, value3);
        }
        break;
    case -205:
        for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
            if (g_aiActionPlayer->getRelation(WorldPlayerIndexIncludingGaia(i)) == 1)
                function(i, value1, value2, value3);
        }
        break;
    case -206:
        function(g_aiActionTacticalAI->getStrategicNumber(251), value1, value2, value3);
        break;
    case -207:
        function(g_aiActionTacticalAI->getStrategicNumber(249), value1, value2, value3);
        break;
    }
}

// 0x4e6050
int isAIAlly(WorldPlayerIndexIncludingGaia player)
{
    if (player.m_value != (unsigned int)g_aiActionPlayer->m_index && g_aiActionPlayer->getRelation(player) == 0)
        return 1;
    return 0;
}

// 0x4e6080
int isAIComputerAlly(WorldPlayerIndexIncludingGaia player)
{
    if (player.m_value != (unsigned int)g_aiActionPlayer->m_index && g_aiActionWorld->m_players[player.m_value]->isComputer()
        && g_aiActionPlayer->getRelation(player) == 0)
        return 1;
    return 0;
}

// 0x4e60d0
int isAIComputerEnemy(WorldPlayerIndexIncludingGaia player)
{
    if (g_aiActionWorld->m_players[player.m_value]->isComputer() && g_aiActionPlayer->getRelation(player) == 3)
        return 1;
    return 0;
}

// 0x4e6110
int isAIComputerNeutral(WorldPlayerIndexIncludingGaia player)
{
    if (g_aiActionWorld->m_players[player.m_value]->isComputer() && g_aiActionPlayer->getRelation(player) == 1)
        return 1;
    return 0;
}

// 0x4e6150
int isAIEnemy(WorldPlayerIndexIncludingGaia player)
{
    return g_aiActionPlayer->getRelation(player) == 3;
}

// 0x4e6180
int isAIHuman(WorldPlayerIndexIncludingGaia player)
{
    return g_aiActionWorld->m_players[player.m_value]->isComputer() == 0;
}

// 0x4e61a0
int isAIHumanAlly(WorldPlayerIndexIncludingGaia player)
{
    if (player.m_value != (unsigned int)g_aiActionPlayer->m_index && !g_aiActionWorld->m_players[player.m_value]->isComputer()
        && g_aiActionPlayer->getRelation(player) == 0)
        return 1;
    return 0;
}

// 0x4e61f0
int isAIHumanEnemy(WorldPlayerIndexIncludingGaia player)
{
    if (!g_aiActionWorld->m_players[player.m_value]->isComputer() && g_aiActionPlayer->getRelation(player) == 3)
        return 1;
    return 0;
}

// 0x4e6230
int isAIHumanNeutral(WorldPlayerIndexIncludingGaia player)
{
    if (!g_aiActionWorld->m_players[player.m_value]->isComputer() && g_aiActionPlayer->getRelation(player) == 1)
        return 1;
    return 0;
}

// 0x4e6270
int isAINeutral(WorldPlayerIndexIncludingGaia player)
{
    return g_aiActionPlayer->getRelation(player) == 1;
}

// 0x4e62a0
void rememberAIFactPlayer(int entry, int player)
{
    g_aiFactCache[entry].m_player = player;
    g_aiFactCache[entry].m_rule = g_aiActionExpert->getCurrentRuleId();
}

// 0x4e62d0
// skybox-clear-signal: a signal (0 to 255) cleared.
void actionSkyboxClearSignal(int signal)
{
    if ((unsigned int)signal <= 0xff)
        g_aiSignals[signal] = 0;
}

// 0x4e62f0
// skybox-set-name-mode: the kind of name the player's slot shows (its
// +0xc), one above the script's.
void actionSkyboxSetNameMode(int mode)
{
    g_aiActionPlayer->m_nameMode = mode + 1;
}

// 0x4e6310
void actionAcknowledgeEvent(int type, int event)
{
    if ((unsigned int)event <= 0xff)
        g_aiEvents[event] = 0;
}

// 0x4e6330
// A taunt (1 to 256) a player (or a set's players, or the player a set's
// fact held for: 101 to 111) sent forgotten.
void actionAcknowledgeTaunt(int player, int taunt)
{
    if (player >= -207 && player <= -101) {
        forAIPlayerSet(player, (void (*)(int, int *))actionAcknowledgeTaunt, (int *)taunt);
        return;
    }
    if (player >= 101 && player <= 111) {
        player = getAIRememberedPlayer(player);
        if (player == -1)
            return;
    }
    if ((unsigned int)(taunt - 1) <= 0xff)
        g_aiTaunts[g_aiActionPlayer->m_index - 1][taunt - 1] &= ~(unsigned char)(1 << (player - 1));
}

// 0x4e63a0
void actionAttackNow()
{
    g_aiActionTacticalAI->attackNow();
}

// 0x4e63b0
void actionBuild(int type)
{
    buildObject(type, 0);
}

// 0x4e63d0
void actionBuildForward(int type)
{
    buildObject(type, 1);
}

// 0x4e63f0
// build-gate: a gate in a ring of wall (1 or 2) placed, when the player
// may build one (master 487) and pay for it: at the place the information
// AI finds (and takes) in the ring, with the unique number of the ring and
// the line (ring * 10000 + line).
void actionBuildGate(int ring)
{
    int index = ring - 1;
    if ((unsigned int)index <= 1 && g_aiActionPlayer->WorldPlayerBase::isMasterAvailable(0x1e7)
        && g_aiActionPlayer->canAfford(0x1e7, NULL, 1.0f, 1, 1, 1)) {
        int line;
        float x;
        float y;
        int master = g_aiActionInformationAI->findGatePlace(index, &line, &x, &y, 1);
        if (master != -1)
            g_aiActionPlayer->build(-1, master, x, y, (index + 1) * 10000 + line);
    }
}

// 0x4e64b0
// build-wall: a line of wall (of a type: palisade 72, stone 117, fortified
// 155, or the wall line -399's latest) placed in a ring (1 or 2): the
// ring's first line left to build, its ends sent as the build-wall
// command of the type's group's first, which the line keeps (+0x4).
void actionBuildWall(int ring, int type)
{
    int index = ring - 1;
    if ((unsigned int)index > 1)
        return;
    if (type != 0x48 && type != 0x75 && type != 0x9b && type != -399)
        return;
    if (type == -399) {
        type = g_aiActionInformationAI->getLatestOfGroup(type);
        if (type == -1)
            return;
    } else if (g_aiActionPlayer->WorldPlayerBase::isMasterAvailable(type) == 0) {
        return;
    }
    TribeInformationWallLine *line = g_aiActionInformationAI->findWallLineToBuild(index);
    if (line == NULL)
        return;
    int group = g_aiActionInformationAI->getTypeGroup(type);
    if (group != -1)
        type = g_aiActionInformationAI->getGroupFirstType(group);
    g_aiActionPlayer->buildWall(-1, type, line->m_startX, line->m_startY, line->m_endX, line->m_endY, -1);
    line->unk_0x4 = type;
}

// 0x4e6570
// A resource bought at the market, when the player has one (84).
void actionBuyCommodity(int resource)
{
    if (aiFinishedObjectCount(g_aiActionPlayer, 84) >= 1)
        g_aiActionPlayer->sendBuyCommand(resource, 1);
}

// 0x4e65a0
// cc-add-resource: an amount added to one of the four resources, sent as a
// cheat's command.
void actionCcAddResource(int resource, int amount)
{
    if ((unsigned int)resource <= 3)
        g_aiActionPlayer->addAttribute(resource, amount);
}

// 0x4e65c0
// chat-debug: a text of the script sent to every player, as a debugging
// message (the chat's last argument 1).
void actionChatDebug(int text)
{
    CommPlayerIndexIncludingGaia from;
    g_aiActionPlayer->getCommPlayerIndex(&from);
    AIChatRecipients everyone(true);
    g_commHandler->sendChat(from, everyone, g_aiActionExpert->getString(text), 1);
}

// 0x4e6640
// chat-local: a text of the script shown in the chat of this computer,
// under the player's name.
void actionChatLocal(int text)
{
    g_chat->addMessage(g_aiActionPlayer->getName(0).cString(), g_aiActionExpert->getString(text), g_nullCommPlayerIndexIncludingGaia, 0,
                         0, 0);
}

// 0x4e66d0
// chat-local-to-self: a text of the script shown in the chat of the
// computer the player is seen from, under the player's name.
void actionChatLocalToSelf(int text)
{
    if (g_game->getViewedPlayer() == g_aiActionPlayer)
        g_chat->addMessage(g_aiActionPlayer->getName(0).cString(), g_aiActionExpert->getString(text),
                             g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
}

// 0x4e6770
// chat-local-using-id: the same of a game text.
void actionChatLocalUsingId(int id)
{
    g_chat->addMessage(g_aiActionPlayer->getName(0).cString(),
                         g_game->get_string(id, g_aiChatText, sizeof(g_aiChatText)), g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
}

// 0x4e6810
// 0.973: the same draw and calls; the executable keeps the remainder and adds
// the first text later (registers only).
// chat-local-using-range: one of `count` game texts from `first`, at
// random.
void actionChatLocalUsingRange(int first, int count)
{
    int pick = debug_rand(__FILE__, 1259) % count;
    g_chat->addMessage(g_aiActionPlayer->getName(0).cString(),
                         g_game->get_string(first + pick, g_aiChatText, sizeof(g_aiChatText)), g_nullCommPlayerIndexIncludingGaia,
                         0, 0, 0);
}

// 0x4e68c0
// chat-to-all: a text of the script sent to every player.
void actionChatToAll(int text)
{
    CommPlayerIndexIncludingGaia from;
    g_aiActionPlayer->getCommPlayerIndex(&from);
    AIChatRecipients everyone(true);
    g_commHandler->sendChat(from, everyone, g_aiActionExpert->getString(text), 0);
}

// The text of a game text's number in the player's language, "" when there
// is none. Inline.
static __forceinline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// 0x4e6940
// chat-to-all-using-id: a game text sent to every player ("" for -2).
void actionChatToAllUsingId(int id)
{
    CommPlayerIndexIncludingGaia from;
    g_aiActionPlayer->getCommPlayerIndex(&from);
    const char *text = id == -2 ? "" : localizedText(id);
    g_commHandler->sendChat(from, AIChatRecipients(true), text, 0);
}

// 0x4e69e0
// chat-to-all-using-range: one of `count` game texts from `first`, at
// random.
void actionChatToAllUsingRange(int first, int count)
{
    actionChatToAllUsingId(debug_rand(__FILE__, 1337) % count + first);
}

// 0x4e6a10
// chat-to-allies: a text of the script sent to the allies.
void actionChatToAllies(int text)
{
    CommPlayerIndexIncludingGaia from;
    g_aiActionPlayer->getCommPlayerIndex(&from);
    g_commHandler->sendChat(from, getAIAllyChatRecipients(), g_aiActionExpert->getString(text), 0);
}

// 0x4e6a80
void actionChatToAlliesUsingId(int id)
{
    CommPlayerIndexIncludingGaia from;
    g_aiActionPlayer->getCommPlayerIndex(&from);
    g_commHandler->sendChat(from, getAIAllyChatRecipients(),
                                g_game->get_string(id, g_aiChatText, sizeof(g_aiChatText)), 0);
}

// 0x4e6b00
// chat-to-allies-using-range: one of `count` game texts from `first`, at
// random, sent to the allies.
void actionChatToAlliesUsingRange(int first, int count)
{
    actionChatToAlliesUsingId(debug_rand(__FILE__, 1382) % count + first);
}

// 0x4e6b30
// chat-to-enemies: a text of the script sent to the players who are not
// its allies.
void actionChatToEnemies(int text)
{
    CommPlayerIndexIncludingGaia from;
    g_aiActionPlayer->getCommPlayerIndex(&from);
    g_commHandler->sendChat(from, getAIEnemyChatRecipients(), g_aiActionExpert->getString(text), 0);
}

// 0x4e6ba0
// chat-to-enemies-using-id: a game text sent to the players who are not
// its allies.
void actionChatToEnemiesUsingId(int id)
{
    CommPlayerIndexIncludingGaia from;
    g_aiActionPlayer->getCommPlayerIndex(&from);
    g_commHandler->sendChat(from, getAIEnemyChatRecipients(),
                            g_game->get_string(id, g_aiChatText, sizeof(g_aiChatText)), 0);
}

// 0x4e6c20
// chat-to-enemies-using-range: one of `count` game texts from `first`, at
// random.
void actionChatToEnemiesUsingRange(int first, int count)
{
    actionChatToEnemiesUsingId(debug_rand(__FILE__, 1427) % count + first);
}

// 0x4e6c50
// chat-to-player: a text of the script sent to a player (or a set's
// players, or the player a set's fact held for).
void actionChatToPlayer(int player, int text)
{
    if (isAIPlayerSet(player)) {
        forAIPlayerSet(player, (void (*)(int, int *))actionChatToPlayer, (int *)text);
        return;
    }
    if (player >= 101 && player <= 111) {
        player = getAIRememberedPlayer(player);
        if (player == -1)
            return;
    }
    CommPlayerIndexIncludingGaia from;
    g_aiActionPlayer->getCommPlayerIndex(&from);
    g_commHandler->sendChat(from, getAIPlayerChatRecipients(WorldPlayerIndexIncludingGaia(player)), g_aiActionExpert->getString(text), 0);
}

// 0x4e6d10
// chat-to-player-using-id: the same of a game text.
void actionChatToPlayerUsingId(int player, int id)
{
    if (isAIPlayerSet(player)) {
        forAIPlayerSet(player, (void (*)(int, int *))actionChatToPlayerUsingId, (int *)id);
        return;
    }
    if (player >= 101 && player <= 111) {
        player = getAIRememberedPlayer(player);
        if (player == -1)
            return;
    }
    CommPlayerIndexIncludingGaia from;
    g_aiActionPlayer->getCommPlayerIndex(&from);
    g_commHandler->sendChat(from, getAIPlayerChatRecipients(WorldPlayerIndexIncludingGaia(player)),
                            g_game->get_string(id, g_aiChatText, sizeof(g_aiChatText)), 0);
}

// 0x4e6dd0
// chat-to-player-using-range: one of `count` game texts from `first`, at
// random, sent to a player.
void actionChatToPlayerUsingRange(int player, int first, int count)
{
    actionChatToPlayerUsingId(player, debug_rand(__FILE__, 1509) % count + first);
}

// 0x4e6e00
// 0.947: the same calls with the same arguments; the executable's frame is 12
// bytes larger and the text sits lower in it (layout only).
// chat-trace: "Trace <value>" shown in the chat of this computer, under
// the player's name.
void actionChatTrace(int value)
{
    char text[0x100];
    formatText(text, "Trace %d", value);
    g_chat->addMessage(g_aiActionPlayer->getName(0).cString(), text, g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
}

// 0x4e6ee0
// clear-tribute-memory: what a player (of the world) gave of a resource
// forgotten.
void actionClearTributeMemory(int player, int resource)
{
    if (!isAIPlayerSet(player)) {
        if (player >= 101 && player <= 111)
            player = getAIRememberedPlayer(player);
        if (player < (int)g_aiActionWorld->m_players.size() && player >= 0
            && g_aiActionWorld->m_players[player].get() != NULL) {
            switch (resource) {
            case 0:
                g_aiActionInformationAI->m_tributeMemory[player - 1][0] = 0;
                break;
            case 1:
                g_aiActionInformationAI->m_tributeMemory[player - 1][1] = 0;
                break;
            case 2:
                g_aiActionInformationAI->m_tributeMemory[player - 1][2] = 0;
                break;
            case 3:
                g_aiActionInformationAI->m_tributeMemory[player - 1][3] = 0;
                break;
            }
        }
        return;
    }
    forAIPlayerSet(player, (void (*)(int, int *))actionClearTributeMemory, (int *)resource);
}

// 0x4e6fb0
// delete-building: one of the player's buildings of a type (of the type a
// line of buildings has reached) deleted, when it has one finished; or one
// of the first type of the type's group.
void actionDeleteBuilding(int type)
{
    RGE_Static_Object **objects = g_aiActionPlayer->m_objects->m_list;
    int count = g_aiActionPlayer->m_objects->m_count;
    if (isAIBuildingLine(type)) {
        type = g_aiActionInformationAI->getLatestOfGroup(type);
        if (type == -1)
            return;
    }
    if (aiFinishedObjectCount(g_aiActionPlayer, type) <= 0)
        return;
    int first = type;
    int group = g_aiActionInformationAI->getTypeGroup(type);
    if (group != -1)
        first = g_aiActionInformationAI->getGroupFirstType(group);
    for (int i = 0; i < count; i++) {
        if (objects[i]->m_master->m_id == type) {
            g_aiActionPlayer->deleteObject(objects[i]);
            return;
        }
    }
    if (first != type) {
        for (int i = 0; i < count; i++) {
            if (objects[i]->m_master->m_id == first) {
                g_aiActionPlayer->deleteObject(objects[i]);
                return;
            }
        }
    }
}

// 0x4e7080
// delete-unit: the same of a unit; for a villager (83), the first of class
// 4 whose slot 90 says so, else the last of that class.
void actionDeleteUnit(int type)
{
    RGE_Static_Object **objects = g_aiActionPlayer->m_objects->m_list;
    int count = g_aiActionPlayer->m_objects->m_count;
    if (type == 83) {
        if (g_aiActionPlayer->m_finishedClassCounts[4] >= 1) {
            RGE_Static_Object *last = NULL;
            for (int i = 0; i < count; i++) {
                RGE_Static_Object *object = objects[i];
                if (object->m_master->m_objectClass == 4) {
                    last = object;
                    if (object->isIdle()) {
                        g_aiActionPlayer->deleteObject(object);
                        return;
                    }
                }
            }
            if (last != NULL)
                g_aiActionPlayer->deleteObject(last);
        }
        return;
    }
    if (aiFinishedObjectCount(g_aiActionPlayer, type) < 1)
        return;
    int first = type;
    int group = g_aiActionInformationAI->getTypeGroup(type);
    if (group != -1)
        first = g_aiActionInformationAI->getGroupFirstType(group);
    for (int i = 0; i < count; i++) {
        if (objects[i]->m_master->m_id == type) {
            g_aiActionPlayer->deleteObject(objects[i]);
            return;
        }
    }
    if (first != type) {
        for (int i = 0; i < count; i++) {
            if (objects[i]->m_master->m_id == first) {
                g_aiActionPlayer->deleteObject(objects[i]);
                return;
            }
        }
    }
}

// 0x4e71a0
// disable-rule: every rule of a name (defrule's name, from 0) disabled.
void actionDisableRule(int name)
{
    g_aiActionExpert->disableRuleName(name);
}

// 0x4e71c0
void actionDisableSelf()
{
    g_aiActionExpert->disableCurrentRule();
}

// 0x4e71d0
void actionDisableTimer(int timer)
{
    g_aiTimers->disableTimer(g_aiActionPlayer->m_index, timer);
}

// 0x4e71f0
// enable-rule: every rule of a name enabled.
void actionEnableRule(int name)
{
    g_aiActionExpert->enableRuleName(name);
}

// 0x4e7210
void actionEnableTimer(int timer, int seconds)
{
    g_aiTimers->enableTimer(g_aiActionPlayer->m_index, timer, seconds);
}

// 0x4e7240
void actionEnableWallPlacement(int ring)
{
    int index = ring - 1;
    if (index >= 0 && index <= 1)
        g_aiActionInformationAI->enableWallPlacement(index);
}

// 0x4e7260
void actionGenerateRandomNumber(int range)
{
    TribeInformationAIModule *information = g_aiActionInformationAI;
    information->m_randomNumber = debug_rand(__FILE__, 512) % range + 1;
}

// 0x4e7290
// log: a text of the script written to the AI's log.
void actionLog(int text)
{
    g_aiLog->log("%s", g_aiActionExpert->getString(text));
}

// 0x4e72c0
// log-trace: "Trace <value>" written to the AI's log.
void actionLogTrace(int value)
{
    g_aiLog->log("Trace %d", value);
}

// 0x4e72e0
void actionReleaseEscrow(int resource)
{
    g_aiActionPlayer->releaseEscrow(resource);
}

// 0x4e7300
// A technology available to the player and that it can research, at the
// building the information AI names for it.
void actionResearch(int tech)
{
    if (g_aiActionPlayer->m_techTree->m_techs[tech].m_state == 1 && g_aiActionPlayer->canResearch(tech, 0, 1, 1)) {
        int building = g_aiActionInformationAI->getResearchBuilding(tech);
        if (building != -1)
            g_aiActionPlayer->researchTech(tech, building, -1);
    }
}

// 0x4e7360
// resign: the player resigns (its slot 51, from its comm player).
void actionResign()
{
    CommPlayerIndexIncludingGaia from;
    g_aiActionPlayer->getCommPlayerIndex(&from);
    g_aiActionPlayer->sendResign(from, 0);
}

// 0x4e73b0
// A resource sold at the market, when the player has one (84).
void actionSellCommodity(int resource)
{
    if (aiFinishedObjectCount(g_aiActionPlayer, 84) >= 1)
        g_aiActionPlayer->sendSellCommand(resource, 1);
}

// 0x4e73e0
// The difficulty's two parameters (0 and 1) sent as the commands' settings
// 1 and 2.
void actionSetDifficultyParameter(int parameter, int value)
{
    switch (parameter) {
    case 0:
        static_cast<TRIBE_Command *>(g_aiActionPlayer->m_world->m_commands)
            ->sendAISetting(WorldPlayerIndexIncludingGaia(g_aiActionPlayer->m_index), 1, value);
        break;
    case 1:
        static_cast<TRIBE_Command *>(g_aiActionPlayer->m_world->m_commands)
            ->sendAISetting(WorldPlayerIndexIncludingGaia(g_aiActionPlayer->m_index), 2, value);
        break;
    }
}

// 0x4e7420
// set-doctrine: the information AI's doctrine (its +0x108; the doctrine
// fact reads it).
void actionSetDoctrine(int doctrine)
{
    g_aiActionInformationAI->m_doctrine = doctrine;
}

// 0x4e7440
void actionSetEscrowPercentage(int resource, int percent)
{
    g_aiActionPlayer->setEscrowPercentage(resource, percent);
}

// 0x4e7460
void actionSetGoal(int goal, int value)
{
    g_aiActionInformationAI->setGoal(goal - 1, value);
}

// 0x4e7480
// set-shared-goal: one of the 256 goals all the computer players share
// (from 1).
void actionSetSharedGoal(int goal, int value)
{
    if ((unsigned int)(goal - 1) <= 0xff)
        g_aiSharedGoals[goal - 1] = value;
}

// 0x4e74a0
// set-signal: a signal (0 to 255) set.
void actionSetSignal(int signal)
{
    if ((unsigned int)signal <= 0xff)
        g_aiSignals[signal] = 1;
}

// 0x4e74c0
// set-stance: the player's stance toward a player (of the world) set.
void actionSetStance(int player, int stance)
{
    if (isAIPlayerSet(player)) {
        forAIPlayerSet(player, (void (*)(int, int *))actionSetStance, (int *)stance);
        return;
    }
    if (player >= 101 && player <= 111)
        player = getAIRememberedPlayer(player);
    if (player < (int)g_aiActionWorld->m_players.size() && player >= 0
        && g_aiActionWorld->m_players[player].get() != NULL)
        g_aiActionPlayer->setDiplomacy(player, stance);
}

// 0x4e7530
// A strategic number; eight of them are also sent as the commands'
// settings 3 to 10 (so that every player's world sets them).
void actionSetStrategicNumber(int number, int value)
{
    switch (number) {
    case 286:
        static_cast<TRIBE_Command *>(g_aiActionPlayer->m_world->m_commands)
            ->sendAISetting(WorldPlayerIndexIncludingGaia(g_aiActionPlayer->m_index), 9, value);
        break;
    case 291:
        static_cast<TRIBE_Command *>(g_aiActionPlayer->m_world->m_commands)
            ->sendAISetting(WorldPlayerIndexIncludingGaia(g_aiActionPlayer->m_index), 10, value);
        break;
    case 218:
        static_cast<TRIBE_Command *>(g_aiActionPlayer->m_world->m_commands)
            ->sendAISetting(WorldPlayerIndexIncludingGaia(g_aiActionPlayer->m_index), 3, value);
        break;
    case 285:
        static_cast<TRIBE_Command *>(g_aiActionPlayer->m_world->m_commands)
            ->sendAISetting(WorldPlayerIndexIncludingGaia(g_aiActionPlayer->m_index), 8, value);
        break;
    case 219:
        static_cast<TRIBE_Command *>(g_aiActionPlayer->m_world->m_commands)
            ->sendAISetting(WorldPlayerIndexIncludingGaia(g_aiActionPlayer->m_index), 4, value);
        break;
    case 143:
        static_cast<TRIBE_Command *>(g_aiActionPlayer->m_world->m_commands)
            ->sendAISetting(WorldPlayerIndexIncludingGaia(g_aiActionPlayer->m_index), 5, value);
        break;
    case 263:
        static_cast<TRIBE_Command *>(g_aiActionPlayer->m_world->m_commands)
            ->sendAISetting(WorldPlayerIndexIncludingGaia(g_aiActionPlayer->m_index), 6, value);
        break;
    case 264:
        static_cast<TRIBE_Command *>(g_aiActionPlayer->m_world->m_commands)
            ->sendAISetting(WorldPlayerIndexIncludingGaia(g_aiActionPlayer->m_index), 7, value);
        break;
    }
    g_aiActionTacticalAI->setStrategicNumber(number, value);
}

// 0x4e7670
// spy: the spies technology bought (its slot 98) when the player has a
// castle (82) and the gold, less what it owes and keeps in escrow.
void actionSpy()
{
    if (aiFinishedObjectCount(g_aiActionPlayer, 0x52) >= 1 && g_aiActionPlayer->canAffordSpies(1, 1))
        g_aiActionPlayer->buySpies();
}

// 0x4e76b0
// taunt: a taunt's number sent to the chat of this computer, without a
// name (the chat plays it).
void actionTaunt(int taunt)
{
    formatText(g_aiChatText, "%d", taunt);
    g_chat->addMessage("", g_aiChatText, g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
}

// 0x4e7730
// taunt-using-range: one of `count` taunts from `first`, at random (the
// first itself for a first below 1).
void actionTauntUsingRange(int first, int count)
{
    int taunt = (first < 1 ? 0 : debug_rand(__FILE__, 2156) % count) + first;
    formatText(g_aiChatText, "%d", taunt);
    g_chat->addMessage("", g_aiChatText, g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
}

// 0x4e77d0
// train: a unit of a type (of the type a line of units has reached) made,
// when the player may make it and pay for it (less what it owes and keeps
// in escrow), at the building the information AI names: the building kept
// as waiting on the type's group's first, which is sent as the train
// command.
void actionTrain(int type)
{
    if (isAIUnitLine(type)) {
        type = g_aiActionInformationAI->getLatestOfGroup(type);
        if (type == -1)
            return;
    } else if (g_aiActionPlayer->WorldPlayerBase::isMasterAvailable(type) == 0) {
        return;
    }
    if (!g_aiActionPlayer->canAfford(type, NULL, 1.0f, 0, 1, 1))
        return;
    int building = g_aiActionInformationAI->getTrainBuilding(type);
    if (building == -1)
        return;
    int group = g_aiActionInformationAI->getTypeGroup(type);
    if (group != -1)
        type = g_aiActionInformationAI->getGroupFirstType(group);
    g_aiActionBuildAI->m_waitingBuildings[building] = type;
    g_aiActionPlayer->trainUnit(type, building, -1);
}

// 0x4e7990
// tribute-to-player: an amount of a resource (0 to 3) given to a player (or
// a set's players, or the player a set's fact held for), when the player
// has some of it and a market (84); the fee is its attribute 46.
// TODO(decomp): the resource's amount is read before the resource is
// checked to be below 4, as in the executable.
void actionTributeToPlayer(int player, int resource, int amount)
{
    if (isAIPlayerSet(player)) {
        forAIPlayerSet2(player, actionTributeToPlayer, resource, amount);
        return;
    }
    if ((unsigned int)(player - 101) <= 10)
        player = getAIRememberedPlayer(player);
    if (player < (int)g_aiActionWorld->m_players.size() && player >= 0
        && g_aiActionWorld->m_players[player].get() != NULL && player != g_aiActionPlayer->m_index
        && !(0.0f >= g_aiActionPlayer->m_attributes[(unsigned int)resource])
        && aiFinishedObjectCount(g_aiActionPlayer, 0x54) >= 1 && (unsigned int)resource <= 3)
        g_aiActionPlayer->sendTribute(player, resource, (float)amount, g_aiActionPlayer->m_attributes[46]);
}

// 0x4e7a60
void defineAIScriptActions(World *world, AIExpert *ai)
{
    g_aiActionWorld = world;
    g_aiActionExpert = ai;
    if (g_aiLog == NULL)
        g_aiLog = new AILog();
    g_aiLog->log("AILog LOGGING STARTED --------------------------------------------");
    ai->defineAction("acknowledge-event", 2, (AIActionFunction)actionAcknowledgeEvent);
    if (g_aiScriptVersion >= 0.08f)
        ai->defineAction("acknowledge-taunt", 2, (AIActionFunction)actionAcknowledgeTaunt);
    if (g_aiScriptVersion >= 0.06f)
        ai->defineAction("attack-now", 0, actionAttackNow);
    ai->defineAction("build", 1, (AIActionFunction)actionBuild);
    if (g_aiScriptVersion >= 0.07f)
        ai->defineAction("build-forward", 1, (AIActionFunction)actionBuildForward);
    ai->defineAction("build-gate", 1, (AIActionFunction)actionBuildGate);
    ai->defineAction("build-wall", 2, (AIActionFunction)actionBuildWall);
    ai->defineAction("buy-commodity", 1, (AIActionFunction)actionBuyCommodity);
    if (g_aiScriptVersion >= 0.18f)
        ai->defineAction("cc-add-resource", 2, (AIActionFunction)actionCcAddResource);
    ai->defineAction("chat-local", 1, (AIActionFunction)actionChatLocal);
    if (g_aiScriptVersion >= 0.03f)
        ai->defineAction("chat-local-using-id", 1, (AIActionFunction)actionChatLocalUsingId);
    if (g_aiScriptVersion >= 0.03f)
        ai->defineAction("chat-local-using-range", 2, (AIActionFunction)actionChatLocalUsingRange);
    ai->defineAction("chat-local-to-self", 1, (AIActionFunction)actionChatLocalToSelf);
    ai->defineAction("chat-to-all", 1, (AIActionFunction)actionChatToAll);
    if (g_readVersion >= 11.96)
        ai->defineAction("chat-debug", 1, (AIActionFunction)actionChatDebug);
    if (g_aiScriptVersion >= 0.03f)
        ai->defineAction("chat-to-all-using-id", 1, (AIActionFunction)actionChatToAllUsingId);
    if (g_aiScriptVersion >= 0.03f)
        ai->defineAction("chat-to-all-using-range", 2, (AIActionFunction)actionChatToAllUsingRange);
    ai->defineAction("chat-to-allies", 1, (AIActionFunction)actionChatToAllies);
    if (g_aiScriptVersion >= 0.03f)
        ai->defineAction("chat-to-allies-using-id", 1, (AIActionFunction)actionChatToAlliesUsingId);
    if (g_aiScriptVersion >= 0.03f)
        ai->defineAction("chat-to-allies-using-range", 2, (AIActionFunction)actionChatToAlliesUsingRange);
    ai->defineAction("chat-to-enemies", 1, (AIActionFunction)actionChatToEnemies);
    if (g_aiScriptVersion >= 0.03f)
        ai->defineAction("chat-to-enemies-using-id", 1, (AIActionFunction)actionChatToEnemiesUsingId);
    if (g_aiScriptVersion >= 0.03f)
        ai->defineAction("chat-to-enemies-using-range", 2, (AIActionFunction)actionChatToEnemiesUsingRange);
    ai->defineAction("chat-to-player", 2, (AIActionFunction)actionChatToPlayer);
    if (g_aiScriptVersion >= 0.03f)
        ai->defineAction("chat-to-player-using-id", 2, (AIActionFunction)actionChatToPlayerUsingId);
    if (g_aiScriptVersion >= 0.03f)
        ai->defineAction("chat-to-player-using-range", 3, (AIActionFunction)actionChatToPlayerUsingRange);
    ai->defineAction("chat-trace", 1, (AIActionFunction)actionChatTrace);
    ai->defineAction("clear-tribute-memory", 2, (AIActionFunction)actionClearTributeMemory);
    ai->defineAction("delete-building", 1, (AIActionFunction)actionDeleteBuilding);
    ai->defineAction("delete-unit", 1, (AIActionFunction)actionDeleteUnit);
    ai->defineAction("disable-rule", 1, (AIActionFunction)actionDisableRule);
    ai->defineAction("disable-self", 0, actionDisableSelf);
    ai->defineAction("disable-timer", 1, (AIActionFunction)actionDisableTimer);
    ai->defineAction("do-nothing", 0, FUN_0044a090);
    ai->defineAction("enable-rule", 1, (AIActionFunction)actionEnableRule);
    ai->defineAction("enable-timer", 2, (AIActionFunction)actionEnableTimer);
    if (g_aiScriptVersion >= 0.22f)
        ai->defineAction("enable-wall-placement", 1, (AIActionFunction)actionEnableWallPlacement);
    ai->defineAction("generate-random-number", 1, (AIActionFunction)actionGenerateRandomNumber);
    ai->defineAction("log", 1, (AIActionFunction)actionLog);
    ai->defineAction("log-trace", 1, (AIActionFunction)actionLogTrace);
    ai->defineAction("release-escrow", 1, (AIActionFunction)actionReleaseEscrow);
    ai->defineAction("research", 1, (AIActionFunction)actionResearch);
    ai->defineAction("resign", 0, actionResign);
    ai->defineAction("sell-commodity", 1, (AIActionFunction)actionSellCommodity);
    if (g_aiScriptVersion >= 0.2f)
        ai->defineAction("set-author-name", 1, (AIActionFunction) static_cast<void (*)(int)>(FUN_0044a090));
    if (g_aiScriptVersion >= 0.2f)
        ai->defineAction("set-author-email", 1, (AIActionFunction) static_cast<void (*)(int)>(FUN_0044a090));
    if (g_aiScriptVersion >= 0.2f)
        ai->defineAction("set-author-version", 1, (AIActionFunction) static_cast<void (*)(int)>(FUN_0044a090));
    ai->defineAction("set-difficulty-parameter", 2, (AIActionFunction)actionSetDifficultyParameter);
    ai->defineAction("set-doctrine", 1, (AIActionFunction)actionSetDoctrine);
    ai->defineAction("set-escrow-percentage", 2, (AIActionFunction)actionSetEscrowPercentage);
    ai->defineAction("set-goal", 2, (AIActionFunction)actionSetGoal);
    if (g_aiScriptVersion >= 0.09f)
        ai->defineAction("set-shared-goal", 2, (AIActionFunction)actionSetSharedGoal);
    ai->defineAction("set-signal", 1, (AIActionFunction)actionSetSignal);
    ai->defineAction("set-stance", 2, (AIActionFunction)actionSetStance);
    ai->defineAction("set-strategic-number", 2, (AIActionFunction)actionSetStrategicNumber);
    if (g_aiScriptVersion >= 0.04f)
        ai->defineAction("spy", 0, actionSpy);
    ai->defineAction("taunt", 1, (AIActionFunction)actionTaunt);
    if (g_aiScriptVersion >= 0.03f)
        ai->defineAction("taunt-using-range", 2, (AIActionFunction)actionTauntUsingRange);
    ai->defineAction("train", 1, (AIActionFunction)actionTrain);
    ai->defineAction("tribute-to-player", 3, (AIActionFunction)actionTributeToPlayer);
    defineAIScriptUserPatchActions(world, ai);
}

// 0x4e8100
// TODO(decomp): "g:max" is defined twice (18 and 19) and "g:mod" not at
// all, as in the executable.
void defineAIScriptUserPatchActions(World *, AIExpert *ai)
{
    ai->defineAction("up-jump-rule", 1, (AIActionFunction)actionUpJumpRule);
    ai->defineAction("up-get-threat-data", 4, (AIActionFunction)FUN_004e95f0);
    ai->defineAction("up-retask-gatherers", 3, (AIActionFunction)actionUpRetaskGatherers);
    ai->defineAction("up-request-hunters", 2, (AIActionFunction)actionUpRequestHunters);
    ai->defineAction("up-chat-data-to-all", 3, (AIActionFunction)actionUpChatDataToAll);
    ai->defineAction("up-chat-data-to-player", 4, (AIActionFunction)actionUpChatDataToPlayer);
    ai->defineAction("up-chat-data-to-self", 3, (AIActionFunction)actionUpChatDataToSelf);
    ai->defineAction("up-assign-builders", 4, (AIActionFunction)actionUpAssignBuilders);
    ai->defineAction("up-reset-unit", 2, (AIActionFunction)actionUpResetUnit);
    ai->defineAction("up-modify-goal", 3, (AIActionFunction)actionUpModifyGoal);
    ai->defineAction("up-modify-sn", 3, (AIActionFunction)actionUpModifySn);
    ai->defineAction("up-retreat-now", 0, actionUpRetreatNow);
    ai->defineAction("up-find-player", 3, (AIActionFunction)actionUpFindPlayer);
    ai->defineAction("up-drop-resources", 3, (AIActionFunction)actionUpDropResources);
    ai->defineAction("up-get-victory-data", 3, (AIActionFunction)FUN_004e96d0);
    ai->defineAction("up-send-scout", 2, (AIActionFunction)actionUpSendScout);
    ai->defineAction("up-get-treaty-data", 1, (AIActionFunction)FUN_004e9690);
    ai->defineAction("up-get-fact", 3, (AIActionFunction)actionUpGetFact);
    ai->defineAction("up-get-fact-min", 4, (AIActionFunction)actionUpGetFactMin);
    ai->defineAction("up-get-fact-max", 4, (AIActionFunction)actionUpGetFactMax);
    ai->defineAction("up-get-fact-sum", 4, (AIActionFunction)actionUpGetFactSum);
    ai->defineAction("up-get-focus-fact", 3, (AIActionFunction)actionUpGetFocusFact);
    ai->defineAction("up-get-player-fact", 4, (AIActionFunction)actionUpGetPlayerFact);
    ai->defineAction("up-get-target-fact", 3, (AIActionFunction)actionUpGetTargetFact);
    ai->defineAction("up-build", 4, (AIActionFunction)actionUpBuild);
    ai->defineAction("up-set-placement-data", 4, (AIActionFunction)actionUpSetPlacementData);
    ai->defineAction("up-get-object-data", 2, (AIActionFunction) static_cast<void (*)(int, int)>(FUN_0044a090));
    ai->defineAction("skybox-clear-signal", 1, (AIActionFunction)actionSkyboxClearSignal);
    ai->defineAction("skybox-set-name-mode", 1, (AIActionFunction)actionSkyboxSetNameMode);
    ai->defineConstant("c:", 0);
    ai->defineConstant("s:", 1);
    ai->defineConstant("g:", 2);
    ai->defineConstant("c:=", 24);
    ai->defineConstant("c:+", 25);
    ai->defineConstant("c:-", 26);
    ai->defineConstant("c:*", 27);
    ai->defineConstant("c:/", 28);
    ai->defineConstant("c:min", 29);
    ai->defineConstant("c:max", 30);
    ai->defineConstant("c:mod", 31);
    ai->defineConstant("c:neg", 32);
    ai->defineConstant("c:z/", 33);
    ai->defineConstant("c:%*", 34);
    ai->defineConstant("c:%/", 35);
    ai->defineConstant("s:=", 0);
    ai->defineConstant("s:+", 1);
    ai->defineConstant("s:-", 2);
    ai->defineConstant("s:*", 3);
    ai->defineConstant("s:/", 4);
    ai->defineConstant("s:min", 5);
    ai->defineConstant("s:max", 6);
    ai->defineConstant("s:mod", 7);
    ai->defineConstant("s:neg", 8);
    ai->defineConstant("s:z/", 9);
    ai->defineConstant("s:%*", 10);
    ai->defineConstant("s:%/", 11);
    ai->defineConstant("g:=", 12);
    ai->defineConstant("g:+", 13);
    ai->defineConstant("g:-", 14);
    ai->defineConstant("g:*", 15);
    ai->defineConstant("g:/", 16);
    ai->defineConstant("g:min", 17);
    ai->defineConstant("g:max", 18);
    ai->defineConstant("g:max", 19);
    ai->defineConstant("g:neg", 20);
    ai->defineConstant("g:z/", 21);
    ai->defineConstant("g:%*", 22);
    ai->defineConstant("g:%/", 23);
}

// 0x4e8560
void setAIActionPlayer(WorldPlayer *player)
{
    g_aiActionPlayer = player;
    TribeMainDecisionAIModule *ai = player->m_ai;
    g_aiActionUnk = 0;
    g_aiActionBuildAI = &ai->m_buildAI;
    g_aiActionInformationAI = &ai->m_informationAI;
    g_aiActionTacticalAI = &ai->m_tacticalAI;
}

// 0x4e85a0
// up-assign-builders: the most villagers to build a master (each operand
// by its kind); none for a master of -1 or a count of 0.
// 0.781 by the size the tables give it, which takes in the next function
// (up-build, 0x4e85e0 starts inside it); its own instructions are the
// executable's.
void actionUpAssignBuilders(int masterKind, int master, int countKind, int count)
{
    int id = aiActionOperandValue(masterKind, master);
    unsigned char builders = (unsigned char)aiActionOperandValue(countKind, count);
    if (id != -1 && builders >= 1)
        g_aiActionBuildAI->setBuilderCount((unsigned short)id, builders);
}

// 0x4e85e0
// up-build: a building of a type (an operand by its kind) placed by the
// place's rule (0 to 3; 0 for another).
void actionUpBuild(int place, int escrow, int kind, int type)
{
    int master = aiActionOperandValue(kind, type);
    buildObject(master, (unsigned int)place <= 3 ? place : 0);
}

// 0x4e8610
// 0.946: the same calls with the same arguments; the executable stores the
// comm index's temporary in other frame slots and in another order (layout
// only).
// The up-chat-data actions' text: a text of the script formatted with an
// operand's value (by its kind), sent to the recipients.
static void sendAIChatData(int text, int kind, int operand, const AIChatRecipients &recipients)
{
    int value = aiActionOperandValue(kind, operand);
    CommPlayerIndexIncludingGaia from;
    g_aiActionPlayer->getCommPlayerIndex(&from);
    char buffer[0x200];
    formatText(buffer, sizeof(buffer), g_aiActionExpert->getString(text), value);
    g_commHandler->sendChat(from, recipients, buffer, 0);
}

// 0x4e86d0
void actionUpChatDataToAll(int text, int kind, int value)
{
    sendAIChatData(text, kind, value, AIChatRecipients(true));
}

// 0x4e8710
// To a player (or a set's players, or the player a set's fact held for):
// the world player's index taken as the comm player's.
void actionUpChatDataToPlayer(int player, int text, int kind, int value)
{
    if (isAIPlayerSet(player)) {
        forAIPlayerSet3(player, actionUpChatDataToPlayer, text, kind, value);
        return;
    }
    if (player >= 101 && player <= 111) {
        player = getAIRememberedPlayer(player);
        if (player == -1)
            return;
    }
    AIChatRecipients recipients;
    recipients.m_players[player] = true;
    sendAIChatData(text, kind, value, recipients);
}

// 0x4e87a0
// The player's own index an array of one: /GS puts it next to the stack
// cookie, where the executable keeps it (exact; 0.793 with a plain
// local; lever s).
void actionUpChatDataToSelf(int text, int kind, int value)
{
    CommPlayerIndexIncludingGaia self[1];
    g_aiActionPlayer->getCommPlayerIndex(self);
    AIChatRecipients recipients;
    recipients.m_players[self[0].m_value] = true;
    sendAIChatData(text, kind, value, recipients);
}

// 0x4e8800
// up-drop-resources: the player's villagers that carry at least an amount
// (an operand by its kind) of a resource sent to drop it at their nearest
// drop site. The kinds: 907 (wood, 16) and 933 (17) name the resource
// carried; 909, 949 and 958 any (the check of what they gather is passed
// by), 910 the resource 15 gathered from an object of class 10; the others
// are the resource itself (0 any).
void actionUpDropResources(int type, int kind, int value)
{
    if (g_aiActionPlayer == NULL || g_aiActionWorld == NULL)
        return;
    int amount = aiActionOperandValue(kind, value);
    int targetClass = -1;
    bool checkTarget = false;
    int resource;
    switch (type) {
    case 907:
        type = 16;
        resource = type;
        break;
    default:
        resource = type;
        break;
    case 909:
    case 949:
    case 958:
        resource = 0;
        targetClass = type - 900;
        checkTarget = true;
        break;
    case 910:
        targetClass = type - 900;
        resource = 15;
        checkTarget = true;
        break;
    case 933:
        type = 17;
        resource = type;
        break;
    }
    for (int i = 0; i < g_aiActionPlayer->m_objects->m_count; i++) {
        RGE_Static_Object *object = g_aiActionPlayer->m_objects->m_list[i];
        if (object == NULL || object->m_master->m_objectClass != 4)
            continue;
        if (resource != 0
            && (object->m_heldAttribute != resource
                || (checkTarget
                    && (object->getActionTarget() == NULL || object->getActionTarget()->m_master->m_objectClass != targetClass))))
            continue;
        if (!(object->m_heldAmount >= (float)amount))
            continue;
        RGE_Static_Object *site = g_aiActionInformationAI->findDropSite(object);
        if (site != NULL)
            g_aiActionPlayer->vfunc_11(object, site, site->m_x, site->m_y);
    }
}

// 0x4e89a0
// up-find-player: a player of a stance toward the player (0 an ally, 1
// neutral, 3 an enemy; any other, any) into a goal, by a method: 0, the
// player of the latest threat; 1, a player at random (TODO(decomp): the
// draw picks a place among all the world's places, Gaia's included, and
// gives -1 unless the player there qualifies); 2, the one with an object
// of class 3 nearest the player's town centre (not itself, still in the
// game); -1 for none.
// Same 0.960 (the result and the town centre's x one-element arrays,
// lever ag; the threat asked in each branch, as the
// executable branches for its argument): the calls, arguments, tests, the
// random draw and the stores match in order; the executable keeps a call to
// actionSetGoal of its own for the random method's miss, and its frame
// slots differ. Two attempts. The pick's own call and return in
// the loop (lever n) scores lower (0.915).
void actionUpFindPlayer(int stance, int method, int goal)
{
    int found[1] = {-1};
    int nearest = -1;
    int relation = -1;
    switch (stance) {
    case 0:
        relation = 0;
        break;
    case 1:
        relation = 1;
        break;
    case 3:
        relation = 3;
        break;
    }
    if (method == 2) {
        int x[1] = {g_aiActionPlayer->getTownCenterX()};
        int y = g_aiActionPlayer->getTownCenterY();
        float nearestDistance = 0.0f;
        for (int i = 1; i < (int)g_aiActionWorld->m_players.size(); i++) {
            World *world = g_aiActionWorld;
            if (world == NULL || world->m_players.size() <= 0 || world->m_players[i] == nullptr)
                continue;
            WorldPlayer *player = world->m_players[i].get();
            int index = player->m_index;
            if (index == g_aiActionPlayer->m_index || player->m_gameStatus == 2 || player->m_hasDropped != 0
                || player->m_hasResigned != 0)
                continue;
            if (relation != -1 && g_aiActionPlayer->m_relations[index] != relation)
                continue;
            for (int j = 0; j < player->m_objects->m_count; j++) {
                RGE_Player_Object_List *objects = player->m_objects;
                RGE_Static_Object *object;
                if (objects != NULL && (object = objects->m_list[j]) != NULL && object->m_master->m_objectClass == 3) {
                    int dx = x[0] - (int)object->m_x;
                    int dy = y - (int)object->m_y;
                    float distance = (float)sqrt((float)(dx * dx + dy * dy));
                    if (nearest == -1 || nearestDistance > distance) {
                        nearestDistance = distance;
                        nearest = index;
                    }
                }
            }
        }
        actionSetGoal(goal, nearest);
        return;
    } else if (method == 0) {
        TribeInformationEntry28 *threat;
        if (relation != -1)
            threat = g_aiActionInformationAI->findLatestThreat(-1);
        else
            threat = g_aiActionInformationAI->findLatestThreat(0);
        if (threat != NULL) {
            actionSetGoal(goal, threat->m_attackingPlayer);
            return;
        }
    } else if (method == 1) {
        int count = 0;
        for (int i = 0; i < (int)g_aiActionWorld->m_players.size(); i++) {
            int index = g_aiActionWorld->m_players[i]->m_index;
            if (index != g_aiActionPlayer->m_index
                && (relation == -1 || g_aiActionPlayer->m_relations[index] == relation))
                count++;
        }
        if (count > 0) {
            int pick = debug_rand(__FILE__, 2607) % count;
            for (int i = 0; i < (int)g_aiActionWorld->m_players.size(); i++) {
                int index = g_aiActionWorld->m_players[i]->m_index;
                if (index != g_aiActionPlayer->m_index
                    && (relation == -1 || g_aiActionPlayer->m_relations[index] == relation) && i == pick) {
                    found[0] = index;
                    break;
                }
            }
        }
    }
    actionSetGoal(goal, found[0]);
}

// 0x4e8cd0
// up-get-fact: a fact's value (by its UserPatch number) into a goal.
void actionUpGetFact(int fact, int parameter, int goal)
{
    g_aiActionInformationAI->setGoal(goal - 1, getAIFactValue(fact, parameter));
}

// 0x4e8d00, 0x4e3b10 (lambda)
// up-get-fact-max: the largest value of a fact (by its number, for an
// argument) among the players of an any- set (-111 to -101), as each sees
// it, into a goal (-1 for none); the player with it is remembered as the
// set's (this-any-...).
void actionUpGetFactMax(int players, int fact, int parameter, int goal)
{
    if (players < -111 || players > -101)
        return;
    int bestPlayer = 1;
    int best = -1;
    auto larger = [&bestPlayer, &best](WorldPlayerIndexIncludingGaia player, int fact, int parameter) -> bool {
        WorldPlayer *self = g_aiActionPlayer;
        setAIActionPlayer(g_aiActionWorld->m_players[player.m_value].get());
        int value = getAIFactValue(fact, parameter);
        setAIActionPlayer(self);
        if (value <= best && best != -1)
            return false;
        best = value;
        bestPlayer = player.m_value;
        return true;
    };
    for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
        switch (players) {
        case -101:
            if (isAIAlly(WorldPlayerIndexIncludingGaia(i)) && larger(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(0, i);
            break;
        case -102:
            if (g_aiActionWorld->m_players[i]->isComputer() && larger(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(1, i);
            break;
        case -103:
            if (isAIComputerAlly(WorldPlayerIndexIncludingGaia(i)) && larger(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(2, i);
            break;
        case -104:
            if (isAIComputerEnemy(WorldPlayerIndexIncludingGaia(i)) && larger(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(3, i);
            break;
        case -105:
            if (isAIComputerNeutral(WorldPlayerIndexIncludingGaia(i)) && larger(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(4, i);
            break;
        case -106:
            if (isAIEnemy(WorldPlayerIndexIncludingGaia(i)) && larger(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(5, i);
            break;
        case -107:
            if (isAIHuman(WorldPlayerIndexIncludingGaia(i)) && larger(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(6, i);
            break;
        case -108:
            if (isAIHumanAlly(WorldPlayerIndexIncludingGaia(i)) && larger(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(7, i);
            break;
        case -109:
            if (isAIHumanEnemy(WorldPlayerIndexIncludingGaia(i)) && larger(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(8, i);
            break;
        case -110:
            if (isAIHumanNeutral(WorldPlayerIndexIncludingGaia(i)) && larger(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(9, i);
            break;
        case -111:
            if (isAINeutral(WorldPlayerIndexIncludingGaia(i)) && larger(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(10, i);
            break;
        }
    }
    g_aiActionInformationAI->setGoal(goal - 1, best);
}

// 0x4e9000, 0x4e3540 (lambda)
// up-get-fact-min: the smallest value of a fact among the players of an
// any- set, as up-get-fact-max (0x4e8d00) the largest.
void actionUpGetFactMin(int players, int fact, int parameter, int goal)
{
    if (players < -111 || players > -101)
        return;
    int bestPlayer = 1;
    int best = -1;
    auto smaller = [&bestPlayer, &best](WorldPlayerIndexIncludingGaia player, int fact, int parameter) -> bool {
        WorldPlayer *self = g_aiActionPlayer;
        setAIActionPlayer(g_aiActionWorld->m_players[player.m_value].get());
        int value = getAIFactValue(fact, parameter);
        setAIActionPlayer(self);
        if (best <= value && best != -1)
            return false;
        best = value;
        bestPlayer = player.m_value;
        return true;
    };
    for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
        switch (players) {
        case -101:
            if (isAIAlly(WorldPlayerIndexIncludingGaia(i)) && smaller(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(0, i);
            break;
        case -102:
            if (g_aiActionWorld->m_players[i]->isComputer() && smaller(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(1, i);
            break;
        case -103:
            if (isAIComputerAlly(WorldPlayerIndexIncludingGaia(i)) && smaller(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(2, i);
            break;
        case -104:
            if (isAIComputerEnemy(WorldPlayerIndexIncludingGaia(i)) && smaller(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(3, i);
            break;
        case -105:
            if (isAIComputerNeutral(WorldPlayerIndexIncludingGaia(i)) && smaller(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(4, i);
            break;
        case -106:
            if (isAIEnemy(WorldPlayerIndexIncludingGaia(i)) && smaller(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(5, i);
            break;
        case -107:
            if (isAIHuman(WorldPlayerIndexIncludingGaia(i)) && smaller(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(6, i);
            break;
        case -108:
            if (isAIHumanAlly(WorldPlayerIndexIncludingGaia(i)) && smaller(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(7, i);
            break;
        case -109:
            if (isAIHumanEnemy(WorldPlayerIndexIncludingGaia(i)) && smaller(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(8, i);
            break;
        case -110:
            if (isAIHumanNeutral(WorldPlayerIndexIncludingGaia(i)) && smaller(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(9, i);
            break;
        case -111:
            if (isAINeutral(WorldPlayerIndexIncludingGaia(i)) && smaller(WorldPlayerIndexIncludingGaia(i), fact, parameter))
                rememberAIFactPlayer(10, i);
            break;
        }
    }
    g_aiActionInformationAI->setGoal(goal - 1, best);
}

// 0x4e9300, 0x4e3b80 (lambda)
// up-get-fact-sum: the sum of a fact's values among the players of an
// any- set, into a goal.
// 0.910: the calls, tests and their order are the same; the executable
// merges the cases' tails into one test and call (layout only). Two
// attempts.
void actionUpGetFactSum(int players, int fact, int parameter, int goal)
{
    if (players < -111 || players > -101)
        return;
    int sum = 0;
    auto add = [&sum](WorldPlayerIndexIncludingGaia player, int fact, int parameter) {
        WorldPlayer *self = g_aiActionPlayer;
        setAIActionPlayer(g_aiActionWorld->m_players[player.m_value].get());
        int value = getAIFactValue(fact, parameter);
        setAIActionPlayer(self);
        sum += value;
    };
    for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
        switch (players) {
        case -101:
            if (isAIAlly(WorldPlayerIndexIncludingGaia(i)))
                add(WorldPlayerIndexIncludingGaia(i), fact, parameter);
            break;
        case -102:
            if (g_aiActionWorld->m_players[i]->isComputer())
                add(WorldPlayerIndexIncludingGaia(i), fact, parameter);
            break;
        case -103:
            if (isAIComputerAlly(WorldPlayerIndexIncludingGaia(i)))
                add(WorldPlayerIndexIncludingGaia(i), fact, parameter);
            break;
        case -104:
            if (isAIComputerEnemy(WorldPlayerIndexIncludingGaia(i)))
                add(WorldPlayerIndexIncludingGaia(i), fact, parameter);
            break;
        case -105:
            if (isAIComputerNeutral(WorldPlayerIndexIncludingGaia(i)))
                add(WorldPlayerIndexIncludingGaia(i), fact, parameter);
            break;
        case -106:
            if (isAIEnemy(WorldPlayerIndexIncludingGaia(i)))
                add(WorldPlayerIndexIncludingGaia(i), fact, parameter);
            break;
        case -107:
            if (isAIHuman(WorldPlayerIndexIncludingGaia(i)))
                add(WorldPlayerIndexIncludingGaia(i), fact, parameter);
            break;
        case -108:
            if (isAIHumanAlly(WorldPlayerIndexIncludingGaia(i)))
                add(WorldPlayerIndexIncludingGaia(i), fact, parameter);
            break;
        case -109:
            if (isAIHumanEnemy(WorldPlayerIndexIncludingGaia(i)))
                add(WorldPlayerIndexIncludingGaia(i), fact, parameter);
            break;
        case -110:
            if (isAIHumanNeutral(WorldPlayerIndexIncludingGaia(i)))
                add(WorldPlayerIndexIncludingGaia(i), fact, parameter);
            break;
        case -111:
            if (isAINeutral(WorldPlayerIndexIncludingGaia(i)))
                add(WorldPlayerIndexIncludingGaia(i), fact, parameter);
            break;
        }
    }
    g_aiActionInformationAI->setGoal(goal - 1, sum);
}

// 0x4e9470
// up-get-focus-fact: a fact's value as the focus player (strategic number
// 251) sees it, into a goal. TODO(decomp): the player is checked against the
// count of the world's players with <=, as in the executable.
void actionUpGetFocusFact(int fact, int parameter, int goal)
{
    int player = g_aiActionPlayer->getStrategicNumber(251);
    WorldPlayer *self = g_aiActionPlayer;
    if ((unsigned int)(player - 1) <= 7 && player <= (int)g_aiActionWorld->m_players.size()) {
        setAIActionPlayer(g_aiActionWorld->m_players[player].get());
        int value = getAIFactValue(fact, parameter);
        setAIActionPlayer(self);
        g_aiActionInformationAI->setGoal(goal - 1, value);
    }
}

// 0x4e94f0, 0x4e35b0 (lambda)
// up-get-player-fact: a fact's value as another player (of the world, 1
// to 8; the first of an any- set, remembered as the set's) sees it, into a
// goal.
// TODO(decomp): the player is let equal the count of the world's players,
// as in the executable. The lambda keeps a stack cookie in the executable
// that this build does not make (as forAIPlayerSet's; layout only).
void actionUpGetPlayerFact(int player, int fact, int parameter, int goal)
{
    auto resolve = [](int player) -> WorldPlayerIndexIncludingGaia {
        if ((unsigned int)(player + 111) <= 10) {
            for (unsigned int i = 1; i < g_aiActionWorld->m_players.size(); i++) {
                switch (player) {
                case -101:
                    if (isAIAlly(WorldPlayerIndexIncludingGaia(i))) {
                        rememberAIFactPlayer(0, i);
                        return WorldPlayerIndexIncludingGaia(i);
                    }
                    break;
                case -102:
                    if (g_aiActionWorld->m_players[i]->isComputer()) {
                        rememberAIFactPlayer(1, i);
                        return WorldPlayerIndexIncludingGaia(i);
                    }
                    break;
                case -103:
                    if (isAIComputerAlly(WorldPlayerIndexIncludingGaia(i))) {
                        rememberAIFactPlayer(2, i);
                        return WorldPlayerIndexIncludingGaia(i);
                    }
                    break;
                case -104:
                    if (isAIComputerEnemy(WorldPlayerIndexIncludingGaia(i))) {
                        rememberAIFactPlayer(3, i);
                        return WorldPlayerIndexIncludingGaia(i);
                    }
                    break;
                case -105:
                    if (isAIComputerNeutral(WorldPlayerIndexIncludingGaia(i))) {
                        rememberAIFactPlayer(4, i);
                        return WorldPlayerIndexIncludingGaia(i);
                    }
                    break;
                case -106:
                    if (isAIEnemy(WorldPlayerIndexIncludingGaia(i))) {
                        rememberAIFactPlayer(5, i);
                        return WorldPlayerIndexIncludingGaia(i);
                    }
                    break;
                case -107:
                    if (isAIHuman(WorldPlayerIndexIncludingGaia(i))) {
                        rememberAIFactPlayer(6, i);
                        return WorldPlayerIndexIncludingGaia(i);
                    }
                    break;
                case -108:
                    if (isAIHumanAlly(WorldPlayerIndexIncludingGaia(i))) {
                        rememberAIFactPlayer(7, i);
                        return WorldPlayerIndexIncludingGaia(i);
                    }
                    break;
                case -109:
                    if (isAIHumanEnemy(WorldPlayerIndexIncludingGaia(i))) {
                        rememberAIFactPlayer(8, i);
                        return WorldPlayerIndexIncludingGaia(i);
                    }
                    break;
                case -110:
                    if (isAIHumanNeutral(WorldPlayerIndexIncludingGaia(i))) {
                        rememberAIFactPlayer(9, i);
                        return WorldPlayerIndexIncludingGaia(i);
                    }
                    break;
                case -111:
                    if (isAINeutral(WorldPlayerIndexIncludingGaia(i))) {
                        rememberAIFactPlayer(10, i);
                        return WorldPlayerIndexIncludingGaia(i);
                    }
                    break;
                }
            }
        }
        return WorldPlayerIndexIncludingGaia(player);
    };
    unsigned int other = resolve(player).m_value;
    if (other - 1 <= 7 && (int)other <= (int)g_aiActionWorld->m_players.size()) {
        WorldPlayer *self = g_aiActionPlayer;
        setAIActionPlayer(g_aiActionWorld->m_players[other].get());
        int value = getAIFactValue(fact, parameter);
        setAIActionPlayer(self);
        g_aiActionInformationAI->setGoal(goal - 1, value);
    }
}

// 0x4e9570
// up-get-target-fact: the same of the target player (strategic number 249).
void actionUpGetTargetFact(int fact, int parameter, int goal)
{
    int player = g_aiActionPlayer->getStrategicNumber(249);
    WorldPlayer *self = g_aiActionPlayer;
    if ((unsigned int)(player - 1) <= 7 && player <= (int)g_aiActionWorld->m_players.size()) {
        setAIActionPlayer(g_aiActionWorld->m_players[player].get());
        int value = getAIFactValue(fact, parameter);
        setAIActionPlayer(self);
        g_aiActionInformationAI->setGoal(goal - 1, value);
    }
}

// 0x4e95f0
// up-get-threat-data: the latest threat against the player (of any
// class): the time since it (milliseconds), the attacking player, its
// object's class and the target's class; the largest time and -1 each
// with none.
void FUN_004e95f0(int elapsedGoal, int playerGoal, int sourceClassGoal, int targetClassGoal)
{
    TribeInformationEntry28 *threat = g_aiActionInformationAI->findLatestThreat(-1);
    if (threat != NULL) {
        actionSetGoal(elapsedGoal, g_aiActionWorld->m_worldTime - threat->m_time);
        actionSetGoal(playerGoal, threat->m_attackingPlayer);
        actionSetGoal(sourceClassGoal, threat->unk_0x1a);
        actionSetGoal(targetClassGoal, threat->unk_0x1c);
        return;
    }
    actionSetGoal(elapsedGoal, 0x7fffffff);
    actionSetGoal(playerGoal, -1);
    actionSetGoal(sourceClassGoal, -1);
    actionSetGoal(targetClassGoal, -1);
}

// 0x4e9690
// up-get-treaty-data: the seconds left of the treaty, 0 with none on.
void FUN_004e9690(int goal)
{
    World *world = static_cast<World *>(g_game->world.get());
    int remaining = 0;
    if (world->isTreatyOn() != 0)
        remaining = world->getTreatyRemaining();
    actionSetGoal(goal, remaining);
}

// 0x4e96d0
// up-get-victory-data: the player nearest to winning, the game's mode, and
// what that player has to reach (plus 4 when positive; -1 for nothing).
// For each player of the world (not Gaia) still in the game, by the mode:
// 6, the first with attribute 14 above 0 (the world's +0x2a0 to reach);
// 10, the first with a master 0x11e or attribute 7 at the world's +0x214;
// 11, the first not to be eliminated by sudden death or with an object of
// kind 0x6d; 8, the player's countdown; any other, the score to reach when
// the victory is 7, else the lowest countdown or relic count, and the
// player with it. Without a winner so far, the player with the most points
// of its victory conditions.
// 0.936 (case 6's select written in the
// executable's sense, `!(held > 0) ? leader : i`, NaN alike): the calls,
// their arguments, the tests and the stores match in order; the frame
// slots and the loop's first test (the executable tests the vector's
// bytes) differ. Two attempts.
// In ehstates.py the first divergence is a state store: the same six
// states, the second player read placed after the loop test here; block
// placement, not a temporary. Not tried further.
void FUN_004e96d0(int playerGoal, int modeGoal, int valueGoal)
{
    int bestPoints = 0;
    int value = -1;
    int leader = 1;
    for (int i = 1; i < (int)g_aiActionWorld->m_players.size(); i++) {
        WorldPlayer *player;
        if (g_aiActionWorld->m_players.size() <= 0 || (player = g_aiActionWorld->m_players[i].get()) == NULL
            || player->m_gameStatus == 2 || player->m_hasDropped != 0 || player->m_hasResigned != 0)
            continue;
        bool reached = false;
        bool byPoints = false;
        switch (g_game->getGameOptions().pointer->mGameMode) {
        case 6: {
            float held = player->m_attributes[14];
            if (held > 0.0f)
                value = (int)g_aiActionWorld->m_wonderCountdown;
            else
                byPoints = true;
            leader = !(held > 0.0f) ? leader : i;
            reached = held > 0.0f;
            break;
        }
        case 10:
            if (player->m_masterCounts[0x11e] > 0
                || player->m_attributes[7] == (float)g_aiActionWorld->m_artifactCount) {
                leader = i;
                goto done;
            }
            byPoints = true;
            break;
        case 11:
            if (!player->m_suddenDeathCanBeEliminated || player->findNextObjectOfMaster(0x6d, NULL) != NULL) {
                leader = i;
                goto done;
            }
            byPoints = true;
            break;
        case 8: {
            int countdown = 0;
            g_game->getCountdown(WorldPlayerIndexIncludingGaia(player->m_index), &countdown);
            if (countdown >= 0)
                value = countdown;
            byPoints = true;
            break;
        }
        default: {
            if (g_game->getGameOptions().pointer->mVictory.m_type == 7) {
                value = (int)g_aiActionWorld->m_countdownClock;
                byPoints = true;
                break;
            }
            int countdown = 0;
            g_game->getCountdown(WorldPlayerIndexIncludingGaia(player->m_index), &countdown);
            if (countdown >= 0 && (value < 0 || countdown < value)) {
                value = countdown;
                leader = i;
            }
            int relics = (int)player->m_artifactHeldTime;
            if (relics >= 0 && (value < 0 || relics < value)) {
                value = relics;
                leader = i;
            }
            byPoints = value < 0;
            break;
        }
        }
        if (byPoints) {
            int points = player->m_victoryConditions->getScore();
            if (points > bestPoints) {
                leader = i;
                bestPoints = points;
            }
        } else if (reached) {
            break;
        }
    }
done:
    actionSetGoal(playerGoal, leader);
    actionSetGoal(modeGoal, g_game->getGameOptions().pointer->mGameMode);
    actionSetGoal(valueGoal, value > 0 ? value + 4 : value);
}

// 0x4e9a10
// The rules the pass skips after this one's (back when negative).
void actionUpJumpRule(int offset)
{
    g_aiActionExpert->m_jump = (short)offset;
}

// 0x4e9a30
// A goal changed by a value taken by the operator's kind (c:, s:, g:): set,
// added, taken away, multiplied, divided (rounded), the smaller or the
// larger kept, the remainder, negated (the value not used), divided
// (truncated), a percentage of it, or it as a percentage. A division or
// remainder by 0 keeps the goal.
void actionUpModifyGoal(int goal, int op, int value)
{
    int current = aiActionOperandValue(2, goal);
    value = aiActionOperandValue(aiMathOperandKind(op), value);
    switch (aiMathBaseOperator(op)) {
    case 2:
        actionSetGoal(goal, current + value);
        break;
    case 3:
        actionSetGoal(goal, current - value);
        break;
    case 4:
        actionSetGoal(goal, current * value);
        break;
    case 5:
        if (value != 0)
            current = (int)((float)current / (float)value + 0.5f);
        actionSetGoal(goal, current);
        break;
    case 6:
        actionSetGoal(goal, Min(current, value));
        break;
    case 7:
        actionSetGoal(goal, Max(current, value));
        break;
    case 8:
        if (value != 0)
            current = current % value;
        actionSetGoal(goal, current);
        break;
    case 9:
        actionSetGoal(goal, -current);
        break;
    case 10:
        if (value != 0)
            current = current / value;
        actionSetGoal(goal, current);
        break;
    case 11:
        actionSetGoal(goal, current * value / 100);
        break;
    case 12:
        if (value != 0)
            current = current * 100 / value;
        actionSetGoal(goal, current);
        break;
    case 1:
        actionSetGoal(goal, value);
        break;
    }
}

// 0x4e9c00
// The same of a strategic number (its value worked out first).
void actionUpModifySn(int number, int op, int value)
{
    value = aiActionOperandValue(aiMathOperandKind(op), value);
    int current = aiActionOperandValue(1, number);
    switch (aiMathBaseOperator(op)) {
    case 1:
        actionSetStrategicNumber(number, value);
        break;
    case 2:
        actionSetStrategicNumber(number, current + value);
        break;
    case 3:
        actionSetStrategicNumber(number, current - value);
        break;
    case 4:
        actionSetStrategicNumber(number, current * value);
        break;
    case 5:
        if (value != 0)
            current = (int)((float)current / (float)value + 0.5f);
        actionSetStrategicNumber(number, current);
        break;
    case 6:
        actionSetStrategicNumber(number, Min(current, value));
        break;
    case 7:
        actionSetStrategicNumber(number, Max(current, value));
        break;
    case 8:
        if (value != 0)
            current = current % value;
        actionSetStrategicNumber(number, current);
        break;
    case 9:
        actionSetStrategicNumber(number, -current);
        break;
    case 10:
        if (value != 0)
            current = current / value;
        actionSetStrategicNumber(number, current);
        break;
    case 11:
        actionSetStrategicNumber(number, current * value / 100);
        break;
    case 12:
        if (value != 0)
            current = current * 100 / value;
        actionSetStrategicNumber(number, current);
        break;
    }
}

// 0x4e9dc0
// up-request-hunters: a number of hunters (an operand by its kind) asked
// of the tactical AI.
void actionUpRequestHunters(int kind, int count)
{
    g_aiActionTacticalAI->requestHunters(aiActionOperandValue(kind, count));
}

// 0x4e9de0
// up-reset-unit: the player's units of a type (an operand by its kind; 83
// any villager) told to stop; for -1, every one but of the classes 2, 3, 4,
// 19, 20, 21, 49 and 50.
void actionUpResetUnit(int kind, int type)
{
    int id = aiActionOperandValue(kind, type);
    for (int i = 0; i < g_aiActionPlayer->m_objects->m_count; i++) {
        RGE_Static_Object *object = g_aiActionPlayer->m_objects->m_list[i];
        RGE_Master_Static_Object *master = object->m_master;
        if (id == -1) {
            short objectClass = master->m_objectClass;
            if (objectClass != 4 && objectClass != 21 && objectClass != 2 && objectClass != 19 && objectClass != 20
                && objectClass != 49 && objectClass != 50 && objectClass != 3)
                g_aiActionTacticalAI->stopUnit(object->m_id, 100);
        } else if (master->m_id == id || (id == 83 && master->m_objectClass == 4)) {
            g_aiActionTacticalAI->stopUnit(object->m_id, 100);
        }
    }
}

// 0x4e9e90
// up-retask-gatherers: a number (an operand by its kind) of a resource's
// gatherers retasked.
void actionUpRetaskGatherers(int resource, int kind, int count)
{
    g_aiActionTacticalAI->retaskGatherers(resource, aiActionOperandValue(kind, count));
}

// 0x4e9ec0
// up-retreat-now: the soldiers called back.
void actionUpRetreatNow()
{
    g_aiActionTacticalAI->retreatNow();
}

// 0x4e9ed0
// up-send-scout: a unit of a group (103 to 108; the kinds of unit tried in
// turn) sent to scout toward a position: 1 the map's middle mirrored from
// the town centre (both ways), 3 the target player's town centre (the
// strategic number 249), 5 mirrored across x only, 6 toward the enemies
// from its start (the random map's, unless its +0x8 is set: then as 1);
// otherwise the map's middle.
void actionUpSendScout(int group, int position)
{
    float x = 0.0f;
    float y = 0.0f;
    float middleX = (float)g_aiActionWorld->m_map->m_width / 2.0f;
    float middleY = (float)g_aiActionWorld->m_map->m_height / 2.0f;
    switch (position) {
    case 6:
        if (!g_randomMapInfo.m_randomizePositions) {
            g_randomMapInfo.findScoutPlace(g_aiActionWorld, WorldPlayerIndexIncludingGaia(g_aiActionPlayer->m_index), &x, &y);
            break;
        }
    // fall through
    case 1: {
        RGE_Static_Object *town = g_aiActionPlayer->m_ai->findObject(-1, 0x6d, -1, -1, -1, -1, -1, -1, -1, -1);
        if (town == NULL)
            return;
        x = (float)((middleX > town->m_x) * 2 - 1) * (float)fabs(middleX - town->m_x) + middleX;
        y = (float)((middleY > town->m_y) * 2 - 1) * (float)fabs(middleY - town->m_y) + middleY;
        break;
    }
    case 3:
        if (g_aiActionTacticalAI->getStrategicNumber(249) > 0) {
            WorldPlayer *target = g_aiActionWorld->m_players[g_aiActionTacticalAI->getStrategicNumber(249)].get();
            x = (float)target->getTownCenterX();
            y = (float)target->getTownCenterY();
        }
        break;
    case 5: {
        RGE_Static_Object *town = g_aiActionPlayer->m_ai->findObject(-1, 0x6d, -1, -1, -1, -1, -1, -1, -1, -1);
        if (town == NULL)
            return;
        x = (float)((middleX > town->m_x) * 2 - 1) * (float)fabs(middleX - town->m_x) + middleX;
        y = town->m_y;
        break;
    }
    default:
        x = middleX;
        y = middleY;
        break;
    }
    int unit;
    switch (group) {
    case 103:
        unit = g_aiActionInformationAI->findNearestObject(0x16, x, y);
        if (unit != -1)
            break;
        unit = g_aiActionInformationAI->findNearestObject(2, x, y);
        if (unit != -1)
            break;
        unit = g_aiActionInformationAI->findNearestObject(0x15, x, y);
        break;
    case 104:
        unit = g_aiActionInformationAI->findNearestObject(0x14, x, y);
        break;
    case 105:
        unit = g_aiActionInformationAI->findNearestObject(0x15, x, y);
        break;
    case 106:
        unit = g_aiActionInformationAI->findNearestObject(2, x, y);
        break;
    case 108:
        unit = g_aiActionInformationAI->findNearestObject(0x12, x, y);
        break;
    default:
        unit = g_aiActionInformationAI->findNearestObject(0x2f, x, y);
        if (unit != -1)
            break;
        unit = g_aiActionInformationAI->findNearestObject(0xc, x, y);
        if (unit != -1)
            break;
        unit = g_aiActionInformationAI->findNearestObject(6, x, y);
        if (unit != -1)
            break;
        unit = g_aiActionInformationAI->findNearestObject(-1, x, y);
        break;
    }
    if (unit != -1)
        g_aiActionTacticalAI->sendScout(unit, x, y);
}

// 0x4ea300
// up-set-placement-data: the tactical AI's placement of buildings by a
// player (or the player a set's fact held for), an object and a distance
// (an operand by its kind).
void actionUpSetPlacementData(int player, int object, int kind, int value)
{
    int distance = aiActionOperandValue(kind, value);
    if ((unsigned int)(player - 101) <= 10) {
        player = getAIRememberedPlayer(player);
        if (player == -1)
            return;
    }
    TribeTacticalAIModule *tactical = g_aiActionTacticalAI;
    tactical->m_placementPlayer = player;
    tactical->m_placementObject = object;
    tactical->m_placementDistance = distance;
}
