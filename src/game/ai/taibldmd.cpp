// taibldmd.cpp: the game's build AI (taibldmd.h). Partly reconstructed: the
// constructor of a new game, the destructor and the main AI's setter, the
// load constructor and slot 15 (0x4eb720, the save). Not reconstructed yet:
// the rest; written besides: addObject (0x4eadf0), a failed build
// (0x4eaed0), the facts' getter 0x4eb150 and the next item to make
// (0x4eb1f0). The instance of std::unordered_set<int>'s
// constructor in front (0x4ea460) is the library's.
//
// Original path: not known; game/ai/taibldmd.cpp is provisional.
//
// Not written here (the compiler's and the library's):
//   0x4eab40               the deleting destructor

#include "game/ai/taibldmd.h"

#include "ucs2utf8.h"

#include <string.h>

#include "Decomp/Placeholders.h"

#include "game/ai/airesitem.h"
#include "game/ai/taimdmd.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/world/worldplayer.h"
#include "map.h"
#include "m_s_obj.h"
#include "stat_obj.h"
#include "t_b_obj.h"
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

// A run of bytes set to a value one by one: the compiler makes the loop the
// executable's inline rep stosd of the byte made a word, then rep stosb.
static inline void fillBytes(void *block, int value, unsigned int count)
{
    for (unsigned int i = 0; i < count; i++)
        static_cast<unsigned char *>(block)[i] = (unsigned char)value;
}

// 0x4ea440
template
void CopyText<257>(char (&buffer)[257], const char *text, unsigned int count);

// 0x4ea500
// 0.978: the fill of old saves is now the executable's rep stos (a byte loop;
// it was a memset call at 0.986); what is left is the order of a few register
// moves around the first two results' release, layout only.
// The load. The executable calls the set's constructor out of line
// (0x4ea460), as the new game's does.
// TODO(decomp): the result is first assigned a copy of itself, as in the
// main decision AI's load (aimdmd.cpp).
TribeBuildAIModule::TribeBuildAIModule(int player, Result *result, Stream *stream)
    : BuildAIModule(player, result, stream)
{
    m_mainAI = NULL;
    *result = Result(*result);
    if (result->failure)
        return;
    *result = readMarker(stream, "AiMarker2", 12.34f, DAT_00aad33c);
    if (result->failure)
        return;
    int count;
    if (g_readVersion >= 12.5f)
        count = 0x578;
    else if (g_readVersion >= 12.34f)
        count = 0x4b0;
    else
        count = g_readVersion >= 12.1f ? 0x3b6 : 600;
    for (int i = 0; i < count; i++) {
        *result = stream->Read(&m_placedCounts[i], 4);
        if (result->failure)
            return;
    }
    if (g_readVersion >= 11.98f) {
        for (int i = 0; i < count; i++) {
            *result = stream->Read(&m_builderCounts[i], 1);
            if (result->failure)
                return;
        }
    } else {
        fillBytes(m_builderCounts, 1, count);
    }
    *result = stream->Read(&m_placedTotal, 4);
    if (result->failure)
        return;
    *result = stream->Read(&unk_0x1bd0, 4);
    if (result->failure)
        return;
    *result = readMarker(stream, "AiMarker3", 12.34f, DAT_00aad340);
}

// 0x4eaa10
// The executable calls the set's constructor out of line (0x4ea460). This
// build inlined it (0.708) until the file included Decomp/Placeholders.h
// first: what the compiler sees before the file's code decides its
// inlining of the library's members and of Result's assignment.
TribeBuildAIModule::TribeBuildAIModule(int unused, int player) : BuildAIModule(unused, player)
{
    m_mainAI = NULL;
    for (int i = 0; i < 0x578; i++) {
        m_placedCounts[i] = 0;
        m_builderCounts[i] = 1;
    }
    m_placedTotal = 0;
    unk_0x1bd0 = 0;
}

// 0x4eaac0, 0x4eab40 (deleting)
TribeBuildAIModule::~TribeBuildAIModule()
{
}

// 0x4eab70
// 0.980: the calls, tests and stores follow the executable's in order. The
// executable lays the item's test out differently (its -1 test jumps
// straight to the next item).
int TribeBuildAIModule::buildingFinished(RGE_Static_Object *building, int uniqueBuildId)
{
    int found = 0;
    BuildItem *item = m_buildList.m_next;
    while (item != &m_buildList && item != NULL && found == 0) {
        if ((uniqueBuildId == -1 ? item->getTypeId() == building->m_master->m_id
                                 : item->getUniqueBuildId() == uniqueBuildId)
            && item->isBuilt() == 0) {
            item->setPending(0);
            item->setBuilt(1);
            item->setObjectId(building->m_id);
            item->addBuilt();
            m_mainAI->m_informationAI.updateNearestFor(item->getTypeId());
            if (item->getTypeId() == 276) {
                m_mainAI->m_tacticalAI.m_hasWonder = 1;
                m_mainAI->m_tacticalAI.m_hasStartedWonder = 0;
            }
            if (item->getTypeId() == 109 && m_mainAI->m_constructionAI.isTownPlaceSet() == 0) {
                RGE_Map *map = m_mainAI->m_worldPlayer->m_world->m_map;
                m_mainAI->m_constructionAI.setTownPlace(map->m_width, map->m_height, building->m_x, building->m_y,
                                                        building->m_z);
            }
            CopyText(m_lastBuiltName, item->getName(), 0x3f);
            m_lastUniqueBuildId = item->getUniqueBuildId();
            m_placedTotal--;
            m_placedCounts[item->getTypeId()]--;
            RGE_Static_Object *object = m_mainAI->getObject(item->getObjectId());
            for (unsigned int i = 1; i < g_game->world->m_players.size(); i++) {
                if (m_mainAI->m_worldPlayer->m_index != i) {
                    WorldPlayer *player = g_game->world->m_players[i].get();
                    if (player->isComputer() != 0
                        && m_mainAI->m_worldPlayer->isAlly(WorldPlayerIndexIncludingGaia(i))
                        && player->isAllyOf(m_mainAI->m_worldPlayer))
                        player->m_ai->m_informationAI.seeObject(object, 1);
                }
            }
            m_mainAI->m_tacticalAI.buildingFinished(object);
            removeItem(item);
            found = 1;
        }
        else
            item = item->m_next;
    }
    return 1;
}

// 0x4eadf0
// 0.932: the calls, tests and stores are the executable's, in its order;
// the executable keeps `this` in a frame slot where this build keeps the
// object there (registers only).
int TribeBuildAIModule::addObject(RGE_Static_Object *object, int settingUp)
{
    if (m_mainAI->m_informationAI.isBuilding(object))
        m_mainAI->m_constructionAI.placeBuilding(object, 1);
    if (settingUp == 0) {
        for (BuildItem *item = m_buildList.m_next; item != &m_buildList && item != NULL; item = item->m_next) {
            if (item->getTypeId() == object->m_master->m_id && item->isBuilt() == 0) {
                item->setObjectId(object->m_id);
                item->setPending(0);
                item->setBuilt(1);
                item->addBuilt();
                if (item->getTypeId() == 276) {
                    m_mainAI->m_tacticalAI.m_hasWonder = 1;
                    m_mainAI->m_tacticalAI.m_hasStartedWonder = 0;
                }
                return 1;
            }
        }
    }
    return 0;
}

// 0x4eaed0
int TribeBuildAIModule::buildFailed(int reason, int obstacle, int master, float x, float y, int uniqueBuildId,
                                    int unit)
{
    if (unit != -1)
        m_mainAI->detask(unit);
    int moveObstacle = 0;
    char state = 2;
    int freed = 0;
    switch (reason) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 10:
    case 11:
        break;
    case 8:
        moveObstacle = 1;
        freed = 1;
        break;
    case -1:
        state = 0;
        // fall through
    default:
        moveObstacle = 0;
        freed = 1;
        break;
    }
    if (m_mainAI->getObject(obstacle) != NULL && moveObstacle == 1) {
        if (m_mainAI->isMovable(obstacle) == 1) {
            ConstructionItem *place = m_mainAI->m_constructionAI.findItem(x, y);
            float left;
            float top;
            float right;
            float bottom;
            if (place != NULL) {
                bottom = place->getY() + place->getHeight() / 2.0f;
                right = place->getX() + place->getWidth() / 2.0f;
                top = place->getY() - place->getHeight() / 2.0f;
                left = place->getX() - place->getWidth() / 2.0f;
            } else {
                left = x - 2.0f;
                right = x + 2.0f;
                top = y - 2.0f;
                bottom = y + 2.0f;
            }
            m_mainAI->m_tacticalAI.moveAside(obstacle, left, top, right, bottom);
        } else {
            m_mainAI->m_constructionAI.increaseUseCountAt(x, y, 10);
        }
    }
    m_mainAI->m_constructionAI.freePlaceAt(x, y, freed);
    BuildItem *item = getItemOfBuilding(uniqueBuildId);
    if (item != NULL) {
        item->setPending(0);
        m_mainAI->m_informationAI.updateBuildingPlace(item->getTypeId(), (unsigned char)(int)x, (unsigned char)(int)y,
                                                      state);
        if (item->getTypeId() == 276)
            m_mainAI->m_tacticalAI.m_hasStartedWonder = 0;
    }
    return 1;
}

// 0x4eb150
int TribeBuildAIModule::getPlacedCount(int type)
{
    return m_placedCounts[type];
}

// 0x4eb170
int TribeBuildAIModule::addBuilding(int type, int forward)
{
    if (m_mainAI->m_worldPlayer->m_masterObjects[type]->m_masterType == 80
        && (m_mainAI->m_tacticalAI.getStrategicNumber(242) == 1 || m_placedCounts[type] <= 0)) {
        m_placedTotal++;
        m_placedCounts[type]++;
        return addItem(m_mainAI->m_worldPlayer, type, 0, -1, 1, forward);
    }
    return 0;
}

// 0x4eb1f0
// 0.978: the calls, tests and stores are the executable's, in its order.
// The executable zeroes the cost's 0x70 bytes before its constructor runs
// (a memset this build does not emit; 0.988).
BuildItem *TribeBuildAIModule::getNextItem(int kind)
{
    int count = 0;
    BuildItem *item = m_buildList.m_next;
    while (count <= m_mainAI->m_tacticalAI.getStrategicNumber(115)) {
        if (item == &m_buildList || item == NULL)
            break;
        if (item->isBuilt() == 0 && item->isPending() == 0) {
            if (item->getKind() == 5 && count == 0) {
                m_mainAI->m_tacticalAI.requestAttack(1);
                item->setPending(0);
                item->setBuilt(1);
            }
            else if (item->getKind() == 6) {
                if (count < 1) {
                    m_mainAI->m_tacticalAI.setStrategicNumber(item->getTypeId() + 156, item->getBuildFrom());
                    item->setPending(0);
                    item->setBuilt(1);
                }
            }
            else if (item->getBuildCap() == -1 || item->getBuiltCount() <= item->getBuildCap()) {
                if ((item->isSkipped() == 1 && item->getBuildAttempts() > 0) || item->getPermanentSkip() != 0)
                    item->decrementBuildAttempts();
                else {
                    if (item->isSkipped() == 1 && item->getBuildAttempts() <= 0) {
                        item->setSkipped(0);
                        if (item->getKind() == 0
                            && (item->getTypeId() == 0x232 || item->getTypeId() == 0x248 || item->getTypeId() == 0x44))
                            item->setBuildAttempts(m_mainAI->m_tacticalAI.getStrategicNumber(114) - 1);
                    }
                    count++;
                    if (kind == item->getKind()) {
                        item->incrementBuildAttempts();
                        if (item->getBuildAttempts() > m_mainAI->m_tacticalAI.getStrategicNumber(114)
                            && item->isSkipped() == 0 && item->getPermanentSkip() == 0
                            && (item->getTypeId() != -1 || item->getKind() != 0)) {
                            item->setSkipped(1);
                            if (item->getKind() == 0
                                && (item->getTypeId() == 0x232 || item->getTypeId() == 0x248
                                    || item->getTypeId() == 0x44))
                                item->setBuildAttempts(m_mainAI->m_tacticalAI.getStrategicNumber(114) * 6);
                            else
                                item->setBuildAttempts(m_mainAI->m_tacticalAI.getStrategicNumber(114));
                        }
                        else if (m_mainAI->m_player2->isMasterAvailable(item->getTypeId()) != 0) {
                            ResourceItem cost(4);
                            m_mainAI->m_player2->addDisplayCost(item->getTypeId(), -1, &cost, 1);
                            if (m_mainAI->m_resourceAI.canAfford(&cost) != 0
                                && m_mainAI->m_constructionAI.hasFreePlace(item) != 0) {
                                CopyText(m_currentBuildName, item->getName(), 0x3f);
                                m_lastUniqueBuildId = item->getUniqueBuildId();
                                CopyText(m_nextBuildName, item->m_next->getName(), 0x3f);
                                m_lastUniqueBuildId = item->getUniqueBuildId();
                                moveItemToEnd(item);
                                return item;
                            }
                            item = item->m_next;
                            continue;
                        }
                    }
                }
            }
        }
        item = item->m_next;
    }
    return NULL;
}

// 0x4eb600
// The object is not checked for NULL before its master is read.
int TribeBuildAIModule::removeObject(int id)
{
    RGE_Static_Object *object = m_mainAI->getObject(id);
    if (object->m_master->m_masterType == 80) {
        BuildItem *item = getItemOfBuilding(((TRIBE_Building_Object *)object)->m_uniqueBuildId);
        if (item != NULL) {
            if (item->getUnk0xb4() != 0) {
                m_placedTotal--;
                m_placedCounts[item->getTypeId()]--;
                removeItem(item);
            }
            else
                item->setUnk0xb4();
        }
    }
    BuildItem *item = m_buildList.m_next;
    int found = 0;
    while (item != &m_buildList && item != NULL && found == 0) {
        if (item->getObjectId() == id) {
            if (item->isBuilt() == 0) {
                item->setPending(0);
                item->setBuilt(0);
                item->setObjectId(-1);
                item->setBuildAttempts(0);
            }
            if (item->getTypeId() == 276) {
                m_mainAI->m_tacticalAI.m_hasWonder = 0;
                m_mainAI->m_tacticalAI.m_hasStartedWonder = 0;
            }
            removeItem(item);
            found = 1;
        }
        else
            item = item->m_next;
    }
    return 1;
}

// 0x4eb720
// Exact: the marker checks written RESULT_CHECK_ELSE (the success
// in the `if`, the failure in the `else`) put the failure out of line at the end,
// where the later failures cross-jump into it, as the executable has it
// (ehstates.py: our extra state pair after the first marker; elsegreedy.py).
// Slot 15, the save: the base's (the list and its items), a marker, the
// counts of the object types one at a time, their bytes one at a time, the
// two words at +0x1bcc, a marker.
Result TribeBuildAIModule::save(Stream *stream)
{
    RESULT_CHECK(BuildAIModule::save(stream));
    RESULT_CHECK_ELSE(writeMarker(stream, "AiMarker2", DAT_00aad33c));
    for (int i = 0; i < 0x578; i++)
        RESULT_CHECK(stream->Write(&m_placedCounts[i], 4));
    for (int i = 0; i < 0x578; i++)
        RESULT_CHECK(stream->Write(&m_builderCounts[i], 1));
    RESULT_CHECK(stream->Write(&m_placedTotal, 4));
    RESULT_CHECK(stream->Write(&unk_0x1bd0, 4));
    RESULT_CHECK_ELSE(writeMarker(stream, "AiMarker3", DAT_00aad340));
    return Result();
}

// 0x4ebca0
void TribeBuildAIModule::setMainAI(TribeMainDecisionAIModule *mainAI)
{
    m_mainAI = mainAI;
}

// 0x4ebcb0
void TribeBuildAIModule::setBuilderCount(unsigned short master, unsigned char count)
{
    // TODO(decomp): the test lets master 0x578 write one past the table
    // (into the next member), as the executable does.
    if (master <= 0x578)
        m_builderCounts[(short)master] = count;
}
