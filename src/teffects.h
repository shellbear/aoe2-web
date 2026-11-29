// teffects.h: the game's effects (TRIBE_Effects, by RTTI): RGE_Effects with
// the commands on technologies, 101 to 103 (`e`, `f`, `g`): a technology's
// cost changed, a technology disabled, its research time changed. The world
// makes one at its initEffects (World's slot 26).
//
// Original path: not known; teffects.cpp is provisional, after the engine's
// effects.cpp (the code lies at 0x855f80 to 0x8561e0). The class name is from
// RTTI; the other names are ours.

#pragma once

#include "effects.h"

// 0xc bytes, no member of its own. The deleting destructor (0x855fe0) is the
// compiler's.
class TRIBE_Effects : public RGE_Effects {
public:
    // 0x855f80: RGE_Effects' reading.
    TRIBE_Effects(Result *result, Stream *stream);
    // Slot 2 (0x856040): the commands on technologies, then RGE_Effects'.
    void applyEffect(short effect, WorldPlayer *player) override;
    // 0x856130: only the commands on technologies (a new player is given its
    // civilization's this way, before the rest).
    void applyTechEffects(short effect, WorldPlayer *player);
};
