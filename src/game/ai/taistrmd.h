// taistrmd.h: the game's strategy AI (TribeStrategyAIModule, by RTTI), and
// the rules it plays to win by (VictoryConditionRuleSystem, by RTTI).
//
// Original path: not known; game/ai/taistrmd.h is provisional (the code,
// 0x517b00 to 0x51c5d0, follows the resource AI's in the order of the AI
// files' names). The class names are from RTTI; every other name is ours.

#pragma once

#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/ai/aistrmd.h"
#include "game/ai/managedarray.h"

class AIExpert;
class WorldPlayer;
class DlcOptions;
class TribeMainDecisionAIModule;

// The strategy AI's numbers (300 of them, -1 where the constructor gives
// none). 0x4b4 bytes; one slot (0x9be11c).
class VictoryConditionRuleSystem {
public:
    // The defaults, and the 256th from the scenario's rules when they give
    // one (their value 0).
    VictoryConditionRuleSystem();               // 0x518bc0
    virtual ~VictoryConditionRuleSystem();      // slot 0, 0x519500 (deleting), 0x5194c0

    int m_values[300];                          // +0x4

    // TODO(decomp): the strategy's update asks this of a condition (the
    // player and the first of its +0x154 list) and acts on 1; the call is to
    // the linker's one body for functions of two arguments returning 0
    // (0x4773c0), so it never does. What the source called is not known.
    int FUN_004773c0(WorldPlayer *player, int condition);
    // -2 for the condition types 1, 2, 12 to 14, 16 to 18 and 21 to 49, 0
    // for the others (the strategy's update applies a type's numbers on -1,
    // which this never gives).
    int getTypeState(WorldPlayer *player, int type);    // 0x5196f0
    // A condition type's strategic numbers set in the player's tactical
    // AI from these values; 1, or 0 for none.
    int setTypeNumbers(WorldPlayer *player, int victoryType, int type);  // 0x519760
};

// 0x7d4 bytes; 16 slots (0x9be124).
class TribeStrategyAIModule : public StrategyAIModule {
public:
    // A saved game's: what the save (slot 15) writes; +0x630 from 1.5 on,
    // the symbol table's entry from 9.71 on; the last pass's counts and the
    // script error cleared.
    TribeStrategyAIModule(int player, Result *result, Stream *stream);    // 0x518210
    TribeStrategyAIModule(int unused, int player);  // 0x5189b0
    virtual ~TribeStrategyAIModule();           // slot 0, 0x5194d0 (deleting), 0x519420
    int update(int unk) override;             // slot 12, 0x51bf00
    virtual Result save(Stream *stream);        // slot 15 (the save), 0x51ad60

    // The main AI, and a symbol table of the computer players' shared AI
    // (the world's) when there is one; `loading` (a saved game's) keeps the
    // one it has.
    // The script's file (m_scriptFile) set; 1. The world player's 0x742b50
    // gives it before the script is read.
    int setScriptFile(const String &file);      // 0x51b500
    void setMainAI(TribeMainDecisionAIModule *mainAI, int loading);   // 0x51b520
    // The victory type set, and its condition types listed (+0x140: 1, 2,
    // 12 to 14, 16 to 18, 21 to 49); each the rules judge (-2) is set up
    // for the type (setTypeNumbers), and kept waiting (+0x154) when that
    // gives 1, else met (+0x168).
    void setVictoryType(int victoryType);       // 0x51b570
    // The player's script read for the content a game may use (its files
    // found in the AI's storage point); on an error, "Player %d AI Script
    // Error" put in front of the result's lines, the expert told, and the
    // error kept to be shown (m_scriptError).
    Result loadScript(const DlcOptions *dlcOptions);    // 0x51aaf0

    TribeMainDecisionAIModule *m_mainAI;        // +0xf0
    int m_victoryType;                          // +0xf4, the type of the player's first victory point (-1 none yet)
    String m_scriptFile;                        // +0xf8, the game's first script's file
    int m_victoryTargetId;                              // +0x104, -1
    int m_victoryTargetMasterId;                              // +0x108, -1
    int m_victoryObjectId;                              // +0x10c, -1
    int m_victoryObjectMasterId;                              // +0x110, -1
    float m_victoryX1;                            // +0x114, -1
    float m_victoryY1;                            // +0x118, -1
    float unk_0x11c;                            // +0x11c, -1
    int unk_0x120;                              // +0x120
    float m_victoryX2;                            // +0x124, -1
    float m_victoryY2;                            // +0x128, -1
    float unk_0x12c;                            // +0x12c, -1
    int unk_0x130;                              // +0x130
    int m_victoryAttribute;                              // +0x134, -1
    int m_victoryAmount;                              // +0x138, -1
    int unk_0x13c;                              // +0x13c
    ManagedArray<int> m_conditionTypes;                // +0x140
    ManagedArray<int> m_waitingConditions;                // +0x154
    ManagedArray<int> m_metConditions;                // +0x168
    VictoryConditionRuleSystem m_victoryRules;  // +0x17c
    int unk_0x630;                              // +0x630
    AIExpert *m_expert;                         // +0x634, the world's
    int m_expertPlayer;                              // +0x638, the expert's symbol table's entry
    int m_lastRunCounts;                              // +0x63c, the last pass's AIRunCounts
    int m_lastRunTime;                              // +0x640, the last pass's time (ms)
    int m_scriptError;                          // +0x644, a script error to show (once)
    // +0x648 to +0x7d4: an AIErrorInfo (aiexpert.h), which loadScript
    // hands the expert. TODO(decomp): one member of that type.
    char m_errorFile[0x104];                    // +0x648, the script's file of the error
    int m_errorLine;                            // +0x74c, its line, -1 none
    char m_errorDetail[0x80];                   // +0x750, what the error names
    int m_errorCode;                            // +0x7d0, 22 (AIExpert's error texts)
};

#if AOE2_LAYOUT_CHECKS
#include <stddef.h>
static_assert(sizeof(VictoryConditionRuleSystem) == 0x4b4, "");
static_assert(offsetof(TribeStrategyAIModule, m_scriptFile) == 0xf8, "");
static_assert(offsetof(TribeStrategyAIModule, m_conditionTypes) == 0x140, "");
static_assert(offsetof(TribeStrategyAIModule, m_victoryRules) == 0x17c, "");
static_assert(offsetof(TribeStrategyAIModule, m_expert) == 0x634, "");
static_assert(offsetof(TribeStrategyAIModule, m_errorDetail) == 0x750, "");
static_assert(sizeof(TribeStrategyAIModule) == 0x7d4, "");
#endif
