// aiexpertengine.cpp: the AI's rule engine (aiexpertengine.h).
//
// Original path: not known (provisional). The file runs from 0x4d0fc0
// to 0x4d3060 (aiexpert.cpp's AIExpert follows). Written: the constructor, the
// destructor, the tables' additions and the facts' update the world's
// createAi reaches, a player's tables (0x4d1f70), the script reader's additions (a rule's name,
// a rule and a text: 0x4d2170 to 0x4d2350), disable-self's 0x4d23c0, disable-rule's and enable-rule's 0x4d23e0 and 0x4d2440, and a pass of a player's
// rules (0x4d24d0 to 0x4d2800), the save (0x4d2810) and the constructor that
// reads the engine from a saved game (0x4d11f0), and a player's tables
// emptied (0x4d1df0). The rest, to 0x4d3040, is not reconstructed yet.

#include "game/ai/aiexpertengine.h"

#include "ucs2utf8.h"

#include <stdlib.h>
#include <string.h>

#include "engine/strings/strings.h"
#include "game/ai/airule.h"
#include "game/baseworld.h"
#include "engine/serialize/stream.h"

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x4d0fc0
AIExpertEngine::AIExpertEngine(short maxRules, short maxFacts, short maxActions, short maxPlayers)
{
    m_maxPlayers = maxPlayers;
    m_maxRules = maxRules;
    m_ruleCount = 0;
    m_currentRule = NULL;
    m_currentPlayer = NULL;
    m_currentBuffer = NULL;
    m_rules = new char *[maxRules];
    m_maxFacts = maxFacts;
    m_factCount = 0;
    m_facts = new AIFact[maxFacts];
    m_maxActions = maxActions;
    m_actionCount = 0;
    m_actions = new AIAction[maxActions];
    m_players = new AIPlayerRules[m_maxPlayers];
    for (int i = 0; i < m_maxPlayers; i++) {
        m_players[i].m_inUse = 0;
        m_players[i].m_index = -1;
        m_players[i].m_maxRules = 0;
        m_players[i].m_ruleCount = 0;
        m_players[i].m_rules = NULL;
    }
    m_playerBuffers = new AIPlayerBuffer[m_maxPlayers];
    for (int i = 0; i < m_maxPlayers; i++) {
        m_playerBuffers[i].m_nameRoom = 0;
        m_playerBuffers[i].m_nameCount = 0;
        m_playerBuffers[i].m_firstRules = NULL;
    }
    m_jump = 0;
}

// 0x4d11f0
// What save wrote, read back: the counts (the table pointers read with
// them are replaced), each rule's text, the facts' and actions' room (made
// empty), each player's rules record and, for a loaded player, its rules
// (0x310 bytes each from 12.0, 400 before), then each player's buffer with
// its values (the rest of its room -1). TODO(decomp): a player's rules are
// made at its +0x8's count and read at its +0xa's.
// 0.934 (the version test is in the executable's sense,
// `version < 12.0f` for the old size: a version that is not a number reads
// the new one, as there): the reads, sizes, version test, allocations and
// stores match in order; the executable tests each read's failure on the returned
// temporary before the assignment's release, and its frame is 8 bytes
// larger (layout). Lever el: the two loops' bounds are read once
// (the reads change neither count).
AIExpertEngine::AIExpertEngine(Result *result, Stream *stream)
{
    *result = stream->Read(&m_maxRules, 8);
    if (result->failure)
        return;
    m_rules = new char *[m_maxRules];
    for (int i = 0; i < m_ruleCount; i++) {
        unsigned int length;
        *result = stream->Read(&length, 4);
        if (result->failure)
            return;
        m_rules[i] = static_cast<char *>(malloc(length + 1));
        *result = stream->Read(m_rules[i], length);
        if (result->failure)
            return;
        m_rules[i][length] = 0;
    }
    *result = stream->Read(&m_maxFacts, 2);
    if (result->failure)
        return;
    m_factCount = 0;
    m_facts = new AIFact[m_maxFacts];
    *result = stream->Read(&m_maxActions, 2);
    if (result->failure)
        return;
    m_actionCount = 0;
    m_actions = new AIAction[m_maxActions];
    *result = stream->Read(&m_maxPlayers, 2);
    if (result->failure)
        return;
    m_players = new AIPlayerRules[m_maxPlayers];
    for (int i = 0; i < m_maxPlayers; i++) {
        AIPlayerRules *player = &m_players[i];
        *result = stream->Read(player, 0x10);
        if (result->failure)
            return;
        if (player->m_inUse == 0) {
            player->m_rules = NULL;
        } else {
            player->m_rules = new AIRule[player->m_maxRules];
            for (int j = 0, jCount = player->m_ruleCount; j < jCount; j++) {
                if (g_readVersion < 12.0f)
                    *result = stream->Read(&player->m_rules[j], 400);
                else
                    *result = stream->Read(&player->m_rules[j], 0x310);
                if (result->failure)
                    return;
            }
        }
    }
    m_playerBuffers = new AIPlayerBuffer[m_maxPlayers];
    for (int i = 0; i < m_maxPlayers; i++) {
        AIPlayerBuffer *buffer = &m_playerBuffers[i];
        *result = stream->Read(buffer, 8);
        if (result->failure)
            return;
        if (m_players[i].m_inUse == 0) {
            buffer->m_firstRules = NULL;
        } else {
            buffer->m_firstRules = new short[buffer->m_nameRoom];
            *result = stream->Read(buffer->m_firstRules, buffer->m_nameCount * 2);
            if (result->failure)
                return;
            for (int j = buffer->m_nameCount, jCount = buffer->m_nameRoom; j < jCount; j++)
                buffer->m_firstRules[j] = -1;
        }
    }
    m_currentRule = NULL;
    m_currentPlayer = NULL;
    m_currentBuffer = NULL;
    m_jump = 0;
}

// 0x4d1c10, 0x4d1dc0 (deleting)
AIExpertEngine::~AIExpertEngine()
{
    for (int i = 0; i < m_ruleCount; i++)
        free(m_rules[i]);
    if (m_rules != NULL)
        delete[] m_rules;
    if (m_facts != NULL)
        delete[] m_facts;
    if (m_actions != NULL)
        delete[] m_actions;
    for (int i = 0; i < m_maxPlayers; i++) {
        if (m_players[i].m_inUse != 0 && m_players[i].m_rules != NULL)
            delete[] m_players[i].m_rules;
    }
    for (int i = 0; i < m_maxPlayers; i++) {
        if (m_players[i].m_inUse != 0 && m_playerBuffers[i].m_firstRules != NULL)
            delete[] (char *)m_playerBuffers[i].m_firstRules;
    }
    if (m_playerBuffers != NULL)
        delete[] m_playerBuffers;
    if (m_players != NULL)
        delete[] m_players;
    m_currentRule = NULL;
    m_currentPlayer = NULL;
    m_currentBuffer = NULL;
}

// 0x4d1df0
int AIExpertEngine::resetPlayer(int player)
{
    if (!hasPlayer(player))
        return 0;
    AIPlayerRules *rules = &m_players[player];
    if (rules->m_rules != NULL)
        delete[] rules->m_rules;
    rules->m_ruleCount = 0;
    rules->m_rules = new AIRule[rules->m_maxRules];
    AIPlayerBuffer *buffer = &m_playerBuffers[player];
    if (buffer->m_firstRules != NULL)
        delete[] (char *)buffer->m_firstRules;
    buffer->m_nameRoom = 100;
    buffer->m_nameCount = 0;
    buffer->m_firstRules = new short[100];
    for (int j = 0; j < 100; j++)
        buffer->m_firstRules[j] = -1;
    return 1;
}

// 0x4d1f70
int AIExpertEngine::addPlayer(short maxRules)
{
    for (int i = 0; i < m_maxPlayers; i++) {
        if (m_players[i].m_inUse == 0) {
            AIPlayerRules *player = &m_players[i];
            player->m_maxRules = maxRules;
            player->m_ruleCount = 0;
            player->m_inUse = 1;
            player->m_index = i;
            player->m_rules = new AIRule[maxRules];
            AIPlayerBuffer *buffer = &m_playerBuffers[i];
            buffer->m_nameRoom = 100;
            buffer->m_nameCount = 0;
            buffer->m_firstRules = new short[100];
            for (int j = 0; j < 100; j++)
                buffer->m_firstRules[j] = -1;
            return player->m_index;
        }
    }
    return -1;
}

// 0x4d20d0
int AIExpertEngine::addAction(char argumentCount, AIActionFunction function)
{
    if (m_actionCount >= m_maxActions)
        return -1;
    m_actions[m_actionCount].set(argumentCount, function, 0, 0, 0, 0);
    return m_actionCount++;
}

// 0x4d2120
int AIExpertEngine::addFact(int kind, char argumentCount, AIFactFunction function)
{
    if (m_factCount >= m_maxFacts)
        return -1;
    m_facts[m_factCount].set(kind, argumentCount, function, 0, 0, 0, 0);
    return m_factCount++;
}

// 0x4d2170
int AIExpertEngine::addRuleName(int player)
{
    if (!hasPlayer(player))
        return -1;
    AIPlayerBuffer *buffer = &m_playerBuffers[player];
    if (buffer->m_nameCount >= buffer->m_nameRoom) {
        short *old = buffer->m_firstRules;
        buffer->m_nameRoom += 100;
        if (buffer->m_nameRoom > 2000)
            return -1;
        buffer->m_firstRules = new short[buffer->m_nameRoom];
        memcpy_s(buffer->m_firstRules, buffer->m_nameRoom * 2, old, buffer->m_nameCount * 2);
        for (int i = buffer->m_nameCount; i < buffer->m_nameRoom; i++)
            buffer->m_firstRules[i] = -1;
        delete[] old;
    }
    return buffer->m_nameCount++;
}

// 0x4d2290
int AIExpertEngine::addRule(int player, int name, const AIRule *rule)
{
    AIPlayerRules *rules = &m_players[player];
    if (rules->m_ruleCount >= rules->m_maxRules)
        return -1;
    rules->m_rules[rules->m_ruleCount] = *rule;
    rules->m_rules[rules->m_ruleCount].unk_0x0 = 1;
    rules->m_rules[rules->m_ruleCount].m_index = rules->m_ruleCount;
    if (name != -1) {
        short *first = &m_playerBuffers[player].m_firstRules[name];
        rules->m_rules[rules->m_ruleCount].m_nextRuleOfName = *first;
        *first = rules->m_ruleCount;
    }
    return rules->m_ruleCount++;
}

// 0x4d2350
int AIExpertEngine::addString(const char *text)
{
    if (m_ruleCount >= m_maxRules)
        return -1;
    size_t size = strlen(text) + 1;
    m_rules[m_ruleCount] = (char *)malloc(size);
    CopyText(m_rules[m_ruleCount], size, text);
    return m_ruleCount++;
}

// 0x4d23c0
int AIExpertEngine::disableCurrentRule()
{
    if (m_currentRule == NULL)
        return 0;
    m_currentRule->m_enabled = 0;
    return 1;
}

// 0x4d23e0
int AIExpertEngine::disableRuleName(int name)
{
    AIPlayerBuffer *names = m_currentBuffer;
    if (names == NULL || name < 0 || name >= names->m_nameCount)
        return 0;
    int rule = names->m_firstRules[name];
    if (rule != -1) {
        do {
            m_currentPlayer->m_rules[rule].m_enabled = 0;
            rule = m_currentPlayer->m_rules[rule].m_nextRuleOfName;
        } while (rule != -1);
    }
    return 1;
}

// 0x4d2440
int AIExpertEngine::enableRuleName(int name)
{
    AIPlayerBuffer *names = m_currentBuffer;
    if (names == NULL || name < 0 || name >= names->m_nameCount)
        return 0;
    int rule = names->m_firstRules[name];
    if (rule != -1) {
        do {
            m_currentPlayer->m_rules[rule].m_enabled = 1;
            rule = m_currentPlayer->m_rules[rule].m_nextRuleOfName;
        } while (rule != -1);
    }
    return 1;
}

// 0x4d24a0
void AIExpertEngine::updateFacts()
{
    for (int i = 0; i < m_factCount; i++)
        m_facts[i].update(i);
}

// 0x4d24d0
int AIExpertEngine::runRule(AIRule *rule)
{
    int index = 0;
    while (index < rule->m_factCount) {
        if (!evaluate(rule, &index))
            return 0;
    }
    for (index = rule->m_factCount; index < rule->m_itemCount; index++) {
        AIRuleItem &item = rule->m_items[index];
        m_actions[item.m_symbol].execute(item.m_argument1, item.m_argument2, item.m_argument3, item.m_argument4);
    }
    return 1;
}

// 0x4d2580
int AIExpertEngine::getCurrentRuleId()
{
    if (m_currentRule == NULL)
        return -1;
    return m_currentRule->m_index;
}

// 0x4d2590
const char *AIExpertEngine::getString(int index)
{
    if (index >= 0 && index < m_ruleCount)
        return m_rules[index];
    return "";
}

// 0x4d25c0
int AIExpertEngine::hasPlayer(int player)
{
    if (player >= 0 && player < m_maxPlayers && m_players[player].m_inUse != 0)
        return 1;
    return 0;
}

// 0x4d25f0
int AIExpertEngine::evaluate(AIRule *rule, int *index)
{
    AIRuleItem *item = &rule->m_items[*index];
    (*index)++;
    if (item->m_kind == 3)
        return m_facts[item->m_symbol].evaluate(item->m_argument1, item->m_argument2, item->m_argument3,
                                                item->m_argument4);
    short op = item->m_symbol;
    int first = evaluate(rule, index);
    if (op == 0)
        return first == 0;
    int second = evaluate(rule, index);
    switch (item->m_symbol) {
    case 1: // and
        if (first != 0 && second != 0)
            return 1;
        break;
    case 2: // xor
        if (first != 0 && second == 0)
            return 1;
        if (first == 0 && second != 0)
            return 1;
        break;
    case 3: // or
        if (first != 0 || second != 0)
            return 1;
        break;
    case 4: // nor
        if (first == 0 && second == 0)
            return 1;
        break;
    case 5: // xnor
        if (first != 0 && second != 0)
            return 1;
        if (first == 0 && second == 0)
            return 1;
        break;
    case 6: // nand
        if (first == 0 || second == 0)
            return 1;
        break;
    }
    return 0;
}

// 0x4d2700
int AIExpertEngine::run(int player, AIRunCounts *counts)
{
    if (!hasPlayer(player))
        return 0;
    m_currentPlayer = &m_players[player];
    m_currentBuffer = &m_playerBuffers[player];
    for (int i = 0; i < m_factCount; i++)
        m_facts[i].reset();
    AIRunCounts result;
    result.m_rules = m_currentPlayer->m_ruleCount;
    result.m_fired = 0;
    for (int i = 0; i < m_currentPlayer->m_ruleCount; i++) {
        AIRule *rule = &m_currentPlayer->m_rules[i];
        if (rule->m_enabled == 0)
            continue;
        m_currentRule = rule;
        if (runRule(rule))
            result.m_fired++;
        if (m_jump > 0) {
            i += m_jump;
            m_jump = 0;
        } else if (m_jump < 0) {
            i = Max(0, i - m_jump);
            m_jump = 0;
        }
    }
    if (counts != NULL)
        *counts = result;
    m_currentRule = NULL;
    m_currentPlayer = NULL;
    m_currentBuffer = NULL;
    return 1;
}

// 0x4d2810
// The engine's part of a saved game: its counts and table pointers as they
// are (8 bytes from +0x4), each rule's text (its length, then its
// characters without the end), the facts' and actions' room, then each
// player's rules record and, for a loaded player, its rules, and each
// player's buffer with its values.
Result AIExpertEngine::save(Stream *outfile)
{
    RESULT_CHECK(outfile->Write(&m_maxRules, 8));
    for (int i = 0; i < m_ruleCount; i++) {
        int length = strlen(m_rules[i]);
        RESULT_CHECK(outfile->Write(&length, 4));
        RESULT_CHECK(outfile->Write(m_rules[i], length));
    }
    RESULT_CHECK(outfile->Write(&m_maxFacts, 2));
    RESULT_CHECK(outfile->Write(&m_maxActions, 2));
    RESULT_CHECK(outfile->Write(&m_maxPlayers, 2));
    for (int i = 0; i < m_maxPlayers; i++) {
        AIPlayerRules *player = &m_players[i];
        RESULT_CHECK(outfile->Write(player, 0x10));
        if (player->m_inUse != 0 && player->m_rules != NULL) {
            for (int j = 0; j < player->m_ruleCount; j++)
                RESULT_CHECK(outfile->Write(&player->m_rules[j], 0x310));
        }
    }
    for (int i = 0; i < m_maxPlayers; i++) {
        AIPlayerBuffer *buffer = &m_playerBuffers[i];
        RESULT_CHECK(outfile->Write(buffer, 8));
        if (m_players[i].m_inUse != 0 && buffer->m_firstRules != NULL)
            RESULT_CHECK(outfile->Write(buffer->m_firstRules, buffer->m_nameCount * 2));
    }
    return Result();
}
