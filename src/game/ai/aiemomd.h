// aiemomd.h: the emotional AI (EmotionalAIModule, by RTTI): a computer
// player's six emotions (aggressive, compassionate, defensive, friendly,
// passive, vengeful), each a number with its name, set from a personality.
//
// Original path: not known; game/ai/aiemomd.h is provisional (the code,
// 0x4d06d0 to 0x4d0fc0, follows the diplomacy AI's in the order of the AI
// files' names). The class name is from RTTI; every other name is ours.

#pragma once

#include "game/ai/aimodule.h"

class TribeMainDecisionAIModule;

// 0x1c0 bytes; 16 slots (0x9b5584).
class EmotionalAIModule : public AIModule {
public:
    // A saved game's: the six emotions between two markers, the names as
    // a new game's.
    EmotionalAIModule(int player, Result *result, Stream *stream);    // 0x4d06d0
    EmotionalAIModule(int unused, int player);  // 0x4d0990
    virtual ~EmotionalAIModule();               // slot 0, 0x4d0b10 (deleting), 0x4d0ab0
    virtual Result save(Stream *stream);        // slot 15 (the save), 0x4d0b40

    // 0x4d0440 (folded with the diplomacy AI's).
    void setMainAI(TribeMainDecisionAIModule *mainAI);
    // The emotions of a personality (0 to 5; another leaves them as they
    // are).
    void setPersonality(int personality);       // 0x4d0e10

    TribeMainDecisionAIModule *m_mainAI;    // +0xf0
    // Aggressive, compassionate, defensive, friendly, passive, vengeful.
    int m_emotions[6];                      // +0xf4
    char m_emotionNames[6][30];             // +0x10c
};

#if AOE2_LAYOUT_CHECKS
#include <stddef.h>
static_assert(offsetof(EmotionalAIModule, m_emotionNames) == 0x10c, "");
static_assert(sizeof(EmotionalAIModule) == 0x1c0, "");
#endif
