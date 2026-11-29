// aitrdmd.h: the trade AI (TradeAIModule, by RTTI).
//
// Original path: not known; game/ai/aitrdmd.h is provisional (the code,
// 0x4d7ee0 to 0x4d8350, follows the class of the 0x644-byte table and comes
// before the units' AI, in the order of the AI files' names). The class name
// is from RTTI; every other name is ours.

#pragma once

#include "game/ai/aimodule.h"

class TribeMainDecisionAIModule;

// 0xf4 bytes; 16 slots (0x9b5d88).
class TradeAIModule : public AIModule {
public:
    // A saved game's: the module's two markers.
    TradeAIModule(int player, Result *result, Stream *stream);  // 0x4d7ee0
    TradeAIModule(int unused, int player);      // 0x4d8080
    virtual ~TradeAIModule();                   // slot 0, 0x4d8150 (deleting), 0x4d80f0
    virtual Result save(Stream *stream);        // slot 15 (the save), 0x4d8180

    // 0x4d0440 (folded with the diplomacy AI's).
    void setMainAI(TribeMainDecisionAIModule *mainAI);

    TribeMainDecisionAIModule *m_mainAI;        // +0xf0
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(TradeAIModule) == 0xf4, "");
#endif
