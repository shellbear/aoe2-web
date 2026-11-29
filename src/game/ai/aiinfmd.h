// aiinfmd.h: the generic information AI (InformationAIModule, by RTTI), the
// base of the game's (TribeInformationAIModule, taiinfmd.h). It adds nothing
// to AIModule.
//
// Original path: not known; game/ai/aiinfmd.h is provisional (the code,
// 0x4d62e0 to 0x4d63d0, follows the expert system's in the order of the AI
// files' names). The class name is from RTTI.

#pragma once

#include "game/ai/aimodule.h"

// 0xf0 bytes; 15 slots (0x9b5b54).
class InformationAIModule : public AIModule {
public:
    InformationAIModule(int unused, int player);    // 0x4d62e0
    virtual ~InformationAIModule();             // slot 0, 0x4d63a0 (deleting), 0x4d6350
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(InformationAIModule) == 0xf0, "");
#endif
