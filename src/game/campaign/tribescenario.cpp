// tribescenario.cpp: the game's scenario (tribescenario.h). Partly
// reconstructed: the constructor and its resets, what the game setup
// screen's start check asks of it, whether a player has an individual
// victory condition.
//
// Original path: not known (provisional, as the header's).

#include "game/campaign/tribescenario.h"

#include <string.h>

#include "engine/ui/picturepanel.h"
#include "game/baseworld.h"
#include "game/settings/gamemode.h"
#include "game/settings/gameoptions.h"
#include "game/world/worldplayer.h"
#include "keptoutofline.h"
#include "victoryconditions.h"
#include "game/world.h"
#include "engine/serialize/stream.h"
#include "engine/serialize/streamserializer.h"

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }
#define RESULT_CHECK_ELSE(expression)          \
    {                                          \
        const Result checked = (expression);   \
        if (!checked.failure)                  \
            checked.inspected = true;          \
        else                                   \
            return checked;                    \
    }

// An array read through its reader, each element in turn (the instances
// are claimed below; bool[16]'s, at 0x543d20, lies in
// game/campaign/basescenario.cpp's span).
template <class T, unsigned int N>
Result SRead(const char *file, int line, const char *expression, Stream *stream, T (*values)[N])
{
    Result result = PassOn(StreamSerializer<T[N]>::Read(stream, values));
    return result;
}

// 0x564190
// The instances of the reads' and writes' templates (engine/serialize/
// streamserializer.h and the array's read above) for the scenario's
// arrays. A plain value read as its bytes: a player's name ("&name").
template
Result SRead<char[256]>(const char *file, int line, const char *expression, Stream *stream, char (*value)[256]);

// 0x564270
// A player's row of the relations, read as its bytes by the relations'
// reader (0x565b40). TODO(decomp): the executable reads "&Opponent"'s rows
// as one block each but the disabled lists' rows (0x565cd0, through
// 0x5645b0) an int at a time; why the two differ is not known. The same
// bytes either way.
template
Result SRead<int[16]>(const char *file, int line, const char *expression, Stream *stream, int (*value)[16]);

// 0x564350
// The victory conditions ("&victory").
template
Result SRead<int[6]>(const char *file, int line, const char *expression, Stream *stream, int (*value)[6]);

// 0x564430
// ("&ScenarioOptions")
template
Result SRead<int, 3>(const char *file, int line, const char *expression, Stream *stream, int (*values)[3]);

// 0x5644f0
// ("&AlliedVictory", "&num_disable_techs" and the other counts)
template
Result SRead<int, 16>(const char *file, int line, const char *expression, Stream *stream, int (*values)[16]);

// 0x5645b0
// A player's disabled list (the rows of 0x565cd0).
template
Result SRead<int, 30>(const char *file, int line, const char *expression, Stream *stream, int (*values)[30]);

// 0x564670
// ("&Opponent")
template
Result SRead<int[16], 16>(const char *file, int line, const char *expression, Stream *stream, int (*values)[16][16]);

// 0x564730
// ("&DisabledTechnology", "&DisabledUnit", "&DisabledBuilding")
template
Result SRead<int[30], 16>(const char *file, int line, const char *expression, Stream *stream, int (*values)[16][30]);

// 0x5647f0
// And their writes. A player's row of the relations, written as its bytes
// by the relations' writer (0x566d30, below): the plain writer of
// streamserializer.h copies its value first, which an array cannot be, so
// the row's instance is a specialization writing the row in place.
// TODO(decomp): as with the reads, "Opponent"'s rows go as one block each
// and the disabled lists' rows (0x566ec0, through 0x564a10) an int at a
// time; the same bytes either way.
template <>
Result SWrite<int[16]>(const char *file, int line, const char *expression, Stream *stream, const int (*value)[16])
{
    return PassOn(stream->Write(value, sizeof(int[16])));
}

// The relations' writer calls the row's writer above, not the array's
// (defined at its address below).
template <>
Result StreamSerializer<int[16][16]>::Write(Stream *stream, int (*values)[16][16]);

// 0x5648b0
// ("ScenarioOptions", the counts, a disabled list's rows, "Opponent", the
// disabled lists)
template
Result SWrite<int, 3>(const char *file, int line, const char *expression, Stream *stream, int (*values)[3]);

// 0x564960
template
Result SWrite<int, 16>(const char *file, int line, const char *expression, Stream *stream, int (*values)[16]);

// 0x564a10
template
Result SWrite<int, 30>(const char *file, int line, const char *expression, Stream *stream, int (*values)[30]);

// 0x564ac0
template
Result SWrite<int[16], 16>(const char *file, int line, const char *expression, Stream *stream, int (*values)[16][16]);

// 0x564b70
template
Result SWrite<int[30], 16>(const char *file, int line, const char *expression, Stream *stream, int (*values)[16][30]);

// 0x564df0
TribeScenario::TribeScenario(const ref_ptr<const DlcOptions> &dlcOptions) : BaseScenario(dlcOptions)
{
    resetPlayers();
    resetVictoryConditions();
    resetDiplomacy();
    m_victoryType = 0;
    m_victoryAmount = 900;
    m_victoryTime = 9000;
    m_victoryAll = 0;
    unk_0x4a3c = 0;
    m_teamsLocked = 0;
    m_playersChooseTeams = true;
    m_randomStartPoints = false;
    m_maxTeams = 4;
    m_rules[0] = 0;
    m_rules[1] = 0;
    m_rules[2] = 0;
    for (unsigned int i = 0; i < 16; i++) {
        for (int j = 0; j < 6; j++)
            m_playerStarts[i].m_resources[j] = 0;
        m_playerStarts[i].m_color = 0;
        m_rules[3 + i] = 2;
        m_playerStarts[i].m_color = i;
    }
    resetDisabledLists();
    m_viewX = -1;
    m_viewY = -1;
}

// PlayerChoices' destructor (game/settings/gameoptions.h) stays the implicit
// inline one: the executable's out-of-line copy here, at 0x564fa0, is the
// compiler's, called from two of the setup screen's largest functions while
// game/settings/gameoptions.cpp expands it. Tried out of line
// (declared in the header, defined here): exact itself, but
// GameOptions::getPlayerChoices falls from exact to 0.839 and the setup screen's
// two callers do not rise.

// 0x564fa0
KEPT_OUT_OF_LINE_CALLED(PlayerChoices::~PlayerChoices);

// 0x565010 (deleting)
// The scalar deleting destructor of the compiler's destructor (implicit,
// lever ec): the base's destructor called, nothing of its own.
KEPT_OUT_OF_LINE_CALLED(TribeScenario::~TribeScenario);

// 0x565070
void TribeScenario::resetDisabledLists()
{
    for (int i = 0; i < 16; i++) {
        m_disabledTechCounts[i] = 0;
        m_disabledUnitCounts[i] = 0;
        m_disabledBuildingCounts[i] = 0;
        for (int j = 0; j < 30; j++)
            m_disabledTechs[i][j] = -1;
        for (int j = 0; j < 30; j++)
            m_disabledUnits[i][j] = -1;
        for (int j = 0; j < 30; j++)
            m_disabledBuildings[i][j] = -1;
    }
}

// 0x565160
// The disabled lists of a player (0 to 15) emptied, their entries -1.
void TribeScenario::clearDisabledBuildings(int player)
{
    if (static_cast<int>(player) >= 0 && static_cast<unsigned int>(player) < 16) {
        for (int i = 0; i < m_disabledBuildingCounts[player]; i++)
            m_disabledBuildings[player][i] = -1;
        m_disabledBuildingCounts[player] = 0;
    }
}

// 0x5651c0
void TribeScenario::clearDisabledTechs(int player)
{
    if (static_cast<int>(player) >= 0 && static_cast<unsigned int>(player) < 16) {
        for (int i = 0; i < m_disabledTechCounts[player]; i++)
            m_disabledTechs[player][i] = -1;
        m_disabledTechCounts[player] = 0;
    }
}

// 0x565220
void TribeScenario::clearDisabledUnits(int player)
{
    if (static_cast<int>(player) >= 0 && static_cast<unsigned int>(player) < 16) {
        for (int i = 0; i < m_disabledUnitCounts[player]; i++)
            m_disabledUnits[player][i] = -1;
        m_disabledUnitCounts[player] = 0;
    }
}

// 0x565280
// The id at an index of a player's disabled buildings, techs (0x5652c0) and
// units (0x565300); -1 for a player outside 0 to 15 or an index past the count.
int TribeScenario::getDisabledBuilding(int player, int index)
{
    if (player >= 0 && static_cast<unsigned int>(player) < 16
        && index < m_disabledBuildingCounts[player])
        return m_disabledBuildings[player][index];
    return -1;
}

// 0x5652c0
int TribeScenario::getDisabledTech(int player, int index)
{
    if (player >= 0 && static_cast<unsigned int>(player) < 16
        && index < m_disabledTechCounts[player])
        return m_disabledTechs[player][index];
    return -1;
}

// 0x565300
int TribeScenario::getDisabledUnit(int player, int index)
{
    if (player >= 0 && static_cast<unsigned int>(player) < 16
        && index < m_disabledUnitCounts[player])
        return m_disabledUnits[player][index];
    return -1;
}

// 0x565340
int TribeScenario::getVictoryType()
{
    return m_victoryType;
}

// 0x565350
int TribeScenario::getAlliedVictory(int player)
{
    return m_alliedVictory[player];
}

// 0x565370
int TribeScenario::getRule(int rule)
{
    return m_rules[rule];
}

// 0x565390
int TribeScenario::getIndividualConditionType(int player, int index)
{
    return m_individualConditions[player][index].m_type;
}

// 0x5653c0
int TribeScenario::getVictoryScore()
{
    return m_victoryAmount;
}

// 0x5653d0
int TribeScenario::getVictoryTime()
{
    return m_victoryTime;
}

// 0x565400
int TribeScenario::getVictoryRelics()
{
    return m_victoryRelics;
}

// 0x565410
int TribeScenario::getVictoryConquest()
{
    return m_victoryConquest;
}

// 0x565420
int TribeScenario::getVictoryExploration()
{
    return m_victoryExploration;
}

// 0x565430
// The sign tested, then the bound as unsigned (js, jae), as the next three
// getters.
int TribeScenario::getPlayerFood(int place)
{
    if (place >= 0 && static_cast<unsigned int>(place) < 16)
        return m_playerStarts[place].m_resources[2];
    return 0;
}

// 0x565460
int TribeScenario::getPlayerGold(int place)
{
    if (place >= 0 && static_cast<unsigned int>(place) < 16)
        return m_playerStarts[place].m_resources[0];
    return 0;
}

// 0x565490
int TribeScenario::getPlayerOre(int place)
{
    if (place >= 0 && static_cast<unsigned int>(place) < 16)
        return m_playerStarts[place].m_resources[4];
    return 0;
}

// 0x5654c0
int TribeScenario::getPlayerStone(int place)
{
    if (place >= 0 && static_cast<unsigned int>(place) < 16)
        return m_playerStarts[place].m_resources[3];
    return 0;
}

// 0x565520
int TribeScenario::getPlayerWood(int place)
{
    if (place >= 0 && static_cast<unsigned int>(place) < 16)
        return m_playerStarts[place].m_resources[1];
    return 0;
}

// 0x5654f0
int TribeScenario::getPlayerTradeGoods(int place)
{
    if (place >= 0 && static_cast<unsigned int>(place) < 16)
        return m_playerStarts[place].m_resources[5];
    return 0;
}

// 0x565550
int TribeScenario::getDiplomacy(int player, int other)
{
    return m_diplomacy[player][other];
}

// 0x565570
int TribeScenario::getVictoryAll()
{
    return m_victoryAll;
}

// 0x565580
void TribeScenario::resetDiplomacy()
{
    for (int i = 0; i < 16; i++) {
        for (int j = 0; j < 16; j++)
            m_diplomacy[i][j] = 3;
    }
}

// 0x5655a0
// Same 0.564: the stores are the executable's, in its order; the executable
// walks the arrays with two pointers (one into the ints from +0x5dc, one
// into the starts) and this build with others: register and addressing
// only (two attempts). The start reached through
// m_playerStarts[i] at each store, 0.538; the executable indexes the byte
// array by the counter where this build walks a pointer and spills it.
// The starts walked by a pointer of their own: 0.538.
void TribeScenario::resetPlayers()
{
    for (unsigned int i = 0; i < 16; i++) {
        m_playerStates[i] = 0;
        ScenarioPlayerStart &start = m_playerStarts[i];
        start.m_color = i;
        start.m_resources[0] = 100;
        start.m_resources[1] = 200;
        start.m_resources[2] = 200;
        start.m_resources[3] = 200;
        start.m_resources[4] = 100;
        start.m_resources[5] = 0;
        m_playerTypes[i] = 0;
        m_playerCivilizations[i] = i + 1;
        m_playerPostures[i] = 4;
        m_alliedVictory[i] = 0;
        m_rules[3 + i] = 2;
        m_basePriorities[i] = 0;
    }
    m_playerTypes[0] = 1;
}

// 0x565640
// Same 0.889: the stores in the executable's order; only the setting up of
// rep stosd's registers is scheduled otherwise. Exact with
// /d2SSAOptimizer- (the original's compiler schedules them so); memset 0.692,
// an unsigned index 0.889: not kept.
void TribeScenario::resetVictoryConditions()
{
    m_victoryConquest = 1;
    m_victoryRuins = 0;
    m_victoryRelics = 0;
    m_victoryDiscoveries = 0;
    m_victoryExploration = 0;
    m_victoryGold = 0;
    // TODO(decomp): cleared as one block of ints (rep stosd over 0x2d00
    // bytes); how the source wrote it is not known.
    int *conditions = (int *)m_individualConditions;
    for (int i = 0; i < 0xb40; i++)
        conditions[i] = 0;
}

// 0x565690
// The arrays' readers, kept out of line for the reads above.
template
Result StreamSerializer<int[3]>::Read(Stream *stream, int (*values)[3]);

// 0x565820
template
Result StreamSerializer<int[16]>::Read(Stream *stream, int (*values)[16]);

// 0x5659b0
template
Result StreamSerializer<int[30]>::Read(Stream *stream, int (*values)[30]);

// 0x565b40
template
Result StreamSerializer<int[16][16]>::Read(Stream *stream, int (*values)[16][16]);

// 0x565cd0
template
Result StreamSerializer<int[16][30]>::Read(Stream *stream, int (*values)[16][30]);

// 0x565e60
// What the scenario gives each player of the world but Gaia, by the place
// the player stands for (its slot 85): its starting resources as its
// attributes (food 0, stone 2, gold 3, wood 1, ore 56, trade goods 9), its
// diplomacy towards every other player but Gaia from the place's stances
// (0 allied, 1 neutral and 3 enemy become 4, 3 and 2; 2 leaves it), its
// allied victory, and the byte at +0x1704 of the place AFTER its own (its
// index + 1, as the executable reads it) as its +0x2d7.
// 0.900 with the count and the other player as one-element
// arrays (lever ag, arr3 --wide). Understood: the calls, their arguments, the tests and the stores
// are the executable's in order. The executable passes the diplomacy as a
// one-byte object through memory (movb to a slot, push of the slot), which
// says 0x748960 and 0x7489d0 take a one-byte class by value where this
// build has unsigned char (pushed as a constant, the three cases' calls
// merged); it keeps `this` and the player in the frame.
// TODO(decomp): the one-byte diplomacy type of WorldPlayer's setters
// (a one-byte class by value for 0x748960 scored 0.862).
void TribeScenario::applyPlayerStarts(BaseWorld *world)
{
    unsigned int count[1] = {world->m_players.size()};
    for (unsigned int i = 1; i < count[0]; i++) {
        WorldPlayer *player = world->m_players[i].get();
        ScenarioPlayerIndexNoGaia place = player->getScenarioPlayerIndex();
        player->setAttributeValue(0, (float)getPlayerFood(place.m_value));
        player->setAttributeValue(2, (float)getPlayerStone(place.m_value));
        player->setAttributeValue(3, (float)getPlayerGold(place.m_value));
        player->setAttributeValue(1, (float)getPlayerWood(place.m_value));
        player->setAttributeValue(0x38, (float)getPlayerOre(place.m_value));
        player->setAttributeValue(9, (float)getPlayerTradeGoods(place.m_value));
        for (unsigned int j = 1; j < count[0]; j++) {
            WorldPlayer *other[1] = {world->m_players[j].get()};
            if (player == other[0])
                continue;
            ScenarioPlayerIndexNoGaia otherPlace = other[0]->getScenarioPlayerIndex();
            switch (m_diplomacy[place.m_value][otherPlace.m_value]) {
            case 0:
                player->setDiplomacyTowards(other[0], 4);
                break;
            case 1:
                player->setDiplomacyTowards(other[0], 3);
                break;
            case 3:
                player->setDiplomacyTowards(other[0], 2);
                break;
            }
        }
        player->setAlliedVictory((unsigned char)m_alliedVictory[place.m_value]);
        player->m_basePriority = getPlayerBasePriority(ScenarioPlayerIndexNoGaia(place.m_value + 1));
    }
}

// 0x566070
// 0.986 (0.906 through a pointer to the condition taken first; this
// reads it from the table at each use, lever m): the calls, their arguments
// and the tests follow the executable's.
void TribeScenario::applyVictoryConditions(BaseWorld *world, int reset)
{
    if (reset)
        applyPlayerStarts(world);
    for (int i = 1; i < (int)world->m_players.size(); i++)
        world->m_players[i]->m_victoryConditions->clearPoints();
    if (m_victoryType == 4) {
        if (m_victoryAll != 0) {
            for (int i = 1; i < (int)world->m_players.size(); i++) {
                RGE_Victory_Conditions *conditions = world->m_players[i]->m_victoryConditions;
                if (m_victoryExploration != 0)
                    conditions->addExplorationPoint(8, m_victoryExploration, 1);
                if (m_victoryRuins != 0)
                    conditions->addAttributePoint(8, 14, m_victoryRuins, 1);
                if (m_victoryRelics != 0)
                    conditions->addAttributePoint(8, 7, m_victoryRelics, 1);
                if (m_victoryDiscoveries != 0)
                    conditions->addAttributePoint(8, 13, m_victoryDiscoveries, 0);
                if (m_victoryGold != 0)
                    conditions->addAttributePoint(8, 3, m_victoryGold, 1);
            }
        }
        if (m_victoryAll == 0) {
            for (int i = 1; i < (int)world->m_players.size(); i++) {
                RGE_Victory_Conditions *conditions = world->m_players[i]->m_victoryConditions;
                if (m_victoryExploration != 0)
                    conditions->addExplorationPoint(8, m_victoryExploration, 1);
                if (m_victoryRuins != 0)
                    conditions->addAttributePoint(9, 14, m_victoryRuins, 1);
                if (m_victoryRelics != 0)
                    conditions->addAttributePoint(10, 7, m_victoryRelics, 1);
                if (m_victoryDiscoveries != 0)
                    conditions->addAttributePoint(11, 13, m_victoryDiscoveries, 0);
                if (m_victoryGold != 0)
                    conditions->addAttributePoint(12, 3, m_victoryGold, 1);
            }
        }
    }
    for (int player = 0; player < (int)world->m_players.size() - 1; player++) {
        RGE_Victory_Conditions *conditions = world->m_players[player + 1]->m_victoryConditions;
        for (int index = 0; index < 12; index++) {
#define CONDITION m_individualConditions[player][index]
            int type = CONDITION.m_type;
            if (type == 0)
                continue;
            if (type == 4) {
                int kind = CONDITION.m_kind;
                if (kind == 6)
                    conditions->addExplorationPoint(1, CONDITION.m_amount, 1);
                else if (kind == 4)
                    conditions->addAttributePoint(1, 11, CONDITION.m_amount, 0);
                else if (kind == 3)
                    conditions->addAttributePoint(1, 0, CONDITION.m_amount, 0);
                else if (kind == 2)
                    conditions->addAttributePoint(1, 2, CONDITION.m_amount, 0);
                else if (kind == 1)
                    conditions->addAttributePoint(1, 1, CONDITION.m_amount, 0);
                else if (kind == 0)
                    conditions->addAttributePoint(1, 3, CONDITION.m_amount, 0);
                else if (kind == 5)
                    conditions->addAttributePoint(1, 6, CONDITION.m_amount, 0);
            } else if (type == 6) {
                conditions->addAttributePoint(1, CONDITION.m_kind, CONDITION.m_amount, 0);
            } else if (type == 5) {
                conditions->addObjectPoint(1, getObject(world, CONDITION.m_object), 1);
            } else if (type == 3) {
                if (getObject(world, CONDITION.m_target) == NULL)
                    conditions->addAreaPoint(1, getObject(world, CONDITION.m_object), CONDITION.m_x1,
                                             CONDITION.m_y1, CONDITION.m_x2, CONDITION.m_y2);
                else
                    conditions->addDeliverPoint(1, getObject(world, CONDITION.m_object),
                                                getObject(world, CONDITION.m_target));
            } else if (type == 2) {
                if (CONDITION.m_x2 > 0.0)
                    conditions->addCountInAreaPoint(1, CONDITION.m_count, CONDITION.m_amount, CONDITION.m_x1,
                                                    CONDITION.m_y1, CONDITION.m_x2, CONDITION.m_y2, 0);
                else
                    conditions->addCountPoint(1, CONDITION.m_count, CONDITION.m_amount, 0);
            } else if (type == 7) {
                static_cast<TRIBE_Victory_Conditions *>(conditions)->addResearchPoint(1, CONDITION.m_kind);
            } else if (type == 1) {
                int count = CONDITION.m_count;
                if (count == 0 || CONDITION.unk_0x4 == 0) {
                    if (CONDITION.m_player == 0) {
                        if (getObject(world, CONDITION.m_object) != NULL)
                            conditions->addDestroyPoint(1, getObject(world, CONDITION.m_object));
                    } else {
                        int number = reinterpret_cast<int>(world->m_players[CONDITION.m_player].get());
                        if (count == 0)
                            conditions->addPlayerPoint(1, number);
                        else
                            conditions->addPlayerObjectsPoint(1, count, CONDITION.m_amount, number);
                    }
                } else {
                    conditions->addKind9Point(1, count, 0);
                }
            }
#undef CONDITION
        }
    }
}

// 0x566580
// An id added to a player's disabled list, 30 at most; 0 when not.
int TribeScenario::addDisabledBuilding(int player, int id)
{
    if (static_cast<int>(player) >= 0 && static_cast<unsigned int>(player) < 16 && m_disabledBuildingCounts[player] < 30) {
        m_disabledBuildings[player][m_disabledBuildingCounts[player]] = id;
        m_disabledBuildingCounts[player]++;
        return 1;
    }
    return 0;
}

// 0x5665d0
int TribeScenario::addDisabledTech(int player, int id)
{
    if (static_cast<int>(player) >= 0 && static_cast<unsigned int>(player) < 16 && m_disabledTechCounts[player] < 30) {
        m_disabledTechs[player][m_disabledTechCounts[player]] = id;
        m_disabledTechCounts[player]++;
        return 1;
    }
    return 0;
}

// 0x566620
int TribeScenario::addDisabledUnit(int player, int id)
{
    if (static_cast<int>(player) >= 0 && static_cast<unsigned int>(player) < 16 && m_disabledUnitCounts[player] < 30) {
        m_disabledUnits[player][m_disabledUnitCounts[player]] = id;
        m_disabledUnitCounts[player]++;
        return 1;
    }
    return 0;
}

// 0x566670
void TribeScenario::setVictoryType(int type)
{
    m_victoryType = type;
    if (type != 4)
        BaseScenario::m_victoryConquest = true;
}

// 0x566690
void TribeScenario::setAlliedVictory(int player, int value)
{
    m_alliedVictory[player] = value;
}

// 0x5666b0
void TribeScenario::setRule(int index, int value)
{
    m_rules[index] = value;
}

// 0x5666d0
void TribeScenario::setVictoryScore(int score)
{
    m_victoryAmount = score;
}

// 0x5666e0
void TribeScenario::setVictoryTime(int time)
{
    m_victoryTime = time;
}

// 0x5666f0
void TribeScenario::setPlayerBasePriority(ScenarioPlayerIndexNoGaia index, char value)
{
    m_basePriorities[index.m_value] = value;
}

// 0x566710
void TribeScenario::setVictoryRelics(int value)
{
    m_victoryRelics = value;
}

// 0x566720
// 0.667: the same stores and call; this build jumps to the base's setter
// as a tail call where the executable pushes the flag before the store and
// calls it (a named flag, a qualified call through the base, an
// explicit return: all 0.667).
void TribeScenario::setVictoryConquest(int value)
{
    m_victoryConquest = value != 0;
    BaseScenario::setVictoryConquest(value != 0);
}

// 0x566750
void TribeScenario::setVictoryDiscoveries(int value)
{
    m_victoryDiscoveries = value;
}

// 0x566760
void TribeScenario::setVictoryExploration(int value)
{
    m_victoryExploration = value;
}

// 0x566770
void TribeScenario::setVictoryGold(int value)
{
    m_victoryGold = value;
}

// 0x566780
void TribeScenario::setVictoryRuins(int value)
{
    m_victoryRuins = value;
}

// 0x566790
void TribeScenario::setPlayerFood(int place, int amount)
{
    m_playerStarts[place].m_resources[2] = amount;
}

// 0x5667b0
void TribeScenario::setPlayerGold(int place, int amount)
{
    m_playerStarts[place].m_resources[0] = amount;
}

// 0x5667d0
void TribeScenario::setPlayerStone(int place, int amount)
{
    m_playerStarts[place].m_resources[3] = amount;
}

// 0x5667f0
void TribeScenario::setPlayerWood(int place, int amount)
{
    m_playerStarts[place].m_resources[1] = amount;
}

// 0x566810
void TribeScenario::setDiplomacy(int player, unsigned int other, int stance)
{
    if ((stance == 1 || stance == 3 || stance == 0) && (int)other >= 0 && other < 16)
        m_diplomacy[player][other] = stance;
}

// 0x566850
void TribeScenario::setVictoryAll(int value)
{
    int all = value >= 0 ? value : 0;
    m_victoryAll = all > 1 ? 1 : all;
}

// 0x566880
// And their writers.
template
Result StreamSerializer<int[3]>::Write(Stream *stream, int (*values)[3]);

// 0x566a10
template
Result StreamSerializer<int[16]>::Write(Stream *stream, int (*values)[16]);

// 0x566ba0
template
Result StreamSerializer<int[30]>::Write(Stream *stream, int (*values)[30]);

// 0x566d30
// Each row ("a[ i ]") through the row's writer (0x5647f0); the first
// failure ends it.
template <>
Result StreamSerializer<int[16][16]>::Write(Stream *stream, int (*values)[16][16])
{
    for (unsigned int i = 0; i < 16; i++) {
        Result checked = SWrite<int[16]>("", 0, "a[ i ]", stream, &(*values)[i]);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    return Result("", 0);
}

// 0x566ec0
template
Result StreamSerializer<int[16][30]>::Write(Stream *stream, int (*values)[16][30]);

// 0x567050
// The disabled technologies of each place given to the world's player of
// the same place (the first after Gaia is the first place): each one
// disabled in its tech tree.
void TribeScenario::applyDisabledTechs(World *world)
{
    for (int i = 1; i < (int)world->m_players.size(); i++) {
        WorldPlayer *player = world->m_players[i].get();
        if (player != NULL) {
            for (int j = 0; j < m_disabledTechCounts[i - 1]; j++)
                player->disableTech(m_disabledTechs[i - 1][j], 0);
        }
    }
}

// getGameMode (0x60cfd0) as the executable expands it: a counted copy made
// by a call it inlines (its temporary's flag in the frame).
static __forceinline ref_ptr<const GameMode> gameModeOf(int mode)
{
    return g_gameModes[mode];
}

// 0x5671a0
// The mode is set as GameOptions::setGameMode sets it (0x6133c0, expanded here).
// Same 0.937 (the mode read through gameModeOf, the
// getter's counted copy as a temporary, lever tt): glue, not the
// simulation; every store and call is the executable's in order, the
// difference is registers.
ref_ptr<GameOptions> TribeScenario::createGameOptions(int mode, const ref_ptr<const Difficulty> &difficulty, bool recordGame)
{
    ref_ptr<GameOptions> options(new GameOptions(0, m_dlcOptions, NULL));
    options.pointer->mrefDifficulty = difficulty;
    options.pointer->mGameMode = mode;
    if (gameModeOf(mode).pointer->m_usesScenario != 1)
        options.pointer->mrefScenarioServer = NULL;
    options.pointer->mAnimalsEnabled = true;
    options.pointer->mPredatorsEnabled = true;
    options.pointer->mVisibility = 0;
    options.pointer->mFogOfWarEnabled = true;
    options.pointer->mCheatsEnabled = true;
    options.pointer->mRandomizePositions = m_randomStartPoints;
    options.pointer->mTeamBonusesDisabled = false;
    options.pointer->mTradingEnabled = true;
    options.pointer->mFullTechTreeEnabled = false;
    options.pointer->mResourceLevel = 0;
    options.pointer->mStartingAge = 0;
    options.pointer->mEndingAge = 5;
    options.pointer->mNumberOfStartingUnits = 0;
    options.pointer->mVictory = VictoryCondition();
    options.pointer->mPopulationLimit = 0x4b;
    options.pointer->mRecordGameEnabled = recordGame;
    options.pointer->setPlayerCount(getActivePlayerCount());
    return options;
}

// 0x5673f0
int TribeScenario::getPlayerColor(int place)
{
    return m_playerStarts[place].m_color;
}

// 0x567410
// 0.992 (0.826 without the member-by-member copy of PlayerChoiceFace):
// the calls, pushes and stores are in order; a few registers differ.
PlayerChoices TribeScenario::getPlayerChoices()
{
    PlayerChoices choices;
    ScenarioPlayerIndexNoGaia count = getActivePlayerCount();
    for (unsigned int i = 0; i < static_cast<unsigned int>(count.m_value); i++) {
        int type = getPlayerType(ScenarioPlayerIndexNoGaia(i));
        (type != 0 ? choices.m_facesForTwoAndZero : choices.m_facesOfType0).push_back(i);
        choices.m_facesForFour.push_back(i);
        int civilization = getPlayerCivilization(ScenarioPlayerIndexNoGaia(i));
        PlayerChoiceFace face;
        face.m_number = i;
        face.m_color = getPlayerColor(i);
        face.m_type = type;
        face.m_civilization = civilization;
        choices.m_faces.push_back(face);
    }
    return choices;
}

// 0x5675c0
RGE_Static_Object *TribeScenario::getObject(BaseWorld *world, int id)
{
    if (id > 0)
        return world->getObject(id - 1);
    return NULL;
}

// 0x5675e0
bool TribeScenario::hasIndividualConditions()
{
    for (unsigned int player = 0; player < 16; player++) {
        if (isPlayerActive(ScenarioPlayerIndexNoGaia(player))) {
            for (int index = 0; index < 12; index++) {
                if (getIndividualConditionType(player, index) != 0)
                    return true;
            }
        }
    }
    return false;
}

// 0x567630
// The scenario read back from a saved game, what write wrote (and the older
// versions' layouts, by the version the base read): the base's, then the
// players' entries, the diplomacy and the victory conditions reset to the
// constructor's; the players' names (up to 1.13), each place's resources
// and colour (or, up to 1.13, its state, resources, type, civilization and
// posture), the general victory conditions, the multiplayer victory, the
// diplomacy, each place's own conditions, the allied victory, the teams'
// settings, the disabled technologies, units and buildings, the options,
// the places' ages (counted from 0 up to 1.25), the two numbers at +0x1714,
// the map's kind (read and dropped) and the bases' priorities, with a
// marker between the parts from 1.03. The base's conquest flag is copied
// into the general condition last.
// 0.793 (three of its loops written as the while loops
// they are, lever cb), layout only (two attempts): the calls, their arguments, the version
// tests and the stores match in order; the frame is four bytes larger (each
// slot shifted), and the compiler arranges the failure paths differently
// (where the executable calls Result's destructor out of line after a few
// checks, this build expands it). Every check in the
// do-while form (lever bd) expands still more, 0.697 (2328 instructions to
// the executable's 1989; this build's plain blocks give 1851). The
// inliner's choices follow the loops' form. The executable expands
// Result's destructor for the four unconditional checks of the players'
// loop from 1.14 (the Ore, Trade Goods and colour checks under their
// version tests call it) and for the first three of the older loop; this
// build, with that first loop a while loop, expands all seven of it and
// none of the older one (the budget is the caller's: cut after the loops,
// the older loop's first three expand). As a for loop both loops take the
// executable's choices (order 0.641 to 0.738, the copy called 21 times to
// its 25, this build's 18) but same falls to 0.780: not kept.
// The base's load checked success-if, failure-else
// (RESULT_CHECK_ELSE, tools/greedy/elsegreedy.py), 0.793; no other
// check of the file gains that way.
Result TribeScenario::load(Stream *stream)
{
    RESULT_CHECK_ELSE(BaseScenario::load(stream));
    resetVictoryConditions();
    resetDiplomacy();
    resetDisabledLists();
    m_victoryType = 0;
    m_victoryAmount = 900;
    m_victoryTime = 9000;
    m_victoryAll = 0;
    unk_0x4a3c = 0;
    if (m_version <= 1.13f) {
        for (unsigned int i = 0; i < 16; i++) {
            char name[256];
            RESULT_CHECK(SRead<char[256]>("", 0, "&name", stream, &name));
            m_playerNames[i].setText(String(name));
        }
    }
    if (m_version > 1.13f) {
        unsigned int i = 0;
        while (i < 16) {
            RESULT_CHECK(SRead("", 0, "&player_info[ i ].Gold", stream, &m_playerStarts[i].m_resources[0]));
            RESULT_CHECK(SRead("", 0, "&player_info[ i ].Wood", stream, &m_playerStarts[i].m_resources[1]));
            RESULT_CHECK(SRead("", 0, "&player_info[ i ].Food", stream, &m_playerStarts[i].m_resources[2]));
            RESULT_CHECK(SRead("", 0, "&player_info[ i ].Stone", stream, &m_playerStarts[i].m_resources[3]));
            if (m_version >= 1.17f) {
                RESULT_CHECK(SRead("", 0, "&player_info[ i ].Ore", stream, &m_playerStarts[i].m_resources[4]));
                RESULT_CHECK(SRead("", 0, "&player_info[ i ].Trade_Goods", stream, &m_playerStarts[i].m_resources[5]));
            } else {
                m_playerStarts[i].m_resources[4] = 100;
                m_playerStarts[i].m_resources[5] = 0;
            }
            if (m_version >= 1.24f)
                RESULT_CHECK(SRead("", 0, "&player_info[ i ].mColorTableIndex", stream, &m_playerStarts[i].m_color))
            else
                m_playerStarts[i].m_color = i;
            i++;
        }
    } else {
        for (unsigned int i = 0; i < 16; i++) {
            RESULT_CHECK(SRead("", 0, "&mPlayerActiveArray[ i ]", stream, &m_playerStates[i]));
            RESULT_CHECK(SRead("", 0, "&player_info[ i ].Gold", stream, &m_playerStarts[i].m_resources[0]));
            RESULT_CHECK(SRead("", 0, "&player_info[ i ].Wood", stream, &m_playerStarts[i].m_resources[1]));
            RESULT_CHECK(SRead("", 0, "&player_info[ i ].Food", stream, &m_playerStarts[i].m_resources[2]));
            RESULT_CHECK(SRead("", 0, "&player_info[ i ].Stone", stream, &m_playerStarts[i].m_resources[3]));
            RESULT_CHECK(SRead("", 0, "&PlType[ i ]", stream, &m_playerTypes[i]));
            RESULT_CHECK((ReadWithTypeConversion<int>("", 0, "&PlCivilization[ i ]", stream, &m_playerCivilizations[i])));
            RESULT_CHECK(SRead("", 0, "&PlayerPosture[ i ]", stream, &m_playerPostures[i]));
        }
    }
    if (m_version > 1.02f) {
        int marker = 0;
        RESULT_CHECK(SRead("", 0, "&checksum", stream, &marker));
    }
    RESULT_CHECK(SRead<int[6]>("", 0, "&victory", stream, reinterpret_cast<int(*)[6]>(&m_victoryConquest)));
    RESULT_CHECK(SRead("", 0, "&victory_all_flag", stream, &m_victoryAll));
    if (m_version >= 1.13f) {
        RESULT_CHECK(SRead("", 0, "&mp_victory_type", stream, &m_victoryType));
        RESULT_CHECK(SRead("", 0, "&victory_score", stream, &m_victoryAmount));
        RESULT_CHECK(SRead("", 0, "&victory_time", stream, &m_victoryTime));
    } else {
        m_victoryType = 4;
        m_victoryAmount = 900;
        m_victoryTime = 9000;
    }
    RESULT_CHECK(SRead("", 0, "&Opponent", stream, &m_diplomacy));
    unsigned int i = 0;
    while (i < 16) {
        RESULT_CHECK(stream->Read(m_individualConditions[i], 0x2d0));
        i++;
    }
    int checksum;
    if (m_version > 1.02f) {
        checksum = 0;
        RESULT_CHECK(stream->Read(&checksum, 4));
    }
    // A file of version 1.01 holds the allied victory once for each player.
    if (m_version == 1.01f) {
        for (unsigned int i = 0; i < 16; i++)
            RESULT_CHECK(SRead("", 0, "&AlliedVictory", stream, &m_alliedVictory));
    }
    if (m_version >= 1.02f)
        RESULT_CHECK(SRead("", 0, "&AlliedVictory", stream, &m_alliedVictory));
    if (m_version == 1.23f) {
        RESULT_CHECK((ReadWithTypeConversion<int>("", 0, "&teams_locked", stream, reinterpret_cast<bool *>(&m_teamsLocked))));
        m_playersChooseTeams = true;
        m_randomStartPoints = false;
        m_maxTeams = 4;
    } else if (m_version >= 1.24f) {
        RESULT_CHECK(SRead("", 0, "&teams_locked", stream, &m_teamsLocked));
        RESULT_CHECK(SRead("", 0, "&can_change_teams", stream, &m_playersChooseTeams));
        RESULT_CHECK(SRead("", 0, "&random_start_locations", stream, &m_randomStartPoints));
        RESULT_CHECK(SRead("", 0, "&mMaxTeams", stream, &m_maxTeams));
    } else {
        m_teamsLocked = 0;
        m_playersChooseTeams = true;
        m_randomStartPoints = false;
        m_maxTeams = 4;
    }
    if (m_version >= 1.18f) {
        RESULT_CHECK(SRead("", 0, "&num_disable_techs", stream, &m_disabledTechCounts));
        RESULT_CHECK(SRead("", 0, "&DisabledTechnology", stream, &m_disabledTechs));
        RESULT_CHECK(SRead("", 0, "&num_disable_units", stream, &m_disabledUnitCounts));
        RESULT_CHECK(SRead("", 0, "&DisabledUnit", stream, &m_disabledUnits));
        RESULT_CHECK(SRead("", 0, "&num_disable_buildings", stream, &m_disabledBuildingCounts));
        if (m_version >= 1.25f) {
            RESULT_CHECK(SRead("", 0, "&DisabledBuilding", stream, &m_disabledBuildings));
        } else {
            for (unsigned int playerIndex = 0; playerIndex < 16; playerIndex++) {
                for (unsigned int diabledBuildingIndex = 0; diabledBuildingIndex < 20; diabledBuildingIndex++)
                    RESULT_CHECK(SRead("", 0, "&DisabledBuilding[ playerIndex ][ diabledBuildingIndex ]", stream,
                                       &m_disabledBuildings[playerIndex][diabledBuildingIndex]));
            }
        }
    } else if (m_version > 1.03f) {
        for (unsigned int playerIndex = 0; playerIndex < 16; playerIndex++) {
            for (unsigned int disabledTechIndex = 0; disabledTechIndex < 20; disabledTechIndex++)
                RESULT_CHECK(SRead("", 0, "&DisabledTechnology[ playerIndex ][ disabledTechIndex ]", stream,
                                   &m_disabledTechs[playerIndex][disabledTechIndex]));
        }
    }
    if (m_version > 1.04f) {
        if (m_version < 1.12f) {
            memset(m_rules, 0, 3 * sizeof(int));
            RESULT_CHECK(SRead("", 0, "&ScenarioOptions[ 0 ]", stream, &m_rules[0]));
        } else {
            RESULT_CHECK(SRead("", 0, "&ScenarioOptions", stream, reinterpret_cast<int(*)[3]>(&m_rules[0])));
        }
    }
    if (m_version > 1.05f) {
        unsigned int i = 0;
        while (i < 16) {
            RESULT_CHECK((ReadWithTypeConversion<int>("", 0, "& mPlayerAge[ i ]", stream, &m_rules[3 + i])));
            i++;
        }
        // An older file counts the ages from 0.
        if (m_version <= 1.25f) {
            for (unsigned int i = 0; i < 16; i++) {
                switch (m_rules[3 + i]) {
                case 0:
                    m_rules[3 + i] = 2;
                    break;
                case 1:
                    m_rules[3 + i] = 3;
                    break;
                case 2:
                    m_rules[3 + i] = 4;
                    break;
                case 3:
                    m_rules[3 + i] = 5;
                    break;
                case 4:
                    m_rules[3 + i] = 6;
                    break;
                default:
                    m_rules[3 + i] = 0;
                }
            }
        }
    }
    if (m_version > 1.02f) {
        checksum = 0;
        RESULT_CHECK(stream->Read(&checksum, 4));
    }
    if (m_version >= 1.19f) {
        RESULT_CHECK(stream->Read(&m_viewX, 4));
        RESULT_CHECK(stream->Read(&m_viewY, 4));
    } else {
        m_viewX = -1;
        m_viewY = -1;
    }
    // The map's kind, read and dropped (into the markers' word).
    if (m_version >= 1.21f)
        RESULT_CHECK(stream->Read(&checksum, 4));
    if (m_version >= 1.24f)
        RESULT_CHECK(SRead("", 0, "&bases_priorities", stream, reinterpret_cast<bool(*)[16]>(m_basePriorities)));
    m_victoryConquest = BaseScenario::m_victoryConquest;
    return Result("", 0);
}

// 0x5653e0
char TribeScenario::getPlayerBasePriority(ScenarioPlayerIndexNoGaia index)
{
    return m_basePriorities[index.m_value];
}

// 0x5673d0
int TribeScenario::getPlayerStartingAge(int index)
{
    return m_rules[index + 3];
}

// 0x569a10
void TribeScenario::setPlayerStartingAge(int index, int age)
{
    m_rules[index + 3] = age;
}

// 0x569a30
void TribeScenario::setPlayerColor(int place, int color)
{
    m_playerStarts[place].m_color = color;
}

// 0x569a50
void TribeScenario::applyToPlayer(WorldPlayer *player)
{
    int townCentreDisabled = 0;
    if (player == NULL)
        return;
    int index = player->getScenarioPlayerIndex().m_value;
    if (index < 0)
        return;
    for (int i = 0; i < m_disabledTechCounts[index]; i++)
        player->disableTech(m_disabledTechs[index][i], 0);
    for (int i = 0; i < m_disabledUnitCounts[index]; i++) {
        int id = m_disabledUnits[index][i];
        if (id >= 0 && id < player->m_masterObjectCount && player->m_masterObjects[id] != NULL) {
            player->m_masterObjects[id]->m_disabled = 1;
            player->m_masterObjects[id]->m_available = 0;
        }
    }
    for (int i = 0; i < m_disabledBuildingCounts[index]; i++) {
        int id = m_disabledBuildings[index][i];
        if (id >= 0 && id < player->m_masterObjectCount && player->m_masterObjects[id] != NULL) {
            if (id == 0x6d)
                townCentreDisabled = 1;
            player->m_masterObjects[id]->m_disabled = 1;
            player->m_masterObjects[id]->m_available = 0;
        }
    }
    switch (m_rules[index + 3]) {
    case 3:
        player->researchAgesUpTo(0x19);
        break;
    case 4:
        player->researchAgesUpTo(0x17);
        break;
    case 5:
        player->researchAgesUpTo(0x18);
        break;
    case 6:
        player->researchAgesUpTo(0x27);
        break;
    }
    if (townCentreDisabled == 1)
        player->m_attributes[48] = 1.0f;
}

// 0x569bf0
// The scenario's part of a saved game, after its disabled technologies are
// given to the world's players again: the base's, then each place's
// resources and colour, the victory conditions, the diplomacy
// ("Opponent"), each place's own conditions, the allied victory, the
// teams' settings, the disabled technologies, units and buildings, the
// options and the places' ages, the two numbers at +0x1714, the map's kind
// (always -2) and the bases' priorities, with a marker (-99) between the
// parts.
Result TribeScenario::write(World *world, Stream *outfile)
{
    int marker = -99;
    applyDisabledTechs(world);
    RESULT_CHECK(BaseScenario::write(world, outfile));
    for (unsigned int i = 0; i < 16; i++) {
        RESULT_CHECK(outfile->Write(&m_playerStarts[i].m_resources[0], 4));
        RESULT_CHECK(outfile->Write(&m_playerStarts[i].m_resources[1], 4));
        RESULT_CHECK(outfile->Write(&m_playerStarts[i].m_resources[2], 4));
        RESULT_CHECK(outfile->Write(&m_playerStarts[i].m_resources[3], 4));
        RESULT_CHECK(outfile->Write(&m_playerStarts[i].m_resources[4], 4));
        RESULT_CHECK(outfile->Write(&m_playerStarts[i].m_resources[5], 4));
        RESULT_CHECK(SWrite("", 0, "player_info[ i ].mColorTableIndex", outfile, &m_playerStarts[i].m_color));
    }
    RESULT_CHECK(outfile->Write(&marker, 4));
    RESULT_CHECK(outfile->Write(&m_victoryConquest, 0x18));
    RESULT_CHECK(outfile->Write(&m_victoryAll, 4));
    RESULT_CHECK(outfile->Write(&m_victoryType, 4));
    RESULT_CHECK(outfile->Write(&m_victoryAmount, 4));
    RESULT_CHECK(outfile->Write(&m_victoryTime, 4));
    RESULT_CHECK(SWrite("", 0, "Opponent", outfile, &m_diplomacy));
    for (unsigned int i = 0; i < 16; i++)
        RESULT_CHECK(outfile->Write(m_individualConditions[i], 0x2d0));
    RESULT_CHECK(outfile->Write(&marker, 4));
    RESULT_CHECK(SWrite("", 0, "AlliedVictory", outfile, &m_alliedVictory));
    RESULT_CHECK(outfile->Write(&m_teamsLocked, 1));
    RESULT_CHECK(outfile->Write(&m_playersChooseTeams, 1));
    RESULT_CHECK(outfile->Write(&m_randomStartPoints, 1));
    RESULT_CHECK(outfile->Write(&m_maxTeams, 1));
    RESULT_CHECK(outfile->Write(m_disabledTechCounts, 0x40));
    RESULT_CHECK(SWrite("", 0, "DisabledTechnology", outfile, &m_disabledTechs));
    RESULT_CHECK(outfile->Write(m_disabledUnitCounts, 0x40));
    RESULT_CHECK(SWrite("", 0, "DisabledUnit", outfile, &m_disabledUnits));
    RESULT_CHECK(outfile->Write(m_disabledBuildingCounts, 0x40));
    RESULT_CHECK(SWrite("", 0, "DisabledBuilding", outfile, &m_disabledBuildings));
    RESULT_CHECK(SWrite("", 0, "ScenarioOptions", outfile, reinterpret_cast<int(*)[3]>(&m_rules[0])));
    for (unsigned int i = 0; i < 16; i++)
        RESULT_CHECK(SWriteWithTypeConversion<int>("", 0, "mPlayerAge[ i ]", outfile, &m_rules[3 + i]));
    RESULT_CHECK(outfile->Write(&marker, 4));
    RESULT_CHECK(outfile->Write(&m_viewX, 4));
    RESULT_CHECK(outfile->Write(&m_viewY, 4));
    int mapType = -2;
    RESULT_CHECK(SWriteWithTypeConversion<int>("", 0, "optionsMapType", outfile, &mapType));
    RESULT_CHECK(SWrite("", 0, "bases_priorities", outfile, reinterpret_cast<bool(*)[16]>(m_basePriorities)));
    return Result("", 0);
}
