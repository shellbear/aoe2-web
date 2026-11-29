// tairesmd.h: the game's resource AI (TribeResourceAIModule, by RTTI).
//
// Original path: not known; game/ai/tairesmd.h is provisional (the code,
// 0x5176e0 to 0x517b00, follows the main decision AI's file, taimdmd.cpp,
// in the order of the AI files' names). The class name is from RTTI; every
// other name is ours.

#pragma once

#include "game/ai/aimodule.h"

class ResourceItem;
class TribeMainDecisionAIModule;

// 0xf8 bytes; 16 slots (0x9be0cc).
class TribeResourceAIModule : public AIModule {
public:
    // The main decision AI makes it with 4, 500, 0, 1000: only the first
    // is kept.
    // A saved game's (named "ResAI", not "Resource AI"): the number of
    // resources between two markers.
    TribeResourceAIModule(int player, Result *result, Stream *stream);    // 0x5176e0
    TribeResourceAIModule(int unused, int player, int unk, int unused1, int unused2, int unused3);   // 0x5178e0
    virtual ~TribeResourceAIModule();           // slot 0, 0x5179b0 (deleting), 0x517960
    virtual Result save(Stream *stream);        // slot 15 (the save), 0x517aa0

    // 0x4d0440 (folded with the diplomacy AI's).
    void setMainAI(TribeMainDecisionAIModule *mainAI);

    // The amount its player has of a resource (0 to +0xf4 less one), as a
    // whole number; -1 out of range.
    int getResource(int resource);              // 0x5179e0
    // Whether its player holds each amount of a set of its count of
    // resources (0 for none or another count).
    int canAfford(ResourceItem *cost);          // 0x517a20

    TribeMainDecisionAIModule *m_mainAI;        // +0xf0
    int m_resourceCount;                               // +0xf4, 4
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(TribeResourceAIModule) == 0xf8, "");
#endif
