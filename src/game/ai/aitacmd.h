// aitacmd.h: the generic tactical AI (TacticalAIModule, by RTTI), the base
// of the game's (TribeTacticalAIModule, taitacmd.h). It adds nothing to
// AIModule.
//
// Original path: not known; game/ai/aitacmd.h is provisional (the code,
// 0x4d7970 to 0x4d7a60, follows the strategy AI's in the order of the AI
// files' names). The class name is from RTTI.

#pragma once

#include "game/ai/aimodule.h"

// 0xf0 bytes; 15 slots (0x9b5d3c).
class TacticalAIModule : public AIModule {
public:
    TacticalAIModule(int unused, int player);   // 0x4d7970
    virtual ~TacticalAIModule();                // slot 0, 0x4d7a30 (deleting), 0x4d79e0
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(TacticalAIModule) == 0xf0, "");
#endif
