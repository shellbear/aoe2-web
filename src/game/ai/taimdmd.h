// taimdmd.h: the computer player's AI (TribeMainDecisionAIModule, by RTTI):
// the main decision module, which holds every other module of the player's
// AI and runs them. WorldPlayer's constructor makes one for a computer
// player on the host (its +0x1b24).
//
// Original path: game/ai/taimdmd.cpp (source anchor 0x516c80); the header's
// name follows. The class names are from RTTI; every other name is ours.
// The modules it holds have their own headers, which give their
// files.

#pragma once

#include "game/ai/aidipmd.h"
#include "game/ai/aiemomd.h"
#include "game/ai/aimdmd.h"
#include "game/ai/aitrdmd.h"
#include "game/ai/taibldmd.h"
#include "game/ai/taiconmd.h"
#include "game/ai/taiinfmd.h"
#include "game/ai/tairesmd.h"
#include "game/ai/taistrmd.h"
#include "game/ai/taitacmd.h"

class RGE_Static_Object;
class WorldPlayer;

// The game's main decision AI. 0x908c bytes; 23 slots (0x9bdf8c).
class TribeMainDecisionAIModule : public MainDecisionAIModule {
public:
    // The AI of a player of an index, with its script's name.
    // A saved game's: the base's and each module's loads in the order they
    // are held, the modules told of it and of the player (as a new game's
    // are), then what the save (slot 15) writes after the modules.
    TribeMainDecisionAIModule(int player, const char *script, WorldPlayer *worldPlayer, Result *result,
                              Stream *stream);  // 0x514ae0
    TribeMainDecisionAIModule(int unk, int player, const char *script, WorldPlayer *worldPlayer);   // 0x5153a0
    virtual ~TribeMainDecisionAIModule();       // slot 0, 0x5158d0 (deleting), 0x5157f0
    // Slot 2: every module's slot 2 in turn, then AIModule's.
    void vfunc_2(int unk) override;             // slot 2, 0x516ba0
    // Slot 12, the update, every pass: at the first pass of a game the
    // diplomacy logged, the strategy run and the starting resources the
    // strategic numbers 138 to 141 give; the strategy every 20th pass (the
    // players staggered by their index); the information each pass; once
    // after 10 seconds the computer players' alliances (one computer picks:
    // some allied computers made to give tribute, the relations set); the
    // strategic number 217's war on the first human; the tactical AI on
    // the pass of its player's turn.
    int update(int unk) override;             // slot 12, 0x516c80
    Result save(Stream *stream) override;       // slot 15 (the save), 0x516360
    // Slots 16 and 17: the tactical and information AIs (and the build AI,
    // of an object that goes) are told first.
    int addObject(RGE_Static_Object *object) override;  // slot 16, 0x515900
    int removeObject(int id) override;          // slot 17, 0x516320
    int getStrategicNumber(int unk) override;             // slot 18, 0x515df0: the tactical AI's
    // Slot 19: the class of object an action of an id is for (4 for the
    // actions 602, 605, 609, 613 and 632, 3 for 619 and 620), else the
    // base's (an error logged, -1).
    int getActionTargetClass(int unk) override;             // slot 19, 0x515f70
    // Slot 20: whether the object of an id is of the class slot 19 gives
    // for the second number.
    int isOfActionTargetClass(int id, int unk) override;     // slot 20, 0x515940
    int getKnownNonWallBuildingCount(int unk) override;             // slot 21, 0x515de0: the information AI's
    int getKnownBuildingCount(int unk) override;             // slot 22, 0x515dd0: the information AI's

    // 0x517560: each of its objects given to the build AI (as not being
    // set up), the town's place set at each in turn; with no town centre
    // (0x6d) among them, at the first object instead when that is a
    // civilian (class 4). The world player's 0x742b50 calls it once the
    // script is set.
    void placeTown();

    // A building told to train or research kept as the last used for its
    // kind (+0x9064).
    void setLastBuilding(RGE_Static_Object *building);  // 0x516b70
    // The information AI's 0x503020 and 0x503060 ask it: a finished
    // building of the player of a type to research or train at, taken in
    // turn, NULL for none (the name is kept while the callers are).
    RGE_Static_Object *findAvailableBuilding(int type);      // 0x5159f0
    // The building last used for a kind (+0x9064), NULL for none; a
    // building type's kind (1 to 9, 0 for none).
    RGE_Static_Object *getLastBuilding(int kind);   // 0x515da0
    // 0x515980 (a computer player's notification): the tactical AI's
    // detask.
    void detask(int id);
    // 0x516c50 (a computer player's notification): a tribute of a
    // resource (0 food to 3 gold) from a player (from 1) counted in the
    // information AI's two tables (+0x910 in all, +0x990 since the AI
    // last cleared it).
    void addTribute(int player, int resource, int amount);
    int getBuildingKind(int type);                  // 0x515e00
    // Whether the object of an id is one that can be moved out of the way:
    // not of the classes 3, 5, 7, 8, 14 to 16, 27 or 30 to 33 (the build
    // AI's buildFailed).
    int isMovable(int id);                          // 0x515f00
    // A message from a player (WorldPlayer's slot 14 passes it on): 0 the
    // whole map explored (the information AI); 1 a tribute asked of an
    // amount of an attribute, sent with the fee (attribute 46) when it has
    // a market (0x54); 2 and 3 an ally's call to attack a player at a
    // place (the tactical AI's helpAttack); 6 a relation with a player
    // (value2: 0 enemy, 1 neutral, 2 allied; the feelings set, the
    // relation asked, and for an ally the game command 5 sent); 7 a
    // tribute's amount kept (unk_0x9018[9]) and the strategic number 217
    // set; 8 attack-now; 9 a building added to the build AI (still 0).
    // 1 when handled.
    int processMessage(int from, int kind, int value1, int value2, int value3);    // 0x515fe0

    TribeBuildAIModule m_buildAI;               // +0x108
    TribeConstructionAIModule m_constructionAI; // +0x2254
    DiplomacyAIModule m_diplomacyAI;            // +0x2474
    EmotionalAIModule m_emotionalAI;            // +0x25c8
    TribeInformationAIModule m_informationAI;   // +0x2788
    TribeResourceAIModule m_resourceAI;         // +0x60d8
    TribeStrategyAIModule m_strategyAI;         // +0x61d0
    TribeTacticalAIModule m_tacticalAI;         // +0x69a4
    TradeAIModule m_tradeAI;                    // +0x8f14
    WorldPlayer *m_player2;                     // +0x9008
    int m_isFirstPass;                             // +0x900c, 1
    int unk_0x9010;                             // +0x9010, 1
    // Counts the passes to the strategy's next run (20); it starts at the
    // player's index, so that the players run theirs on different passes.
    int m_strategyCountdown;                    // +0x9014
    // [1] the world's time of the tactical AI's last run, [8] whether the
    // alliances were set (after 10 s), [9] the 0x515fe0 message 7's value.
    int unk_0x9018[10];                         // +0x9018
    int unk_0x9040[9];                          // +0x9040
    int m_lastBuildings[10];                         // +0x9064, -1
};

// The game's AI history log is on (the command line's; 0xaeefc4).
extern int DAT_00aeefc4;

#if AOE2_LAYOUT_CHECKS
#include <stddef.h>
static_assert(offsetof(TribeMainDecisionAIModule, m_buildAI) == 0x108, "");
static_assert(offsetof(TribeMainDecisionAIModule, m_constructionAI) == 0x2254, "");
static_assert(offsetof(TribeMainDecisionAIModule, m_diplomacyAI) == 0x2474, "");
static_assert(offsetof(TribeMainDecisionAIModule, m_emotionalAI) == 0x25c8, "");
static_assert(offsetof(TribeMainDecisionAIModule, m_informationAI) == 0x2788, "");
static_assert(offsetof(TribeMainDecisionAIModule, m_resourceAI) == 0x60d8, "");
static_assert(offsetof(TribeMainDecisionAIModule, m_strategyAI) == 0x61d0, "");
static_assert(offsetof(TribeMainDecisionAIModule, m_tacticalAI) == 0x69a4, "");
static_assert(offsetof(TribeMainDecisionAIModule, m_tradeAI) == 0x8f14, "");
static_assert(offsetof(TribeMainDecisionAIModule, m_player2) == 0x9008, "");
static_assert(sizeof(TribeMainDecisionAIModule) == 0x908c, "");
#endif
