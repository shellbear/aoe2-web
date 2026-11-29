// aidipmd.h: the diplomacy AI (DiplomacyAIModule, by RTTI): what a computer
// player thinks of each other player.
//
// Original path: not known; game/ai/aidipmd.h is provisional (the code,
// 0x4cf500 to 0x4d06d0, follows the construction AI's in the order of the
// AI files' names). The class name is from RTTI; every other name is ours.

#pragma once

#include "game/ai/aimodule.h"

class TribeMainDecisionAIModule;

// 0x154 bytes; 16 slots (0x9b5530).
class DiplomacyAIModule : public AIModule {
public:
    // A saved game's: each player's dislike, like and flag between two
    // markers; no player to fight (-1).
    DiplomacyAIModule(int player, Result *result, Stream *stream);    // 0x4cf500
    DiplomacyAIModule(int unused, int player);  // 0x4cf870
    virtual ~DiplomacyAIModule();               // slot 0, 0x4cf980 (deleting), 0x4cf920
    // Slot 12, the update: each other player it is allied with that does
    // not hold it an ally disliked one more; each it is not allied with
    // that holds it an ally liked one more. 1.
    int update(int unk) override;             // slot 12, 0x4d05f0
    virtual Result save(Stream *stream);        // slot 15 (the save), 0x4cffc0

    // 0x4d0440: the one body of this and the emotional, resource and trade
    // AIs' setters (the linker folded them).
    void setMainAI(TribeMainDecisionAIModule *mainAI);
    // Whether a player's dislike and like may take any value from 0 to 100
    // (otherwise the dislike stays from 50 and the like up to 48).
    void setUnbounded(int player, char unbounded);              // 0x4d0400
    // A player's dislike (kind 0) or like (kind 2) set, kept in its bounds.
    void setFeeling(int player, int kind, int value);            // 0x4d0450
    // 0x4cf9b0 (a computer player's notification): a player's dislike
    // (kind 0) or like (kind 2) changed by an amount, kept in its bounds.
    void changeFeeling(int player, int kind, int amount);
    // A player's dislike (0), like (2), or ambivalence (1: 100 less how far
    // each is from 49, not below 0); -1 for another kind or player.
    int getFeeling(int player, int kind);                         // 0x4d0540
    // Its relation with a player: allied (0; itself too), neutral (1),
    // enemy (3). A player number up to the world's count of players passes
    // the bound (the executable's).
    int isAlly(int player);                     // 0x4cfb80
    // Whether another player (of the world, not gaia) holds this one its
    // ally (the reverse of isAlly).
    int isAlliedBy(int player);                 // 0x4cfb20
    int isEnemy(int player);                    // 0x4cfc20
    int isNeutral(int player);                  // 0x4cfc70
    // Whether a player's feelings are unbounded (setUnbounded).
    int isUnbounded(int player);                // 0x4cfbd0
    // The player to fight (kept in +0x150; -1 for none): of the other
    // players that play (their +0x35 not 2), not allied nor neutral, and
    // (but a regicide's king holder, which counts five times) that the
    // main AI's slot 22 accepts, the one of the highest dislike, raised (or
    // with `raise` not 1 lowered) by its victory conditions' +0x1c over
    // the divisor when the divisor is above 1, and by 500 over the divisor
    // for the last one chosen. The strategic numbers 124, 128, 188 and 195
    // (the tactical AI's update).
    int chooseEnemy(int keep, int keepPlayer, int raise, int divisor);  // 0x4cfcc0
    // The player to fight chosen with the main AI's strategic numbers 124,
    // 128, 188 and 195 (the information AI's findBuildingPlace).
    int chooseEnemyByNumbers();                 // 0x4cfac0
    // The player it likes most, of the other players that play (-1 for
    // none); with `keep` above 0, `keepPlayer` passed over when it is an
    // enemy.
    int chooseFriend(int keep, int keepPlayer); // 0x4cfee0
    // A relation the AI would ask for with a player: empty in this build
    // (the linker folded it with the game's other empty functions of two
    // arguments, 0x43c7b0).
    void requestRelation(int player, int relation);

    TribeMainDecisionAIModule *m_mainAI;    // +0xf0
    int m_dislike[10];                      // +0xf4, a number per player, 49
    int m_like[10];                         // +0x11c, a number per player, 49
    char m_unbounded[10];                   // +0x144, a flag per player, 1
    int m_chosenEnemy;                          // +0x150, -1
};

#if AOE2_LAYOUT_CHECKS
#include <stddef.h>
static_assert(offsetof(DiplomacyAIModule, m_unbounded) == 0x144, "");
static_assert(offsetof(DiplomacyAIModule, m_chosenEnemy) == 0x150, "");
static_assert(sizeof(DiplomacyAIModule) == 0x154, "");
#endif
