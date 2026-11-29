// taimdmd.cpp: the computer player's AI, its main decision module
// (taimdmd.h).
//
// Original path: game/ai/taimdmd.cpp (source anchor 0x516c80, with
// game/settings/difficulty.h). The file runs from 0x514ae0 to 0x5176e0 (the
// resource AI's file follows). Written: the constructor of a new game's AI
// and the destructor, the slots, the update (slot 12) and the save (slot
// 15), the constructor that reads the AI from a saved game (0x514ae0).
// Not reconstructed yet: the rest. The AI's messages
// (0x515fe0, processMessage) are written: WorldPlayer's slot 14 passes them on.
//
// Not written here (the compiler's):
//   0x5158d0               the deleting destructor
// GameOptions::getDifficulty, inline in game/settings/gameoptions.h, is
// claimed where its copy kept out of line lies (0x515990).

#include "game/ai/taimdmd.h"

#include <string.h>

#include "game/basegame.h"
#include "game/game.h"
#include "game/settings/difficulty.h"
#include "game/settings/gameoptions.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "m_s_obj.h"
#include "obj_list.h"
#include "map.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "tcommand.h"
#include "game/ai/taiscript.h"
#include "engine/serialize/stream.h"
#include "keptoutofline.h"

// ManagedArray<int>'s constructor with a step: the executable calls its
// out-of-line copy (0x511ed0, taiinfmd.cpp) from 0x5159f0.
template <>
ManagedArray<int>::ManagedArray(int growBy);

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

// 0x514ae0
// The load. Older saved games: to 1.2 without the words +0x9020 to
// +0x9034, to 7.08 without +0x9038 on (the nine at +0x9040 zeroed), to
// 10.89 without the buildings last used (-1 each).
// TODO(decomp): after the modules' loads the result is assigned a copy of
// itself, as in the base's load (aimdmd.cpp).
TribeMainDecisionAIModule::TribeMainDecisionAIModule(int player, const char *script, WorldPlayer *worldPlayer,
                                                     Result *result, Stream *stream)
    : MainDecisionAIModule(player, worldPlayer, result, stream), m_buildAI(player, result, stream),
      m_constructionAI(player, result, stream), m_diplomacyAI(player, result, stream),
      m_emotionalAI(player, result, stream), m_informationAI(player, result, stream),
      m_resourceAI(player, result, stream), m_strategyAI(player, result, stream), m_tacticalAI(player, result, stream),
      m_tradeAI(player, result, stream)
{
    m_player2 = worldPlayer;
    m_isFirstPass = 1;
    unk_0x9010 = 1;
    m_strategyCountdown = player;
    unk_0x9018[0] = 0;
    unk_0x9018[1] = 0;
    unk_0x9018[8] = 0;
    unk_0x9018[9] = 0;
    *result = Result(*result);
    if (result->failure)
        return;
    setPlayer(player, script);
    if (DAT_00aeefc4 != 0)
        setLogging(1);
    else
        setLogging(0);

    m_buildAI.setMainAI(this);
    m_constructionAI.setMainAI(this);
    m_diplomacyAI.setMainAI(this);
    m_emotionalAI.setMainAI(this);
    m_informationAI.setMainAI(this);
    m_resourceAI.setMainAI(this);
    m_strategyAI.setMainAI(this, 1);
    m_tacticalAI.setMainAI(this);
    m_tradeAI.setMainAI(this);

    m_buildAI.setPlayer(player, script);
    m_constructionAI.setPlayer(player, script);
    m_diplomacyAI.setPlayer(player, script);
    m_emotionalAI.setPlayer(player, script);
    m_informationAI.setPlayer(player, script);
    m_resourceAI.setPlayer(player, script);
    m_strategyAI.setPlayer(player, script);
    m_tacticalAI.setPlayer(player, script);
    m_tradeAI.setPlayer(player, script);

    *result = readMarker(stream, "AiMarker2", 12.34f, DAT_00aad354);
    if (result->failure)
        return;
    *result = stream->Read(&m_strategyCountdown, 4);
    if (result->failure)
        return;
    *result = stream->Read(&unk_0x9018[0], 4);
    if (result->failure)
        return;
    *result = stream->Read(&unk_0x9018[1], 4);
    if (result->failure)
        return;
    if (g_readVersion >= 1.2f) {
        *result = stream->Read(&unk_0x9018[2], 4);
        if (result->failure)
            return;
        *result = stream->Read(&unk_0x9018[3], 4);
        if (result->failure)
            return;
        *result = stream->Read(&unk_0x9018[4], 4);
        if (result->failure)
            return;
        *result = stream->Read(&unk_0x9018[5], 4);
        if (result->failure)
            return;
        *result = stream->Read(&unk_0x9018[6], 4);
        if (result->failure)
            return;
        *result = stream->Read(&unk_0x9018[7], 4);
        if (result->failure)
            return;
    }
    if (g_readVersion >= 7.08f) {
        *result = stream->Read(&unk_0x9018[8], 4);
        if (result->failure)
            return;
        *result = stream->Read(&unk_0x9018[9], 4);
        if (result->failure)
            return;
        *result = stream->Read(unk_0x9040, sizeof(unk_0x9040));
        if (result->failure)
            return;
    } else {
        memset(unk_0x9040, 0, sizeof(unk_0x9040));
    }
    *result = readMarker(stream, "AiMarker1", 12.34f, DAT_00aad350);
    if (result->failure)
        return;
    if (g_readVersion >= 10.89f) {
        for (int i = 0; i < 10; i++) {
            *result = stream->Read(&m_lastBuildings[i], 4);
            if (result->failure)
                return;
        }
    } else {
        for (int i = 0; i < 10; i++)
            m_lastBuildings[i] = -1;
    }
    *result = readMarker(stream, "AiMarker3", 12.34f, DAT_00aad358);
}

// 0x5153a0
// 0.929: the calls, their arguments and the stores are the executable's, in
// its order; the executable pushes the player from the frame at each call
// where this keeps it in a register (two attempts; layout only).
TribeMainDecisionAIModule::TribeMainDecisionAIModule(int unk, int player, const char *script,
                                                     WorldPlayer *worldPlayer)
    : MainDecisionAIModule(unk, player, worldPlayer), m_buildAI(unk, player), m_constructionAI(unk, player),
      m_diplomacyAI(unk, player), m_emotionalAI(unk, player), m_informationAI(unk, player),
      m_resourceAI(unk, player, 4, 500, 0, 1000), m_strategyAI(unk, player), m_tacticalAI(unk, player),
      m_tradeAI(unk, player)
{
    m_player2 = worldPlayer;
    m_isFirstPass = 1;
    unk_0x9010 = 1;
    m_strategyCountdown = player;
    for (int i = 0; i < 10; i++)
        unk_0x9018[i] = 0;
    setPlayer(player, script);
    for (int i = 0; i < 10; i++)
        m_lastBuildings[i] = -1;
    setLogging(DAT_00aeefc4 != 0 ? 1 : 0);

    m_buildAI.setMainAI(this);
    m_constructionAI.setMainAI(this);
    m_diplomacyAI.setMainAI(this);
    m_emotionalAI.setMainAI(this);
    m_informationAI.setMainAI(this);
    m_resourceAI.setMainAI(this);
    m_strategyAI.setMainAI(this, 0);
    m_tacticalAI.setMainAI(this);
    m_tradeAI.setMainAI(this);

    m_buildAI.setPlayer(player, script);
    m_constructionAI.setPlayer(player, script);
    m_diplomacyAI.setPlayer(player, script);
    m_emotionalAI.setPlayer(player, script);
    m_informationAI.setPlayer(player, script);
    m_resourceAI.setPlayer(player, script);
    m_strategyAI.setPlayer(player, script);
    m_tacticalAI.setPlayer(player, script);
    m_tradeAI.setPlayer(player, script);

    // The object types the information AI keeps track of.
    m_informationAI.addTrackedType(0, 0x3b);
    m_informationAI.addTrackedType(0, 0x30);
    m_informationAI.addTrackedType(0, 0x41);
    m_informationAI.addTrackedType(0, 0x473);
    m_informationAI.addTrackedType(0, 0x35);
    m_informationAI.addTrackedType(0, 0x336);
    m_informationAI.addTrackedType(0, 0x3a8);
    m_informationAI.addTrackedType(0, 0x32);
    m_informationAI.addTrackedType(0, 0x4a3);
    m_informationAI.addTrackedType(1, 0x11c);
    for (int type = 0x15c; type <= 0x15f; type++)
        m_informationAI.addTrackedType(1, type);
    for (int type = 0x18f; type <= 0x19e; type++)
        m_informationAI.addTrackedType(1, type);
    m_informationAI.addTrackedType(2, 0x66);
    m_informationAI.addTrackedType(3, 0x42);

    m_emotionalAI.setPersonality(0);
    memset(unk_0x9040, 0, sizeof(unk_0x9040));
}

// 0x5157f0, 0x5158d0 (deleting)
TribeMainDecisionAIModule::~TribeMainDecisionAIModule()
{
}

// 0x515900
int TribeMainDecisionAIModule::addObject(RGE_Static_Object *object)
{
    if (object == NULL)
        return 0;
    m_tacticalAI.addObject(object);
    m_informationAI.addObject(object);
    return MainDecisionAIModule::addObject(object);
}

// 0x515940
int TribeMainDecisionAIModule::isOfActionTargetClass(int id, int unk)
{
    RGE_Static_Object *object = getObject(id);
    if (object != NULL && object->m_master->m_objectClass == getActionTargetClass(unk))
        return 1;
    return 0;
}

// 0x515980
void TribeMainDecisionAIModule::detask(int id)
{
    m_tacticalAI.detask(id);
}

// 0x515990
// GameOptions::getDifficulty (gameoptions.h), kept out of line here; the
// tactical AI's 0x5328c0 calls it.
KEPT_OUT_OF_LINE(GameOptions::getDifficulty);

// 0x5159f0
// A building of the player of a type to train or research at, taken in
// turn: of its objects (+0xf4, up to 16 of them), those of the type that
// are buildings (80) standing (state 2) with a unit AI, not researching
// (task 103), not training with their queue at the most (2 when the
// strategic number 264 is 1, else 1), not waited on by the build AI;
// a dock (45) only, when the number 281 is 1, with a building or ship
// (class 3, 20, 21, 22) of another player known in its zone, when it is
// 2 with one seen there in the last 305 seconds. The one after the
// building last used for the type's kind (0x515e00, +0x9064), the first
// when that is the last; the last found when none was used. NULL for none.
// Exact (the list of classes' constructor calls ManagedArray<int>'s
// out-of-line copy, 0x511ed0, as the executable does; the `+id` is
// lever cc).
RGE_Static_Object *TribeMainDecisionAIModule::findAvailableBuilding(int type)
{
    if (type == -1 || aiObjectCount(m_worldPlayer, type) == 0)
        return NULL;
    int count = 0;
    int mostQueued = getStrategicNumber(264) == 1 ? 2 : 1;
    RGE_Static_Object *buildings[16];
    for (int i = 0; i < m_objects.m_count; i++) {
        RGE_Static_Object *object = m_worldPlayer->m_world->getObject(m_objects[i]);
        if (object == NULL || object->m_master->m_id != type || object->m_state != 2
            || object->m_master->m_masterType != 80 || object->getUnitAI() == NULL)
            continue;
        TRIBE_Building_Object *building = (TRIBE_Building_Object *)object;
        short task;
        short itemId;
        short percent;
        if (building->getCurrentActivity(&task, &itemId, &percent, 0, 0) && task == 103)
            continue;
        if (building->getTrainingProgress((short *)&itemId, (short *)&percent) && building->m_queueCount >= mostQueued)
            continue;
        int id = object->m_id;
        if (m_buildAI.m_waitingBuildings.find(+id) != m_buildAI.m_waitingBuildings.end())
            continue;
        if (type == 45) {
            int setting = getStrategicNumber(281);
            if (setting != 0) {
                ManagedArray<int> classes(16);
                classes.add(3);
                classes.add(20);
                classes.add(21);
                classes.add(22);
                if (setting == 1) {
                    if (!m_informationAI.hasOtherInZone(object->getOwnZone(), &classes))
                        continue;
                } else if (setting == 2) {
                    TribeInformationEntry34 *seen = m_informationAI.findLastSeenInZone(object->getOwnZone(), &classes);
                    if (seen == NULL || (unsigned int)(g_game->world->m_worldTime - seen->m_seenTime) > 305000)
                        continue;
                }
            }
        }
        buildings[count] = object;
        count++;
        if (count >= 16)
            break;
    }
    if (count == 0)
        return NULL;
    RGE_Static_Object *last = getLastBuilding(getBuildingKind(type));
    if (last == NULL)
        return buildings[count - 1];
    RGE_Static_Object *chosen = buildings[0];
    int found = 0;
    for (int i = 0; i < count; i++) {
        RGE_Static_Object *building = buildings[i];
        if (found) {
            chosen = building;
            break;
        }
        if (building == last)
            found = 1;
    }
    return chosen;
}

// 0x515da0
// The building last used for a kind (+0x9064), NULL for none.
RGE_Static_Object *TribeMainDecisionAIModule::getLastBuilding(int kind)
{
    int id = m_lastBuildings[kind];
    if (id == -1)
        return NULL;
    return m_worldPlayer->m_world->getObject(id);
}

// 0x515dd0
int TribeMainDecisionAIModule::getKnownBuildingCount(int unk)
{
    return m_informationAI.getKnownBuildingCount(unk);
}

// 0x515de0
int TribeMainDecisionAIModule::getKnownNonWallBuildingCount(int unk)
{
    return m_informationAI.getKnownNonWallBuildingCount(unk);
}

// 0x515df0
int TribeMainDecisionAIModule::getStrategicNumber(int unk)
{
    return m_tacticalAI.getStrategicNumber(unk);
}

// 0x515e00
// The kind of a building that trains or researches (its place in
// +0x9064): the barracks (12) 2, the dock (45) 5, the siege workshop (49)
// 7, the castle (82) 3, the market (84) 6, the monastery (104) 4, the
// archery range (87) 1, the blacksmith (101) 8, the town centre (109) 9;
// 0 for another.
int TribeMainDecisionAIModule::getBuildingKind(int type)
{
    switch (type) {
    case 87:
        return 1;
    case 12:
        return 2;
    case 82:
        return 3;
    case 104:
        return 4;
    case 45:
        return 5;
    case 84:
        return 6;
    case 49:
        return 7;
    case 101:
        return 8;
    case 109:
        return 9;
    }
    return 0;
}

// 0x515f00
int TribeMainDecisionAIModule::isMovable(int id)
{
    RGE_Static_Object *object = getObject(id);
    if (object != NULL) {
        short objectClass = object->m_master->m_objectClass;
        if (objectClass != 3 && objectClass != 27 && objectClass != 30 && objectClass != 31 && objectClass != 5
            && objectClass != 33 && objectClass != 7 && objectClass != 8 && objectClass != 32 && objectClass != 16
            && objectClass != 14 && objectClass != 15)
            return 1;
    }
    return 0;
}

// 0x515f70
int TribeMainDecisionAIModule::getActionTargetClass(int unk)
{
    switch (unk) {
    case 602:
    case 605:
    case 609:
    case 613:
    case 632:
        return 4;
    case 619:
    case 620:
        return 3;
    default:
        return MainDecisionAIModule::getActionTargetClass(unk);
    }
}

// 0x515fe0
// same 0.984: the calls, tests and stores are the executable's in order;
// the executable pushes the command's byte (1, or 0 for a computer on the
// easiest level) on two paths that meet before the call, where this build
// repeats the call's set-up (two attempts; layout only).
int TribeMainDecisionAIModule::processMessage(int from, int kind, int value1, int value2, int value3)
{
    switch (kind) {
    case 0:
        m_informationAI.exploreWholeMap();
        return 1;
    case 8:
        m_tacticalAI.attackNow();
        return 1;
    case 1:
        if (from != m_worldPlayer->m_index && m_player2->m_objects->findObject(0x54, -1.0f, -1.0f, 1, 2, NULL) != NULL)
            m_player2->sendTribute(from, value1, (float)value2, m_player2->m_attributes[46]);
        return 1;
    case 2:
    case 3:
        if (from != m_worldPlayer->m_index) {
            m_tacticalAI.helpAttack(from, value1, value2, value3);
            return 1;
        }
        return 1;
    case 7:
        unk_0x9018[9] = value1;
        m_tacticalAI.setStrategicNumber(0xd9, 1);
        return 1;
    case 6:
        m_diplomacyAI.setUnbounded(value1, 1);
        switch (value2) {
        case 0:
            m_diplomacyAI.setFeeling(value1, 0, 100);
            m_diplomacyAI.requestRelation(value1, 3);
            break;
        case 1:
            m_diplomacyAI.setFeeling(value1, 0, 49);
            m_diplomacyAI.setFeeling(value1, 2, 49);
            m_diplomacyAI.requestRelation(value1, 1);
            break;
        case 2: {
            m_diplomacyAI.setFeeling(value1, 2, 100);
            m_diplomacyAI.requestRelation(value1, 0);
            int level = g_game->getGameOptions().pointer->getDifficulty().pointer->m_id;
            if (level == 4 && m_worldPlayer->m_world->m_players[value1]->isComputer() != 0)
                static_cast<TRIBE_Command *>(m_worldPlayer->m_world->m_commands)
                    ->sendAlliedVictory(WorldPlayerIndexIncludingGaia(m_worldPlayer->m_index), 0);
            else
                static_cast<TRIBE_Command *>(m_worldPlayer->m_world->m_commands)
                    ->sendAlliedVictory(WorldPlayerIndexIncludingGaia(m_worldPlayer->m_index), 1);
            m_diplomacyAI.setUnbounded(value1, 0);
            return 1;
        }
        }
        m_diplomacyAI.setUnbounded(value1, 0);
        return 1;
    case 9:
        m_buildAI.addBuilding(value1, value2);
        // fall through
    default:
        return 0;
    }
}

// 0x516320
int TribeMainDecisionAIModule::removeObject(int id)
{
    m_tacticalAI.removeObject(id);
    m_buildAI.removeObject(id);
    m_informationAI.removeObject(id);
    return MainDecisionAIModule::removeObject(id);
}

// 0x516360
// Slot 15, the save: the base's (its objects), each module's in the order
// they are held (the information AI's by a direct call: its class has no
// slot 15), then its own numbers between markers. The last part is the
// write's of the step to the strategy's run, the ten words at +0x9018
// one by one, the nine at +0x9040 at once, and the ten buildings last used.
// Same 0.990: the executable calls the success's constructor kept out of
// line (0x4327c0) where this build inlines it.
Result TribeMainDecisionAIModule::save(Stream *stream)
{
    RESULT_CHECK_ELSE(MainDecisionAIModule::save(stream));
    RESULT_CHECK(m_buildAI.save(stream));
    RESULT_CHECK(m_constructionAI.save(stream));
    RESULT_CHECK(m_diplomacyAI.save(stream));
    RESULT_CHECK(m_emotionalAI.save(stream));
    RESULT_CHECK(m_informationAI.save(stream));
    RESULT_CHECK(m_resourceAI.save(stream));
    RESULT_CHECK(m_strategyAI.save(stream));
    RESULT_CHECK(m_tacticalAI.save(stream));
    RESULT_CHECK(m_tradeAI.save(stream));
    RESULT_CHECK(writeMarker(stream, "AiMarker2", DAT_00aad354));
    RESULT_CHECK(stream->Write(&m_strategyCountdown, 4));
    RESULT_CHECK(stream->Write(&unk_0x9018[0], 4));
    RESULT_CHECK(stream->Write(&unk_0x9018[1], 4));
    RESULT_CHECK(stream->Write(&unk_0x9018[2], 4));
    RESULT_CHECK(stream->Write(&unk_0x9018[3], 4));
    RESULT_CHECK(stream->Write(&unk_0x9018[4], 4));
    RESULT_CHECK(stream->Write(&unk_0x9018[5], 4));
    RESULT_CHECK(stream->Write(&unk_0x9018[6], 4));
    RESULT_CHECK(stream->Write(&unk_0x9018[7], 4));
    RESULT_CHECK(stream->Write(&unk_0x9018[8], 4));
    RESULT_CHECK(stream->Write(&unk_0x9018[9], 4));
    RESULT_CHECK(stream->Write(unk_0x9040, sizeof(unk_0x9040)));
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad350));
    for (int i = 0; i < 10; i++)
        RESULT_CHECK(stream->Write(&m_lastBuildings[i], 4));
    RESULT_CHECK(writeMarker(stream, "AiMarker3", DAT_00aad358));
    return Result("", 0);
}

// 0x516b70
void TribeMainDecisionAIModule::setLastBuilding(RGE_Static_Object *building)
{
    m_lastBuildings[getBuildingKind(building->m_master->m_id)] = building->m_id;
}

// 0x516ba0
void TribeMainDecisionAIModule::vfunc_2(int unk)
{
    m_buildAI.vfunc_2(unk);
    m_constructionAI.vfunc_2(unk);
    m_diplomacyAI.vfunc_2(unk);
    m_emotionalAI.vfunc_2(unk);
    m_informationAI.vfunc_2(unk);
    m_resourceAI.vfunc_2(unk);
    m_strategyAI.vfunc_2(unk);
    m_tacticalAI.vfunc_2(unk);
    m_tradeAI.vfunc_2(unk);
    MainDecisionAIModule::vfunc_2(unk);
}

// 0x516c50
void TribeMainDecisionAIModule::addTribute(int player, int resource, int amount)
{
    TribeInformationAIModule *informationAI = &m_informationAI;
    informationAI->m_tributeReceived[player - 1][resource] += amount;
    informationAI->m_tributeMemory[player - 1][resource] += amount;
}

// 0x516c80
// 0.940: the calls, their arguments, the random draws and the stores are the
// executable's in its order. The rest is the compiler's: frame slots and
// registers (this kept at -0x28, the counts swapped between slots).
// Difficulty::drawRandom would pass its header's own line (47) to
// debug_rand where the executable passes 108 (the `// :108` marker maps
// lines only in the file compare.py scores): the line is written out here.
int TribeMainDecisionAIModule::update(int unk)
{
    if (m_worldPlayer->m_world->m_gameState == 0 && m_isFirstPass == 1) {
        m_isFirstPass = 0;
        log("Initial Diplomacy Settings:");
        for (int i = 1; i < (int)m_worldPlayer->m_world->m_players.size(); i++)
            log("  Player #%d: Dislike=%d, Like=%d, Ambivalence=%d.", i, m_diplomacyAI.getFeeling(i, 0),
                m_diplomacyAI.getFeeling(i, 2), m_diplomacyAI.getFeeling(i, 1));
        m_strategyAI.update(0);
        m_informationAI.startGame();
        // The resources the script gives at the start.
        int amount = m_tacticalAI.getStrategicNumber(138);
        if (amount != 0)
            m_worldPlayer->sendAddResource(0, (float)amount);
        amount = m_tacticalAI.getStrategicNumber(139);
        if (amount != 0)
            m_worldPlayer->sendAddResource(3, (float)amount);
        amount = m_tacticalAI.getStrategicNumber(140);
        if (amount != 0)
            m_worldPlayer->sendAddResource(2, (float)amount);
        amount = m_tacticalAI.getStrategicNumber(141);
        if (amount != 0)
            m_worldPlayer->sendAddResource(1, (float)amount);
    }

    m_strategyCountdown++;
    if (m_strategyCountdown >= 20) {
        m_strategyAI.update(0);
        m_strategyCountdown = 0;
    }
    m_informationAI.update(0);

    // Once, after 10 seconds: the computer players' alliances.
    if (unk_0x9018[8] == 0 && (unsigned int)m_worldPlayer->m_world->m_worldTime > 10000) {
        unk_0x9018[8] = 1;
        World *world = (World *)m_worldPlayer->m_world;
        int computers = 0;
        int humans = 0;
        int alliedComputers = 0;
        int allied[9];
        for (int i = 1; i < (int)world->m_players.size(); i++) {
            WorldPlayer *player = world->m_players[i].get();
            if (player->isComputer() == 0) {
                humans++;
            } else {
                computers++;
                if (player->vfunc_4() == 1) {
                    alliedComputers++;
                    allied[i] = 1;
                } else {
                    allied[i] = 0;
                }
            }
        }
        // One computer player decides for all of them.
        if (world->m_controllingComputerPlayer == -1) {
            if (computers == 1) {
                world->m_controllingComputerPlayer = (char)m_worldPlayer->m_index;
            } else {
                int pick = debug_rand(__FILE__, __LINE__) % computers + 1; // :404
                for (int i = 1; i < (int)world->m_players.size(); i++) {
                    WorldPlayer *player = world->m_players[i].get();
                    if (player->isComputer() == 1 && --pick == 0)
                        world->m_controllingComputerPlayer = (char)player->m_index;
                }
            }
        }
        if (world->m_controllingComputerPlayer == (char)m_worldPlayer->m_index) {
            int half = (computers - humans) / 2;
            if (half < 0)
                half = 0;
            int givers = half <= alliedComputers ? half : alliedComputers;
            int count = g_game->getGameOptions().pointer->mGameMode != 2 ? givers : 0;
            if (alliedComputers >= count && alliedComputers > 0) {
                ManagedArray<int> picked;
                for (int i = 1; i < (int)world->m_players.size(); i++) {
                    WorldPlayer *player = world->m_players[i].get();
                    if (player->isComputer() != 0 && allied[i] != 0
                        && (unsigned char)world->m_controllingComputerPlayer != player->m_index && picked.m_count < count)
                        picked.add(i);
                }
                int tribute = g_game->getGameOptions().pointer->getDifficulty().pointer->drawRandom();
                for (int i = 1; i < (int)world->m_players.size(); i++) {
                    WorldPlayer *player = world->m_players[i].get();
                    if (player->isComputer() != 0 && allied[i] != 0) {
                        if (picked.contains(i)) {
                            player->processAIMessage(m_worldPlayer->m_index, 7, tribute, 0, 0);
                            tribute *= 2;
                        }
                        for (int j = 1; j < (int)world->m_players.size(); j++) {
                            if (i == j)
                                continue;
                            WorldPlayer *other = world->m_players[j].get();
                            int relation;
                            if (other->isComputer() == 0 && !picked.contains(i))
                                relation = 0;
                            else if (other->isComputer() == 1)
                                relation = 2;
                            else
                                continue;
                            player->processAIMessage(m_worldPlayer->m_index, 6, j, relation, 0);
                        }
                    }
                }
            }
        }
    }

    // The strategic number 217: once the time the number 104 gives (less 3
    // seconds) is past, war on the first human player, and on that
    // player's side.
    if (m_tacticalAI.getStrategicNumber(217) == 1) {
        int start = (m_tacticalAI.getStrategicNumber(104) - 3) * 1000;
        if (start < 0)
            start = 0;
        if ((unsigned int)m_worldPlayer->m_world->m_worldTime > (unsigned int)start) {
            m_tacticalAI.setStrategicNumber(217, 0);
            unsigned int target = g_nullWorldPlayerIndex.m_value;
            for (unsigned int i = 1; i < m_worldPlayer->m_world->m_players.size(); i++) {
                if (m_worldPlayer->m_world->m_players[i].get()->isComputer() != 1) {
                    target = i;
                    break;
                }
            }
            if (target != 0xffffffff) {
                if (!m_worldPlayer->isEnemy(WorldPlayerIndexIncludingGaia(target)))
                    m_worldPlayer->processAIMessage(m_worldPlayer->m_index, 6, target, 0, 0);
                for (unsigned int j = 1; j < m_worldPlayer->m_world->m_players.size(); j++) {
                    if (m_worldPlayer->m_index == j || target == j)
                        continue;
                    WorldPlayer *other = m_worldPlayer->m_world->m_players[j].get();
                    if (other->isEnemy(WorldPlayerIndexIncludingGaia(target)) == 1) {
                        m_worldPlayer->processAIMessage(m_worldPlayer->m_index, 6, j, 2, 0);
                        if (other->isComputer() == 1)
                            other->processAIMessage(m_worldPlayer->m_index, 6, m_worldPlayer->m_index, 2, 0);
                    } else if (other->isAlly(WorldPlayerIndexIncludingGaia(target)) == 1) {
                        m_worldPlayer->processAIMessage(m_worldPlayer->m_index, 6, j, 0, 0);
                    }
                }
            }
        }
    }

    m_tacticalAI.maintain();
    if (m_worldPlayer->m_world->m_gameState == 0
        && m_worldPlayer->m_index == m_worldPlayer->m_world->getAITurnPlayer().m_value) {
        m_tacticalAI.update(0);
        unk_0x9018[1] = m_worldPlayer->m_world->m_worldTime;
    }
    return 1;
}

// 0x517560
// 0.920: the calls, arguments, tests and stores match in order; the
// executable compares the count in memory and keeps the flag in a register
// (layout only). One counter for both loops (0.906) and the
// second loop as a `while` (0.920) tried; the executable tests the second
// loop's bound at its top against a zeroed register it does not fold.
void TribeMainDecisionAIModule::placeTown()
{
    bool hasTownCenter = false;
    for (int j = 0; j < m_objects.m_count; j++) {
        RGE_Static_Object *object = getObject(m_objects[j]);
        if (object != NULL) {
            m_buildAI.addObject(object, 0);
            if (object->m_master->m_id == 0x6d)
                hasTownCenter = true;
            RGE_Map *map = m_worldPlayer->m_world->m_map;
            m_constructionAI.setTownPlace(map->m_width, map->m_height, object->m_x, object->m_y, object->m_z);
        }
    }
    int i = 0;
    if (!hasTownCenter) {
        for (; i < m_objects.m_count; i++) {
            RGE_Static_Object *object = getObject(m_objects[i]);
            if (object != NULL) {
                if (object->m_master->m_objectClass != 4)
                    return;
                RGE_Map *map = m_worldPlayer->m_world->m_map;
                m_constructionAI.setTownPlace(map->m_width, map->m_height, object->m_x, object->m_y,
                                              object->m_z);
                return;
            }
        }
    }
}
