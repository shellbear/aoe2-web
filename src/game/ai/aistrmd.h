// aistrmd.h: the generic strategy AI (StrategyAIModule, by RTTI), the base
// of the game's (TribeStrategyAIModule, taistrmd.h). It adds nothing to
// AIModule.
//
// Original path: not known; game/ai/aistrmd.h is provisional (the code,
// 0x4d7880 to 0x4d7970, follows the AI rules' in the order of the AI files'
// names). The class name is from RTTI.

#pragma once

#include "game/ai/aimodule.h"

// 0xf0 bytes; 15 slots (0x9b5cf0).
class StrategyAIModule : public AIModule {
public:
    StrategyAIModule(int unused, int player);   // 0x4d7880
    virtual ~StrategyAIModule();                // slot 0, 0x4d7940 (deleting), 0x4d78f0
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(StrategyAIModule) == 0xf0, "");
#endif
