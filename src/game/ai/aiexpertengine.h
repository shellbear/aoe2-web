// aiexpertengine.h: the AI's rule engine (AIExpertEngine, by RTTI): the
// tables of the rules, facts and actions the scripts use, and each player's
// rules. AIExpert (aiexpert.h) derives from it and reads the scripts.
//
// Original path: not known; game/ai/aiexpertengine.h is provisional (its
// code, 0x4d0fc0 to 0x4d3060, lies in front of aiexpert.cpp's). The class
// name is from RTTI; every other name is ours.

#pragma once

#include "game/ai/aiaction.h"
#include "game/ai/aifact.h"
#include "engine/result.h"

class Stream;

class AIRule;

// A player's rules. 0x10 bytes; set by the engine's constructor.
struct AIPlayerRules {
    int m_inUse;            // +0x0, the rules are loaded when not 0
    int m_index;            // +0x4, -1
    short m_maxRules;          // +0x8
    short m_ruleCount;      // +0xa
    AIRule *m_rules;        // +0xc, an array (new[])
};

// What a pass of a player's rules did (two shorts the strategy AI keeps
// as one int, its +0x63c): the player's rules, and those that fired.
struct AIRunCounts {
    short m_rules;          // +0x0
    short m_fired;          // +0x2
};

// 8 bytes a player; its buffer is the player's (new[]).
struct AIPlayerBuffer {
    short m_nameRoom;          // +0x0
    short m_nameCount;          // +0x2
    short *m_firstRules;         // +0x4, 100 values (addPlayer)
};

class AIExpertEngine {
public:
    // The engine of a number of rules, facts, actions and players (the
    // world's four shorts at +0x2b0).
    AIExpertEngine(short maxRules, short maxFacts, short maxActions, short maxPlayers);    // 0x4d0fc0
    // 0x4d11f0: the engine read back from a saved game, what save writes
    // (AIExpert's stream constructor).
    AIExpertEngine(Result *result, class Stream *stream);
    virtual ~AIExpertEngine();      // slot 0, 0x4d1dc0 (deleting), 0x4d1c10
    // 0x4d2810: the engine's part of a saved game (AIExpert's save, 0x4d6000,
    // calls it).
    Result save(Stream *outfile);

    // 0x4d1df0: a player's tables emptied (AIExpert::resetPlayer): its rules
    // made again with the room it had, none read, and its 100 values -1
    // again; 0 for a player it does not have, else 1.
    int resetPlayer(int player);
    // A player's tables, in the first free entry: room for a number of
    // rules, and 100 values of -1. The entry, or -1 when there is none.
    int addPlayer(short maxRules);                                              // 0x4d1f70
    // The next action or fact: its index, or -1 when the table is full.
    int addAction(char argumentCount, AIActionFunction function);              // 0x4d20d0
    int addFact(int kind, char argumentCount, AIFactFunction function);        // 0x4d2120
    // 0x4d2170: a new name for a player's rules (its buffer grown by 100
    // names, at most 2000, the new ones -1): its index, or -1.
    int addRuleName(int player);
    // 0x4d2290: a rule added to a player's rules, enabled, with its index;
    // under a name (not -1) the rule is put first among that name's (its
    // +0xa the name's previous first). Its index, or -1 when they are full.
    int addRule(int player, int name, const AIRule *rule);
    // 0x4d2350: a copy of a text into the string table (m_rules); its
    // index, or -1 when the table is full.
    int addString(const char *text);
    // disable-self: the rule that runs is disabled; whether one runs.
    int disableCurrentRule();                                                   // 0x4d23c0
    // disable-rule and enable-rule: every rule of a name (of the player
    // whose pass runs) disabled or enabled; whether the name is one.
    int disableRuleName(int name);                                              // 0x4d23e0
    int enableRuleName(int name);                                               // 0x4d2440
    // Works the value of every fact out again (0x4d6190 on each).
    void updateFacts();                                                         // 0x4d24a0
    // A rule's facts tested (the items in prefix order, from the one at
    // `index`, which moves on past them): whether they hold. Each operator's
    // operands are all worked out, whatever the first gives.
    int evaluate(AIRule *rule, int *index);                                     // 0x4d25f0
    // The number of the rule that runs (its +0x8), -1 when none does.
    int getCurrentRuleId();                                                     // 0x4d2580
    // Runs a rule: when its facts hold, its actions in order; whether they
    // did.
    int runRule(AIRule *rule);                                                  // 0x4d24d0
    // A text of the string table by its index (the chat actions' texts),
    // "" out of range (0x4d2590).
    const char *getString(int index);
    // Whether a player's entry is in range and its rules loaded.
    int hasPlayer(int player);                                                  // 0x4d25c0
    // A pass of a player's rules: each fact of kind 2 forgotten, then each
    // enabled rule run in order, an action's jump (+0x34) moving the pass
    // on; how many ran and fired into `counts` (if given). 0 for a player
    // without rules.
    int run(int player, AIRunCounts *counts);                                   // 0x4d2700

    short m_maxRules;               // +0x4
    short m_ruleCount;              // +0x6
    char **m_rules;                 // +0x8, each malloc'd
    short m_maxFacts;               // +0xc
    short m_factCount;              // +0xe
    AIFact *m_facts;                // +0x10
    short m_maxActions;             // +0x14
    short m_actionCount;            // +0x16
    AIAction *m_actions;            // +0x18
    short m_maxPlayers;             // +0x1c
    AIPlayerRules *m_players;       // +0x20
    AIPlayerBuffer *m_playerBuffers;    // +0x24
    // While a pass runs: the rule, the player's rules and buffer (the
    // actions' functions reach them).
    AIRule *m_currentRule;          // +0x28
    AIPlayerRules *m_currentPlayer; // +0x2c
    AIPlayerBuffer *m_currentBuffer;    // +0x30
    // The rules a rule's action has the pass skip (forward when above 0),
    // cleared after each rule that sets it.
    short m_jump;                   // +0x34
};

#if AOE2_LAYOUT_CHECKS
#include <stddef.h>
static_assert(sizeof(AIPlayerRules) == 0x10, "");
static_assert(sizeof(AIPlayerBuffer) == 8, "");
static_assert(offsetof(AIExpertEngine, m_maxPlayers) == 0x1c, "");
static_assert(offsetof(AIExpertEngine, m_jump) == 0x34, "");
static_assert(sizeof(AIExpertEngine) == 0x38, "");
#endif
