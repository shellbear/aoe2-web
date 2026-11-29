// techtree.cpp: the technologies of the game's data and a player's states of
// them (techtree.h). Partly reconstructed: see the header.
//
// Original path: not known; techtree.cpp is provisional.

#include "techtree.h"

#include <stdlib.h>

#include <map>

#include "effects.h"
#include "engine/serialize/stream.h"
#include "game/baseworld.h"
#include "game/dlc/civilization.h"
#include "game/dlc/dlcpackage.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/world/worldplayer.h"
#include "engine/core/timesystem.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0x84b8f0
// 0.877: the reads, tests and stores follow the executable's; the gap is
// the readers' shared one (TechTree's below): the frame and the registers
// that keep `result` and the offset of the entry. Two attempts made.
// A player's states from a saved game (what save writes): the count, then
// for each technology the research time spent (2 bytes up to version 7.03),
// the state, the three cost changes (from 10.09, else 0) and the time's
// change (from 10.45). When told to, each researched technology is
// researched again from available, then the states that follow are made.
PlayerTechTree::PlayerTechTree(Result *result, Stream *stream, TechTree *worldTree, WorldPlayer *player,
                               bool setUp)
{
    *result = stream->Read(&m_count, 2);
    if (result->failure)
        return;
    m_worldTree = worldTree;
    m_player = player;
    m_techs = NULL;
    if (m_count <= 0)
        return;
    m_techs = (PlayerTech *)calloc(sizeof(PlayerTech), m_count);
    for (short i = 0; i < m_count; i++) {
        if (g_readVersion <= 7.03f)
            *result = stream->Read(&m_techs[i].m_progress, 2);
        else
            *result = stream->Read(&m_techs[i].m_progress, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_techs[i].m_state, 2);
        if (result->failure)
            return;
        if (g_readVersion >= 10.09f) {
            for (int j = 0; j < 3; j++) {
                *result = stream->Read(&m_techs[i].m_costModifiers[j], 2);
                if (result->failure)
                    return;
            }
        } else {
            m_techs[i].m_costModifiers[0] = 0;
            m_techs[i].m_costModifiers[1] = 0;
            m_techs[i].m_costModifiers[2] = 0;
        }
        if (g_readVersion >= 10.45f) {
            *result = stream->Read(&m_techs[i].m_timeModifier, 2);
            if (result->failure)
                return;
        }
    }
    if (setUp) {
        for (short i = 0; i < m_count; i++) {
            if (m_techs[i].m_state == 3) {
                m_techs[i].m_state = 1;
                research(i);
            }
        }
        setFirstStates();
    }
}

// 0x84bde0
// The table is calloc'd as `count` elements of 0x10 bytes the other way
// round (the size first), the same bytes.
PlayerTechTree::PlayerTechTree(TechTree *worldTree, WorldPlayer *player, bool setUp)
{
    m_worldTree = worldTree;
    m_player = player;
    m_count = worldTree->m_count;
    m_techs = m_count > 0 ? (PlayerTech *)calloc(sizeof(PlayerTech), m_count) : NULL;
    if (setUp)
        setFirstStates();
}

// 0x84be30
// 0.696: the reads, tests and stores follow the executable's; the gap is the
// shared one of the readers that assign into `*result`: the executable
// expands Result's assignment for the first reads and then calls its copy
// kept out of line (0x45bac0), with the shared pointer's assignment
// (0x452250) out of line, where this build expands both at every read.
// Each technology: the required ones, the three costs (a type, an amount and
// whether it is paid, in turn), the count of required ones, the
// civilization, the full tech mode, where it is researched, the texts of its
// name and description, the time, the effect, the type, the icon, the
// button, the help text's number, the tech tree's text, the hotkey, and the
// name (its length first).
TechTree::TechTree(Result *result, Stream *stream, World *world)
{
    m_world = world;
    *result = stream->Read(&m_count, 2);
    if (result->failure)
        return;
    if (m_count < 1) {
        m_count = 0;
        m_techs = NULL;
        return;
    }
    m_techs = (Tech *)calloc(sizeof(Tech), m_count);
    for (short i = 0; i < m_count; i++) {
        short requiredCount = 6;
        if (g_readVersion < 9.72f)
            requiredCount = 4;
        for (short j = 0; j < requiredCount; j++) {
            *result = stream->Read(&m_techs[i].m_requiredTechs[j], 2);
            if (result->failure)
                return;
        }
        for (short j = 0; j < 3; j++) {
            *result = stream->Read(&m_techs[i].m_costTypes[j], 2);
            if (result->failure)
                return;
            *result = stream->Read(&m_techs[i].m_costAmounts[j], 2);
            if (result->failure)
                return;
            *result = stream->Read(&m_techs[i].m_costPaid[j], 1);
            if (result->failure)
                return;
        }
        *result = stream->Read(&m_techs[i].m_requiredTechCount, 2);
        if (result->failure)
            return;
        if (g_readVersion >= 10.22f) {
            *result = stream->Read(&m_techs[i].m_civilization, 2);
            if (result->failure)
                return;
        } else {
            m_techs[i].m_civilization = -1;
        }
        if (g_readVersion >= 10.77f) {
            *result = stream->Read(&m_techs[i].m_fullTechMode, 2);
            if (result->failure)
                return;
        } else {
            m_techs[i].m_fullTechMode = 0;
        }
        *result = stream->Read(&m_techs[i].m_researchLocation, 2);
        if (result->failure)
            return;
        *result = stream->Read(&m_techs[i].m_nameId, 2);
        if (result->failure)
            return;
        *result = stream->Read(&m_techs[i].m_descriptionId, 2);
        if (result->failure)
            return;
        *result = stream->Read(&m_techs[i].m_researchTime, 2);
        if (result->failure)
            return;
        *result = stream->Read(&m_techs[i].m_effectId, 2);
        if (result->failure)
            return;
        *result = stream->Read(&m_techs[i].m_type, 2);
        if (result->failure)
            return;
        *result = stream->Read(&m_techs[i].m_iconId, 2);
        if (result->failure)
            return;
        *result = stream->Read(&m_techs[i].m_buttonId, 1);
        if (result->failure)
            return;
        int helpId;
        *result = stream->Read(&helpId, 4);
        if (result->failure)
            return;
        m_techs[i].m_help.setId(helpId);
        *result = stream->Read(&m_techs[i].m_techTreeId, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_techs[i].m_hotkey, 4);
        if (result->failure)
            return;
        short nameLength;
        *result = stream->Read(&nameLength, 2);
        if (result->failure)
            return;
        if (nameLength < 1) {
            m_techs[i].m_name = NULL;
        } else {
            m_techs[i].m_name = (char *)calloc(1, nameLength);
            *result = stream->Read(m_techs[i].m_name, nameLength);
            if (result->failure)
                return;
        }
    }
}

// 0x84ca80
PlayerTechTree::~PlayerTechTree()
{
    if (m_techs != NULL) {
        free(m_techs);
        m_techs = NULL;
    }
}

// 0x84cad0
TechTree::~TechTree()
{
    if (m_techs != NULL) {
        for (int i = 0; i < m_count; i++) {
            if (m_techs[i].m_name != NULL)
                free(m_techs[i].m_name);
        }
        free(m_techs);
        m_techs = NULL;
    }
}

// 0x84cb60
// A technology's research cancelled (state 2 back to 1, its progress
// cleared), its cost given back when `refund` is set (each paid cost with
// the player's modifier, times its research cost factor, attribute 85, but
// for the ages 101 to 103). Whether it was being researched.
// 0.955: the executable counts the three costs down in a second counter
// (kept in the argument's slot); the tests and the stores match.
bool PlayerTechTree::cancelResearch(short tech, char refund)
{
    if (tech < 0 || tech >= m_count)
        return false;
    Tech *data = &m_worldTree->m_techs[tech];
    float factor = m_player->m_attributes[85];
    if ((unsigned short)(tech - 101) <= 2)
        factor = 0.0f;
    if (m_techs[tech].m_state != 2)
        return false;
    if (refund) {
        for (int i = 0; i < 3; i++) {
            short type = data->m_costTypes[i];
            if (type >= 0 && data->m_costPaid[i]) {
                float cost = (float)(m_techs[tech].m_costModifiers[i] + data->m_costAmounts[i]);
                if (0.0f < factor)
                    cost = (float)(short)(int)(cost * factor);
                float *attributes = m_player->m_attributes;
                attributes[type] = attributes[type] + cost;
            }
        }
    }
    m_techs[tech].m_state = 1;
    m_techs[tech].m_progress = 0.0f;
    return true;
}

// 0x84cc80
// 0.904 (the world's technologies read from their
// tree at each use, lever m): the tests, calls and stores follow the executable's, in its order
// (a short counter keeps the six required technologies' loop a loop, as the
// executable's; an int one is unrolled); the executable keeps the required
// technologies' count in the same byte as the "unavailable" flag and lays
// its frame and registers out otherwise (layout only).
// The package id declared at its block's top, out of the needsPackage test (declup out: 0.908).
void PlayerTechTree::setFirstStates()
{
    short pending = 0;
    for (short i = 0; i < m_count; i++) {
        unsigned short state = m_techs[i].m_state;
        if (state <= 1) {
            short civilization = m_worldTree->m_techs[i].m_civilization;
            bool unavailable = civilization > 0
                               && (civilization != (short)m_player->m_civilization.pointer->m_id
                                   || (g_game->getGameOptions().pointer->mFullTechTreeEnabled
                                       && m_worldTree->m_techs[i].m_fullTechMode == 0));
            if (!unavailable) {
                int id = 6;
                bool needsPackage = i == 0x276 && g_game->getGameOptions().pointer->mFullTechTreeEnabled
                                    && g_game->getGameOptions().pointer->mMultiPlayerKind != 0;
                if (needsPackage) {
                    DlcPackage *package = g_dlcPackages.Find(id);
                    if (package == NULL || package->GetSubscriptionState() != SteamApp::INSTALLED)
                        unavailable = true;
                }
                if (!unavailable) {
                    bool modeOnly = i == 0x198 && (g_game->getGameOptions().pointer->mGameMode == 1
                                                   || g_game->getGameOptions().pointer->mGameMode == 2);
                    if (!modeOnly) {
                        short before = pending;
                        pending++;
                        unsigned char researched = 0;
                        for (short k = 0; k < 6; k++) {
                            short required = m_worldTree->m_techs[i].m_requiredTechs[k];
                            if (required >= 0 && m_techs[required].m_state == 3)
                                researched++;
                        }
                        if ((short)researched < m_worldTree->m_techs[i].m_requiredTechCount) {
                            if (m_techs[i].m_state > 0)
                                m_techs[i].m_state = 0;
                        } else if ((float)(m_worldTree->m_techs[i].m_researchTime + m_techs[i].m_timeModifier)
                                   <= m_techs[i].m_progress) {
                            research(i);
                            pending = before;
                        } else if (m_techs[i].m_state < 1) {
                            m_techs[i].m_state = 1;
                        }
                        continue;
                    }
                }
            }
            m_techs[i].m_state = -1;
        } else if (state == 2) {
            pending++;
        }
    }
    if (pending == 0 && m_player->m_attributes[39] == 0.0)
        m_player->m_attributes[39] = 1.0f;
}

// 0x84d040
int PlayerTechTree::canAffordTech(short tech, short *missing, int lessPending, int lessEscrow)
{
    float factor = m_player->m_attributes[85];
    if (tech >= 0 && tech < m_count) {
        Tech *data = &m_worldTree->m_techs[tech];
        if ((unsigned short)(tech - 101) <= 2)
            factor = 0.0f;
        if (tech == 408) {
            int villagers = m_player->getEnemyVillagerCount();
            if (villagers < 1)
                villagers = 1;
            else if (villagers > 150)
                villagers = 150;
            if (factor <= 0.0f)
                factor = 1.0f;
            factor = factor * (float)villagers;
            if (0.0f < m_player->m_attributes[197])
                factor = factor / 2.0f;
        }
        if (m_techs[tech].m_state == 1) {
            for (int i = 0; i < 3; i++) {
                int type = data->m_costTypes[i];
                if (type >= 0 && data->m_costPaid[i]) {
                    float cost = (float)(m_techs[tech].m_costModifiers[i] + data->m_costAmounts[i]);
                    if (0.0f < factor)
                        cost = (float)(short)(int)(cost * factor);
                    float amount = m_player->m_attributes[type];
                    if (type == 0 || type == 1 || type == 2 || type == 3) {
                        if (lessPending)
                            amount -= m_player->getPendingDebit(type);
                        if (lessEscrow)
                            amount -= m_player->getEscrow(type);
                    }
                    if (amount < cost) {
                        if (missing != NULL)
                            *missing = (short)type;
                        return 0;
                    }
                }
            }
            return 1;
        }
    }
    if (missing != NULL)
        *missing = -1;
    return 0;
}

// 0x84d230
void PlayerTechTree::disableTech(short tech)
{
    if (tech < 0) {
        for (int i = 0; i < m_count; i++) {
            if (m_techs[i].m_state != 3)
                m_techs[i].m_state = -1;
        }
    }
    else if (tech < m_count) {
        if (m_techs[tech].m_state != 3)
            m_techs[tech].m_state = -1;
    }
}

// 0x84d2a0
void PlayerTechTree::researchWithRequired(short tech)
{
    if (tech >= 0 && tech < m_count) {
        for (int k = 0; k < 6; k++) {
            short required = m_worldTree->m_techs[tech].m_requiredTechs[k];
            if (required >= 0 && (unsigned short)m_techs[required].m_state <= 2)
                researchWithRequired(required);
        }
        research(tech);
    }
}

// Whether a game mode lets the first player research a technology again
// (modes 5, 3 and 4). Inline: the executable expands it.
static inline bool isRepeatingMode(int mode)
{
    return mode == 5 || mode == 3 || mode == 4;
}

// 0x84d300
// 0.926 (the world's technology read from its table
// at each use, lever m): the tests, calls and their order match; the
// executable passes the parameter's own slot for the first cost's amount
// and returns from each age's case separately, where this build uses
// locals and one exit.
// TODO(decomp): the first player in game modes 3 to 5 researches a
// technology again even when it is researched already (its state is 3).
bool PlayerTechTree::research(short tech)
{
    if (tech < 0 || tech >= m_count)
        return false;
    bool again = m_player->m_index == 0 && isRepeatingMode(g_game->getGameOptions().pointer->mGameMode);
    short state = m_techs[tech].m_state;
    if ((!again && state >= 3) || state <= -1)
        return false;
    m_techs[tech].m_state = 3;
    m_worldTree->applyTech(tech, m_player);
    setFirstStates();
    if (state == 3)
        return true;
    if (tech < m_worldTree->m_count) {
        if (m_worldTree->m_techs[tech].m_researchLocation >= 0 && m_worldTree->m_techs[tech].m_buttonId > 0) {
            m_player->setAttribute(0x15, 1.0f, 0);
            short type1, amount1, type2, amount2, type3, amount3;
            getTechCost(tech, &type1, &amount1, &type2, &amount2, &type3, &amount3);
            m_player->setAttribute(0x63, (float)(amount1 + amount2 + amount3), 0);
        }
    }
    if (tech == 0x65)
        m_player->m_history->addEvent(0, 0.0f, 0.0f, 0);
    else if (tech == 0x66)
        m_player->m_history->addEvent(1, 0.0f, 0.0f, 0);
    else if (tech == 0x67)
        m_player->m_history->addEvent(2, 0.0f, 0.0f, 0);
    if (m_player->isViewedPlayer()) {
        switch (tech) {
        case 0x65:
            g_game->timeAgeChange(2, 3, TimeSystem::GetMilliseconds());
            return true;
        case 0x66:
            g_game->timeAgeChange(3, 4, TimeSystem::GetMilliseconds());
            return true;
        case 0x67:
            g_game->timeAgeChange(4, 5, TimeSystem::GetMilliseconds());
            break;
        case 0x68:
            g_game->timeAgeChange(0, 2, TimeSystem::GetMilliseconds());
            return true;
        }
    }
    return true;
}

// 0x84d5f0
bool TechTree::applyTech(short tech, WorldPlayer *player)
{
    if (tech >= 0 && tech <= m_count) {
        short effect = m_techs[tech].m_effectId;
        if (effect >= 0)
            m_world->m_effects->applyEffect(effect, player);
        return true;
    }
    return false;
}

// 0x84d640
void PlayerTechTree::enableTech(short tech)
{
    if (tech < 0) {
        for (int i = 0; i < m_count; i++) {
            if (m_techs[i].m_state == -1)
                m_techs[i].m_state = 0;
        }
    }
    else if (tech < m_count) {
        if (m_techs[tech].m_state == -1)
            m_techs[tech].m_state = 0;
    }
}

// 0x84d6b0
// 0.920 (two attempts): the tests, the options' conditional temporary and the
// map's calls follow the executable's in order; the executable scales the
// tech's index by 0x2a and 2 where this build by 0x54 (layout only).
// The set's tree is expanded as std::map's own (0x5970f0, 0x5963a0, 0x84b610,
// 0x596c70: the template's instances). 1 without a table, not 0.
int PlayerTechTree::countResearchable()
{
    if (m_count > 0 && m_worldTree != NULL && m_techs != NULL && m_player != NULL) {
        std::map<int, int> researchable;
        for (int i = 0; i < m_count; i++) {
            bool researchableHere =
                m_techs[i].m_state != -1
                && (m_worldTree->m_techs[i].m_civilization == -1
                    || m_worldTree->m_techs[i].m_civilization == (short)m_player->m_civilization.pointer->m_id
                    || (g_game->getGameOptions().pointer->mFullTechTreeEnabled
                        && m_worldTree->m_techs[i].m_fullTechMode == 0))
                && m_worldTree->m_techs[i].m_researchLocation >= 0 && m_worldTree->m_techs[i].m_buttonId != 0;
            if (researchableHere) {
                int required = m_worldTree->m_techs[i].m_requiredTechs[0] >= 0 ? 1 : 0;
                if (m_worldTree->m_techs[i].m_requiredTechs[1] >= 0)
                    required++;
                if (m_worldTree->m_techs[i].m_requiredTechs[2] >= 0)
                    required++;
                if (m_worldTree->m_techs[i].m_requiredTechs[3] >= 0)
                    required++;
                if (m_worldTree->m_techs[i].m_requiredTechs[4] >= 0)
                    required++;
                if (m_worldTree->m_techs[i].m_requiredTechs[5] >= 0)
                    required++;
                if (required >= m_worldTree->m_techs[i].m_requiredTechCount)
                    researchable[i] = 1;
            }
        }
        return (int)researchable.size();
    }
    return 1;
}

// 0x84d900
short PlayerTechTree::getAge()
{
    if (getTechState(0x67) == 3)
        return 0x67;
    if (getTechState(0x66) == 3)
        return 0x66;
    return getTechState(0x65) == 3 ? 0x65 : 0x68;
}

// 0x84d950
int PlayerTechTree::getAgeNameId(short age)
{
    int id = 0;
    switch (age) {
    case 0x68:
        id = 0x1069;
        break;
    case 0x65:
        id = 0x106a;
        break;
    case 0x66:
        id = 0x106b;
        break;
    case 0x67:
        id = 0x106c;
        break;
    }
    return id;
}

// 0x84d9a0
unsigned char PlayerTechTree::getButtonId(short tech)
{
    if (tech >= 0 && tech < m_count)
        return m_worldTree->m_techs[tech].m_buttonId;
    return 0;
}

// 0x84d9d0
// Not tested against the count (TechTree::getHelp is not either).
LocalizedString PlayerTechTree::getHelp(short tech)
{
    return m_worldTree->getHelp(tech);
}

// 0x84da30
LocalizedString TechTree::getHelp(short tech)
{
    return m_techs[tech].m_help;
}

// 0x84dac0
int PlayerTechTree::getTechTreeId(short tech)
{
    if (tech >= 0 && tech < m_count)
        return m_worldTree->getTechTreeId(tech);
    return -1;
}

// 0x84daf0
// Of the last one, one past the count, too (as getNameId).
int TechTree::getTechTreeId(short tech)
{
    if (tech >= 0 && tech <= m_count)
        return m_techs[tech].m_techTreeId;
    return -1;
}

// 0x84db20
int PlayerTechTree::getHotkey(short tech)
{
    if (tech >= 0 && tech < m_count)
        return m_worldTree->getHotkey(tech);
    return -1;
}

// 0x84db50
// Of the last one, one past the count, too (as getNameId).
int TechTree::getHotkey(short tech)
{
    if (tech >= 0 && tech <= m_count)
        return m_techs[tech].m_hotkey;
    return -1;
}

// 0x84db80
// Of the last one, one past the count, too (as getNameId).
int TechTree::getIconId(short tech)
{
    if (tech >= 0 && tech <= m_count)
        return m_techs[tech].m_iconId;
    return -1;
}

// 0x84dbb0
const char *PlayerTechTree::getName(short tech)
{
    if (tech >= 0 && tech < m_count)
        return m_worldTree->m_techs[tech].m_name;
    return "";
}

// 0x84dbe0
// Of the last one, one past the count, too (as getNameId).
const char *TechTree::getName(short tech)
{
    if (tech >= 0 && tech <= m_count)
        return m_techs[tech].m_name;
    return "";
}

// 0x84dc10 (same 0.96: the executable keeps a second return of 0 before
// it saves its registers, and zero-extends the percent; the tests and the
// sum match)
unsigned short PlayerTechTree::getResearchPercent(short tech)
{
    if (tech < 0 || tech >= m_count)
        return 0;
    if (m_techs[tech].m_state == 2) {
        int time = m_techs[tech].m_timeModifier + m_worldTree->m_techs[tech].m_researchTime;
        if (time > 0)
            return (unsigned short)(int)(m_techs[tech].m_progress * 100.0f / (float)time);
    } else if (m_techs[tech].m_state == 3) {
        return 100;
    }
    return 0;
}

// 0x84dca0
short PlayerTechTree::getDescriptionId(short tech)
{
    if (tech >= 0 && tech < m_count)
        return m_worldTree->m_techs[tech].m_descriptionId;
    return -1;
}

// 0x84dcd0
short PlayerTechTree::getNameId(short tech)
{
    if (tech >= 0 && tech < m_count)
        return m_worldTree->m_techs[tech].m_nameId;
    return -1;
}

// 0x84dd00
// The number of a technology's name: of the last one, one past the count,
// too (the executable's test, as applyTech's).
short TechTree::getNameId(short tech)
{
    if (tech >= 0 && tech <= m_count)
        return m_techs[tech].m_nameId;
    return -1;
}

// 0x84dd30
short PlayerTechTree::getTechState(short tech)
{
    if (tech >= 0 && tech < m_count)
        return m_techs[tech].m_state;
    return -1;
}

// 0x84dd60
void PlayerTechTree::modifyTechCost(short tech, short resource, short amount, unsigned char set)
{
    if (tech >= 0 && tech < m_count) {
        Tech *worldTech = &m_worldTree->m_techs[tech];
        for (int i = 0; i < 3; i++) {
            if (worldTech->m_costPaid[i] && worldTech->m_costTypes[i] == resource) {
                if (set)
                    m_techs[tech].m_costModifiers[i] = amount;
                else
                    m_techs[tech].m_costModifiers[i] = amount - worldTech->m_costAmounts[i];
                return;
            }
        }
    }
}

// 0x84ddf0
void PlayerTechTree::modifyTechTime(short tech, short amount, unsigned char set)
{
    if (tech >= 0 && tech < m_count) {
        Tech *worldTech = &m_worldTree->m_techs[tech];
        if (set)
            m_techs[tech].m_timeModifier = amount;
        else
            m_techs[tech].m_timeModifier = amount - worldTech->m_researchTime;
    }
}

// 0x84de40
// Research time spent on a technology being researched (state 2); once
// its time (the data's, times the player's research time factor, attribute
// 86, when above 0, and its modifier) is spent it is researched. True while
// it is still being researched. A progress or time that is not a number
// keeps it researching, as the executable's test does (the test
// in its sense, 0.981).
bool PlayerTechTree::advanceResearch(short tech, float amount)
{
    if (tech >= 0 && tech < m_count && m_techs[tech].m_state == 2) {
        m_techs[tech].m_progress = m_techs[tech].m_progress + amount;
        float time = (float)m_worldTree->m_techs[tech].m_researchTime;
        float factor = m_player->m_attributes[86];
        if (0.0f < factor)
            time = time * factor;
        if (!(m_techs[tech].m_progress >= (float)m_techs[tech].m_timeModifier + time))
            return true;
        research(tech);
    }
    return false;
}

// 0x84dee0
bool PlayerTechTree::researchWithFollowing(short tech)
{
    if (tech < 0 || tech >= m_count)
        return false;
    research(tech);
    for (int i = 0; i < m_count; i++) {
        for (int k = 0; k < 6; k++) {
            if (m_worldTree->m_techs[i].m_requiredTechs[k] == tech && i != 0x198)
                researchWithRequired(i);
        }
    }
    return true;
}

// 0x84df80
// The states into a saved game: the count, then for each technology the
// research time spent, the state, the three cost changes and the time's
// change (not its last two bytes).
Result PlayerTechTree::save(Stream *outfile)
{
    RESULT_CHECK(outfile->Write(&m_count, 2));
    for (short i = 0; i < m_count; i++) {
        RESULT_CHECK(outfile->Write(&m_techs[i].m_progress, 4));
        RESULT_CHECK(outfile->Write(&m_techs[i].m_state, 2));
        for (int j = 0; j < 3; j++)
            RESULT_CHECK(outfile->Write(&m_techs[i].m_costModifiers[j], 2));
        RESULT_CHECK(outfile->Write(&m_techs[i].m_timeModifier, 2));
    }
    return Result();
}

// 0x84e490
// A technology's research started, at a building of a master (-1 for any;
// the technology's place, when it has one, must be it): when the player can
// pay for it (canAffordTech), and `pay` is set, each paid cost (as
// cancelResearch gives it back; the spies' times the enemies' villagers, 1
// to 150, halved with attribute 197) comes out of the resource, the part
// above what it holds out of the gold (attribute 3), and the state becomes
// 2. When it cannot pay, the reason is -1 (canAffordTech's resource
// overwritten), as for a number out of range.
char PlayerTechTree::startResearch(short tech, char pay, short *reason, int building)
{
    float factor = m_player->m_attributes[85];
    if (tech < 0 || tech >= m_count) {
        if (reason != NULL)
            *reason = -1;
        return 0;
    }
    Tech *data = &m_worldTree->m_techs[tech];
    if (building > -1 && data->m_researchLocation > -1 && data->m_researchLocation != building)
        return 0;
    if ((unsigned short)(tech - 101) <= 2)
        factor = 0.0f;
    if (tech == 408) {
        int villagers = m_player->getEnemyVillagerCount();
        if (villagers < 1)
            villagers = 1;
        else if (villagers > 150)
            villagers = 150;
        if (factor <= 0.0f)
            factor = 1.0f;
        factor = factor * (float)villagers;
        if (0.0f < m_player->m_attributes[197])
            factor = factor / 2.0f;
    }
    if (!canAffordTech(tech, reason, 0, 0)) {
        if (reason != NULL)
            *reason = -1;
        return 0;
    }
    if (pay) {
        for (int i = 0; i < 3; i++) {
            int type = data->m_costTypes[i];
            if (type >= 0 && data->m_costPaid[i]) {
                float cost = (float)(m_techs[tech].m_costModifiers[i] + data->m_costAmounts[i]);
                if (0.0f < factor)
                    cost = (float)(short)(int)(cost * factor);
                float held = m_player->m_attributes[type];
                if (cost > held) {
                    m_player->m_attributes[3] = m_player->m_attributes[3] - (cost - held);
                    m_player->m_attributes[type] = 0.0f;
                } else {
                    m_player->m_attributes[type] = held - cost;
                }
            }
        }
        m_techs[tech].m_state = 2;
    }
    return 1;
}

// 0x84e670
void PlayerTechTree::getTechCost(short tech, short *type1, short *amount1, short *type2, short *amount2,
                                 short *type3, short *amount3)
{
    float multiplier = m_player->m_attributes[85];
    if ((unsigned short)(tech - 0x65) <= 2)
        multiplier = 0.0f;
    if (tech == 0x198) {
        int count = m_player->getEnemyVillagerCount();
        if (count < 1)
            count = 1;
        else if (count > 150)
            count = 150;
        if (multiplier <= 0.0f)
            multiplier = 1.0f;
        multiplier = multiplier * (float)count;
        if (m_player->m_attributes[197] > 0.0f)
            multiplier = multiplier / 2.0f;
    }
    *type1 = -1;
    *amount1 = 0;
    *type2 = -1;
    *amount2 = 0;
    *type3 = -1;
    *amount3 = 0;
    if (tech >= 0 && tech < m_count) {
        Tech *worldTech = &m_worldTree->m_techs[tech];
        if (worldTech->m_costPaid[0] && (*type1 = worldTech->m_costTypes[0]) >= 0) {
            short amount = m_techs[tech].m_costModifiers[0] + worldTech->m_costAmounts[0];
            *amount1 = amount;
            if (multiplier > 0.0f)
                *amount1 = (short)(int)((float)amount * multiplier);
        }
        if (worldTech->m_costPaid[1] && (*type2 = worldTech->m_costTypes[1]) >= 0) {
            short amount = m_techs[tech].m_costModifiers[1] + worldTech->m_costAmounts[1];
            *amount2 = amount;
            if (multiplier > 0.0f)
                *amount2 = (short)(int)((float)amount * multiplier);
        }
        if (worldTech->m_costPaid[2] && (*type3 = worldTech->m_costTypes[2]) >= 0) {
            short amount = m_techs[tech].m_costModifiers[2] + worldTech->m_costAmounts[2];
            *amount3 = amount;
            if (multiplier > 0.0f)
                *amount3 = (short)(int)((float)amount * multiplier);
        }
        if (*amount1 <= 0)
            *type1 = -1;
        if (*amount2 <= 0)
            *type2 = -1;
        if (*amount3 <= 0)
            *type3 = -1;
    }
}

// 0x84e870
void TechTree::getTechCost(short tech, short *type1, short *amount1, short *type2, short *amount2, short *type3,
                           short *amount3)
{
    *type1 = -1;
    *amount1 = 0;
    *type2 = -1;
    *amount2 = 0;
    *type3 = -1;
    *amount3 = 0;
    if (tech >= 0 && tech < m_count) {
        Tech *data = &m_techs[tech];
        if (data->m_costPaid[0] && (*type1 = data->m_costTypes[0]) >= 0)
            *amount1 = data->m_costAmounts[0];
        if (data->m_costPaid[1] && (*type2 = data->m_costTypes[1]) >= 0)
            *amount2 = data->m_costAmounts[1];
        if (data->m_costPaid[2] && (*type3 = data->m_costTypes[2]) >= 0)
            *amount3 = data->m_costAmounts[2];
        if (*amount1 <= 0)
            *type1 = -1;
        if (*amount2 <= 0)
            *type2 = -1;
        if (*amount3 <= 0)
            *type3 = -1;
    }
}

// 0x84e950
bool PlayerTechTree::clearStates()
{
    for (int i = 0; i < m_count; i++)
        m_techs[i].m_state = 0;
    return true;
}

// 0x84e980
bool PlayerTechTree::resetTechState(short tech)
{
    if (tech >= 0 && tech < m_count && m_techs[tech].m_state >= 1) {
        m_techs[tech].m_state = 0;
        setFirstStates();
        return true;
    }
    return false;
}
