// worldplayer.cpp: see worldplayer.h.
//
// Written: the constructor and the destructor, and the small functions the
// world's new game calls, an attribute set (slot 24), and the effects'
// commands it overrides (slots 32 to 34
// and 36, 0x749020), its victory conditions (slot 75) and the reading of a
// saved player (its stream constructor 0x73a9f0, slot 23 0x742160, the
// masters, the victory conditions). The file's other slots are not
// reconstructed yet.

// game/world.h first, as game/world.cpp does: game/baseworld.h includes
// Placeholders.h, which includes game/world.h before BaseWorld is complete.
#define _CRT_SECURE_NO_WARNINGS

#include "game/world.h"
#include "game/dlc/dlccampaign.h"
#include "game/world/worldplayer.h"

#include "game/ai/airesitem.h"
#include "techtreelayout.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/errors.h"
#include "engine/core/timesystem.h"
#include "engine/result.h"
#include "game/baseworld.h"
#include "game/basegame.h"
#include "game/campaign/scenarioserver.h"
#include "game/campaign/tribescenario.h"
#include "game/ai/aiscripts.h"
#include "game/ai/taimdmd.h"
#include "game/ai/taiscript.h"
#include "game/ai/actions/tribeactions.h"
#include "tcommand.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/settings/difficulty.h"
#include "engine/localization/localizationmanager.h"
#include "engine/ui/styledpanel.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/dlc/civilization.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "game/ui/gamescreen.h"
#include "engine/core/strformat.h"
#include "engine/ui/uicolor.h"
#include "playerhistory.h"
#include "tchat.h"
#include "tvw_dmap.h"
#include "dmap.h"
#include "group.h"
#include "aspritelist.h"
#include "map.h"
#include "teffects.h"
#include "tmasterobject.h"
#include "m_s_obj.h"
#include "ucs2utf8.h"
#include "obstructionmanager.h"
#include "mshortpather.h"
#include "game/ai/unitaimodule.h"
#include "stat_obj.h"
#include "obj_list.h"
#include "t_b_obj.h"
#include "dopl_obj.h"
#include "interfacemessages.h"
#include "t_c_obj.h"
#include "victoryconditions.h"
#include "engine/serialize/streamserializer.h"

// This file's own copy of the players' save markers (11, 22, 33, at
// addresses 0xaae3f0 to 0xaae3f2): the executable's worldplayer code reads
// these three bytes, worldplayerbase's the copy game/baseworld.cpp defines
// (0xaae3f3 to 0xaae3f5), as a header's file-static data would give. Never
// written.
static unsigned char s_writeMarker1 = 11;
static unsigned char s_writeMarker2 = 22;
static unsigned char s_writeMarker3 = 33;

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

// A read of a load: its result is the load's, and a failure ends it. A
// plain block, not do { } while (0): the compiler weighs a loop's body as
// hot and expands Result's assignment and destructor at many more reads
// than the executable, which expands them at the first few.
#define LOAD_CHECK(expression)                 \
    {                                          \
        *result = (expression);                \
        if (result->failure)                   \
            return;                            \
    }
// The same read with its failure in the else: the compiler then puts the
// failure's return out of line (tools/greedy/elsegreedy.py
// --macro=LOAD_CHECK). No site of this file gains from it.
#define LOAD_CHECK_ELSE(expression)            \
    {                                          \
        *result = (expression);                \
        if (!result->failure)                  \
            ;                                  \
        else                                   \
            return;                            \
    }

// The first of the game's two speed factors (0xaadfd8, game/game.cpp's): a
// new player's attribute 191 is multiplied by it.
extern float g_turboSpeedFactor;

// Defined here: what slot 40 (0x73dc60) counts of the selection: how many
// of it heal (0xaf4dd0) and the number of the last one (0xaf4dd4); slot 41
// shows no healing over that one alone.
int g_selectedMonkCount;
int g_lastSelectedMonkId;

// The number of a world's players. Inline.
static inline unsigned int playerCount(BaseWorld *world)
{
    return world->m_players.end() - world->m_players.begin();
}

// The world a player's world is (a function template outside a class, so
// called: every instance is the code that returns its argument, 0x426d40).
template <class T, class U>
T *worldCast(U *world);

template <class T, class U>
T *worldCast(U *world)
{
    return static_cast<T *>(world);
}

// The text of a game text's number in the player's language, "" when there
// is none. Inline.
static inline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// A localized string as a text: its text, its number's from the
// interface's texts (StyledPanel::GetString), its key's, or "". Inline.
static inline const char *interfaceText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    if (text.m_id != -2)
        return StyledPanel::GetString(text.m_id);
    if (text.m_keyOrText.Length() == 0)
        return "";
    const char *found = g_localization->GetString(text.m_keyOrText.cString());
    return found != NULL ? found : "";
}

// 0x73a9f0
// tools/greedy/ehstates.py: 190 states there and 189
// here, first divergence in the kills-by-player loop (9.32): the
// executable expands the Read temporary's shared-pointer release under a
// state of its own (0x58) between PassOn's copy and the out-of-line
// destructor 0x431a30, where this build calls the destructor straight
// away; the calls, flags and assignments are the same. One try: a PassOn
// taking its result by value for that loop's read gave 1 state divergence
// instead of 9 (the executable's state 0x56 zeroes the copy's 0x18 bytes
// before the read, which this build does not) but same 0.912 against
// 0.934 (more of Result's copies expanded elsewhere); reverted.
// Tried: a default-constructed Result assigned the read's PassOn,
// then checked: 0.932 (order 0.889); reverted.
// Tried: lever es (LOAD_CHECK's assignment through a member pointer
// from the fifth read, or the fourth, sixth or first): 0.934 unchanged.
// 0.934 with the flared town centres' loop taking the
// players' count once (lever eg on an index loop; the loop only reads the
// stream into m_tcFlared, the players do not change).
// The trade flags cleared by memset.
// Each offer's message length read into a one-element
// array (lever s: the executable keeps it in the frame's top word).
// The load of what save (0x746100) wrote after the base's part, between the
// same markers; the AI is made whenever a computer's save holds one (a 1),
// on this computer or not. Older saved games: the alerts' attacks from
// 10.02; no history to read until after 5.0 (the count kept 0); the ruins'
// and relics' times from 5.3 (else -1); the diplomacy and offers from 9.13,
// the two blocks of +0x266a from 9.17 and 9.18, the market from 9.22, the
// production queue from 9.67, the missiles' and archers' chances from 9.9,
// the gates from 11.42, the farm queue from 11.57, the nomad lock from
// 11.75, the sudden death flag from 12.33, the town centres flared from
// 12.5, the kills from 9.3 and 9.31, the kills by player from 9.32 and the
// tech tree layout from 9.38 (else none); each missing part as a new
// player's. Attribute 7 is cleared, and the scenario's rules give a
// computer's AI the value 233 of their table, as a new player's.
// LOAD_CHECK is a plain block (an inline destructor of Result and a
// goto to one exit change nothing):
// the reads, markers, version tests (each branch in the executable's
// order), news and stores match in order and size, and the calls match.
// The gap is the compiler's: the executable expands Result's assignment
// at the first four reads only and calls it out of line (0x45bac0) at the
// other 75, testing the failure through a pointer to it kept in the frame;
// this build still expands it at a few more, and the frame's slots differ
// with it (layout only).
WorldPlayer::WorldPlayer(Result *result, Stream *stream, World *world, WorldPlayerIndexIncludingGaia index)
    : WorldPlayerBase(result, stream, world, index), m_techTree(NULL), m_attackAlerts(NULL), m_ai(NULL),
      m_history(NULL), m_techTreeHelp(NULL), unk_0x2694(NULL), m_gates(NULL)
{
    LOAD_CHECK(readPlayerMarker(stream, "PlayerMarker1", 9.28f, s_writeMarker1));
    int type;
    // Read as an unsigned byte (the executable calls the <unsigned char, int>
    // instance 0x613d00: a byte above 127 is not negative; callscan).
    LOAD_CHECK(ReadWithTypeConversion<unsigned char>("", 0, "& type", stream, &type));
    m_type = type;
    LOAD_CHECK(stream->Read(&m_updateCount, 4));
    LOAD_CHECK(stream->Read(&m_updateCountNeedHelp, 4));
    if (g_readVersion >= 10.02f) {
        LOAD_CHECK(stream->Read(&m_enemyAlertCount, 4));
        LOAD_CHECK(stream->Read(&m_regularAttackCount, 4));
        LOAD_CHECK(stream->Read(&m_regularAttackFlag, 1));
        LOAD_CHECK(stream->Read(&m_regularAttackX, 4));
        LOAD_CHECK(stream->Read(&m_regularAttackY, 4));
        LOAD_CHECK(stream->Read(&m_townAttackCount, 4));
        LOAD_CHECK(stream->Read(&m_townAttackFlag, 1));
        LOAD_CHECK(stream->Read(&m_townAttackX, 4));
        LOAD_CHECK(stream->Read(&m_townAttackY, 4));
    }
    LOAD_CHECK(stream->Read(&m_fogUpdate, 4));
    LOAD_CHECK(stream->Read(&m_updateTime, 4));
    m_techTree = new PlayerTechTree(result, stream, world->m_techTree, this, 0);
    LOAD_CHECK(Result(*result));
    if (g_readVersion > 5.0f) {
        LOAD_CHECK(stream->Read(&m_updateHistoryCount, 4));
        Result historyResult;
        m_history = new PlayerHistory(this, historyResult, stream);
        LOAD_CHECK(Result(historyResult));
    } else {
        Result historyResult;
        m_updateHistoryCount = 0;
        m_history = new PlayerHistory(this, historyResult, NULL);
        LOAD_CHECK(Result(historyResult));
    }
    if (g_readVersion >= 5.3f) {
        LOAD_CHECK(stream->Read(&m_ruinHeldTime, 4));
        LOAD_CHECK(stream->Read(&m_artifactHeldTime, 4));
    } else {
        m_ruinHeldTime = -1.0f;
        m_artifactHeldTime = -1.0f;
    }
    LOAD_CHECK(readPlayerMarker(stream, "PlayerMarker1", 9.28f, s_writeMarker1));
    if (g_readVersion >= 9.13f) {
        for (unsigned int i = 0; i < 9; i++) {
            LOAD_CHECK(stream->Read(&m_diplomacy[i], 1));
            LOAD_CHECK(stream->Read(&m_intelligence[i], 1));
            LOAD_CHECK(stream->Read(&m_trade[i], 1));
            LOAD_CHECK(stream->Read(&m_offer[i].m_sequence, 1));
            LOAD_CHECK(stream->Read(&m_offer[i].m_startedBy, 1));
            LOAD_CHECK(stream->Read(&m_offer[i].m_gameTime, 4));
            LOAD_CHECK(stream->Read(&m_offer[i].m_declare, 1));
            LOAD_CHECK(stream->Read(&m_offer[i].m_oldDiplomacy, 1));
            LOAD_CHECK(stream->Read(&m_offer[i].m_newDiplomacy, 1));
            LOAD_CHECK(stream->Read(&m_offer[i].m_oldIntelligence, 1));
            LOAD_CHECK(stream->Read(&m_offer[i].m_newIntelligence, 1));
            LOAD_CHECK(stream->Read(&m_offer[i].m_oldTrade, 1));
            LOAD_CHECK(stream->Read(&m_offer[i].m_newTrade, 1));
            LOAD_CHECK(stream->Read(&m_offer[i].m_demand, 1));
            LOAD_CHECK(stream->Read(&m_offer[i].m_gold, 4));
            unsigned char length[1] = {0};
            LOAD_CHECK(stream->Read(length, 1));
            if (length[0] != 0)
                LOAD_CHECK(stream->Read(m_offer[i].m_message, length[0]));
            m_offer[i].m_message[length[0]] = 0;
            LOAD_CHECK(stream->Read(&m_offer[i].m_status, 1));
        }
        LOAD_CHECK(stream->Read(&m_fealty, 2));
    } else {
        for (int i = 0; i < 9; i++)
            m_diplomacy[i] = 0;
        for (int i = 0; i < 9; i++)
            m_intelligence[i] = 0;
        memset(m_trade, 0, 9 * sizeof(m_trade[0]));
        for (int i = 0; i < 9; i++) {
            for (int j = 0; j < 0x20; j++)
                m_offer[i].m_words[j] = 0;
        }
        m_fealty = 0;
    }
    LOAD_CHECK(readPlayerMarker(stream, "PlayerMarker1", 9.28f, s_writeMarker1));
    if (g_readVersion >= 9.17f) {
        LOAD_CHECK(stream->Read(m_offboardTradeRouteExplored, 0x14));
    } else {
        for (int i = 0; i < 0x14; i++)
            m_offboardTradeRouteExplored[i] = 0;
    }
    if (g_readVersion >= 9.18f) {
        LOAD_CHECK(stream->Read(m_offboardTradeRouteBeingExplored, 0x14));
    } else {
        for (int i = 0; i < 0x14; i++)
            m_offboardTradeRouteBeingExplored[i] = 0;
    }
    LOAD_CHECK(readPlayerMarker(stream, "PlayerMarker1", 9.28f, s_writeMarker1));
    if (g_readVersion >= 9.22f) {
        LOAD_CHECK(stream->Read(&m_maxTradeAmount, 4));
        LOAD_CHECK(stream->Read(&m_oldMaxTradeAmount, 4));
        LOAD_CHECK(stream->Read(&m_maxTradeLimit, 4));
        LOAD_CHECK(stream->Read(&m_currentWoodLimit, 4));
        LOAD_CHECK(stream->Read(&m_currentFoodLimit, 4));
        LOAD_CHECK(stream->Read(&m_currentStoneLimit, 4));
        LOAD_CHECK(stream->Read(&m_currentOreLimit, 4));
        LOAD_CHECK(stream->Read(&m_commodityVolumnDelta, 4));
        LOAD_CHECK(stream->Read(&m_tradeVigRate, 4));
        LOAD_CHECK(stream->Read(&m_tradeRefreshTimer, 4));
        LOAD_CHECK(stream->Read(&m_tradeRefreshRate, 4));
    } else {
        m_maxTradeAmount = 1;
        m_oldMaxTradeAmount = 1;
        m_maxTradeLimit = 100;
        m_currentWoodLimit = 100;
        m_currentFoodLimit = 100;
        m_currentStoneLimit = 100;
        m_currentOreLimit = 100;
        m_commodityVolumnDelta = 100;
        m_tradeVigRate = 0.1f;
        m_tradeRefreshTimer = 501;
        m_tradeRefreshRate = 500;
    }
    if (g_readVersion >= 9.67f) {
        LOAD_CHECK(stream->Read(&m_prodQueueOn, 1));
    } else
        m_prodQueueOn = 1;
    if (g_readVersion >= 9.9f) {
        LOAD_CHECK(stream->Read(&m_chanceToDodgeMissiles, 1));
        LOAD_CHECK(stream->Read(&m_chanceForArchersToMaintainDistance, 1));
    } else {
        m_chanceToDodgeMissiles = 100;
        m_chanceForArchersToMaintainDistance = 100;
    }
    if (g_readVersion >= 11.42f) {
        LOAD_CHECK(stream->Read(&m_openGatesForPathingCount, 4));
    } else
        m_openGatesForPathingCount = 0;
    if (g_readVersion >= 11.57f) {
        LOAD_CHECK(stream->Read(&m_farmQueueCount, 4));
    } else
        m_farmQueueCount = 0;
    if (g_readVersion >= 11.75f) {
        LOAD_CHECK(stream->Read(&m_cpNomadTcBuildLock, 4));
    } else
        m_cpNomadTcBuildLock = 0;
    if (g_readVersion >= 12.33f) {
        LOAD_CHECK(readPlayerMarker(stream, "PlayerMarker1", 9.28f, s_writeMarker1));
        LOAD_CHECK(stream->Read(&m_suddenDeathCanBeEliminated, 1));
    } else {
        m_suddenDeathCanBeEliminated = false;
    }
    m_tcFlared.assign(playerCount(g_game->world.get()), false);
    if (g_readVersion >= 12.5f) {
        for (int i = 0, iCount = (int)g_game->world->m_players.size(); i < iCount; i++) {
            bool flared;
            LOAD_CHECK(stream->Read(&flared, 1));
            m_tcFlared[i] = flared;
        }
    }
    if (g_readVersion >= 9.3f) {
        LOAD_CHECK(stream->Read(&m_oldKills, 4));
        LOAD_CHECK(stream->Read(&m_oldRazings, 4));
        LOAD_CHECK(stream->Read(&m_battleFlag, 4));
        LOAD_CHECK(stream->Read(&m_razingsFlag, 4));
        LOAD_CHECK(stream->Read(&m_totalKills, 4));
        LOAD_CHECK(stream->Read(&m_totalRazings, 4));
    } else {
        m_oldKills = 0;
        m_oldRazings = 0;
        m_battleFlag = 0;
        m_razingsFlag = 0;
        m_totalKills = 0;
        m_totalRazings = 0;
    }
    if (g_readVersion >= 9.31f) {
        LOAD_CHECK(stream->Read(&m_oldHitPoints, 4));
        LOAD_CHECK(stream->Read(&m_totalHitPoints, 4));
    } else {
        m_oldHitPoints = 0;
        m_totalHitPoints = 0;
    }
    if (g_readVersion >= 9.32f) {
        for (unsigned int i = 0; i < 9; i++)
            LOAD_CHECK(PassOn(stream->Read(&m_oldPlayerKills[i], 4)));
    } else {
        for (int i = 0; i < 9; i++)
            m_oldPlayerKills[i] = 0;
    }
    if (g_readVersion >= 9.38f) {
        Result layoutResult;
        m_techTreeHelp = new TechTreeLayout(&layoutResult, stream, 0);
        LOAD_CHECK(Result(layoutResult));
    } else {
        m_techTreeHelp = NULL;
    }
    LOAD_CHECK(readPlayerMarker(stream, "PlayerMarker1", 9.28f, s_writeMarker1));
    if (type == 3) {
        int hasAI = 1;
        if (g_readVersion >= 7.03f)
            LOAD_CHECK(stream->Read(&hasAI, 4));
        if (hasAI == 1) {
            m_ai = new TribeMainDecisionAIModule(m_index, getName(0).cString(), this, result, stream);
            LOAD_CHECK(Result(*result));
        }
    }
    LOAD_CHECK(readPlayerMarker(stream, "PlayerMarker1", 9.28f, s_writeMarker1));
    unk_0x2694 = new RGE_Object_List();
    m_gates = new RGE_Object_List();
    m_attackAlerts = NULL;
    m_attributes[7] = 0.0f;
    if (type == 3 && m_ai != NULL) {
        ref_ptr<DlcCampaignScenario> rules = getWorld()->getScenarioRules();
        if (rules.pointer != NULL) {
            int value = 0;
            if (rules.pointer->m_aiValues.tryGet(static_cast<DlcCampaignScenarioValue>(0), &value))
                m_ai->m_tacticalAI.setStrategicNumber(0xe9, value);
        }
    }
}

// 0x73c6b0
// 0.921 with the offers' inner loop counted unsigned
// (lever nn).
// The random numbers the AI's making uses are put back as they were. The
// scenario's rules give the AI the value 233 of their table.
// 0.918 (the rules' lookup through HashMap::tryGet, which only
// moves frame slots): the calls, the tests and the stores follow the executable; its frame
// is 8 bytes smaller (it gives the nomad flag the slot of assign's `false`
// and turns it into the member with a setne), and the two halves of
// +0x266a are zeroed in other pieces.
// 0.927, the rules' `value` (constant-initialised)
// declared at the function's top.
WorldPlayer::WorldPlayer(World *world, const WorldPlayerSettings &settings)
    : WorldPlayerBase(world, settings), m_ai(NULL)
{
    int value = 0;
    RGE_Master_Player *masterPlayer = reinterpret_cast<RGE_Master_Player *>(
        world->m_masterPlayers[static_cast<Civilization *>(settings.m_civilization.pointer)->m_id]);
    for (int i = 0; i < 9; i++)
        m_diplomacy[i] = 0;
    for (int i = 0; i < 9; i++)
        m_intelligence[i] = 0;
    for (int i = 0; i < 9; i++)
        m_trade[i] = 0;
    for (int i = 0; i < 9; i++) {
        for (unsigned int j = 0; j < 0x20; j++)
            m_offer[i].m_words[j] = 0;
    }
    m_fealty = 0;
    m_chanceToDodgeMissiles = 100;
    m_chanceForArchersToMaintainDistance = 100;
    m_openGatesForPathingCount = 0;
    m_farmQueueCount = 0;
    m_tcFlared.assign(playerCount(g_game->world.get()), false);

    bool flag = g_game->getGameOptions().pointer->getMapType() == 33 ||
                g_game->getGameOptions().pointer->getMapType() == 75 || DAT_00dd9f8c;
    m_suddenDeathCanBeEliminated = false;
    m_cpNomadTcBuildLock = flag;
    m_visibleResources = new VisibleResourceLists(this, 5);

    int seed = debug_rand(__FILE__, 492);
    g_syncLogger->FUN_0076dca0(0, "Host create AI", __FILE__, 493);
    if (m_type == 3 && g_commHandler->IsHost())
        m_ai = new TribeMainDecisionAIModule(0, m_index, getName(0).cString(), this);
    g_syncLogger->FUN_0076dca0(1, "Host create AI", __FILE__, 508);
    debug_srand(__FILE__, 509, seed);

    m_objects = new TRIBE_Object_List(0x800, 0x200);
    if (m_index != 0)
        m_sleepingObjects = new TRIBE_Object_List(0x40, 0x80);
    else
        m_sleepingObjects = new TRIBE_Object_List(0x4000, 0x2000);
    m_dopplegangerObjects = new TRIBE_Object_List(0x200, 0x200);
    createVictoryConditions();
    m_visibleMap = new RGE_Visible_Map(world->m_map, this);

    // Every other player from 1 on starts as an enemy.
    for (unsigned int i = 1; i < playerCount(getWorld()); i++) {
        if (i != (unsigned int)m_index) {
            setDiplomacy(WorldPlayerIndexIncludingGaia(i), 2);
            setIntelligence((short)i, 1);
            setTrade((short)i, 3);
        }
    }

    for (int i = 0; i < 9; i++) {
        unk_0x2620[i] = 0;
        unk_0x2644[i] = 0;
    }
    m_updateCount = 0;
    m_enemyAlertCount = 0;
    m_updateCountNeedHelp = 0;
    m_regularAttackCount = 0;
    m_regularAttackFlag = 0;
    m_regularAttackX = 0.0f;
    m_regularAttackY = 0.0f;
    m_townAttackCount = 0;
    m_townAttackFlag = 0;
    m_townAttackX = 0.0f;
    m_townAttackY = 0.0f;
    m_fogUpdate = debug_rand(__FILE__, 555) * 3 / 0x7fff + 3;
    m_updateTime = 0.0f;
    m_techTree = new PlayerTechTree(world->m_techTree, this, 0);
    m_techTreeHelp = new TechTreeLayout(world->m_techTreeHelp, 0);
    Result historyResult;
    m_history = new PlayerHistory(this, historyResult, NULL);
    historyResult.inspected = true;
    m_ruinHeldTime = -1.0f;
    m_artifactHeldTime = -1.0f;
    unk_0x2694 = new RGE_Object_List();
    m_maxTradeAmount = 1;
    m_oldMaxTradeAmount = 1;
    m_maxTradeLimit = 100;
    m_currentWoodLimit = 100;
    m_currentFoodLimit = 100;
    m_currentStoneLimit = 100;
    m_currentOreLimit = 100;
    m_commodityVolumnDelta = 100;
    m_tradeVigRate = 0.1f;
    m_tradeRefreshTimer = 501;
    m_tradeRefreshRate = 500;
    m_prodQueueOn = 1;
    m_updateHistoryCount = 0;
    m_oldKills = 0;
    m_oldHitPoints = 0;
    m_oldRazings = 0;
    m_totalKills = 0;
    m_totalHitPoints = 0;
    m_totalRazings = 0;
    m_battleFlag = 0;
    m_razingsFlag = 0;
    memset(m_oldPlayerKills, 0, sizeof m_oldPlayerKills);
    for (int i = 0; i < 4; i++)
        m_otherPointWords[i] = 0;
    for (int i = 0; i < 4; i++)
        m_retreatPointWords[i] = 0;
    for (int i = 0; i < 0x14; i++)
        m_offboardTradeRouteExplored[i] = 0;
    for (int i = 0; i < 0x14; i++)
        m_offboardTradeRouteBeingExplored[i] = 0;

    // The effect of its civilization, unless every technology is open.
    flag = masterPlayer->m_techTreeEffectId >= 0 && !g_game->getGameOptions().pointer->mFullTechTreeEnabled;
    if (flag)
        static_cast<TRIBE_Effects *>(getWorld()->m_effects)->applyTechEffects(masterPlayer->m_techTreeEffectId, this);
    m_techTreeHelp->setPlayer(this);
    m_gates = new RGE_Object_List();
    m_attackAlerts = NULL;
    if (m_type == 3 && m_ai != NULL) {
        ref_ptr<DlcCampaignScenario> rules = world->getScenarioRules();
        if (rules.pointer != NULL) {
            if (rules.pointer->m_aiValues.tryGet(static_cast<DlcCampaignScenarioValue>(0), &value))
                m_ai->m_tacticalAI.setStrategicNumber(0xe9, value);
        }
    }
    m_attributes[191] = m_attributes[191] * g_turboSpeedFactor;
}

// 0x73d250, 0x73d4c0 (deleting)
WorldPlayer::~WorldPlayer()
{
    if (m_techTree != NULL) {
        delete m_techTree;
        m_techTree = NULL;
    }
    if (m_techTreeHelp != NULL) {
        delete m_techTreeHelp;
        m_techTreeHelp = NULL;
    }
    if (m_ai != NULL) {
        delete m_ai;
        m_ai = NULL;
    }
    if (m_history != NULL) {
        delete m_history;
        m_history = NULL;
    }
    if (unk_0x2694 != NULL) {
        unk_0x2694->freeNodes();
        delete unk_0x2694;
        unk_0x2694 = NULL;
    }
    if (m_gates != NULL) {
        m_gates->freeNodes();
        delete m_gates;
        m_gates = NULL;
    }
    while (m_attackAlerts != NULL) {
        AttackAlert *next = m_attackAlerts->m_next;
        delete m_attackAlerts;
        m_attackAlerts = next;
    }
}

// 0x73d6e0
RGE_Static_Object **WorldPlayer::addObject(RGE_Static_Object *object, int alive, int doppleganger)
{
    RGE_Static_Object **entry = WorldPlayerBase::addObject(object, alive, doppleganger);
    if (object->m_master->m_objectClass == 0xb)
        return entry;
    if (m_ai != NULL && object->m_id >= 0) {
        m_ai->addObject(object);
        m_ai->m_buildAI.addObject(object, getWorld()->m_gameState != 2 && getWorld()->m_gameState != 3);
    }
    short objectClass = object->m_master->m_objectClass;
    if (objectClass == 0x2a || objectClass == 0x2b)
        unk_0x2694->addNode(object);
    if (object->m_master->m_masterType == 80 &&
        static_cast<TRIBE_Master_Building_Object *>(object->m_master)->m_transformUnit >= 0)
        m_gates->addNode(object);
    return entry;
}

// 0x73d7a0
void WorldPlayer::addAttribute(int attribute, int amount)
{
    m_world->m_commands->addAttribute(WorldPlayerIndexIncludingGaia(m_index), (unsigned char)attribute, (float)amount);
}

// 0x73d7e0
// Gold collected (3) also counts in attribute 49 and gold's total collected
// (169), the other resources in theirs (food 166, wood 167, stone 168);
// attribute 0xc4, unless the player has it already, is told to the game
// (0x94) and added to every other player without it (Gaia aside); 0x32 marks
// the player and 0xb7 is told to the game (0x8b), both with the world's
// slot 15 done. After the base's, the game is told (0x80) of food, wood,
// stone or attribute 0x38 crossing 100 either way, and of any gold.
void WorldPlayer::setAttribute(short attribute, float amount, char collected)
{
    if (attribute == 3) {
        if (collected)
            m_attributes[49] += amount;
        if (collected == 1)
            WorldPlayerBase::setAttribute(0xa9, amount, 1);
    } else if (attribute == 0xc4) {
        if (m_attributes[0xc4] > 0.0f)
            return;
        g_game->notify(0x94, m_index, 0, -1, 0);
        for (int i = 1; i < (int)getWorld()->m_players.size(); i++) {
            if (i != m_index && getWorld()->m_players[i]->m_attributes[0xc4] <= 0.0f)
                getWorld()->m_players[i]->m_attributes[0xc4] += amount;
        }
    } else if (attribute == 0) {
        if (collected == 1)
            WorldPlayerBase::setAttribute(0xa6, amount, 1);
    } else if (attribute == 1) {
        if (collected == 1)
            WorldPlayerBase::setAttribute(0xa7, amount, 1);
    } else if (attribute == 2) {
        if (collected == 1)
            WorldPlayerBase::setAttribute(0xa8, amount, 1);
    } else if (attribute == 0x32) {
        m_alliedLOSEnable = 1;
        getWorld()->updatePlayerVisibility();
    } else if (attribute == 0xb7) {
        getWorld()->updatePlayerVisibility();
        g_game->notify(0x8b, m_index, 0, 0, 0);
    }
    float before = m_attributes[attribute];
    WorldPlayerBase::setAttribute(attribute, amount, collected);
    if (attribute == 1 || attribute == 0 || attribute == 2 || attribute == 0x38) {
        if ((before >= 100.0f && m_attributes[attribute] < 100.0f)
            || (before < 100.0f && m_attributes[attribute] >= 100.0f))
            g_game->notify(0x80, attribute, 0, 0, 0);
    } else if (attribute == 3) {
        g_game->notify(0x80, attribute, 0, 0, 0);
    }
}

// 0x73dbb0
// As many as it can pay for of the count asked; 0 when none.
int WorldPlayer::queueFarms(int count)
{
    int amount = count;
    if (count < 1 || m_farmQueueCount >= 0x28)
        return 0;
    short missing;
    if (!canAfford(0x32, &missing, (float)count, 1, 0, 0)) {
        do {
            if (amount <= 1)
                return 0;
            amount--;
        } while (canAfford(0x32, &missing, (float)amount, 1, 0, 0) != true);
    }
    if (payMasterCost(0x32, (float)amount, 1))
        m_farmQueueCount += amount;
    return 1;
}

// 0x73e0e0
// The caps written `x < k ? k : x` give the executable's maxss operand order
// (0.975).
int WorldPlayer::getTradeProfit(RGE_Static_Object *market)
{
    RGE_Static_Object *own = m_objects->findObject(market->m_master->m_id, market->m_x, market->m_y, 1, 2, market);
    if (own != NULL) {
        float dx = market->m_x - own->m_x;
        float dy = market->m_y - own->m_y;
        if (dx < 0.0f)
            dx = -dx;
        if (dy < 0.0f)
            dy = -dy;
        float gapX = dx - market->m_master->m_radiusX * 2.0f - 1.0f;
        float clearX = gapX < 0.0f ? 0.0f : gapX;
        float gapY = dy - market->m_master->m_radiusY * 2.0f - 1.0f;
        float clearY = gapY < 0.0f ? 0.0f : gapY;
        float distance = (float)sqrt((double)(clearY * clearY + clearX * clearX));
        float range = distance < 0.1f ? 0.1f : distance;
        float bonus = range / (float)getWorld()->m_map->m_width + 0.3f;
        if (market->m_master->m_id == 0x54) {
            RGE_Master_Action_Object *cog = (RGE_Master_Action_Object *)m_masterObjects[0x80];
            return (int)(cog->m_workRate * range * 2.0f * bonus / cog->m_speed + 0.5f);
        }
        RGE_Master_Action_Object *cart = (RGE_Master_Action_Object *)m_masterObjects[0x11];
        return (int)(cart->m_workRate * range * 2.0f * bonus / cart->m_speed + 0.5f);
    }
    return 100;
}

// 0x73e660
bool WorldPlayer::attackGroundWithSelection(float x, float y)
{
    RGE_Static_Object **units;
    short count;
    if (findSelectedObjects(&units, &count, 4, -1, -1, 4, 0, 0, 0)) {
        units[0]->playCommandSound();
        static_cast<TRIBE_Command *>(m_world->m_commands)->sendAttackGround(units, count, x, y);
        return true;
    }
    return false;
}

// 0x73ded0
void WorldPlayer::build(int unit, int master, float x, float y, int uniqueBuildId)
{
    int units[1];
    units[0] = unit;
    static_cast<TRIBE_Command *>(m_world->m_commands)
        ->sendBuild(WorldPlayerIndexIncludingGaia(m_index), units, 1, (short)master, x, y, uniqueBuildId);
}

// 0x73df40
void WorldPlayer::buildWall(int unit, int master, int x1, int y1, int x2, int y2, int unk)
{
    int units[1];
    units[0] = unit;
    static_cast<TRIBE_Command *>(m_world->m_commands)
        ->sendBuildWall(WorldPlayerIndexIncludingGaia(m_index), units, 1, (short)master, x1, y1, x2, y2, unk);
}

// 0x73dfa0
// True when anything was bought. A price or gold that is not a number stops
// the buying, as the executable's tests do (both tests in its
// sense; `price <= 0`, `gold < cost` would go on).
// The calls, tests and arithmetic follow the executable; it keeps the
// bought flag in its frame and the gold and price in registers.
bool WorldPlayer::buyResource(unsigned char attribute, int times)
{
    bool bought = false;
    for (int i = 0; i < times; i++) {
        int volume = m_commodityVolumnDelta;
        if (volume < 1)
            break;
        float gold;
        getAttribute(3, &gold);
        float price;
        static_cast<World *>(m_world)->getPrice(attribute, &price);
        if (!(price > 0.0f))
            break;
        float value = (float)volume * price;
        float cost = m_attributes[78] * value + value + 0.5f;
        if (cost < 25.0f)
            cost = 25.0f;
        if (!(gold >= cost))
            break;
        setAttribute(3, -(float)(int)cost, 0);
        static_cast<World *>(m_world)->raisePrice(attribute);
        setAttribute(attribute, (float)volume, 0);
        bought = true;
    }
    return bought;
}

// 0x73da70
// A master's (0) or a technology's (1) cost added to the pending debits
// (a train command sent, not carried out yet).
void WorldPlayer::addPendingDebit(short id, int isTech)
{
    short food = 0;
    short wood = 0;
    short stone = 0;
    short gold = 0;
    getCost(id, isTech, &food, &wood, &stone, &gold);
    m_pendingDebit[0] += (float)food;
    m_pendingDebit[1] += (float)wood;
    m_pendingDebit[2] += (float)stone;
    m_pendingDebit[3] += (float)gold;
}

// 0x73db80
// An amount added to a resource's pending debit.
void WorldPlayer::addPendingDebitAmount(unsigned char resource, float amount)
{
    m_pendingDebit[resource] += amount;
}

// 0x73db30
void WorldPlayer::recordStartingHistory()
{
    float first;
    float second;
    if (0 > m_attributes[11]) {
        second = 0;
        first = 0;
    } else {
        first = (float)(short)m_attributes[37];
        second = (float)(short)m_attributes[40];
    }
    m_history->addPoint(0, first, second);
}

// 0x73dc50
// An empty text, whatever the number (the base's is NULL).
const char *WorldPlayer::vfunc_3(int unk)
{
    return "";
}

// 0x73dc60
// What the selection can do (+0x250): each of its own objects' class's
// abilities (a monk's 0x116, 0x416 for the master 0x307, 0x80 more with
// 100 of faith, each one counted, the last one's number kept), a villager's
// drop site for what it carries (0x800 food, 0x1000 wood, 0x2000 stone and
// gold), the master 0xd's (0x4000) while it carries something, the class
// 0x2b's 0x8000, and 1 for the masters 0x4f and 0xea to 0xec. The others'
// objects count among the selection's number but give nothing.
// 0.95: the stores and tests match in order; the executable keeps the
// selection's count in a register between objects.
void WorldPlayer::updateSelectionAbilities()
{
    g_selectedMonkCount = 0;
    m_selectionAbilities = 0;
    if (m_selectionCount == 0)
        return;
    int found = 0;
    for (int i = 0; i < 0x3c; i++) {
        if (found >= m_selectionCount)
            return;
        RGE_Static_Object *object = m_selection[i];
        if (object == NULL)
            continue;
        if (object->m_owner->m_index == m_index) {
            int objectClass = object->m_master->m_objectClass;
            if (objectClass >= 0 && objectClass < g_classAbilityCount) {
                unsigned int abilities;
                if (objectClass == 0x12) {
                    abilities = object->m_master->m_id != 0x307 ? 0x116 : 0x416;
                    g_selectedMonkCount++;
                    abilities |= m_selectionAbilities;
                    m_selectionAbilities = abilities;
                    g_lastSelectedMonkId = m_selection[i]->m_id;
                    if (m_selection[i]->m_heldAmount >= 100.0f)
                        m_selectionAbilities = abilities | 0x80;
                } else {
                    abilities = g_classAbilities[objectClass] | m_selectionAbilities;
                    m_selectionAbilities = abilities;
                    if (objectClass == 4) {
                        if (m_selection[i]->m_heldAmount > 0.0f) {
                            switch (m_selection[i]->m_heldAttribute) {
                            case 0:
                            case 0xf:
                            case 0x10:
                            case 0x11:
                                m_selectionAbilities = abilities | 0x800;
                                break;
                            case 1:
                                m_selectionAbilities = abilities | 0x1000;
                                break;
                            case 2:
                            case 3:
                                m_selectionAbilities = abilities | 0x2000;
                                break;
                            }
                        }
                    } else if (m_selection[i]->m_master->m_id == 0xd) {
                        if (m_selection[i]->m_heldAmount > 0.0f)
                            m_selectionAbilities = abilities | 0x4000;
                    } else if (objectClass == 0x2b) {
                        m_selectionAbilities = abilities | 0x8000;
                    }
                }
            }
            short id = m_selection[i]->m_master->m_id;
            if (id == 0x4f || id == 0xea || id == 0xeb || id == 0xec)
                m_selectionAbilities |= 1;
        }
        found++;
    }
}

// 0x73e270
// 0.951: the test written `gold >= price` setting
// a result first 0; what is left is the resource pushed widened here (the
// price's getter takes an int) where the executable pushes its argument's
// word as it is.
int WorldPlayer::canBuyCommodity(unsigned char resource, int *amount, int lessEscrow1, int lessEscrow2)
{
    *amount = 100;
    float gold = m_attributes[3];
    if (lessEscrow1)
        gold -= m_pendingDebit[3];
    if (lessEscrow2)
        gold -= m_escrow[3];
    int result = 0;
    if (gold >= (float)getMarketPrice(resource, 1))
        result = 1;
    return result;
}

// 0x73e2e0
// Exact with a result set to 1 under the test (the
// executable's conditional move; 0.909 returning the comparison).
int WorldPlayer::canSellCommodity(unsigned char resource, int lessEscrow1, int lessEscrow2)
{
    float amount = m_attributes[resource];
    if (lessEscrow1)
        amount -= m_pendingDebit[resource];
    if (lessEscrow2)
        amount -= m_escrow[resource];
    int result = 0;
    if (amount >= 100.0f)
        result = 1;
    return result;
}

// 0x73e330
void WorldPlayer::buildFailed(int reason, int obstacle, int master, float x, float y, int uniqueBuildId, int unit)
{
    if (m_ai != NULL) {
        m_ai->m_buildAI.buildFailed(reason, obstacle, master, x, y, uniqueBuildId, unit);
        if (uniqueBuildId > 10000)
            m_ai->m_informationAI.buildFailed(uniqueBuildId);
    }
}

// 0x73e3b0
// A building with a head unit is paid as its head unit. The population (a
// cost in the attribute 4) is checked unless `ignorePopulation`: the
// population (11) plus what is being made (80) plus the units asked may
// not pass the headroom (4) over the population, nor the cap (32); the
// attribute missing is then 4, or 32 when the cap is what stops it (or the
// population is at the cap already). A resource's amount can be less its
// pending debits and its escrow. The smaller of the headroom and the cap
// written (std::min) gives the executable's compare and branch (lever ff,
// 0.982); this build keeps `this` in a register where the
// executable keeps it in its frame.
bool WorldPlayer::canAfford(short master, short *missing, float count, int ignorePopulation, int lessPending,
                            int lessEscrow)
{
    if (missing != NULL)
        *missing = -1;
    TRIBE_Master_Combat_Object *object = (TRIBE_Master_Combat_Object *)m_masterObjects[master];
    if (object == NULL || object->m_masterType < 70) {
        if (missing != NULL)
            *missing = -1;
        return false;
    }
    if (object->m_masterType == 80) {
        short head = ((TRIBE_Master_Building_Object *)object)->m_headUnit;
        if (head != -1 && m_masterObjects[head] != NULL)
            object = (TRIBE_Master_Combat_Object *)m_masterObjects[head];
    }
    for (int i = 0; i < 3; i++) {
        int type = object->m_resourceCosts[i].type;
        if (type < 0)
            continue;
        float needed = (float)object->m_resourceCosts[i].amount * count;
        if (type == 4) {
            if (ignorePopulation)
                continue;
            float population = m_attributes[11];
            float cap = m_attributes[32];
            if (population >= cap) {
                if (missing != NULL)
                    *missing = 32;
                return false;
            }
            float headroom = m_attributes[4];
            if (m_attributes[80] + population + needed > (std::min)(headroom + population, cap)) {
                if (missing != NULL) {
                    if (cap > headroom + population)
                        *missing = 4;
                    else
                        *missing = 32;
                }
                return false;
            }
        } else {
            float amount = m_attributes[type];
            if (type == 0 || type == 1 || type == 2 || type == 3) {
                if (lessPending)
                    amount -= m_pendingDebit[type];
                if (lessEscrow)
                    amount -= m_escrow[type];
            }
            if (needed > amount) {
                if (missing != NULL)
                    *missing = (short)type;
                return false;
            }
        }
    }
    return true;
}

// 0x73e550
// Exact as the executable tests it, `gold < 400` false
// giving 1 (0.84 as `400 <= gold`; NaN gives 1, as the
// executable's setbe does).
int WorldPlayer::canAffordSpies(int lessEscrow1, int lessEscrow2)
{
    float gold = m_attributes[3];
    if (lessEscrow1)
        gold -= m_pendingDebit[3];
    if (lessEscrow2)
        gold -= m_escrow[3];
    if (gold < 400.0f)
        return 0;
    return 1;
}

// 0x73e590
// Bool, as its five callers test al (factCanAffordResearch's
// movzx, factCanResearch, factCanResearchWithEscrow, GameScreen::researchTech:
// three exact, one same 1.000). The executable's body is a bare jmp to
// canAffordTech, whose callers test eax (int, returning 0 or 1 only): its
// build knew the callee's range and kept the tail jump; this build converts
// (`!= 0`, 0.471). Same values either way; a cast to a bool member pointer
// would trap in the browser.
bool WorldPlayer::canResearch(int tech, short *missing, int lessPending, int lessEscrow)
{
    return m_techTree->canAffordTech((short)tech, missing, lessPending, lessEscrow) != 0;
}

// 0x73e5a0
int WorldPlayer::closeGateById(int object)
{
    RGE_Static_Object *found = getWorld()->getObject(object);
    if (object >= 0 && found != NULL) {
        closeGate(found);
        return 1;
    }
    return 0;
}

// 0x73e5e0
bool WorldPlayer::closeGate(RGE_Static_Object *object)
{
    if (object->m_master->m_radiusZ > 0.0f)
        return false;
    transformUnit(object);
    return true;
}

// 0x73e610
void WorldPlayer::closeGatesForPathing(WorldPlayerIndexIncludingGaia player)
{
    m_openGatesForPathingCount--;
    for (ObjectListNode *node = m_gates->m_head; node != NULL; node = node->m_next) {
        if (node->m_object->passableFor(player))
            g_obstructionManager->placeObject(node->m_object);
    }
}

// 0x73e700
bool WorldPlayer::researchAtSelection(int tech)
{
    RGE_Static_Object *selected = m_selectedObject;
    if (selected != NULL && selected->m_master->m_masterType == 80) {
        static_cast<TRIBE_Command *>(m_world->m_commands)->researchAt(selected, tech);
        return true;
    }
    return false;
}

// 0x73e740
// 1.000: each case with its own body (lever
// ay), which gives the executable's table of the cases; grouped labels gave
// a range test.
bool WorldPlayer::sendBuyCommand(unsigned char resource, int amount)
{
    switch (resource) {
    case 0:
        static_cast<TRIBE_Command *>(m_world->m_commands)
            ->buy(WorldPlayerIndexIncludingGaia(m_index), resource, (unsigned char)amount,
                  m_selectedObject != NULL ? m_selectedObject->m_id : -1);
        return true;
    case 1:
        static_cast<TRIBE_Command *>(m_world->m_commands)
            ->buy(WorldPlayerIndexIncludingGaia(m_index), resource, (unsigned char)amount,
                  m_selectedObject != NULL ? m_selectedObject->m_id : -1);
        return true;
    case 2:
        static_cast<TRIBE_Command *>(m_world->m_commands)
            ->buy(WorldPlayerIndexIncludingGaia(m_index), resource, (unsigned char)amount,
                  m_selectedObject != NULL ? m_selectedObject->m_id : -1);
        return true;
    case 0x38:
        static_cast<TRIBE_Command *>(m_world->m_commands)
            ->buy(WorldPlayerIndexIncludingGaia(m_index), resource, (unsigned char)amount,
                  m_selectedObject != NULL ? m_selectedObject->m_id : -1);
        return true;
    }
    return false;
}

// 0x73e7e0
bool WorldPlayer::deleteObject(RGE_Static_Object *object)
{
    if (object != NULL && object->m_owner == this
        && (object->m_master->m_masterType == 80 || object->m_master->m_masterType == 70)) {
        static_cast<TRIBE_Command *>(m_world->m_commands)->cancelBuild(object);
        return true;
    }
    return false;
}

// 0x73e820
// The first unit that carries something (a boat's master, class 0x15, or a
// villager's for what it carries, its master's +0x12c telling which of two)
// acknowledges it; then the order 6. 0.82: the tests, the switch's masters
// and the calls match; the executable makes each case's number a byte offset
// and shares the load; this build indexes after the switch. Two attempts.
bool WorldPlayer::sendSelectionToDropOff()
{
    RGE_Static_Object **units;
    short count;
    if (findSelectedObjects(&units, &count, 4, -1, -1, -1, 0, 0, 0)) {
        RGE_Master_Static_Object *master = NULL;
        for (int i = 0; i < count; i++) {
            if (master != NULL)
                goto acknowledge;
            RGE_Static_Object *unit = units[i];
            if (unit->m_heldAmount > 0.0f) {
                RGE_Master_Static_Object *own = unit->m_master;
                if (own->m_objectClass == 0x15)
                    master = own;
                else if (own->m_objectClass == 4) {
                    char group = ((RGE_Master_Action_Object *)own)->m_taskSwapGroup;
                    int id;
                    switch (unit->m_heldAttribute) {
                    case 0:
                        id = group == 1 ? 0x250 : 0x24e;
                        break;
                    case 1:
                        id = group == 1 ? 0x7b : 0xda;
                        break;
                    case 2:
                        id = group == 1 ? 0x7c : 0xdc;
                        break;
                    case 3:
                        id = group == 1 ? 0x243 : 0x245;
                        break;
                    default:
                        continue;
                    case 0xf:
                        id = group == 1 ? 0x7a : 0xd8;
                        break;
                    case 0x10:
                        id = group == 1 ? 0x78 : 0x162;
                        break;
                    case 0x11:
                        id = group == 1 ? 0x38 : 0x39;
                        break;
                    }
                    master = m_masterObjects[id];
                }
            }
        }
        if (master != NULL) {
        acknowledge:
            master->playCommandSound(this);
        }
        static_cast<TRIBE_Command *>(m_world->m_commands)->sendUnitOrder(units, count, 6, 0, NULL, -1.0f, -1.0f, -1);
        return true;
    }
    return false;
}

// 0x73ed40
// A repair of its own or an ally's: of a damaged building, or of a ship or
// siege (these classes) when it is damaged; the target's player with no
// comm player counts as an ally too, for the building.
bool WorldPlayer::repairWithSelection(RGE_Static_Object *target)
{
    if (target->m_owner == this)
        goto own;
    if (isAllyOf(target->m_owner) || target->m_owner->m_index == 0) {
    own:
        if (target->m_master->m_masterType == 80 && (float)target->m_master->m_hitPoints > target->m_hitPoints &&
            target->m_state < 3)
            goto repair;
    }
    if (target->m_owner != this && (!isAllyOf(target->m_owner) || !target->m_owner->isAlly(WorldPlayerIndexIncludingGaia(m_index))))
        return false;
    {
        short objectClass = target->m_master->m_objectClass;
        if (objectClass != 0x14 && objectClass != 0x15 && objectClass != 0x16 && objectClass != 2 &&
            objectClass != 0x35 && objectClass != 0xd && objectClass != 0x33 && objectClass != 0x36 &&
            objectClass != 0x37)
            return false;
        if (!((float)target->m_master->m_hitPoints > target->m_hitPoints) || target->m_state >= 3)
            return false;
    }
repair:
    RGE_Static_Object **units;
    short count;
    if (findSelectedObjects(&units, &count, 4, 4, -1, -1, 0, 0, 0)) {
        RGE_Master_Static_Object *master = units[0]->getMasterForOrder(target, 0.0f, 0.0f, 0.0f);
        if (master != NULL)
            master->playCommandSound(this);
        static_cast<TRIBE_Command *>(m_world->m_commands)->sendRepair(units, count, target);
        return true;
    }
    return false;
}

// 0x73eed0
bool WorldPlayer::unloadSelection(float x, float y)
{
    RGE_Static_Object **units;
    short count;
    if (findSelectedObjects(&units, &count, 4, -1, -1, -1, 0, 0, 1)) {
        units[0]->playCommandSound();
        static_cast<TRIBE_Command *>(m_world->m_commands)->sendUnload(units, count, x, y, 0, -1);
        return true;
    }
    return false;
}

// 0x73e9f0
bool WorldPlayer::sendTribute(int toPlayer, int attribute, float amount, float fee)
{
    if (attribute != -1 && amount != 0.0f) {
        static_cast<TRIBE_Command *>(m_world->m_commands)
            ->giveAttribute(WorldPlayerIndexIncludingGaia(m_index), (char)toPlayer, (char)attribute, amount, fee);
        return true;
    }
    return false;
}

// 0x73ea50
// Master 199 (a fish trap) is built by the selected boats (class 0x15),
// every other master (one it may build, or a town centre) by the selected
// villagers (class 4), whose builder's master (0xd4 for the task swap
// group 2, else 0x76) acknowledges the order first.
bool WorldPlayer::buildWithSelection(short master, float x, float y, short unk)
{
    RGE_Master_Static_Object *kind = m_masterObjects[master];
    if (kind == NULL || (!kind->m_available && master != 0x26d))
        return false;
    RGE_Static_Object **units;
    short count;
    if (master == 199) {
        if (!findSelectedObjects(&units, &count, 4, 0x15, -1, -1, 0, 0, 0))
            return false;
        static_cast<TRIBE_Command *>(m_world->m_commands)->sendPlaceBuilding(units, count, 199, x, y, (char)unk);
        return true;
    }
    if (!findSelectedObjects(&units, &count, 4, 4, -1, -1, 0, 0, 0))
        return false;
    RGE_Master_Static_Object *builder =
        static_cast<RGE_Master_Action_Object *>(units[0]->m_master)->m_taskSwapGroup == 2 ? m_masterObjects[0xd4]
                                                                                         : m_masterObjects[0x76];
    builder->playCommandSound(this);
    static_cast<TRIBE_Command *>(m_world->m_commands)->sendPlaceBuilding(units, count, master, x, y, (char)unk);
    return true;
}

// 0x73eba0
bool WorldPlayer::orderSelection(RGE_Static_Object *target, float x, float y)
{
    if (target != NULL) {
        short master;
        switch (target->m_master->m_id) {
        case 0x116:
            master = 199;
            break;
        case 0x165:
            master = 0x32;
            break;
        case 0x4a4:
            master = 0x4a3;
            break;
        default:
            goto other;
        }
        short missing;
        if (canAfford(master, &missing, 1.0f, 0, 0, 0))
            return buildWithSelection(master, target->m_x, target->m_y, 0);
        g_game->notify(0x7e, m_index, target->m_id, 0, 0);
        return false;
    }
other:
    return WorldPlayerBase::orderSelection(target, x, y);
}

// 0x73ec70
bool WorldPlayer::FUN_0073ec70(RGE_Static_Object *target)
{
    RGE_Static_Object **units;
    short count;
    if (!findSelectedObjects(&units, &count, 4, -1, -1, -1, 0, 0, 0))
        return false;
    RGE_Master_Static_Object *kind = units[0]->getMasterForOrder(target, 0.0f, 0.0f, 0.0f);
    if (kind != NULL)
        kind->playCommandSound(this);
    static_cast<TRIBE_Command *>(m_world->m_commands)->sendUnitOrder(units, count, 5, 0, target, -1.0f, -1.0f, -1);
    return true;
}

// 0x73ef70
// As buildWithSelection, for a line of wall (no town centre).
bool WorldPlayer::buildWallWithSelection(short master, int x1, int y1, int x2, int y2)
{
    RGE_Master_Static_Object *kind = m_masterObjects[master];
    if (kind == NULL || !kind->m_available)
        return false;
    RGE_Static_Object **units;
    short count;
    if (master == 199) {
        if (!findSelectedObjects(&units, &count, 4, 0x15, -1, -1, 0, 0, 0))
            return false;
        static_cast<TRIBE_Command *>(m_world->m_commands)->sendPlaceWall(units, count, 199, x1, y1, x2, y2);
        return true;
    }
    if (!findSelectedObjects(&units, &count, 4, 4, -1, -1, 0, 0, 0))
        return false;
    RGE_Master_Static_Object *builder =
        static_cast<RGE_Master_Action_Object *>(units[0]->m_master)->m_taskSwapGroup == 2 ? m_masterObjects[0xd4]
                                                                                         : m_masterObjects[0x76];
    builder->playCommandSound(this);
    static_cast<TRIBE_Command *>(m_world->m_commands)->sendPlaceWall(units, count, master, x1, y1, x2, y2);
    return true;
}

// 0x73f0a0
// 1.000: as 0x73e740.
bool WorldPlayer::sendSellCommand(unsigned char resource, int amount)
{
    switch (resource) {
    case 0:
        static_cast<TRIBE_Command *>(m_world->m_commands)
            ->sell(WorldPlayerIndexIncludingGaia(m_index), resource, (unsigned char)amount,
                   m_selectedObject != NULL ? m_selectedObject->m_id : -1);
        return true;
    case 1:
        static_cast<TRIBE_Command *>(m_world->m_commands)
            ->sell(WorldPlayerIndexIncludingGaia(m_index), resource, (unsigned char)amount,
                   m_selectedObject != NULL ? m_selectedObject->m_id : -1);
        return true;
    case 2:
        static_cast<TRIBE_Command *>(m_world->m_commands)
            ->sell(WorldPlayerIndexIncludingGaia(m_index), resource, (unsigned char)amount,
                   m_selectedObject != NULL ? m_selectedObject->m_id : -1);
        return true;
    case 0x38:
        static_cast<TRIBE_Command *>(m_world->m_commands)
            ->sell(WorldPlayerIndexIncludingGaia(m_index), resource, (unsigned char)amount,
                   m_selectedObject != NULL ? m_selectedObject->m_id : -1);
        return true;
    }
    return false;
}

// 0x73f140
// Monks (master 0x39's class): on a building of another's not allied with it
// that is alive and past half its hit points (kind 1), or a unit of class
// 4 of another's (kind 2) when the selection is one of the class.
bool WorldPlayer::FUN_0073f140(RGE_Static_Object *target)
{
    RGE_Static_Object **units;
    short count;
    if (m_selectedObject != NULL && m_attributes[82] > 0.0f) {
        if (target->m_owner != this && !isAllyOf(target->m_owner) && target->m_master->m_masterType == 80 &&
            target->m_state < 3 && target->m_hitPoints / (float)target->m_master->m_hitPoints >= 0.5045f) {
            if (!findSelectedObjects(&units, &count, 4, 0x39, -1, 4, 0, 0, 0))
                return false;
            RGE_Master_Static_Object *master = units[0]->getMasterForOrder(target, 0.0f, 0.0f, 0.0f);
            if (master != NULL)
                master->playCommandSound(this);
            static_cast<TRIBE_Command *>(m_world->m_commands)->sendSpecial(units, count, target, 1);
            return true;
        }
        if (m_selectedObject->m_master->m_objectClass == 0x39 && target->m_owner != this && !isAllyOf(target->m_owner) &&
            target->m_master->m_objectClass == 4 && target->m_state < 3) {
            if (findSelectedObjects(&units, &count, 4, 0x39, -1, -1, 0, 0, 0)) {
                RGE_Master_Static_Object *master = units[0]->getMasterForOrder(target, 0.0f, 0.0f, 0.0f);
                if (master != NULL)
                    master->playCommandSound(this);
                static_cast<TRIBE_Command *>(m_world->m_commands)->sendSpecial(units, count, target, 2);
                return true;
            }
        }
    }
    return false;
}

// 0x73f310
bool WorldPlayer::setUnitTradeAttribute(int unit, int resource)
{
    static_cast<TRIBE_Command *>(m_world->m_commands)->setTradeAttribute(unit, WorldPlayerIndexIncludingGaia(m_index),
                                                                       resource);
    return true;
}

// 0x73f340
bool WorldPlayer::sendSelectionTradeAttribute(int value)
{
    RGE_Static_Object **units;
    short count;
    if (findSelectedObjects(&units, &count, 4, -1, -1, 5, 0, 0, 0)) {
        units[0]->playCommandSound();
        static_cast<TRIBE_Command *>(m_world->m_commands)->sendTradeAttribute(units, count, value);
        return true;
    }
    return false;
}

// 0x73f8c0
void WorldPlayer::sendSelectionBackToWork()
{
    RGE_Static_Object **units;
    short count;
    if (findSelectedObjects(&units, &count, -1, -1, -1, -1, 0, 0, 0)) {
        for (int i = 0; i < count; i++) {
            if (units[i]->m_master->m_masterType == 80)
                static_cast<TRIBE_Command *>(m_world->m_commands)->sendGoBackToWork(units[i]);
        }
    }
}

// 0x73f950
// 0.927: as the executable's but for frame slots and its test's flag, kept in
// the frame (layout only). The gold's test in the executable's
// sense (gold that is not a number pays, as there).
// 0.952 with the found object as a one-element array (lever
// ag: the executable keeps it in the frame).
// Spies: their price (400 gold, 200 with attribute 0xc5), paid when it has
// that and the game's mode is 1; each building of master 0x1b2 of every other player not allied
// with it then seen by its allies and itself (an object of master 0x2b9 on
// it, the sound and the map's mark for the viewed player).
void WorldPlayer::buyTreason()
{
    float price = 400.0f;
    if (m_attributes[0xc5] > 0.0f)
        price = 200.0f;
    bool refused;
    if (!(price > m_attributes[3]) && g_game->getGameOptions().pointer->mGameMode == 1)
        refused = false;
    else
        refused = true;
    if (refused)
        return;
    m_attributes[3] -= price;
    g_game->notify(0x91, m_index, 0, 0, 0);
    for (unsigned int i = 1; i < getWorld()->m_players.size(); i++) {
        if (!isAlly(WorldPlayerIndexIncludingGaia(i))) {
            RGE_Static_Object *found = getWorld()->m_players[i]->m_objects->findObject(0x1b2, -1.0f, -1.0f, 0, 0, NULL);
            if (found != NULL) {
                RGE_Static_Object *object[1] = {found};
                if (found->m_carrier != NULL)
                    object[0] = found->m_carrier;
                for (unsigned int j = 1; j < getWorld()->m_players.size(); j++) {
                    if (isAlly(WorldPlayerIndexIncludingGaia(j))) {
                        getWorld()->m_players[j]->createObject(0x2b9, object[0]->m_x, object[0]->m_y,
                                                               object[0]->m_z, 0);
                        if (getWorld()->m_localPlayerIndex == j) {
                            g_gameSoundEffectsManager->cueSound(0x11, 0, 0);
                            int view = g_game->getMapView();
                            if (view != 0)
                                ((TRIBE_Diamond_Map_View *)view)->markFlare(object[0], 1);
                        }
                    }
                }
            }
        }
    }
}

// 0x73fbd0
// 0.982 with a call in each branch, each
// with its constant (lever u: the executable branches to push 1 or 0).
void WorldPlayer::toggleSelectionTownBell()
{
    RGE_Static_Object **units;
    short count;
    if (findSelectedObjects(&units, &count, -1, -1, -1, -1, 0, 0, 0)) {
        for (int i = 0; i < count; i++) {
            RGE_Static_Object *unit = units[i];
            if (unit->m_master->m_id == 0x6d) {
                if (((TRIBE_Combat_Object *)unit)->m_townBellLevel == 0)
                    static_cast<TRIBE_Command *>(m_world->m_commands)->sendTownBell(unit, 1);
                else
                    static_cast<TRIBE_Command *>(m_world->m_commands)->sendTownBell(unit, 0);
            }
        }
    }
}

// 0x73f3d0
// As modifyResource; between them, each ship (class 13) of the old master
// that has its own copy of it is given the new master (slot 25).
void WorldPlayer::upgradeMasterObject(short id, short newId)
{
    int count = m_objects->m_count;
    RGE_Static_Object **objects = m_objects->m_list;
    for (int i = 0; i < count; i++) {
        TRIBE_Combat_Object *object = static_cast<TRIBE_Combat_Object *>(objects[i]);
        unsigned char type = object->m_master->m_masterType;
        if (type == 70 || type == 80)
            object->removeCarriedBonus();
        if (object->m_master->m_id == id && object->m_master->m_objectClass == 13 && object->hasOwnMaster() != 0)
            object->upgradeTo(m_masterObjects[newId]);
    }
    WorldPlayerBase::upgradeMasterObject(id, newId);
    for (int i = 0; i < count; i++) {
        unsigned char type = objects[i]->m_master->m_masterType;
        if (type == 70 || type == 80)
            static_cast<TRIBE_Combat_Object *>(objects[i])->giveCarriedBonus();
    }
}

// 0x73f490
// The players other than itself not allied with it (by the treaty while
// it is on, else each way) and still playing (+0x35 clear), their
// attribute 37 (the villagers) added up as whole numbers.
int WorldPlayer::getEnemyVillagerCount()
{
    int count = 0;
    int allied[9];
    World *world = static_cast<World *>(m_world);
    if (world->isTreatyOn()) {
        world->getTreatyAllies(WorldPlayerIndexIncludingGaia(m_index), allied);
    } else {
        for (unsigned int i = 1; i < getWorld()->m_players.size(); i++) {
            int both;
            if (isAlly(WorldPlayerIndexIncludingGaia(i)) == true
                && getWorld()->m_players[i].get()->isAlly(WorldPlayerIndexIncludingGaia(m_index)) == true)
                both = 1;
            else
                both = 0;
            allied[i] = both;
        }
    }
    for (int i = 1; i < (int)getWorld()->m_players.size(); i++) {
        if (i != m_index && getWorld()->m_players[i].get()->m_gameStatus == 0 && allied[i] == 0)
            count += (int)getWorld()->m_players[i].get()->m_attributes[37];
    }
    return count;
}

// 0x73f600
// Once out (+0x35 2, not by +0x36 1, a player of the game): of the other
// players (not Gaia), the one whose attribute 68 + its index is the
// highest (the first player and 0 for none above 0) goes to the history
// as the event 0x14; 1. 0 otherwise.
int WorldPlayer::recordDefeat()
{
    unsigned char bestPlayer = 1;
    int best = 0;
    if (m_gameStatus != 2 || m_hasResigned == 1 || m_index < 1)
        return 0;
    for (int i = 0; i < (int)m_world->m_players.size(); i++) {
        WorldPlayer *other = m_world->m_players[i].get();
        int index = other->m_index;
        if (index == 0 || index == m_index)
            continue;
        switch (index) {
        case 1:
            if (other->m_attributes[69] > (float)best) {
                best = (int)other->m_attributes[69];
                bestPlayer = (unsigned char)index;
            }
            break;
        case 2:
            if (other->m_attributes[70] > (float)best) {
                best = (int)other->m_attributes[70];
                bestPlayer = (unsigned char)index;
            }
            break;
        case 3:
            if (other->m_attributes[71] > (float)best) {
                best = (int)other->m_attributes[71];
                bestPlayer = (unsigned char)index;
            }
            break;
        case 4:
            if (other->m_attributes[72] > (float)best) {
                best = (int)other->m_attributes[72];
                bestPlayer = (unsigned char)index;
            }
            break;
        case 5:
            if (other->m_attributes[73] > (float)best) {
                best = (int)other->m_attributes[73];
                bestPlayer = (unsigned char)index;
            }
            break;
        case 6:
            if (other->m_attributes[74] > (float)best) {
                best = (int)other->m_attributes[74];
                bestPlayer = (unsigned char)index;
            }
            break;
        case 7:
            if (other->m_attributes[75] > (float)best) {
                best = (int)other->m_attributes[75];
                bestPlayer = (unsigned char)index;
            }
            break;
        case 8:
            if (other->m_attributes[76] > (float)best) {
                best = (int)other->m_attributes[76];
                bestPlayer = (unsigned char)index;
            }
            break;
        }
    }
    m_history->addEvent(0x14, (float)bestPlayer, (float)best, 0);
    return 1;
}

// 0x73f850
void WorldPlayer::disableAgesAfter(int attribute)
{
    switch (attribute) {
    case 23:
        m_techTree->disableTech((unsigned short)m_attributes[24]);
        break;
    case 25:
        m_techTree->disableTech((unsigned short)m_attributes[23]);
        m_techTree->disableTech((unsigned short)m_attributes[24]);
        break;
    case 58:
        m_techTree->disableTech((unsigned short)m_attributes[23]);
        m_techTree->disableTech((unsigned short)m_attributes[25]);
        m_techTree->disableTech((unsigned short)m_attributes[24]);
        break;
    }
}

// 0x73fc60
// The list and its count are read once, before the base's change.
void WorldPlayer::modifyResource(short resource, float amount, unsigned char add)
{
    int count = m_objects->m_count;
    RGE_Static_Object **objects = m_objects->m_list;
    for (int i = 0; i < count; i++) {
        unsigned char type = objects[i]->m_master->m_masterType;
        if (type == 70 || type == 80)
            static_cast<TRIBE_Combat_Object *>(objects[i])->removeCarriedBonus();
    }
    WorldPlayerBase::modifyResource(resource, amount, add);
    for (int i = 0; i < count; i++) {
        unsigned char type = objects[i]->m_master->m_masterType;
        if (type == 70 || type == 80)
            static_cast<TRIBE_Combat_Object *>(objects[i])->giveCarriedBonus();
    }
}

// 0x73fcf0
// As modifyResource (0x73fc60): the carried bonuses come off around the
// base's multiply and go back on after it.
void WorldPlayer::multiplyResource(short resource, float amount)
{
    int count = m_objects->m_count;
    RGE_Static_Object **objects = m_objects->m_list;
    for (int i = 0; i < count; i++) {
        unsigned char type = objects[i]->m_master->m_masterType;
        if (type == 70 || type == 80)
            static_cast<TRIBE_Combat_Object *>(objects[i])->removeCarriedBonus();
    }
    WorldPlayerBase::multiplyResource(resource, amount);
    for (int i = 0; i < count; i++) {
        unsigned char type = objects[i]->m_master->m_masterType;
        if (type == 70 || type == 80)
            static_cast<TRIBE_Combat_Object *>(objects[i])->giveCarriedBonus();
    }
}

// 0x73ff80
RGE_Static_Object *WorldPlayer::findNextObjectOfMaster(short kind, RGE_Static_Object *after)
{
    RGE_Static_Object **list = m_objects->m_list;
    int count = m_objects->m_count;
    if (after != NULL) {
        int found = 0;
        for (int i = 0; i < count; i++) {
            RGE_Static_Object *object = list[i];
            if (found) {
                if (object->m_master->m_id == kind && list[i]->m_state <= 2)
                    return list[i];
            }
            else if (object == after) {
                found = 1;
            }
        }
    }
    for (int i = 0; i < count; i++) {
        RGE_Static_Object *object = list[i];
        if (object != NULL && object->m_master->m_id == kind && object->m_state == 2)
            return object;
    }
    return NULL;
}

// 0x740010
void WorldPlayer::getCommPlayerIndex(CommPlayerIndexIncludingGaia *player)
{
    if (m_type == 2) {
        *player = CommPlayerIndexIncludingGaia(0);
        return;
    }
    std::vector<CommPlayer *> players = getCommPlayers();
    *player = players[0]->getIndexIncludingGaia();
}

// 0x7400f0
World *WorldPlayer::getWorld()
{
    return worldCast<World>(m_world);
}

// 0x740100
int WorldPlayer::getTownCenterX()
{
    RGE_Static_Object *townCenter = m_objects->findObject(0x6d, -1.0f, -1.0f, 1, 2, NULL);
    if (townCenter != NULL)
        return (int)townCenter->m_x;
    return m_mapX;
}

// 0x740140
int WorldPlayer::getTownCenterY()
{
    RGE_Static_Object *townCenter = m_objects->findObject(0x6d, -1.0f, -1.0f, 1, 2, NULL);
    if (townCenter != NULL)
        return (int)townCenter->m_y;
    return m_mapY;
}

// 0x740180
// 0.957: the floor of 25 is std::max (lever
// o), which gives the executable's one tail for the conversion and the
// cookie's check.
// cmpscan: the executable caps with maxsd(25, value), whose NaN
// result (the value) is std::max's; `value < 25.0 ? 25.0 : value` and
// `25.0 > value ? ...` give comisd and a branch as well (0.907): kept.
int WorldPlayer::getMarketPrice(int resource, unsigned char kind)
{
    float price = 0.0f;
    static_cast<World *>(m_world)->getPrice((unsigned char)resource, &price);
    double value = price * 100.0f;
    switch (kind) {
    case 2:
        value = value - m_attributes[78] * value + 0.5;
        break;
    case 1:
        value = value * m_attributes[78] + value + 0.5;
        value = (std::max)(value, 25.0);
        break;
    }
    return (int)value;
}

// 0x740230
// The amounts are added to what the four hold.
void WorldPlayer::getCost(short id, int isTech, short *food, short *wood, short *stone, short *gold)
{
    if (isTech == 0) {
        if (id >= 0 && id < m_masterObjectCount) {
            TRIBE_Master_Combat_Object *object = (TRIBE_Master_Combat_Object *)m_masterObjects[id];
            if (object != NULL && (object->m_masterType == 70 || object->m_masterType == 80)) {
                for (int i = 0; i < 3; i++) {
                    switch (object->m_resourceCosts[i].type) {
                    case 0:
                        *food += object->m_resourceCosts[i].amount;
                        break;
                    case 1:
                        *wood += object->m_resourceCosts[i].amount;
                        break;
                    case 2:
                        *stone += object->m_resourceCosts[i].amount;
                        break;
                    case 3:
                        *gold += object->m_resourceCosts[i].amount;
                        break;
                    }
                }
            }
        }
    } else if (m_techTree != NULL && id >= 0 && id < m_techTree->m_count) {
        short types[3];
        short amounts[3];
        m_techTree->getTechCost(id, &types[0], &amounts[0], &types[1], &amounts[1], &types[2], &amounts[2]);
        for (int i = 0; i < 3; i++) {
            switch (types[i]) {
            case 0:
                *food += amounts[i];
                break;
            case 1:
                *wood += amounts[i];
                break;
            case 2:
                *stone += amounts[i];
                break;
            case 3:
                *gold += amounts[i];
                break;
            }
        }
    }
}

// The game's tables of the interface's messages (Game's +0x784 and +0x78c):
// the entry of a class, at its index when it is there, else the first of
// that class; null for none.
static inline const InterfaceMessages *findInterfaceMessages(const InterfaceMessages *table, int count,
                                                             int objectClass)
{
    if (objectClass >= 0 && objectClass < count && table[objectClass].object_class == objectClass)
        return &table[objectClass];
    for (int i = 0; i < count; i++) {
        if (table[i].object_class == objectClass)
            return &table[i];
    }
    return NULL;
}

// 0x7403a0
int WorldPlayer::getFarmQueueCount()
{
    return m_farmQueueCount;
}

// 0x7403b0
// The help lines' strings are 200 further on while the option 3 is off. An
// object stands for its head building, a doppleganger for its original
// (its master, hit points, state and owner). The messages' action picks
// what the selection does (its abilities, +0x250: 1 gather, 2 and 4 two
// orders on the others' objects, 0x10 heal, 0x20 repair, 0x40 farm, 0x80
// convert, 0x100 and 0x400 garrison, 0x800 to 0x8000 the drop sites of the
// resources, 0x10000 unload); the masters 0x9e and 0xa3 take the lines 50
// further on. Actions 8 and 9 go on as 7 and 1 with those 50 added.
// Slot 40 (0x73dc60) sets the abilities and g_selectedMonkCount/4 (how many of
// the selection heal and the last one's number).
int WorldPlayer::getPointerCursorAndHelp(int overObject, int object, int overTile, int tileX, int tileY, int *cursor, int *text)
{
    int mode = g_game->game_mode;
    int textOffset = 0;
    if (g_registryOptions->getNumberOption(3) == 0)
        textOffset = 200;
    switch (mode) {
    case 0x69:
        *cursor = 0xf;
        *text = textOffset + 0xe83;
        return 1;
    case 0x7d:
        *cursor = 0xf;
        *text = textOffset + 0xe8d;
        return 1;
    case 0x6f:
        *cursor = 0x12;
        *text = textOffset + 0xe88;
        return 1;
    case 0x88:
        *cursor = 10;
        *text = textOffset + 0xe85;
        return 1;
    case 0x6b:
        *cursor = 9;
        *text = textOffset + 0xe86;
        return 1;
    case 0x6a:
        *cursor = 0xb;
        *text = textOffset + 0xe87;
        return 1;
    case 0x89:
        *cursor = 0x12;
        *text = textOffset + 200000;
        return 1;
    case 0x6d:
        *cursor = 0x12;
        *text = textOffset + 0xe89;
        return 1;
    case 0x71:
        *cursor = 0xe;
        *text = -2;
        return 1;
    case 100:
        *cursor = 8;
        *text = -2;
        return 1;
    case 7:
    case 0x68:
        *cursor = 7;
        *text = -2;
        return 1;
    }
    *cursor = 0;
    *text = -2;
    if (overObject == 0)
        return 0;
    RGE_Static_Object *target = getWorld()->getObject(object);
    if (target == NULL)
        return 0;
    if (target->m_master->m_masterType == 0x50 && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
        target = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
    int owner;
    short id;
    float hitPoints;
    unsigned char state;
    unsigned char capacity;
    short objectClass;
    short maxHitPoints;
    if (target->m_type == 0x19) {
        RGE_Doppleganger_Object *doppleganger = static_cast<RGE_Doppleganger_Object *>(target);
        RGE_Static_Object *original = doppleganger->m_original;
        if (original == NULL)
            return 0;
        RGE_Master_Static_Object *master = doppleganger->m_originalMaster;
        if (master == NULL)
            return 0;
        owner = doppleganger->m_originalPlayer;
        id = master->m_id;
        hitPoints = original->m_hitPoints;
        state = original->m_state;
        capacity = master->m_garrisonCapacity;
        objectClass = master->m_objectClass;
        maxHitPoints = master->m_hitPoints;
    } else {
        RGE_Master_Static_Object *master = target->m_master;
        hitPoints = target->m_hitPoints;
        owner = target->m_owner->m_index;
        id = master->m_id;
        state = target->m_state;
        objectClass = master->m_objectClass;
        capacity = master->m_garrisonCapacity;
        maxHitPoints = master->m_hitPoints;
    }
    int maxHp = maxHitPoints;
    int kind = id;
    int kindClass = objectClass;
    if (owner < 0 || owner >= (int)getWorld()->m_players.size())
        return 0;
    updateSelectionAbilities();
    for (;;) {
        int bonus = 0;
        if (kind == 0x9e || kind == 0xa3)
            bonus = 50;
        int useActions;
        const InterfaceMessages *table;
        int count;
        if (m_selectionCount != 0 && m_selectionAbilities != 0) {
            useActions = 1;
            table = static_cast<const InterfaceMessages *>(g_game->m_actionMessages);
            count = g_game->m_actionMessageCount;
        } else {
            useActions = 0;
            table = static_cast<const InterfaceMessages *>(g_game->m_selectMessages);
            count = g_game->m_selectMessageCount;
        }
        const InterfaceMessages *entry = findInterfaceMessages(table, count, kindClass);
        if (entry == NULL)
            return 0;
        int action;
        int message;
        switch (m_unitDiplomacy[owner]) {
        case 0:
            message = entry->gaia.text;
            action = entry->gaia.action;
            break;
        case 1:
            message = entry->own.text;
            action = entry->own.action;
            break;
        case 2:
            message = entry->ally.text;
            action = entry->ally.action;
            break;
        case 3:
            message = entry->neutral.text;
            action = entry->neutral.action;
            break;
        case 4:
            message = entry->enemy.text;
            action = entry->enemy.action;
            break;
        default:
            action = -1;
            message = -2;
            break;
        }
        unsigned int abilities = m_selectionAbilities;
        if ((abilities & 0x20) != 0 && (float)target->m_master->m_hitPoints > target->m_hitPoints) {
            short targetClass = target->m_master->m_objectClass;
            if (targetClass == 2 || targetClass == 0x14 && (abilities & 2) == 0 || targetClass == 0x15
                || targetClass == 0x16 || targetClass == 0xd || targetClass == 0x33 || targetClass == 0x36
                || targetClass == 0x37) {
                *cursor = 3;
                *text = textOffset + 0xe95;
                return 1;
            }
        }
        RGE_Static_Object *selected = m_selectedObject;
        if (selected != NULL && selected->m_master->m_id == 0x451) {
            if (selected->getCarriedCount() < 1)
                return 0;
            if (entry->object_class != 0x1b)
                return 0;
            *cursor = 0x10;
            *text = message + bonus;
            return 1;
        }
        if (action == -1)
            return 0;
    again:
        switch (action) {
        case 0:
            if (owner == m_index) {
                if (abilities != 0) {
                    if (isDeadFarm(kind)) {
                        if ((abilities & 0x41) == 0x41) {
                            *text = textOffset + 0xe92;
                            *cursor = 3;
                            break;
                        }
                    } else if (kind == 0x116 && (abilities & 0x41) == 0x40) {
                        *text = textOffset + 0xe93;
                        *cursor = 3;
                        break;
                    }
                }
                if (isDeadFarm(kind)) {
                    *text = 0xef6;
                    *cursor = 0;
                } else if (kind == 0x116) {
                    *text = 0xef7;
                    *cursor = 0;
                } else {
                    *cursor = 0;
                    *text = message + bonus;
                    if (kind == 199)
                        *text = message + bonus + 1;
                }
            } else {
                *cursor = 0;
                *text = message + bonus;
            }
            break;
        case 1:
        case 8:
            if ((m_selectionAbilities & 1) != 0 && state <= 2) {
                *cursor = 4;
                *text = message + bonus;
                break;
            }
            if (action == 8) {
                bonus = 50;
                action = 7;
                goto again;
            }
            break;
        case 2:
            if ((abilities & 2) != 0) {
                *cursor = 0x10;
                *text = message + bonus;
            }
            break;
        case 3:
            if ((abilities & 4) != 0) {
                *cursor = 5;
                *text = message + bonus;
            }
            break;
        case 4:
            if ((abilities & 0x10) != 0 && (g_selectedMonkCount != 1 || object != g_lastSelectedMonkId) && (int)hitPoints > 0
                && (int)hitPoints < maxHp) {
                *cursor = 5;
                *text = message + bonus;
            }
            break;
        case 5:
            if ((abilities & 0x20) != 0) {
                if (state == 0)
                    bonus = 50;
                if ((int)hitPoints > 0 && (int)hitPoints < maxHp) {
                    *cursor = 3;
                    *text = message + bonus;
                }
            }
            break;
        case 6:
        case 9:
            if ((m_selectionAbilities & 0x40) != 0) {
                if ((m_selectionAbilities & 1) != 0) {
                    if (FUN_004aa9c0(kind) && state == 0) {
                        *cursor = 3;
                        *text = textOffset + 0xeab;
                        break;
                    }
                    if (kind != 199 && kindClass != 5 && kindClass != 0x1f) {
                        *cursor = 3;
                        *text = message + bonus;
                    }
                } else if (kind == 199) {
                    *cursor = 3;
                    if (state == 0)
                        *text = textOffset + 0xe8c;
                    else
                        *text = textOffset + 0xe90;
                } else if (kindClass == 5 || kindClass == 0x1f || kindClass == 0x21) {
                    *cursor = 3;
                    *text = message + bonus;
                }
            } else if (action == 9) {
                bonus = 50;
                action = 1;
                goto again;
            }
            break;
        case 7:
            if ((abilities & 0x80) != 0 && (kindClass != 0x12 && kindClass != 0x2b || m_attributes[27] != 0.0f)
                && (kindClass != 3 || m_attributes[28] != 0.0f && kind != 0x6d && kind != 0x114)) {
                *cursor = 5;
                *text = message + bonus;
            }
            break;
        case 10:
            if ((abilities & 0x100) != 0 && state == 2) {
                *cursor = 0xe;
                *text = message + bonus;
            }
            break;
        case 11:
            if (owner == m_index || target->m_owner->m_unitDiplomacy[m_index] == 2) {
                bool optionOff = g_registryOptions->getNumberOption(7) == 0;
                for (int pass = 1; pass < 3; pass++) {
                    if (pass == 1 && !optionOff || pass == 2 && optionOff) {
                        if (state == 2) {
                            unsigned int flags = m_selectionAbilities;
                            if ((flags & 0x800) != 0 && (kind == 0x6d || kind == 0x44)
                                || (flags & 0x1000) != 0 && (kind == 0x6d || kind == 0x232)
                                || (flags & 0x2000) != 0 && (kind == 0x6d || kind == 0x248)
                                || (flags & 0x4000) != 0 && kind == 0x2d) {
                                *cursor = 3;
                                *text = textOffset + 0xe8b;
                                return 1;
                            }
                            if ((flags & 0x8000) != 0 && kind == 0x68) {
                                *cursor = 3;
                                *text = textOffset + 0xe94;
                                return 1;
                            }
                        }
                        if ((m_selectionAbilities & 0x20) != 0) {
                            if (state == 0 && kind != 199) {
                                *cursor = 3;
                                *text = textOffset + 0xeab;
                                return 1;
                            }
                            if ((int)hitPoints > 0 && (int)hitPoints < maxHp) {
                                *cursor = 3;
                                *text = textOffset + 0xe79;
                                return 1;
                            }
                        }
                    }
                    if ((pass == 1 && optionOff || pass == 2 && !optionOff) && state == 2) {
                        bool garrison;
                        if (kind == 0x6d || kindClass == 0x34
                            || kind == 0x46 && m_civilization.pointer->m_id == 0x1c)
                            garrison = capacity > 0 && (m_selectionAbilities & 0x100) != 0;
                        else
                            garrison = capacity > 0 && kind == 0x52 && (m_selectionAbilities & 0x500) != 0;
                        if (garrison) {
                            if (optionOff) {
                                *cursor = 0xe;
                                *text = textOffset + 0xe96;
                                return 1;
                            }
                            if (GetKeyState(VK_MENU) < 0)
                                *cursor = 0xe;
                            *text = message + bonus;
                            return 1;
                        }
                    }
                }
            }
            break;
        case 12:
            if ((abilities & 0x10000) != 0 && (kind == 0x23 || kind == 0x1a6 || kind == 0x224 || kind == 0x451)) {
                *cursor = 0x10;
                *text = message + bonus;
            }
            break;
        default:
            *cursor = 0;
            *text = -2;
            break;
        }
        if (useActions != 1 || *cursor != 0 || *text != -2)
            return 1;
        m_selectionAbilities = 0;
    }
}

// 0x741070
// A free route drawn for a trade unit: the first ten are for class 20's, the
// next ten for the others'; marked in use. -1 when there is none.
int WorldPlayer::pickFreeOffboardRoute(RGE_Static_Object *unit)
{
    int base = 0;
    if (unit->m_master->m_objectClass != 0x14)
        base = 10;
    int count = 0;
    for (int i = 0; i < 10; i++) {
        if (m_offboardTradeRouteBeingExplored[base + i] == 0)
            count++;
    }
    int draw = debug_rand(__FILE__, 0x1c45) * count / 0x7fff;
    int found = 0;
    for (int i = 0; i < 10; i++) {
        int route = base + i;
        if (m_offboardTradeRouteBeingExplored[route] == 0) {
            if (draw == found) {
                m_offboardTradeRouteBeingExplored[route] = 1;
                return route;
            }
            found++;
        }
    }
    return -1;
}

// 0x741190
// A unit come back from a chosen route: what it carries (attribute 9) turned to
// gold at the route's rate, unless the draw says it was lost.
void WorldPlayer::sellOffboardCargo(int route, RGE_Static_Object *unit)
{
    float amount = 0.0f;
    int rate = 0;
    int risk = 100;
    // 0.946: the rate is a stack of immediates in the executable where this
    // build makes some by lea (layout only; each rate and risk is checked).
    switch (route) {
    case 0:
    case 10:
        risk = 10;
        rate = 100;
        break;
    case 1:
    case 11:
        risk = 20;
        rate = 120;
        break;
    case 2:
    case 12:
        risk = 10;
        rate = 140;
        break;
    case 3:
    case 13:
        risk = 30;
        rate = 160;
        break;
    case 4:
    case 14:
        risk = 40;
        rate = 180;
        break;
    case 5:
    case 15:
        risk = 50;
        rate = 200;
        break;
    case 6:
    case 16:
        risk = 20;
        rate = 220;
        break;
    case 7:
    case 17:
        risk = 70;
        rate = 240;
        break;
    case 8:
    case 18:
        risk = 30;
        rate = 260;
        break;
    case 9:
    case 19:
        risk = 40;
        rate = 280;
        break;
    }
    if (unit->m_heldAttribute == 9)
        amount = (float)rate * unit->m_heldAmount;
    if (debug_rand(__FILE__, 0x1cd7) * 100 / 0x7fff <= risk)
        amount = 0.0f;
    unit->m_heldAmount = amount;
    unit->m_heldAttribute = 3;
}

// 0x7412d0
// A route's time, a draw on top of its base; -1 for no such route. 0.963: the
// executable keeps the draw in a register, one return each, for no change.
int WorldPlayer::getOffboardRouteTime(int route)
{
    switch (route) {
    case 0:
    case 10:
        return debug_rand(__FILE__, 0x1c6b) * 0xb4 / 0x7fff + 0x32a;
    case 1:
    case 11:
        return debug_rand(__FILE__, 0x1c6f) * 0x76 / 0x7fff + 0x221;
    case 2:
    case 12:
        return debug_rand(__FILE__, 0x1c73) * 0xe6 / 0x7fff + 0x40d;
    case 3:
    case 13:
        return debug_rand(__FILE__, 0x1c77) * 0x52 / 0x7fff + 0x175;
    case 4:
    case 14:
        return debug_rand(__FILE__, 0x1c7b) * 0x62 / 0x7fff + 0x1bc;
    case 5:
    case 15:
        return debug_rand(__FILE__, 0x1c7f) * 0x6c / 0x7fff + 0x1e6;
    case 6:
    case 16:
        return debug_rand(__FILE__, 0x1c83) * 0xc4 / 0x7fff + 0x373;
    case 7:
    case 17:
        return debug_rand(__FILE__, 0x1c87) * 0x74 / 0x7fff + 0x20f;
    case 8:
    case 18:
        return debug_rand(__FILE__, 0x1c8b) * 0x7d2 / 0x7fff + 0x394;
    case 9:
    case 19:
        return debug_rand(__FILE__, 0x1c8f) * 0x36 / 0x7fff + 0xf3;
    }
    return -1;
}

// 0x741540
// Quirks kept: the test lets through a place one past the last; a fee of 1 is
// the player's own rate (attribute 46); without an index (Gaia, 0) the player
// is first given what it pays. The amount falls to what the player has less the
// fee. The attributes 0x66 to 0x6d count what went to each player, 0x9c to 0xa3
// what came from each.
bool WorldPlayer::tributeResource(int player, unsigned int resource, float amount, int unk1, float feeRate)
{
    float fee = 0.0f;
    if (player < 0)
        return false;
    if (player > static_cast<int>(m_world->m_players.size()))
        return false;
    if (m_world->m_players[player] == nullptr)
        return false;
    float rate = feeRate;
    if (rate == 1.0f)
        rate = m_attributes[46];
    if (amount > 0.0)
        fee = rate * amount;
    if (m_index == 0)
        m_attributes[resource] = amount + fee;
    if (amount + fee > m_attributes[resource])
        amount = m_attributes[resource] - fee;
    m_world->m_players[player]->setAttribute(static_cast<short>(resource), amount, 0);
    setAttribute(static_cast<short>(resource), -(amount + fee), 0);
    setAttribute(0x35, amount, 0);
    setAttribute(0xaf, amount + fee, 0);
    switch (player) {
    case 1:
        setAttribute(0x66, amount, 0);
        break;
    case 2:
        setAttribute(0x67, amount, 0);
        break;
    case 3:
        setAttribute(0x68, amount, 0);
        break;
    case 4:
        setAttribute(0x69, amount, 0);
        break;
    case 5:
        setAttribute(0x6a, amount, 0);
        break;
    case 6:
        setAttribute(0x6b, amount, 0);
        break;
    case 7:
        setAttribute(0x6c, amount, 0);
        break;
    case 8:
        setAttribute(0x6d, amount, 0);
        break;
    }
    m_world->m_players[player]->setAttribute(0xab, amount, 0);
    switch (m_index) {
    case 1:
        m_world->m_players[player]->setAttribute(0x9c, amount, 0);
        break;
    case 2:
        m_world->m_players[player]->setAttribute(0x9d, amount, 0);
        break;
    case 3:
        m_world->m_players[player]->setAttribute(0x9e, amount, 0);
        break;
    case 4:
        m_world->m_players[player]->setAttribute(0x9f, amount, 0);
        break;
    case 5:
        m_world->m_players[player]->setAttribute(0xa0, amount, 0);
        break;
    case 6:
        m_world->m_players[player]->setAttribute(0xa1, amount, 0);
        break;
    case 7:
        m_world->m_players[player]->setAttribute(0xa2, amount, 0);
        break;
    case 8:
        m_world->m_players[player]->setAttribute(0xa3, amount, 0);
        break;
    }
    int whole = static_cast<int>(amount);
    g_baseGame->notify(7, m_index, player, resource, whole);
    m_world->m_players[player]->notify(m_index, player, 0x20a, resource, whole, 0);
    return true;
}

// 0x741900
// A building sends the villagers it carries back to work, the last first,
// each to its own target; the first that cannot get out ends it.
void WorldPlayer::releaseGarrisonedVillagers(RGE_Static_Object *unit)
{
    if (unit != NULL && unit->m_master->m_masterType == 80 && unit->m_carried != NULL) {
        for (int i = unit->m_carried->m_count - 1; i >= 0; i--) {
            TRIBE_Combat_Object *carried = (TRIBE_Combat_Object *)unit->m_carried->m_objects[i];
            if (carried != NULL && carried->m_master->m_masterType == 70 && carried->m_master->m_objectClass == 4) {
                if (((TRIBE_Building_Object *)unit)->ejectObject(carried, carried->m_townBellTargetX, carried->m_townBellTargetY) == 0)
                    return;
                carried->m_townBellLevel = 1;
                carried->backToWork();
            }
        }
    }
}

// 0x741a30
// The help is moved from the master's copy, which is then let go.
void WorldPlayer::getTrainableUnits(TrainableUnit **units, short *count, short location)
{
    unsigned short found = 0;
    short addTownCenter = 0;
    for (short i = 0; i < m_masterObjectCount; i++) {
        TRIBE_Master_Combat_Object *master = (TRIBE_Master_Combat_Object *)m_masterObjects[i];
        if (master != NULL && master->m_masterType >= 70 && master->m_available
            && master->m_trainLocationId == location && !master->m_disabled)
            found++;
    }
    if (location == 0x76 && m_attributes[48] == 0.0f) {
        RGE_Master_Static_Object *townCenter = m_masterObjects[0x26d];
        if (!townCenter->m_disabled && m_masterObjectCount > 0x26d && townCenter != NULL && !townCenter->m_available) {
            addTownCenter = 1;
            for (int i = 0; i < m_objects->m_count; i++) {
                short id = m_objects->m_list[i]->m_master->m_id;
                if (id == 0x26d || id == 0x6d)
                    addTownCenter = 0;
            }
        }
    }
    unsigned short total = addTownCenter ? found + 1 : found;
    if (*units != NULL) {
        free(*units);
        *units = NULL;
    }
    *count = total;
    if (total == 0)
        return;
    *units = (TrainableUnit *)calloc((short)total, sizeof(TrainableUnit));
    short entry = 0;
    for (short i = 0; i < m_masterObjectCount; i++) {
        TRIBE_Master_Combat_Object *master = (TRIBE_Master_Combat_Object *)m_masterObjects[i];
        if (master != NULL && master->m_masterType >= 70 && master->m_available
            && master->m_trainLocationId == location && !master->m_disabled) {
            (*units)[entry].m_master = i;
            (*units)[entry].m_iconId = m_masterObjects[i]->m_iconId;
            (*units)[entry].m_name = m_masterObjects[i]->m_name.cString();
            short type1;
            short amount1;
            short type2;
            short amount2;
            short type3;
            short amount3;
            getDisplayCost(i, NULL, &type1, &amount1, &type2, &amount2, &type3, &amount3, 1.0f);
            (*units)[entry].m_costType1 = type1;
            (*units)[entry].m_costAmount1 = (float)amount1;
            (*units)[entry].m_costType2 = type2;
            (*units)[entry].m_costAmount2 = (float)amount2;
            (*units)[entry].m_costType3 = type3;
            (*units)[entry].m_costAmount3 = (float)amount3;
            (*units)[entry].m_help = m_masterObjects[i]->getHelp();
            (*units)[entry].m_hotkeyId = m_masterObjects[i]->FUN_00898920();
            entry++;
        }
    }
    if (addTownCenter) {
        (*units)[entry].m_master = 0x26d;
        (*units)[entry].m_iconId = m_masterObjects[0x26d]->m_iconId;
        (*units)[entry].m_name = m_masterObjects[0x26d]->m_name.cString();
        short type1;
        short amount1;
        short type2;
        short amount2;
        short type3;
        short amount3;
        getDisplayCost(0x26d, NULL, &type1, &amount1, &type2, &amount2, &type3, &amount3, 1.0f);
        (*units)[entry].m_costType1 = type1;
        (*units)[entry].m_costAmount1 = (float)amount1;
        (*units)[entry].m_costType2 = type2;
        (*units)[entry].m_costAmount2 = (float)amount2;
        (*units)[entry].m_costType3 = type3;
        (*units)[entry].m_costAmount3 = (float)amount3;
        (*units)[entry].m_help = m_masterObjects[0x26d]->getHelp();
        (*units)[entry].m_hotkeyId = m_masterObjects[0x26d]->FUN_00898920();
    }
}

// 0x741ea0
// The technologies are counted against the world's table (+0x204), the
// player's tree giving their states.
void WorldPlayer::getResearchableTechs(TrainableUnit **techs, short *count, short location)
{
    short found = 0;
    unsigned short techCount = m_techTree->m_count;
    Tech *worldTechs = static_cast<World *>(m_world)->m_techTree->m_techs;
    for (short i = 0; i < (short)techCount; i++) {
        if (m_techTree->m_techs[i].m_state == 1 && worldTechs[i].m_researchLocation == location)
            found++;
    }
    if (*techs != NULL) {
        free(*techs);
        *techs = NULL;
    }
    *count = found;
    if (found == 0)
        return;
    *techs = (TrainableUnit *)calloc(found, sizeof(TrainableUnit));
    short entry = 0;
    for (short i = 0; i < m_techTree->m_count; i++) {
        if (m_techTree->m_techs[i].m_state == 1 && worldTechs[i].m_researchLocation == location) {
            (*techs)[entry].m_master = i;
            (*techs)[entry].m_iconId = worldTechs[i].m_iconId;
            (*techs)[entry].m_name = worldTechs[i].m_name;
            short type1;
            short amount1;
            short type2;
            short amount2;
            short type3;
            short amount3;
            m_techTree->getTechCost(i, &type1, &amount1, &type2, &amount2, &type3, &amount3);
            (*techs)[entry].m_costType1 = type1;
            (*techs)[entry].m_costAmount1 = (float)amount1;
            (*techs)[entry].m_costType2 = type2;
            (*techs)[entry].m_costAmount2 = (float)amount2;
            (*techs)[entry].m_costType3 = type3;
            (*techs)[entry].m_costAmount3 = (float)amount3;
            (*techs)[entry].m_help = m_techTree->getHelp(i);
            (*techs)[entry].m_hotkeyId = m_techTree->getTechTreeId(i);
            entry++;
        }
    }
}

// 0x742120
bool WorldPlayer::isDeadFarm(int id)
{
    return id == 0x165 || id == 0x4a4;
}

// 0x742140
int WorldPlayer::isInTacticalGroup(int object)
{
    if (m_ai == NULL)
        return 0;
    return m_ai->m_tacticalAI.hasGroupOf(object);
}

// 0x742160
// What save2 (0x7514f0) wrote, between the same markers: before 9.28 the
// count of masters is a short. Gaia's civilization is the first (0)
// again. Each master that exists is read by its kind (0x743690); then what
// it sees, its unit lists, its three lists of objects; and its buildings
// that change into a unit go on that list (+0x26bc), as addObject puts
// them. Gaia's civilization's number is named,
// as the executable keeps it in the slot of its spills; understood:
// the reads, markers, news, tests and calls match in order; the
// executable's frame has one word more, its spills and that number in the
// top word, which shifts every temporary result's slot by four bytes
// (layout only, three attempts; setCivilization takes
// its argument as a class built in place). 0.953, the
// master's kind read into a one-byte array (lever s), which /GS puts in
// the top word; the last marker's check written out drops it (0.855).
Result WorldPlayer::loadObjects(Stream *infile)
{
    RESULT_CHECK(readPlayerMarker(infile, "PlayerMarker1", 9.28f, s_writeMarker1));
    if (g_readVersion >= 9.28f) {
        RESULT_CHECK(infile->Read(&m_masterObjectCount, 4));
    } else {
        short count;
        RESULT_CHECK(infile->Read(&count, 2));
        m_masterObjectCount = count;
    }
    if (m_index == 0) {
        int gaia = 0;
        setCivilization(g_civilizations.Find(gaia));
    }
    if (m_masterObjectCount > 0) {
        m_masterObjects = static_cast<RGE_Master_Static_Object **>(
            calloc((std::max)((int)m_masterPlayer->m_masterObjectCount, m_masterObjectCount),
                   sizeof(RGE_Master_Static_Object *)));
        // Whether each master exists (a 1 or a 0), into the places the
        // masters then take.
        RESULT_CHECK(infile->Read(m_masterObjects, m_masterObjectCount * 4));
        RESULT_CHECK(readPlayerMarker(infile, "PlayerMarker1", 9.28f, s_writeMarker1));
        for (short i = 0; i < m_masterObjectCount; i++) {
            if (m_masterObjects[i] != NULL) {
                RESULT_CHECK(readPlayerMarker(infile, "PlayerMarker2", 9.28f, s_writeMarker2));
                unsigned char type[1];
                RESULT_CHECK(infile->Read(type, 1));
                World *world = getWorld();
                RESULT_CHECK(loadMasterObject(infile, i, type[0], &world->m_sprites, &world->m_sounds));
                RESULT_CHECK(readPlayerMarker(infile, "PlayerMarker3", 9.28f, s_writeMarker3));
            }
        }
    } else {
        m_masterObjects = NULL;
    }
    RESULT_CHECK(readPlayerMarker(infile, "PlayerMarker1", 9.28f, s_writeMarker1));
    Result loaded;
    m_visibleMap = new RGE_Visible_Map(&loaded, infile, m_world);
    RESULT_CHECK(loaded);
    m_visibleResources = new VisibleResourceLists(&loaded, infile, this);
    RESULT_CHECK(loaded);
    RESULT_CHECK(readPlayerMarker(infile, "PlayerMarker1", 9.28f, s_writeMarker1));
    m_objects = new TRIBE_Object_List(0x800, 0x200);
    if (m_index == 0)
        m_sleepingObjects = new TRIBE_Object_List(0x4000, 0x2000);
    else
        m_sleepingObjects = new TRIBE_Object_List(0x40, 0x80);
    m_dopplegangerObjects = new TRIBE_Object_List(0x200, 0x200);
    RESULT_CHECK(m_objects->read(infile, static_cast<World *>(m_world)));
    RESULT_CHECK(readPlayerMarker(infile, "PlayerMarker1", 9.28f, s_writeMarker1));
    RESULT_CHECK(m_sleepingObjects->read(infile, static_cast<World *>(m_world)));
    RESULT_CHECK(readPlayerMarker(infile, "PlayerMarker1", 9.28f, s_writeMarker1));
    RESULT_CHECK(m_dopplegangerObjects->read(infile, static_cast<World *>(m_world)));
    for (int i = 0; i < m_objects->m_count; i++) {
        RGE_Static_Object *object = m_objects->m_list[i];
        if (object->m_master->m_masterType == 80 &&
            static_cast<TRIBE_Master_Building_Object *>(object->m_master)->m_transformUnit >= 0)
            m_gates->addNode(object);
    }
    RESULT_CHECK(readPlayerMarker(infile, "PlayerMarker1", 9.28f, s_writeMarker1));
    return Result("", 0);
}

// 0x742b50
// 0.880: the calls, their arguments, the tests and the stores match in
// order; the frame is laid out otherwise (the locals sit 4 to 0x40 bytes
// apart, and this build keeps a second copy of the scenario server's
// pointer): layout only. 0.892 with the random text and
// the scenario as one-element arrays (levers ag, cs). The
// unbounded flag given by a call in each branch (lever u), as the
// executable pushes 1 or 0.
// TODO(decomp): two Strings are made and dropped without use (one for the
// whole set-up, one in the scenario's branch), as in the executable.
Result WorldPlayer::setupAI()
{
    const char *random[1] = {localizedText(0x277b)};
    if (m_ai == NULL)
        return Result("", 0);
    g_syncLogger->FUN_0076ce40(false, __FILE__, 3681);
    m_ai->m_informationAI.getMapWidth();
    m_ai->m_informationAI.getMapHeight();
    String unused;
    ref_ptr<GameOptions> options = g_game->getGameOptions();
    String scriptFile;
    ref_ptr<RefCounted> server = options.pointer->mrefScenarioServer;
    int posture = 0;
    if (server.pointer != NULL) {
        ScenarioPlayerIndexNoGaia index = getScenarioPlayerIndex();
        String unused2;
        ref_ptr<TribeScenario> scenario[1] = {static_cast<ScenarioServer *>(server.pointer)->getScenario()};
        {
            const Result checked = scenario[0].pointer->getOrExtractPlayerAiRulesFileName(index, &scriptFile);
            if (checked.failure)
                return checked;
            checked.inspected = true;
        }
        posture = scenario[0].pointer->getPlayerPosture(index);
    }
    if (scriptFile.Length() == 0)
        scriptFile = getFirstCommPlayer().pointer->getAiScript();
    if (scriptFile.Length() == 0 || scriptFile == random[0])
        scriptFile = getDefaultAiScript();
    m_ai->m_strategyAI.setScriptFile(scriptFile);
    m_ai->log("Setting difficulty level to %s.",
              interfaceText(ref_ptr<const Difficulty>(options.pointer->mrefDifficulty).pointer->m_name));
    m_ai->placeTown();
    for (unsigned int i = 1; i < getWorld()->m_players.size(); i++) {
        if (m_index == i) {
            m_ai->m_diplomacyAI.setFeeling(i, 0, 0);
            m_ai->m_diplomacyAI.setFeeling(i, 2, 100);
        } else if (isEnemy(WorldPlayerIndexIncludingGaia(i))) {
            m_ai->m_diplomacyAI.setFeeling(i, 0, 0x4a);
            m_ai->m_diplomacyAI.setFeeling(i, 2, 0x18);
        } else if (isAlly(WorldPlayerIndexIncludingGaia(i))) {
            m_ai->m_diplomacyAI.setFeeling(i, 0, 0x18);
            m_ai->m_diplomacyAI.setFeeling(i, 2, 0x4a);
        }
    }
    for (unsigned int i = 1; i < getWorld()->m_players.size(); i++) {
        if (isEnemy(WorldPlayerIndexIncludingGaia(i)) || isAlly(WorldPlayerIndexIncludingGaia(i)))
            m_ai->m_diplomacyAI.setUnbounded(i, 0);
        else
            m_ai->m_diplomacyAI.setUnbounded(i, 1);
    }
    m_ai->m_emotionalAI.setPersonality(posture);
    if (getWorld()->m_scenario.pointer->m_scenarioName.Length() > 0) {
        String scenarioName(getWorld()->m_scenario.pointer->m_scenarioName);
        const Result checked = m_ai->m_informationAI.loadLearnInfo(scenarioName.cString());
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    g_syncLogger->FUN_0076ce40(true, __FILE__, 3781);
    return Result("", 0);
}

// 0x743230
// A computer player without
// an AI on this computer (one that becomes the host) gets one: the player
// becomes a computer, the AI is made and set up (a failure is fatal), then
// told what the player sees: each tile in sight or explored, and on each
// what stands there. A doppleganger of the player's own counts on an
// explored tile; other objects on a tile in sight, or explored when their
// master shows in the fog. Near the town centre (when there is one) only
// the class-15 objects within 30 tiles and the class-5 within 100 count.
// Then the player's own objects are added and the strategy updated once.
// Same 0.925 (game logic below 0.95, understood): the calls, their
// arguments, the tests and the stores are the executable's in order. The
// executable places the doppleganger's case after the function's end,
// converts the object's y with its x before the first distance test, tests
// a tile's count once before its loop, and lays the frame out otherwise
// (layout only; two attempts).
void WorldPlayer::setupAiOnHost()
{
    if (m_ai != NULL)
        return;
    m_type = 3;
    m_ai = new TribeMainDecisionAIModule(0, m_index, getName(0).cString(), this);
    {
        const Result &result = WorldPlayer::setupAI();
        if (result.failure)
            FatalError(result.description().c_str());
        result.inspected = true;
    }
    int townX = -1;
    int townY = -1;
    if (m_objects != NULL) {
        RGE_Static_Object *town = m_objects->findObject(0x6d, -1.0f, -1.0f, 1, 2, NULL);
        if (town != NULL) {
            townX = (int)town->m_x;
            townY = (int)town->m_y;
        }
    }
    for (int y = 0; y < getWorld()->m_map->m_height; y++) {
        for (int x = 0; x < getWorld()->m_map->m_width; x++) {
            char visible = m_visibleMap->get_visible(x, y);
            if (visible == 0)
                continue;
            m_ai->m_informationAI.tileExplored(x, y);
            RGE_Tile *tile = &getWorld()->m_map->m_tileRows[y][x];
            if (tile == NULL || tile->m_objectCount == 0)
                continue;
            for (int i = 0; i < tile->m_objectCount; i++) {
                RGE_Static_Object *object = tile->m_objectArray[i];
                if (object->m_id <= 0)
                    continue;
                RGE_Master_Static_Object *master = object->m_master;
                if (master->m_masterType == 25) {
                    if (visible == -128 && object->m_owner == this
                        && static_cast<RGE_Doppleganger_Object *>(object)->m_original != NULL)
                        m_ai->m_informationAI.seeObject(object, 0);
                } else if (visible == 15 || (visible == -128 && master->m_fogVisibility != 0)) {
                    if (master->m_objectClass == 15) {
                        if (townX == -1
                            || (abs(townX - (int)object->m_x) <= 30 && abs(townY - (int)object->m_y) <= 30))
                            m_ai->m_informationAI.seeObject(object, 0);
                    } else if (master->m_objectClass != 5 || townX == -1
                               || (abs(townX - (int)object->m_x) <= 100 && abs(townY - (int)object->m_y) <= 100)) {
                        m_ai->m_informationAI.seeObject(object, 0);
                    }
                }
            }
        }
    }
    if (m_objects != NULL) {
        for (int i = 0; i < m_objects->m_count; i++) {
            RGE_Static_Object *object = m_objects->m_list[i];
            if (object != NULL && object->m_id > 0)
                m_ai->addObject(object);
        }
    }
    m_ai->m_strategyAI.update(0);
}

// 0x743610
Result WorldPlayer::setupAiForContent(const DlcOptions *dlcOptions)
{
    if (m_ai == NULL)
        return Result(0, "", 0, "No player Ai");
    return m_ai->m_strategyAI.loadScript(dlcOptions);
}

// 0x743690
Result WorldPlayer::loadMasterObject(Stream *stream, short id, unsigned char type, MasterSprites *sprites,
                                     MasterSounds *sounds)
{
    Result result;
    if (g_readVersion >= 10.8f) {
        if (type == 15)
            m_masterObjects[id] = new TRIBE_Master_Tree_Object(&result, stream, m_masterPlayer->m_masterObjects,
                                                               sprites, sounds, 1);
        else if (type == 70)
            m_masterObjects[id] = new TRIBE_Master_Combat_Object(&result, stream, m_masterPlayer->m_masterObjects,
                                                                 sprites, sounds, 1);
        else if (type == 80)
            m_masterObjects[id] = new TRIBE_Master_Building_Object(&result, stream, m_masterPlayer->m_masterObjects,
                                                                   sprites, sounds, 1);
        else
            result = WorldPlayerBase::loadMasterObject(stream, id, type, sprites, sounds);
    } else if (type == 15) {
        m_masterObjects[id] = new TRIBE_Master_Tree_Object(&result, stream, sprites, sounds, 1);
    } else if (type == 70) {
        m_masterObjects[id] = new TRIBE_Master_Combat_Object(&result, stream, sprites, sounds, 1);
    } else if (type == 80) {
        m_masterObjects[id] = new TRIBE_Master_Building_Object(&result, stream, sprites, sounds, 1);
    } else {
        result = WorldPlayerBase::loadMasterObject(stream, id, type, sprites, sounds);
    }
    RESULT_CHECK(result);
    return Result("", 0);
}

// 0x743b10
Result WorldPlayer::load_victory(Stream *infile, int mapPlayers, int withVersion)
{
    Result result;
    m_victoryConditions = new TRIBE_Victory_Conditions(&result, this, infile, mapPlayers, withVersion);
    return result;
}

// 0x743bf0
void WorldPlayer::logAI(const char *format, ...)
{
    if (m_ai != NULL) {
        char text[1024];
        va_list arguments;
        va_start(arguments, format);
        vsprintf(text, format, arguments);
        m_ai->log(text);
    }
}

// 0x743c60
// The player's part of the AI log: its civilization and, a computer's, its
// city plan, the first time; its points, population, kills, resources and,
// a computer's, its tactical AI's civilians and soldiers.
void WorldPlayer::writeAILog(FILE *file, int first)
{
    if (file == NULL)
        return;
    fprintf(file, "Player %d:\n", m_index);
    if (first == 1) {
        const char *civilization;
        int nameId = m_civilization.pointer->m_nameId;
        if (nameId == -2) {
            civilization = "";
        } else {
            _itoa_s(nameId, DAT_00ada368, 100, 10);
            civilization = g_localization->GetString(DAT_00ada368);
            if (civilization == NULL)
                civilization = "";
        }
        if (m_ai == NULL) {
            fprintf(file, "  Human Player, %s.\n", civilization);
        } else {
            fprintf(file, "  Computer Player, %s.\n", civilization);
            fprintf(file, "  City Plan:       %s.\n", m_ai->m_constructionAI.getPlanName());
        }
    }
    fprintf(file, "  Points:\n");
    fprintf(file, "    Combat         %d.\n", m_victoryConditions->getEntriesScore(0));
    fprintf(file, "    Economy        %d.\n", m_victoryConditions->getEntriesScore(1));
    fprintf(file, "    Religion       %d.\n", m_victoryConditions->getEntriesScore(2));
    fprintf(file, "    Science        %d.\n", m_victoryConditions->getEntriesScore(3));
    fprintf(file, "    Survival       %d.\n", m_victoryConditions->getEntryScore(0x16));
    fprintf(file, "    Wonder         %d.\n", m_victoryConditions->getEntryScore(0x17));
    fprintf(file, "      Total:       %d.\n", m_victoryConditions->getScore());
    fprintf(file, "  Population:      %d.\n", (int)m_attributes[11]);
    fprintf(file, "  Kills:           %d.\n", m_victoryConditions->getEntryAmount(0));
    fprintf(file, "  Kill Ratio:      %d.\n", m_victoryConditions->getEntryAmount(2));
    fprintf(file, "  Razings:         %d.\n", m_victoryConditions->getEntryAmount(1));
    fprintf(file, "  Food:            %d.\n", (int)m_attributes[0]);
    fprintf(file, "  Gold:            %d.\n", (int)m_attributes[3]);
    fprintf(file, "  Stone:           %d.\n", (int)m_attributes[2]);
    fprintf(file, "  Wood:            %d.\n", (int)m_attributes[1]);
    fprintf(file, "  Technology:      %d.\n", m_victoryConditions->getEntryAmount(0x11));
    fprintf(file, "  Exploration:     %d.\n", m_victoryConditions->getEntryAmount(7));
    if (m_ai != NULL) {
        TribeTacticalAIModule &tactical = m_ai->m_tacticalAI;
        fprintf(file, "Civilians: Total=%d, Exp(%d/%d), Gat(%d/%d).\n", tactical.getCivilianCount(),
                tactical.getExplorerCount(), tactical.getWantedExplorerCount(), tactical.getGathererCount(),
                tactical.getWantedGathererCount());
        fprintf(file, "Number Soldiers=%d.\n", tactical.getSoldierCount());
    }
}

// 0x743f50
// The base's object; when announced, the world told of it (0x68ac70) and a
// building finished at once. In the editor's mode (4) a sprite list of an
// object of class 5, 0x21 or 0x1f has its slot 7 with the sprite and 5. An
// object tracked as a resource, while the world's game has not started
// (+0x78 0), goes in its resource group's list of every player that sees its
// tile.
RGE_Static_Object *WorldPlayer::createObject(int id, float x, float y, float z, int announce)
{
    RGE_Static_Object *object = WorldPlayerBase::createObject(id, x, y, z, announce);
    if (object != NULL) {
        if (announce) {
            static_cast<World *>(m_world)->clearUnderObject(WorldPlayerIndexIncludingGaia(m_index), id, x, y, 0);
            if (object->m_master->m_masterType == 80)
                static_cast<TRIBE_Building_Object *>(object)->addBuildWork(10000.0f);
        }
        if (g_game->prog_mode.pointer->m_mode == 4) {
            short objectClass = object->m_master->m_objectClass;
            if ((objectClass == 5 || objectClass == 0x21 || objectClass == 0x1f) && object->m_spriteList != NULL)
                object->m_spriteList->setSpriteFrame(object->m_sprite, 5);
        }
        if (object->m_master->m_trackAsResource && getWorld()->m_gameState == 0) {
            int tileX = (int)object->m_x;
            int tileY = (int)object->m_y;
            for (int i = 0; i < (int)getWorld()->m_players.size(); i++) {
                if (getWorld()->m_players[i]->m_visibleMap->get_visible(tileX, tileY))
                    getWorld()->m_players[i]->m_visibleResources->addObject(object->m_id,
                                                                    object->m_master->m_resourceGroup);
            }
        }
    }
    return object;
}

// 0x7440e0
// As the base's, for a master other than the ones a scenario can't place: the
// frame instead of the facing for masters below class 31, and a building of
// state 2 is finished.
RGE_Static_Object *WorldPlayer::placeObject(float x, float y, float z, short master, unsigned char state, float facing)
{
    int id = master;
    switch (id) {
    case 0x50:
    case 0x51:
    case 0x180:
    case 0x1e1:
    case 0x1e2:
    case 0x1e3:
    case 0x263:
    case 0x264:
    case 0x265:
    case 0x266:
    case 0x267:
    case 0x268:
    case 0x26a:
    case 0x26b:
    case 0x26c:
    case 0x297:
    case 0x298:
    case 0x29f:
    case 0x2a0:
        return NULL;
    }
    RGE_Static_Object *object = NULL;
    if (id < m_masterObjectCount && m_masterObjects[id] != NULL) {
        object = m_masterObjects[id]->make_new_obj(this, x, y, z);
        if (state >= 7)
            object->flagForDeletion();
        else if (state >= 3)
            object->kill();
        else if (object->m_master->m_masterType > 0x1e)
            object->setFacing(facing);
        else
            object->m_frame = (unsigned char)(int)facing;
        if (m_masterObjects[id]->m_masterType == 0x50 && state == 2)
            static_cast<TRIBE_Building_Object *>(object)->addBuildWork(10000.0f);
    }
    return object;
}

// 0x744250
// As modifyResource, and the ships' 0x8c7120 after each bonus given again.
void WorldPlayer::ModifyOwnMasterObjects(short id, short objectClass, float amount, unsigned char attribute)
{
    int count = m_objects->m_count;
    RGE_Static_Object **objects = m_objects->m_list;
    for (int i = 0; i < count; i++) {
        unsigned char type = objects[i]->m_master->m_masterType;
        if (type == 70 || type == 80)
            static_cast<TRIBE_Combat_Object *>(objects[i])->removeCarriedBonus();
    }
    WorldPlayerBase::ModifyOwnMasterObjects(id, objectClass, amount, attribute);
    for (int i = 0; i < count; i++) {
        TRIBE_Combat_Object *object = static_cast<TRIBE_Combat_Object *>(objects[i]);
        unsigned char type = object->m_master->m_masterType;
        if (type == 70 || type == 80) {
            object->giveCarriedBonus();
            object->giveShipCarriedBonus();
        }
    }
}

// 0x7442e0
void WorldPlayer::ModifyOwnMasterObjectsDelta(short id, short objectClass, float amount, unsigned char attribute)
{
    int count = m_objects->m_count;
    RGE_Static_Object **objects = m_objects->m_list;
    for (int i = 0; i < count; i++) {
        unsigned char type = objects[i]->m_master->m_masterType;
        if (type == 70 || type == 80)
            static_cast<TRIBE_Combat_Object *>(objects[i])->removeCarriedBonus();
    }
    WorldPlayerBase::ModifyOwnMasterObjectsDelta(id, objectClass, amount, attribute);
    for (int i = 0; i < count; i++) {
        TRIBE_Combat_Object *object = static_cast<TRIBE_Combat_Object *>(objects[i]);
        unsigned char type = object->m_master->m_masterType;
        if (type == 70 || type == 80) {
            object->giveCarriedBonus();
            object->giveShipCarriedBonus();
        }
    }
}

// 0x744370
void WorldPlayer::ModifyOwnMasterObjectsPercent(short id, short objectClass, float amount, unsigned char attribute)
{
    int count = m_objects->m_count;
    RGE_Static_Object **objects = m_objects->m_list;
    for (int i = 0; i < count; i++) {
        unsigned char type = objects[i]->m_master->m_masterType;
        if (type == 70 || type == 80)
            static_cast<TRIBE_Combat_Object *>(objects[i])->removeCarriedBonus();
    }
    WorldPlayerBase::ModifyOwnMasterObjectsPercent(id, objectClass, amount, attribute);
    for (int i = 0; i < count; i++) {
        TRIBE_Combat_Object *object = static_cast<TRIBE_Combat_Object *>(objects[i]);
        unsigned char type = object->m_master->m_masterType;
        if (type == 70 || type == 80) {
            object->giveCarriedBonus();
            object->giveShipCarriedBonus();
        }
    }
}

// 0x744400
// Attribute 0x32 marks the player (+0xf4) and has the world do its slot 15;
// attribute 0xc4, unless the player has it already, is told to the game
// (0x94) and given to every other player without it (Gaia aside). After the
// base's, attribute 0xb7 has the world do its slot 15 and is told to the game
// (0x8b).
void WorldPlayer::setAttributeValue(short attribute, float value)
{
    if (attribute == 0x32) {
        m_alliedLOSEnable = 1;
        getWorld()->updatePlayerVisibility();
    } else if (attribute == 0xc4) {
        if (m_attributes[0xc4] > 0.0f)
            return;
        g_game->notify(0x94, m_index, 0, -1, 0);
        for (int i = 1; i < (int)getWorld()->m_players.size(); i++) {
            if (i != m_index && getWorld()->m_players[i]->m_attributes[0xc4] <= 0.0f)
                getWorld()->m_players[i]->m_attributes[0xc4] = value;
        }
    }
    WorldPlayerBase::setAttributeValue(attribute, value);
    if (attribute == 0xb7) {
        getWorld()->updatePlayerVisibility();
        g_game->notify(0x8b, m_index, 0, 0, 0);
    }
}

// 0x744540
void WorldPlayer::createVictoryConditions()
{
    m_victoryConditions = new TRIBE_Victory_Conditions(this);
}

// Set while the game runs without its sounds (0xaeefbc).
extern bool g_isGeneratingMap;

// 0x7445d0
// An attack on one of its objects (0x201, 0x212) seen by the viewed player
// with sounds on: when the attacker (value1) is after that object (its unit
// AI's target) and is not a monk (class 0x12) or of the
// masters 0x30, 0x336, 0x3a8 and 0x473, the attack is listed for its
// turn (+0x1b18): 0xc by a class 10 attacker, 5 on a building of the
// classes 3, 4, 0x15, 0x1b and 0x34, else 6; an attack listed within 10
// tiles is renewed instead (and becomes a building's when it was of the
// kind 2). The messages 0x206, 0x207 and 0x20c (of master 0x267) tell the
// game (notices 2, 1, 3). Then, the random draws kept as they were, the
// pather's searched area reset and the notice passed to the computer's AI.
void WorldPlayer::notify(int object, int to, int message, int value1, int value2, int value3)
{
    switch (message) {
    case 0x201:
    case 0x212: {
        if (!isViewedPlayer() || g_isGeneratingMap)
            break;
        RGE_Static_Object *target = getWorld()->getObject(object);
        RGE_Static_Object *attacker = getWorld()->getObject(value1);
        if (target == NULL || attacker == NULL || attacker->getUnitAI() == NULL ||
            attacker->getUnitAI()->getCurrentTarget() != object)
            break;
        short attackerClass = attacker->m_master->m_objectClass;
        if (attackerClass == 0x12)
            break;
        short attackerMaster = attacker->m_master->m_id;
        if (attackerMaster == 0x30 || attackerMaster == 0x336 || attackerMaster == 0x3a8 || attackerMaster == 0x473)
            break;
        unsigned char kind;
        bool building;
        if (attackerClass == 10) {
            kind = 0xc;
            building = false;
        }
        else {
            switch (target->m_master->m_objectClass) {
            case 3:
            case 4:
            case 0x15:
            case 0x1b:
            case 0x34:
                kind = 5;
                building = true;
                break;
            default:
                kind = 6;
                building = false;
                break;
            }
        }
        float x = target->m_x;
        float y = target->m_y;
        AttackAlert *attack;
        for (attack = m_attackAlerts; attack != NULL; attack = attack->m_next) {
            float dx = x - attack->m_x;
            float dy = y - attack->m_y;
            if (dx < 0.0f)
                dx = -dx;
            if (dy < 0.0f)
                dy = -dy;
            if (dx < 10.0f && dy < 10.0f) {
                if (building && (attack->m_flags & 2)) {
                    attack->m_flags = 5;
                    attack->m_turns = 15;
                    attack->m_x = x;
                    attack->m_y = y;
                    attack->m_player = attacker->m_owner->m_index;
                    attack->m_objectId = target->m_id;
                }
                else {
                    attack->m_turns = 15;
                }
                break;
            }
        }
        if (attack == NULL) {
            attack = new AttackAlert;
            attack->m_x = x;
            attack->m_flags = kind;
            attack->m_turns = 15;
            attack->m_y = y;
            attack->m_player = attacker->m_owner->m_index;
            attack->m_objectId = target->m_id;
            attack->m_next = m_attackAlerts;
            m_attackAlerts = attack;
        }
        break;
    }
    case 0x206:
        g_baseGame->notify(2, m_index, 0, 0, 0);
        break;
    case 0x207:
        g_baseGame->notify(1, m_index, 0, 0, 0);
        break;
    case 0x20c:
        if (value1 == 0x267)
            g_baseGame->notify(3, m_index, 0, 0, 0);
        break;
    }
    int seed = debug_rand(__FILE__, 0xf6d);
    g_syncLogger->FUN_0076dca0(0, "reset hulled area", __FILE__, 0xf6e);
    g_obstructionManager->m_pather->resetBounds();
    if (m_ai != NULL)
        notifyAI(object, to, message, value1, value2, value3);
    g_obstructionManager->unmarkTiles();
    g_syncLogger->FUN_0076dca0(1, "reset hulled area", __FILE__, 0xf83);
    debug_srand(__FILE__, 0xf84, seed);
}

// 0x744940
// A notification passed to the computer player's AI. The ones about an
// attack or a unit (0x68, 0x6c to 0x6e, 0x72 to 0x75, 0x88, 0x201) go to
// its tactical AI (slot 16), as do the others for an object with a unit
// AI; then a group of 0x69 (a unit of master 0x25d that failed, 0x1f9)
// is let go; a villager or a scout (0x25d, 0x26f) done exploring (0x202)
// is sent to explore a tile found from its place (from the town centre's,
// or a villager's, until the strategic number 256's seconds have passed,
// five minutes when it is -1), else given no more work; 0x207 clears a
// landing, 0x209 makes the AI dislike the player of an object more, 0x20a
// counts a tribute and 0x20d lets the information AI see an object.
void WorldPlayer::notifyAI(int object, int to, int message, int value1, int value2, int value3)
{
    RGE_Static_Object *target = getWorld()->getObject(object);
    if (message != 0x20a && message != 0x72 && message != 0x73 && message != 0x74 && message != 0x75
        && message != 0x6d && message != 0x6e && message != 0x6c && message != 0x88 && message != 0x68
        && message != 0x20d && (target == NULL || target->getUnitAI() == NULL))
        return;
    switch (message) {
    case 0x68:
    case 0x6c:
    case 0x6d:
    case 0x6e:
    case 0x72:
    case 0x73:
    case 0x74:
    case 0x75:
    case 0x88:
    case 0x201:
        m_ai->m_tacticalAI.notify(object, to, message, value1, value2, value3);
        return;
    case 0x1f9:
        if (value1 == 0x25d) {
            TacticalAIGroup *group = m_ai->m_tacticalAI.getGroupOf(object);
            if (group != NULL && group->m_type == 0x69) {
                m_ai->m_tacticalAI.removeGroup(group->m_id);
                return;
            }
        }
        break;
    case 0x202: {
        float x = target->m_x;
        float y = target->m_y;
        if (value1 != 0x25d && value1 != 0x26f)
            break;
        if ((m_ai->m_tacticalAI.getStrategicNumber(0x100) == -1 && getWorld()->m_worldTime < 300000)
            || getWorld()->m_worldTime < (unsigned long)(m_ai->m_tacticalAI.getStrategicNumber(0x100) * 1000)) {
            RGE_Static_Object *home = m_ai->findObject(-1, 0x6d, -1, -1, -1, -1, -1, -1, -1, -1);
            if (home != NULL || (home = m_ai->findObject(-1, -1, 4, -1, -1, -1, -1, -1, -1, -1)) != NULL) {
                x = home->m_x;
                y = home->m_y;
            }
        }
        float exploreX;
        float exploreY;
        if (m_ai->m_informationAI.findExploreTarget(object, x, y, &exploreX, &exploreY) == 1) {
            m_ai->m_tacticalAI.sendScout(object, exploreX, exploreY);
            return;
        }
        m_ai->m_tacticalAI.detask(object);
        return;
    }
    case 0x207:
        m_ai->m_tacticalAI.clearLanding(object);
        break;
    case 0x209: {
        RGE_Static_Object *from = getWorld()->getObject(value1);
        if (from != NULL) {
            m_ai->m_diplomacyAI.changeFeeling(from->m_owner->m_index, 0, 10);
            return;
        }
        break;
    }
    case 0x20a:
        m_ai->addTribute(object, value1, value2);
        return;
    case 0x20d:
        m_ai->m_informationAI.seeObjectById(value1);
        return;
    }
}

// 0x744d00
void WorldPlayer::objectAttacked(int object, int attacker)
{
    if (m_ai != NULL) {
        m_ai->m_informationAI.seeObjectById(attacker);
        m_ai->m_informationAI.noteAttacked(object, attacker);
    }
}

// 0x744d40
// A unit come back from a drawn route: the route marked as travelled. The unit
// isn't used.
void WorldPlayer::markOffboardRouteExplored(RGE_Static_Object *unit, int route)
{
    m_offboardTradeRouteExplored[route] = 1;
}

// 0x744d60
void WorldPlayer::getDisplayCost(short master, const char **name, short *type1, short *amount1, short *type2,
                                 short *amount2, short *type3, short *amount3, float multiplier)
{
    short shortfall = 0;
    *type1 = -1;
    *amount1 = 0;
    *type2 = -1;
    *amount2 = 0;
    *type3 = -1;
    *amount3 = 0;
    bool affordable = canAfford(master, NULL, 1.0f, 0, 0, 0);
    TRIBE_Master_Combat_Object *object = (TRIBE_Master_Combat_Object *)m_masterObjects[master];
    if (object == NULL || object->m_masterType < 70)
        return;
    if (name != NULL)
        *name = object->m_name.cString();
    *type1 = object->m_resourceCosts[0].type;
    if (*type1 >= 0) {
        short amount = (short)((float)object->m_resourceCosts[0].amount * multiplier);
        *amount1 = amount;
        float held = m_attributes[*type1];
        if ((float)amount > held && affordable) {
            short have = (short)held;
            shortfall = amount - have;
            *amount1 = have;
        }
    }
    *type2 = object->m_resourceCosts[1].type;
    if (*type2 >= 0) {
        short amount = (short)((float)object->m_resourceCosts[1].amount * multiplier);
        *amount2 = amount;
        float held = m_attributes[*type2];
        if ((float)amount > held && affordable) {
            short have = (short)held;
            shortfall += amount - have;
            *amount2 = have;
        }
    }
    *type3 = object->m_resourceCosts[2].type;
    if (*type3 >= 0) {
        short amount = (short)((float)object->m_resourceCosts[2].amount * multiplier);
        *amount3 = amount;
        float held = m_attributes[*type3];
        if ((float)amount > held && affordable) {
            short have = (short)held;
            shortfall += amount - have;
            *amount3 = have;
        }
    }
    if (shortfall > 0) {
        if (*type1 == 3 || *type1 == -1) {
            *type1 = 3;
            *amount1 += shortfall;
        } else if (*type2 == 3 || *type2 == -1) {
            *type2 = 3;
            *amount2 += shortfall;
        } else if (*type3 == 3 || *type3 == -1) {
            *type3 = 3;
            *amount3 = shortfall;
        }
    }
    if (*amount1 <= 0)
        *type1 = -1;
    if (*amount2 <= 0)
        *type2 = -1;
    if (*amount3 <= 0)
        *type3 = -1;
}

// 0x744fc0
int WorldPlayer::isMasterAvailable(int master)
{
    if ((m_masterObjects[master] != NULL && m_masterObjects[master]->m_available) || master == 109)
        return 1;
    return 0;
}

// 0x744ff0
void WorldPlayer::addDisplayCost(int master, int unused1, ResourceItem *cost, int unused2)
{
    short type1;
    short amount1;
    short type2;
    short amount2;
    short type3;
    short amount3;
    getDisplayCost((short)master, NULL, &type1, &amount1, &type2, &amount2, &type3, &amount3, 1.0f);
    cost->addAmount(type1, amount1);
    cost->addAmount(type2, amount2);
    cost->addAmount(type3, amount3);
}

// 0x745060
// The sum of the amounts of a master's cost as shown.
int WorldPlayer::getTotalDisplayCost(short master)
{
    short type1;
    short amount1;
    short type2;
    short amount2;
    short type3;
    short amount3;
    getDisplayCost(master, NULL, &type1, &amount1, &type2, &amount2, &type3, &amount3, 1.0f);
    return amount1 + amount2 + amount3;
}

// 0x7450b0
int WorldPlayer::openGateById(int object)
{
    RGE_Static_Object *found = getWorld()->getObject(object);
    if (object >= 0 && found != NULL && found->isGateLocked() != 1) {
        openGate(found);
        return 1;
    }
    return 0;
}

// What a closing gate finds in its way (0xaf4dd8).
static int s_objectsInTheWay[25];

// 0x745100
// A gate opened or closed: it becomes an object of its master's transform
// master (slot 24, not the upgrade's slot 25: with it the gate keeps
// its master and kills what walks into it); a closed one kills what is in
// its way (slot 30).
void WorldPlayer::transformUnit(RGE_Static_Object *object)
{
    if (object == NULL)
        return;
    short to = static_cast<TRIBE_Master_Building_Object *>(object->m_master)->m_transformUnit;
    if (to == -1)
        return;
    RGE_Master_Static_Object *master = object->m_owner->m_masterObjects[to];
    if (master == NULL)
        return;
    TRIBE_Combat_Object *combat = static_cast<TRIBE_Combat_Object *>(object);
    if (combat->hasOwnMaster() == 0) {
        object->changeMaster(master);
    } else {
        object->changeMaster(getWorld()->m_players[0]->m_masterObjects[to]);
        combat->useOwnMaster();
    }
    if (object->m_master->m_radiusZ > 0.0f) {
        int allies;
        int count;
        static_cast<TRIBE_Building_Object *>(object)->findGateBlockers(s_objectsInTheWay, &count, 0x19, &allies);
        for (int i = 0; i < count; i++) {
            int id = s_objectsInTheWay[i];
            RGE_Static_Object *found = getWorld()->getObject(id);
            if (found != NULL)
                found->kill();
        }
        static_cast<RGE_Moving_Object *>(object)->m_lastMoveTime = g_baseGame->world->m_worldTime;
    }
}

// 0x745210
bool WorldPlayer::openGate(RGE_Static_Object *object)
{
    if (!(object->m_master->m_radiusZ < 1.0f) && object->isGateLocked() != 1) {
        transformUnit(object);
        return true;
    }
    return false;
}

// 0x745260
void WorldPlayer::openGatesForPathing(WorldPlayerIndexIncludingGaia player)
{
    m_openGatesForPathingCount++;
    for (ObjectListNode *node = m_gates->m_head; node != NULL; node = node->m_next) {
        if (node->m_object->passableFor(player))
            g_obstructionManager->removeObject(node->m_object);
    }
}

// 0x7452b0
bool WorldPlayer::payMasterCost(short master, float count, int unk)
{
    if (!canAfford(master, NULL, count, unk, 0, 0))
        return false;
    TRIBE_Master_Combat_Object *object = (TRIBE_Master_Combat_Object *)m_masterObjects[master];
    for (int i = 0; i < 3; i++) {
        int type = object->m_resourceCosts[i].type;
        if (type >= 0 && (char)object->m_resourceCosts[i].paid != 0)
            m_attributes[type] -= (float)object->m_resourceCosts[i].amount * count;
    }
    return true;
}

// 0x7453a0
// 0.97: the calls, tests and random draws are the executable's in its
// order; the rest is frame slots, the setMapPosition arguments' widening and
// the order of one addition's loads (layout only).
void WorldPlayer::placeStart()
{
    TribeScenario *scenario = getWorld()->m_scenario.pointer;
    RGE_Static_Object *centre = m_objects->findObject(0x6d, 0.0f, 0.0f, 0, 0, NULL);
    if (((centre == NULL && scenario != NULL && scenario->m_randomStartPoints && m_startX != -1) || m_objects->m_count == 0)
        && isPlaying()) {
        int objectCount = m_objects->m_count;
        int master = 0x6d;
        if (!isComputer() && m_attributes[82] > 0.0f)
            master = 0x1bc;
        RGE_Master_Static_Object *centreMaster = m_masterObjects[master];
        bool atStart = scenario != NULL && m_startX != -1 && g_game->getGameOptions().pointer->isScenarioMode()
                       && scenario->m_randomStartPoints;
        float x;
        float y;
        if (atStart) {
            y = (float)m_startY;
            x = (float)m_startX;
        } else {
            float halfX = centreMaster->m_radiusX - (float)(short)centreMaster->m_radiusX > 0.0f ? 0.5f : 0.0f;
            float halfY = centreMaster->m_radiusY - (float)(short)centreMaster->m_radiusY > 0.0f ? 0.5f : 0.0f;
            int tries = 0;
            do {
                y = (float)(debug_rand(__FILE__, 2887) * (getWorld()->m_map->m_height - 30) / 0x7fff + 15) + halfY;
                x = (float)(debug_rand(__FILE__, 2888) * (getWorld()->m_map->m_width - 30) / 0x7fff + 15) + halfX;
                tries++;
                if (tries >= 5000)
                    goto view;
            } while (centreMaster->checkPlacement(this, x, y, NULL, 0, 1, 1, 1, 1, 1, NULL, 0));
        }
        {
            RGE_Static_Object *object = centreMaster->make_new_obj(this, x, y, 0.0f);
            float offset = -heightOffset(object->m_z);
            setMapPosition((short)(int)x, (short)(int)y);
            setViewPosition(x - offset, offset + y, 0);
            static_cast<TRIBE_Building_Object *>(object)->addBuildWork(10000.0f);
        }
        if (objectCount == 0) {
            int scout = 0x1c0;
            switch (m_civilization.pointer->m_id) {
            case AZTEC_CIV:
            case MAYAN_CIV:
                scout = 0x2ef;
                break;
            case INCAS_CIV:
                scout = 0x2f1;
                break;
            }
            int count = (int)m_attributes[84] + 1;
            for (int i = 0; i < count; i++) {
                int unit;
                if (i == 0)
                    unit = scout;
                else
                    unit = debug_rand(__FILE__, 2932) % 100 >= 50 ? 0x125 : 0x53;
                float unitX;
                float unitY;
                do {
                    int dy = debug_rand(__FILE__, 2937) * 6 / 0x7fff - 2;
                    int dx = debug_rand(__FILE__, 2938) * 6 / 0x7fff - 2;
                    unitY = (float)debug_rand(__FILE__, 2939) / 32767.0f + ((float)dy + y);
                    unitX = (float)debug_rand(__FILE__, 2940) / 32767.0f + ((float)dx + x);
                } while (!(unitY >= 0.0f && unitY < (float)getWorld()->m_map->m_height && unitX >= 0.0f
                           && unitX < (float)getWorld()->m_map->m_width)
                         || m_masterObjects[unit]->checkPlacement(this, unitX, unitY, NULL, 0, 1, 1, 1, 1, 1, NULL, 0));
                m_masterObjects[unit]->make_new_obj(this, unitX, unitY, 0.0f);
            }
        }
    } else {
        if (centre == NULL && (centre = m_objects->findObject(0x1bc, 0.0f, 0.0f, 0, 0, NULL)) == NULL)
            centre = m_objects->m_list[0];
        float offset = -heightOffset(centre->m_z);
        setMapPosition((short)(int)centre->m_x, (short)(int)centre->m_y);
        setViewPosition(centre->m_x - offset, centre->m_y + offset, 0);
    }
view:
    bool scenarioView = m_index == 1 && g_game->getGameOptions().pointer->mMultiPlayerKind == 0 && scenario != NULL
                        && !scenario->m_randomStartPoints && g_game->getGameOptions().pointer->isScenarioMode();
    if (scenarioView && getWorld()->m_scenario.pointer->m_viewX != -1)
        setViewPosition((float)scenario->m_viewX, (float)scenario->m_viewY, 0);
}

// 0x745b30
void WorldPlayer::buildingFinished(RGE_Static_Object *building, int uniqueBuildId)
{
    if (m_ai != NULL)
        m_ai->m_buildAI.buildingFinished(building, uniqueBuildId);
}

// 0x745b50
void WorldPlayer::researchDone(int tech, int building, int unk)
{
    if (m_ai != NULL)
        m_ai->detask(building);
}

// 0x745b70
void WorldPlayer::unitTrained(int master, int building, int unk, int unit)
{
    if (m_ai != NULL)
        m_ai->detask(building);
}

// 0x745b90
void WorldPlayer::signalAIEvent(int event)
{
    sendAIEvent(event);
}

// 0x745bb0
void WorldPlayer::refundMasterCost(short master, int count)
{
    TRIBE_Master_Combat_Object *object = (TRIBE_Master_Combat_Object *)m_masterObjects[master];
    if (object->m_masterType < 70)
        return;
    for (int i = 0; i < 3; i++) {
        short type = object->m_resourceCosts[i].type;
        if (type >= 0 && (char)object->m_resourceCosts[i].paid != 0)
            m_attributes[type] = (float)(object->m_resourceCosts[i].amount * count) + m_attributes[type];
    }
}

// 0x745c80
void WorldPlayer::removeObject(RGE_Static_Object *object, int alive, int doppleganger, RGE_Static_Object **entry)
{
    if (m_ai != NULL && object->m_master->m_objectClass != 0xb && object->m_id >= 0)
        m_ai->removeObject(object->m_id);
    WorldPlayerBase::removeObject(object, alive, doppleganger, entry);
    short objectClass = object->m_master->m_objectClass;
    if (objectClass == 0x2a || objectClass == 0x2b)
        unk_0x2694->removeNode(object, NULL);
    if (object->m_master->m_masterType == 80 &&
        static_cast<TRIBE_Master_Building_Object *>(object->m_master)->m_transformUnit >= 0)
        m_gates->removeNode(object, NULL);
}

// 0x745d10
void WorldPlayer::releasePendingDebit(short id, int isTech)
{
    short food = 0;
    short wood = 0;
    short stone = 0;
    short gold = 0;
    getCost(id, isTech, &food, &wood, &stone, &gold);
    m_pendingDebit[0] -= (float)food;
    m_pendingDebit[1] -= (float)wood;
    m_pendingDebit[2] -= (float)stone;
    m_pendingDebit[3] -= (float)gold;
}

// 0x745de0
void WorldPlayer::reducePendingDebit(unsigned char resource, float amount)
{
    m_pendingDebit[resource] -= amount;
}

// 0x745e10
// At most what is queued; each one's cost given back.
int WorldPlayer::unqueueFarms(int count)
{
    if (count > m_farmQueueCount)
        count = m_farmQueueCount;
    if (count < 1)
        return 0;
    m_farmQueueCount -= count;
    refundMasterCost(0x32, count);
    return 1;
}

// 0x745e50
void WorldPlayer::researchTech(int tech, int building, int unk)
{
    static_cast<TRIBE_Command *>(m_world->m_commands)
        ->sendResearch(WorldPlayerIndexIncludingGaia(m_index), building, (short)tech, unk);
}

// 0x745e80
unsigned char WorldPlayer::getTechState(short tech)
{
    return (unsigned char)m_techTree->getTechState(tech);
}

// 0x745e90
int WorldPlayer::FUN_00745e90(char unk1, char unk2, char unk3, short unk4, void *data)
{
    return 1;
}

// 0x745ea0
void WorldPlayer::reapplyLoadedTech()
{
    if (m_techTree != NULL && m_techTree->m_worldTree != NULL && m_techTree->getTechState(0x243) == 3)
        m_techTree->m_worldTree->applyTech(0x243, this);
}

// 0x745ee0
void WorldPlayer::researchAgesUpTo(int attribute)
{
    switch (attribute) {
    case 58:
        m_techTree->research((unsigned short)m_attributes[58]);
        break;
    case 25:
        m_techTree->disableTech((unsigned short)m_attributes[25]);
        m_techTree->researchWithFollowing((unsigned short)m_attributes[58]);
        m_techTree->enableTech((unsigned short)m_attributes[25]);
        m_techTree->research((unsigned short)m_attributes[25]);
        break;
    case 23:
        researchAgesUpTo(25);
        m_techTree->disableTech((unsigned short)m_attributes[23]);
        m_techTree->researchWithFollowing((unsigned short)m_attributes[25]);
        m_techTree->enableTech((unsigned short)m_attributes[23]);
        m_techTree->research((unsigned short)m_attributes[23]);
        break;
    case 24:
        researchAgesUpTo(23);
        m_techTree->disableTech((unsigned short)m_attributes[24]);
        m_techTree->researchWithFollowing((unsigned short)m_attributes[23]);
        m_techTree->enableTech((unsigned short)m_attributes[24]);
        m_techTree->research((unsigned short)m_attributes[24]);
        break;
    case 39:
        researchAgesUpTo(24);
        m_techTree->researchWithFollowing((unsigned short)m_attributes[24]);
        break;
    }
    m_attributes[99] = 0;
}

// 0x746100
// The first marker and the next two writes checked
// success-if, failure-else (elsegreedy.py): 0.997.
// The player's own part of a saved game, after the base's: its kind again,
// the attack counts and places its alerts keep, its tech tree, its history,
// how long it has held the ruins and relics; for each player the
// diplomacy, the intelligence, the trade and the offer between them (the
// message with its length); its fealty, the trade routes, the market's
// limits, the production queue, the missiles' and archers' chances, the
// farm queue, the town centres it flared for each player, the kills and
// razings, its tech tree layout, and a computer's AI (a 1 and its save
// when the AI runs on this computer, the host, else a 0), with the markers
// a load checks between the parts.
Result WorldPlayer::save(Stream *outfile)
{
    RESULT_CHECK(WorldPlayerBase::save(outfile));
    RESULT_CHECK_ELSE(writePlayerMarker(outfile, "WriteMarker1", s_writeMarker1));
    int *type = &m_type;
    RESULT_CHECK_ELSE(SWriteWithTypeConversion<char>("", 0, "getType()", outfile, type));
    RESULT_CHECK_ELSE(outfile->Write(&m_updateCount, 4));
    RESULT_CHECK(outfile->Write(&m_updateCountNeedHelp, 4));
    RESULT_CHECK(outfile->Write(&m_enemyAlertCount, 4));
    RESULT_CHECK(outfile->Write(&m_regularAttackCount, 4));
    RESULT_CHECK(outfile->Write(&m_regularAttackFlag, 1));
    RESULT_CHECK(outfile->Write(&m_regularAttackX, 4));
    RESULT_CHECK(outfile->Write(&m_regularAttackY, 4));
    RESULT_CHECK(outfile->Write(&m_townAttackCount, 4));
    RESULT_CHECK(outfile->Write(&m_townAttackFlag, 1));
    RESULT_CHECK(outfile->Write(&m_townAttackX, 4));
    RESULT_CHECK(outfile->Write(&m_townAttackY, 4));
    RESULT_CHECK(outfile->Write(&m_fogUpdate, 4));
    RESULT_CHECK(outfile->Write(&m_updateTime, 4));
    RESULT_CHECK(m_techTree->save(outfile));
    RESULT_CHECK(outfile->Write(&m_updateHistoryCount, 4));
    RESULT_CHECK(m_history->save(outfile));
    RESULT_CHECK(outfile->Write(&m_ruinHeldTime, 4));
    RESULT_CHECK(outfile->Write(&m_artifactHeldTime, 4));
    RESULT_CHECK(writePlayerMarker(outfile, "WriteMarker1", s_writeMarker1));
    for (unsigned int i = 0; i < 9; i++) {
        RESULT_CHECK(outfile->Write(&m_diplomacy[i], 1));
        RESULT_CHECK(outfile->Write(&m_intelligence[i], 1));
        RESULT_CHECK(outfile->Write(&m_trade[i], 1));
        RESULT_CHECK(outfile->Write(&m_offer[i].m_sequence, 1));
        RESULT_CHECK(outfile->Write(&m_offer[i].m_startedBy, 1));
        RESULT_CHECK(outfile->Write(&m_offer[i].m_gameTime, 4));
        RESULT_CHECK(outfile->Write(&m_offer[i].m_declare, 1));
        RESULT_CHECK(outfile->Write(&m_offer[i].m_oldDiplomacy, 1));
        RESULT_CHECK(outfile->Write(&m_offer[i].m_newDiplomacy, 1));
        RESULT_CHECK(outfile->Write(&m_offer[i].m_oldIntelligence, 1));
        RESULT_CHECK(outfile->Write(&m_offer[i].m_newIntelligence, 1));
        RESULT_CHECK(outfile->Write(&m_offer[i].m_oldTrade, 1));
        RESULT_CHECK(outfile->Write(&m_offer[i].m_newTrade, 1));
        RESULT_CHECK(outfile->Write(&m_offer[i].m_demand, 1));
        RESULT_CHECK(outfile->Write(&m_offer[i].m_gold, 4));
        unsigned char length = static_cast<unsigned char>(strlen(m_offer[i].m_message));
        RESULT_CHECK(outfile->Write(&length, 1));
        if (length != 0)
            RESULT_CHECK(outfile->Write(m_offer[i].m_message, length));
        RESULT_CHECK(outfile->Write(&m_offer[i].m_status, 1));
    }
    RESULT_CHECK(outfile->Write(&m_fealty, 2));
    RESULT_CHECK(writePlayerMarker(outfile, "WriteMarker1", s_writeMarker1));
    RESULT_CHECK(outfile->Write(m_offboardTradeRouteExplored, 0x14));
    RESULT_CHECK(outfile->Write(m_offboardTradeRouteBeingExplored, 0x14));
    RESULT_CHECK(writePlayerMarker(outfile, "WriteMarker1", s_writeMarker1));
    RESULT_CHECK(outfile->Write(&m_maxTradeAmount, 4));
    RESULT_CHECK(outfile->Write(&m_oldMaxTradeAmount, 4));
    RESULT_CHECK(outfile->Write(&m_maxTradeLimit, 4));
    RESULT_CHECK(outfile->Write(&m_currentWoodLimit, 4));
    RESULT_CHECK(outfile->Write(&m_currentFoodLimit, 4));
    RESULT_CHECK(outfile->Write(&m_currentStoneLimit, 4));
    RESULT_CHECK(outfile->Write(&m_currentOreLimit, 4));
    RESULT_CHECK(outfile->Write(&m_commodityVolumnDelta, 4));
    RESULT_CHECK(outfile->Write(&m_tradeVigRate, 4));
    RESULT_CHECK(outfile->Write(&m_tradeRefreshTimer, 4));
    RESULT_CHECK(outfile->Write(&m_tradeRefreshRate, 4));
    RESULT_CHECK(outfile->Write(&m_prodQueueOn, 1));
    RESULT_CHECK(outfile->Write(&m_chanceToDodgeMissiles, 1));
    RESULT_CHECK(outfile->Write(&m_chanceForArchersToMaintainDistance, 1));
    RESULT_CHECK(outfile->Write(&m_openGatesForPathingCount, 4));
    RESULT_CHECK(outfile->Write(&m_farmQueueCount, 4));
    RESULT_CHECK(outfile->Write(&m_cpNomadTcBuildLock, 4));
    RESULT_CHECK(writePlayerMarker(outfile, "WriteMarker1", s_writeMarker1));
    RESULT_CHECK(outfile->Write(&m_suddenDeathCanBeEliminated, 1));
    for (int i = 0; i < (int)g_game->world->m_players.size(); i++) {
        bool flared = m_tcFlared[i];
        RESULT_CHECK(SWrite("", 0, "mTCFlared[i]", outfile, &flared));
    }
    RESULT_CHECK(outfile->Write(&m_oldKills, 4));
    RESULT_CHECK(outfile->Write(&m_oldRazings, 4));
    RESULT_CHECK(outfile->Write(&m_battleFlag, 4));
    RESULT_CHECK(outfile->Write(&m_razingsFlag, 4));
    RESULT_CHECK(outfile->Write(&m_totalKills, 4));
    RESULT_CHECK(outfile->Write(&m_totalRazings, 4));
    RESULT_CHECK(outfile->Write(&m_oldHitPoints, 4));
    RESULT_CHECK(outfile->Write(&m_totalHitPoints, 4));
    for (unsigned int i = 0; i < 9; i++)
        RESULT_CHECK(SWrite("", 0, "old_player_kills[ i ]", outfile, &m_oldPlayerKills[i]));
    RESULT_CHECK(m_techTreeHelp->save(outfile));
    RESULT_CHECK(writePlayerMarker(outfile, "WriteMarker1", s_writeMarker1));
    if (*type == 3) {
        if (m_ai != NULL && g_commHandler->IsHost() == true) {
            int hasAI = 1;
            RESULT_CHECK(outfile->Write(&hasAI, 4));
            RESULT_CHECK(m_ai->save(outfile));
        } else {
            int hasAI = 0;
            RESULT_CHECK(outfile->Write(&hasAI, 4));
        }
    }
    RESULT_CHECK(writePlayerMarker(outfile, "WriteMarker1", s_writeMarker1));
    return Result("", 0);
}

// 0x747ce0
// The attributes a scenario holds for a player (by the version: the four
// resources from 1.07, attributes 56 and 9 from 1.13; attribute 32 from
// 1.14, held between 25 and 500, else 75), then its technologies made anew:
// read from the scenario up to version 1.03, else the world's, with its
// civilization's effects unless the game has the full tech tree or the
// scenario's rule 2 is set.
Result WorldPlayer::scenario_load(Stream *infile, float version, bool runningScenarioEditor)
{
    RESULT_CHECK(WorldPlayerBase::scenario_load(infile, version, runningScenarioEditor));
    if (m_techTree != NULL)
        delete m_techTree;
    if (version > 1.06) {
        RESULT_CHECK(infile->Read(&m_attributes[0], 4));
        RESULT_CHECK(infile->Read(&m_attributes[1], 4));
        RESULT_CHECK(infile->Read(&m_attributes[3], 4));
        RESULT_CHECK(infile->Read(&m_attributes[2], 4));
    }
    if (version > 1.12) {
        RESULT_CHECK(infile->Read(&m_attributes[56], 4));
        RESULT_CHECK(infile->Read(&m_attributes[9], 4));
    }
    // 1.14 in single precision (comiss), as the executable has it: in
    // double, the 1.14f of a new scenario falls short.
    if (version >= 1.14f) {
        RESULT_CHECK(infile->Read(&m_attributes[32], 4));
        if (m_attributes[32] < 25.0f)
            m_attributes[32] = 25.0f;
        else if (m_attributes[32] > 500.0f)
            m_attributes[32] = 500.0f;
    } else {
        m_attributes[32] = 75.0f;
    }
    m_attributes[30] = 0.0f;
    m_attributes[21] = 0.0f;
    if (version <= 1.03) {
        Result result;
        m_techTree = new PlayerTechTree(&result, infile, static_cast<World *>(m_world)->m_techTree, this, 0);
        RESULT_CHECK(result);
    } else {
        m_techTree = new PlayerTechTree(static_cast<World *>(m_world)->m_techTree, this, 0);
        if (m_techTreeEffectId >= 0 && !g_game->getGameOptions().pointer->mFullTechTreeEnabled &&
            getWorld()->m_scenario.pointer->getRule(2) == 0)
            static_cast<TRIBE_Effects *>(getWorld()->m_effects)->applyTechEffects((short)m_techTreeEffectId, this);
        m_techTreeHelp->setPlayer(this);
    }
    return Result("", 0);
}

// 0x7482c0
// The base's, then the stance toward each other player from the relation
// the scenario gave: 0 is 4, 1 is 3 and 3 is 2.
Result WorldPlayer::scenario_postload(Stream *infile, TribeScenario *scenario, float version)
{
    RESULT_CHECK(WorldPlayerBase::scenario_postload(infile, scenario, version));
    for (unsigned int i = 1; i < getWorld()->m_players.size(); i++) {
        if ((unsigned int)m_index != i) {
            switch (m_relations[i]) {
            case 0:
                m_diplomacy[i] = 4;
                break;
            case 1:
                m_diplomacy[i] = 3;
                break;
            case 3:
                m_diplomacy[i] = 2;
                break;
            }
        }
    }
    return Result("", 0);
}

// 0x7484b0
// What slot 20 reads: the four resources, attributes 56, 9 and 32.
Result WorldPlayer::scenario_save(Stream *outfile)
{
    RESULT_CHECK(WorldPlayerBase::scenario_save(outfile));
    RESULT_CHECK(outfile->Write(&m_attributes[0], 4));
    RESULT_CHECK(outfile->Write(&m_attributes[1], 4));
    RESULT_CHECK(outfile->Write(&m_attributes[3], 4));
    RESULT_CHECK(outfile->Write(&m_attributes[2], 4));
    RESULT_CHECK(outfile->Write(&m_attributes[56], 4));
    RESULT_CHECK(outfile->Write(&m_attributes[9], 4));
    RESULT_CHECK(outfile->Write(&m_attributes[32], 4));
    return Result("", 0);
}

// 0x748810
// True when anything was sold. An amount or price that is not a number stops
// the selling, as the executable's tests do (both tests in its
// sense). The calls, tests and arithmetic follow
// the executable; it keeps its count and the sold flag in one frame slot,
// passes the attribute on as it came, and tests the amount and the price
// from registers, which this build lays out otherwise.
bool WorldPlayer::sellResource(unsigned char attribute, int times)
{
    bool sold = false;
    for (int i = 0; i < times; i++) {
        float amount = 0.0f;
        getAttribute(attribute, &amount);
        if (!(amount >= (float)m_commodityVolumnDelta))
            break;
        float price;
        static_cast<World *>(m_world)->getPrice(attribute, &price);
        if (!(price > 0.0f))
            break;
        static_cast<World *>(m_world)->lowerPrice(attribute);
        float value = (float)m_commodityVolumnDelta * price;
        setAttribute(3, (float)(int)(value - m_attributes[78] * value + 0.5f), 1);
        setAttribute(attribute, (float)-m_commodityVolumnDelta, 0);
        sold = true;
    }
    return sold;
}

// 0x748940
int WorldPlayer::processAIMessage(int from, int kind, int value1, int value2, int value3)
{
    if (m_ai == NULL)
        return 0;
    return m_ai->processMessage(from, kind, value1, value2, value3);
}

// 0x748960
void WorldPlayer::setDiplomacyTowards(WorldPlayer *player, unsigned char diplomacy)
{
    setDiplomacy(WorldPlayerIndexIncludingGaia(player->m_index), diplomacy);
}

// 0x748980
void WorldPlayer::setDiplomacy(int player, int stance)
{
    static_cast<TRIBE_Command *>(m_world->m_commands)
        ->sendDiplomacy(WorldPlayerIndexIncludingGaia(m_index), (short)player, (short)stance);
}

// 0x7489b0
void WorldPlayer::tileExplored(int x, int y)
{
    if (m_ai != NULL)
        m_ai->m_informationAI.tileExplored(x, y);
}

// 0x7489d0
// 0.886: the executable keeps `this` in another register (its diplomacy's
// byte goes through cl); the stores, the switch and the calls match.
void WorldPlayer::setDiplomacy(WorldPlayerIndexIncludingGaia player, unsigned char diplomacy)
{
    m_diplomacy[player.m_value] = diplomacy;
    switch (diplomacy) {
    case 1:
    case 2:
        setRelation(player, 3);
        break;
    case 3:
        setRelation(player, 1);
        break;
    case 4:
    case 5:
        setRelation(player, 0);
        break;
    }
}

// 0x748a40
// The base's, then: in a game of kind 1 (the options' +0x408), a player
// that has just won or lost (1, 2) sees the whole map (the unified map's
// bits 0x10001000, its own 0x1000 and 0x10000000) and the minimap is
// redrawn. Out (2): when the game is not of kind 0 only after its first
// minute, its units leave their groups, its villagers and class 0x15
// units lose their numbers and stop (slots 45 and 155), class 3 units
// stop (slot 45). Just out: the history's event (recordDefeat) and, with
// a player it owes fealty to (+0x2668) while the game is on (the world's
// +0x78 0), its food, wood, stone, gold and attributes 9 and 0x38 handed
// to that player, and its objects of a unit level 2 or above too.
void WorldPlayer::setGameStatus(int state)
{
    unsigned char previous = m_gameStatus;
    WorldPlayerBase::setGameStatus(state);
    int kind = g_game->getGameOptions().pointer->mMultiPlayerKind;
    if (kind == 1 && m_gameStatus != previous && (m_gameStatus == 2 || m_gameStatus == 1)) {
        getWorld()->m_map->m_unifiedVisMap->addBits(0x10001000);
        m_visibleBits |= 0x1000;
        m_exploredBits |= 0x10000000;
        RGE_Diamond_Map *map = (RGE_Diamond_Map *)g_game->getMapView();
        if (map != NULL)
            map->redrawAll();
    }
    if (m_gameStatus != 2)
        return;
    bool release = (g_game->getGameOptions().pointer->mMultiPlayerKind == 0 || getWorld()->m_worldTime > 60000)
                   && m_objects != NULL;
    if (release) {
        for (int i = 0; i < m_objects->m_count; i++) {
            RGE_Static_Object *object = m_objects->m_list[i];
            if (object == NULL)
                continue;
            if (object->m_unitGroupId != -1) {
                BUnitGroup *group = getWorld()->getUnitGroup(object->m_unitGroupId);
                if (group != NULL)
                    group->removeUnit(object->m_id);
            }
            if (object->m_master->m_objectClass == 4 || object->m_master->m_objectClass == 0x15) {
                object->clearNumbers();
                object->stop();
                object->stopAndResetPath();
            }
            if (object->m_master->m_objectClass == 3)
                object->stop();
        }
    }
    if (m_gameStatus == 2 && previous != 2) {
        recordDefeat();
        short lord = m_fealty;
        if (lord > 0 && getWorld()->m_gameState == 0) {
            WorldPlayer *player = getWorld()->m_players[lord].get();
            float *attributes = player->m_attributes;
            for (int i = 0; i < 6; i++) {
                int attribute = 0;
                switch (i) {
                case 0:
                    attribute = 0;
                    break;
                case 1:
                    attribute = 1;
                    break;
                case 2:
                    attribute = 2;
                    break;
                case 3:
                    attribute = 3;
                    break;
                case 4:
                    attribute = 9;
                    break;
                case 5:
                    attribute = 0x38;
                    break;
                }
                attributes[attribute] = m_attributes[attribute] + attributes[attribute];
                m_attributes[attribute] = 0.0f;
            }
            for (int i = 0; i < m_objects->m_count; i++) {
                RGE_Static_Object *object = m_objects->m_list[i];
                if (object->m_master->m_unitLevel >= 2)
                    object->changeOwner(player);
            }
        }
    }
}

// 0x748d30
void WorldPlayer::setIntelligence(short player, unsigned char value)
{
    m_intelligence[player] = value;
}

// 0x748d50
// The route is the unit's offboard trade action's, one made when it has none.
void WorldPlayer::setOffboardRoute(int route, RGE_Static_Object *unit)
{
    TRIBE_Action_Offboard_Trade *action =
        (TRIBE_Action_Offboard_Trade *)((RGE_Action_Object *)unit)->m_actions->getByType(0x83);
    if (action == NULL) {
        ((RGE_Action_Object *)unit)->startTaskOfActionType(0x83);
        action = (TRIBE_Action_Offboard_Trade *)((RGE_Action_Object *)unit)->m_actions->getByType(0x83);
        if (action == NULL)
            return;
    }
    action->setRoute(route);
}

// 0x748da0
// 0.821 with the player's index a one-element array (lever ag).
// 0.77: the tests and stores follow the executable's, in order; it keeps the
// index times 0x80 in a register and adds it to each field's address where
// this build keeps the offer's address, and computes the next sequence with
// sbb, where this build uses cmov. Two attempts. The message is copied by
// the game's CopyText<100> (0x5f8ad0) as the executable calls it (not
// strcpy_s).
// An offer to a player, by the offer's sequence: the changes it asks for
// (0 when the same as now), recorded in this player's offer to it and copied
// into the other's offer from this one; an offer that needs an answer
// (m_declare 0) flashes the diplomacy button when the player it goes to is
// the viewed one (the executable asks `other`, kept in the first
// parameter's slot: `mov ecx, [ebp + 0x8]` at 0x748ecd; not
// the offering player; argsrcscan.py). The other player living
// to the end costs a register: 0.821 to 0.778, its pointer a one-element
// array 0.789 (the index a plain int 0.771); the executable keeps it in
// the dead parameter's slot. Layout, two attempts.
int WorldPlayer::makeOffer(short toPlayer, char sequence, char declare, char diplomacy, char intelligence,
                              char trade, char demand, short gold, void *message)
{
    int to[1] = {toPlayer};
    if (sequence != (char)m_offer[to[0]].m_sequence)
        return 0;
    WorldPlayer *other[1] = {(WorldPlayer *)getWorld()->m_players[to[0]].get()};
    m_offer[to[0]].m_startedBy = (unsigned char)m_index;
    m_offer[to[0]].m_words[1] = TimeSystem::GetMilliseconds();
    m_offer[to[0]].m_gameTime = getWorld()->m_worldTime;
    m_offer[to[0]].m_declare = declare;
    char old;
    if (diplomacy == 0 || diplomacy == (old = m_diplomacy[to[0]])) {
        diplomacy = 0;
        old = 0;
    }
    m_offer[to[0]].m_oldDiplomacy = old;
    m_offer[to[0]].m_newDiplomacy = diplomacy;
    if (intelligence == 0 || intelligence == (old = m_intelligence[to[0]])) {
        intelligence = 0;
        old = 0;
    }
    m_offer[to[0]].m_oldIntelligence = old;
    m_offer[to[0]].m_newIntelligence = intelligence;
    if (trade == 0 || trade == (old = m_trade[to[0]])) {
        trade = 0;
        old = 0;
    }
    m_offer[to[0]].m_oldTrade = old;
    m_offer[to[0]].m_newTrade = trade;
    m_offer[to[0]].m_demand = demand;
    m_offer[to[0]].m_gold = gold;
    if (message == NULL)
        m_offer[to[0]].m_message[0] = 0;
    else
        CopyText(m_offer[to[0]].m_message, (const char *)message);
    m_offer[to[0]].m_status = 1;
    m_offer[to[0]].m_sequence = -(sequence != -1) & (sequence + 1);
    char *from = (char *)&m_offer[to[0]];
    char *into = (char *)&other[0]->m_offer[m_index];
    for (int i = 0; i < 0x80; i++)
        into[i] = from[i];
    if (declare == 0) {
        other[0]->m_offer[m_index].m_status = 2;
        if (other[0]->isViewedPlayer() && g_gameScreen != NULL) {
            g_gameSoundEffectsManager->cueSound(4, 0, 0);
            g_gameScreen->setDiplomacyFlash(true);
        }
    }
    return 1;
}

// 0x748f50
void WorldPlayer::setTrade(short player, unsigned char value)
{
    m_trade[player] = value;
}

// 0x748f70
void WorldPlayer::buySpies()
{
    static_cast<TRIBE_Command *>(m_world->m_commands)->sendBuySpies(WorldPlayerIndexIncludingGaia(m_index));
}

// 0x748f90
int WorldPlayer::getStrategicNumber(int number)
{
    if (m_ai != NULL)
        return m_ai->m_tacticalAI.getStrategicNumber(number);
    return -1;
}

// 0x748fb0 (slot 99's code too)
void WorldPlayer::orderUnit(int unit, int target, int targetPlayer, float x, float y)
{
    int units[1];
    units[0] = unit;
    m_world->m_commands->sendWorkByIds(WorldPlayerIndexIncludingGaia(m_index), units, 1, target, targetPlayer, x, y);
}

// Slot 99: orderUnit's code (the linker kept one body for both, at 0x748fb0,
// scored above).
void WorldPlayer::vfunc_99(int unit, int target, int targetPlayer, float x, float y)
{
    int units[1];
    units[0] = unit;
    m_world->m_commands->sendWorkByIds(WorldPlayerIndexIncludingGaia(m_index), units, 1, target, targetPlayer, x, y);
}

// 0x749020
// The number comes as a whole int (every caller pushes one) and goes on as
// its low unsigned 16 bits (the executable's movzx).
void WorldPlayer::disableTech(int tech, unsigned char enable)
{
    if (enable)
        m_techTree->enableTech((unsigned short)tech);
    else
        m_techTree->disableTech((unsigned short)tech);
}

// 0x7496a0
// A computer's: the amount dropped off counted by its AI's tactical module.
void WorldPlayer::resourceDroppedOff(int unit, int resource, int amount)
{
    if (m_ai != NULL)
        m_ai->m_tacticalAI.addDroppedOff(unit, resource, amount);
}

// 0x7496c0
void WorldPlayer::trainUnit(int master, int building, int unk)
{
    static_cast<TRIBE_Command *>(m_world->m_commands)
        ->sendTrain(WorldPlayerIndexIncludingGaia(m_index), building, (short)master, unk);
}

// 0x7496f0
float WorldPlayer::getMasterPopulation(int master)
{
    float population = 0.0f;
    RGE_Master_Static_Object *object = m_masterObjects[master];
    if (object != NULL) {
        if (object->m_attributeTypeHeld[0] == 4)
            population -= object->m_attributeAmountHeld[0];
        if (object->m_attributeTypeHeld[1] == 4)
            population -= object->m_attributeAmountHeld[1];
        if (object->m_attributeTypeHeld[2] == 4)
            population -= object->m_attributeAmountHeld[2];
    }
    return population;
}

// The formatting into a buffer the executable inlines, with a size of 0x1000
// whatever the buffer's (as world.cpp's).
static inline unsigned int formatText(char *buffer, const char *format)
{
    return FormatToBuffer(buffer, 0x1000, format, 0, NULL);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, 0x1000, format, 1, arguments);
}

// 0x749750
// 0.947: the calls, their arguments, the tests and the stores match in
// order; what differs is the frame (the executable keeps the excluded
// masters' ids 0xd1 to 0x2cf in its frame, as an inlined helper's
// arguments would leave them; TODO(decomp): which). 0.958
// with the attack's sound cued in each branch, its own constant
// (lever u), where this build computed the choice without branches.
void WorldPlayer::update()
{
    float time = getWorld()->m_worldTimeDeltaSeconds + m_updateTime;
    m_updateTime = time;
    while (time >= 1.0f) {
        m_updateTime = time - 1.0f;
        m_history->updateTimeline();
        if (g_game->getGameOptions().pointer->mVisibility == 1)
            m_attributes[22] = 100.0f;
        else if (g_game->getGameOptions().pointer->mVisibility == 2)
            m_attributes[22] = 100.0f;
        else
            m_attributes[22] = m_visibleMap->explored_share() * 100.0f;
        m_attributes[44] = m_attributes[20] - (m_attributes[19] - m_attributes[11]);
        if (m_attributes[44] < 0.0f)
            m_attributes[44] = 0.0f;

        // The attacks to tell of.
        AttackAlert **link = &m_attackAlerts;
        for (AttackAlert *attack = *link; attack != NULL; attack = *link) {
            if (attack->m_flags & 4) {
                RGE_Static_Object *object = getWorld()->getObject(attack->m_objectId);
                if (object != NULL) {
                    unsigned char flags = (*link)->m_flags;
                    if (flags & 1)
                        g_gameSoundEffectsManager->cueSound(0x10, 0, 0);
                    else if (flags & 8)
                        g_gameSoundEffectsManager->cueSound(0x2f, 0, 0);
                    else
                        g_gameSoundEffectsManager->cueSound(0xf, 0, 0);
                    if (g_gameScreen->m_mapView != NULL)
                        g_gameScreen->m_mapView->markFlare(object, 1);
                    if (g_registryOptions->getNumberOption(0xb) != 0 && !g_commHandler->m_commandLog.m_replaying
                        && g_chat != NULL) {
                        char text[400];
                        if ((*link)->m_flags & 8) {
                            formatText(text, g_baseGame->getStringText(0x912d));
                        } else {
                            int color = g_game->world->m_players[(*link)->m_player]->m_displayColor->m_id;
                            formatText(text, "%S", g_uiPlayerColors[color].m_tag.cString());
                            char *after = text + g_uiPlayerColors[color].m_tag.m_Length;
                            formatText(after, g_baseGame->getStringText(0x9128),
                                       getWorld()->m_players[(*link)->m_player]->getName(0).cString());
                        }
                        g_chat->addMessage(NULL, text, g_nullCommPlayerIndexIncludingGaia, 1, 0, 0);
                    }
                }
                (*link)->m_flags -= 4;
                attack = *link;
            }
            attack->m_turns--;
            attack = *link;
            if (attack->m_turns < 0) {
                AttackAlert *next = attack->m_next;
                delete attack;
                *link = next;
            } else
                link = &attack->m_next;
        }

        // Whether it is out of the game.
        if (isPlaying()) {
            bool inGame = false;
            int count = m_objects->m_count;
            for (int i = 0; i < count; i++) {
                RGE_Static_Object *object = m_objects->m_list[i];
                short objectClass = object->m_master->m_objectClass;
                short id = object->m_master->m_id;
                if (objectClass != 0xb && objectClass != 0x1e && objectClass != 0x1b && objectClass != 0x34
                    && objectClass != 0x27 && objectClass != 1 && objectClass != 0x3c && objectClass != 0x2a
                    && objectClass != 0x15 && objectClass != 0x14 && objectClass != 2 && objectClass != 0x13
                    && objectClass != 0x31 && objectClass != 0x25 && objectClass != 0x3a && objectClass != 0xe
                    && id != 0x46 && id != 0x67 && id != 0xd1 && id != 0x80 && id != 0x256 && id != 0x248
                    && id != 0x44 && id != 0x232 && (id < 0x270 || id > 0x272) && (id < 0x2c8 || id > 0x2cf)
                    && object->m_state == 2) {
                    inGame = true;
                    break;
                }
                if ((objectClass == 0x33 || objectClass == 0x36) && object->m_state == 0) {
                    inGame = true;
                    break;
                }
            }
            bool suddenDeath = inGame && g_game->getGameOptions().pointer->mGameMode == 0xb;
            bool stays = inGame;
            if (suddenDeath) {
                RGE_Static_Object *townCenter = findNextObjectOfMaster(0x6d, NULL);
                if (!m_suddenDeathCanBeEliminated) {
                    if (townCenter != NULL)
                        m_suddenDeathCanBeEliminated = true;
                } else
                    stays = townCenter != NULL ? inGame : false;
            }
            if (!stays || (g_game->getGameOptions().pointer->mGameMode == 1 && m_masterCounts[0x1b2] == 0)) {
                WorldPlayer::setGameStatus(2);
                m_attributes[45] = 0.0f;
            }
        }
        time = m_updateTime;
    }

    WorldPlayerBase::update();
    int seed = debug_rand(__FILE__, 1137);
    g_syncLogger->FUN_0076dca0(0, "ai update", __FILE__, 1138);
    if (g_nullWorldPlayerIndex.m_value == getWorld()->getAITurnPlayer().m_value
        || (m_index == getWorld()->getAITurnPlayer().m_value && (m_ai == NULL || m_gameStatus != 0)))
        getWorld()->passAITurn();
    if (m_ai != NULL && g_commHandler->IsHost() && !g_commHandler->m_commandLog.m_replaying && m_gameStatus == 0) {
        CommSpectatorCommandsAllowed hold;
        AIModule *ai = m_ai;
        if (!g_commHandler->isGameUnderway())
            ai = &m_ai->m_informationAI;
        ai->update(0);
    }
    g_syncLogger->FUN_0076dca0(1, "ai update", __FILE__, 1170);
    debug_srand(__FILE__, 1171, seed);
}

// 0x749050
// Each shelter's room is its master's capacity less what it carries; it
// rings (sound 0x27) where it is on the screen and is marked (+0x1ad).
// Then, in rings of 5 out to 625 (the square of the distance in tiles),
// each villager not inside anything goes to the nearest shelter with room
// once that is within the ring; one whose nearest is beyond 625 stays.
void WorldPlayer::ringTownBell(int building)
{
    RGE_Static_Object *townCenter = getWorld()->getObject(building);
    if (townCenter == NULL || townCenter->m_master->m_id != 0x6d)
        return;
    int x1 = (int)townCenter->m_x - 25;
    int x2 = (int)townCenter->m_x + 25;
    int y1 = (int)townCenter->m_y - 25;
    int y2 = (int)townCenter->m_y + 25;
    RGE_Static_Object *villagers[999];
    RGE_Static_Object *shelters[999];
    int room[999];
    char done[999];
    int bestDistance[999];
    int bestShelter[999];
    int villagerCount = m_objects->count(-1, 4, 2, x1, y1, x2, y2, -1, villagers);
    int shelterCount = m_objects->count(0x6d, -1, 2, x1, y1, x2, y2, -1, shelters);
    shelterCount += m_objects->count(-1, 0x34, 2, x1, y1, x2, y2, -1, shelters + shelterCount);
    shelterCount += m_objects->count(0x52, -1, 2, x1, y1, x2, y2, -1, shelters + shelterCount);
    if (m_civilization.pointer->m_id == 0x1c)
        shelterCount += m_objects->count(0x46, -1, 2, x1, y1, x2, y2, -1, shelters + shelterCount);
    for (int i = 0; i < shelterCount; i++) {
        room[i] = shelters[i]->m_master->m_garrisonCapacity
                  - (shelters[i]->m_carried != NULL ? shelters[i]->m_carried->m_count : 0);
        int x;
        int y;
        shelters[i]->getSoundPlace(&x, &y);
        if (y > -3000)
            g_gameSoundEffectsManager->cueSound(0x27, x, y);
        ((TRIBE_Combat_Object *)shelters[i])->m_townBellLevel = 1;
    }
    for (int i = 0; i < villagerCount; i++) {
        done[i] = 0;
        bestDistance[i] = 999999;
        bestShelter[i] = -1;
    }
    int radius = 5;
    bool finished;
    do {
        if (radius > 625)
            break;
        finished = true;
        for (int i = 0; i < villagerCount; i++) {
            if (done[i] || villagers[i]->m_carrier != NULL)
                continue;
            RGE_Static_Object *villager = villagers[i];
            int shelter = bestShelter[i];
            int distance = bestDistance[i];
            finished = false;
            if (shelter < 0 || room[shelter] < 1) {
                shelter = -1;
                distance = 999999;
                int x = (int)villager->m_x;
                int y = (int)villager->m_y;
                for (int j = 0; j < shelterCount; j++) {
                    if (room[j] > 0) {
                        int dx = (int)shelters[j]->m_x - x;
                        int dy = (int)shelters[j]->m_y - y;
                        int squared = dx * dx + dy * dy;
                        if (squared < distance) {
                            distance = squared;
                            shelter = j;
                        }
                    }
                }
            }
            if (shelter >= 0 && distance <= radius) {
                ((TRIBE_Combat_Object *)villagers[i])->rememberBackToWork(1);
                RGE_Static_Object *target = shelters[shelter];
                ((TRIBE_Combat_Object *)villagers[i])->startTaskFor(target, target->m_x, target->m_y, 0.0f, 1, 3);
                room[shelter]--;
            } else if (distance <= 625) {
                bestDistance[i] = distance;
                bestShelter[i] = shelter;
                continue;
            }
            done[i] = 1;
        }
        radius += 5;
    } while (!finished);
}

// 0x749420
// Each shelter stops ringing (sound 0x28) and lets out, from the last, the
// units it holds that took shelter (+0x1ad), each at the place it
// remembered, until one cannot be let out; then the villagers about that
// are not inside anything go back to what they did.
void WorldPlayer::stopTownBell(int building)
{
    RGE_Static_Object *townCenter = getWorld()->getObject(building);
    if (townCenter == NULL || townCenter->m_master->m_id != 0x6d)
        return;
    int x1 = (int)townCenter->m_x - 25;
    int x2 = (int)townCenter->m_x + 25;
    int y1 = (int)townCenter->m_y - 25;
    int y2 = (int)townCenter->m_y + 25;
    RGE_Static_Object *villagers[999];
    RGE_Static_Object *shelters[999];
    int shelterCount = m_objects->count(0x6d, -1, 2, x1, y1, x2, y2, -1, shelters);
    shelterCount += m_objects->count(-1, 0x34, 2, x1, y1, x2, y2, -1, shelters + shelterCount);
    shelterCount += m_objects->count(0x52, -1, 2, x1, y1, x2, y2, -1, shelters + shelterCount);
    if (m_civilization.pointer->m_id == 0x1c)
        shelterCount += m_objects->count(0x46, -1, 2, x1, y1, x2, y2, -1, shelters + shelterCount);
    if (shelterCount == 0)
        return;
    for (int i = 0; i < shelterCount; i++) {
        int x;
        int y;
        shelters[i]->getSoundPlace(&x, &y);
        if (y > -3000)
            g_gameSoundEffectsManager->cueSound(0x28, x, y);
        ((TRIBE_Combat_Object *)shelters[i])->m_townBellLevel = 0;
        if (shelters[i]->m_carried != NULL) {
            for (int j = shelters[i]->m_carried->m_count - 1; j >= 0; j--) {
                TRIBE_Combat_Object *unit = (TRIBE_Combat_Object *)shelters[i]->m_carried->m_objects[j];
                if (unit != NULL && unit->m_master->m_masterType == 70 && unit->m_townBellLevel) {
                    if (!((TRIBE_Building_Object *)shelters[i])->ejectObject(unit, unit->m_townBellTargetX, unit->m_townBellTargetY))
                        break;
                    unit->m_townBellLevel = 1;
                }
            }
        }
    }
    int villagerCount = m_objects->count(-1, 4, 2, x1, y1, x2, y2, -1, villagers);
    for (int i = 0; i < villagerCount; i++) {
        if (villagers[i]->m_carrier == NULL)
            ((TRIBE_Combat_Object *)villagers[i])->backToWork();
    }
}

// 0x749f90
void WorldPlayer::updateDopplegangers()
{
    WorldPlayerBase::updateDopplegangers();
}

// 0x749fa0
int WorldPlayer::takeQueuedFarm()
{
    if (m_farmQueueCount < 1)
        return 0;
    m_farmQueueCount--;
    return 1;
}
