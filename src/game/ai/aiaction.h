// aiaction.h: an action an AI script can name (`(train ...)`, `(build ...)`),
// as the expert keeps it: the function that carries it out and how many
// arguments it takes.
//
// Original path: not known; game/ai/aiaction.h is provisional (the AI's
// files are linked in the order of their names, and this one's code comes
// first, at 0x4c87c0). The class has no virtual function: its name and its
// members' are ours.

#pragma once

// The function of an action, called with as many int arguments as the
// action takes (0 to 4, __cdecl).
typedef void (*AIActionFunction)();

// 0xc bytes. AIExpertEngine keeps an array of them (+0x18).
class AIAction {
public:
    AIAction();                 // 0x4c87c0
    ~AIAction();                // 0x4c87e0
    // Carries the action out with the first of the arguments it takes.
    void execute(int a, int b, int c, int d);   // 0x4c87f0
    int getArgumentCount();                     // 0x4c8870
    void set(char argumentCount, AIActionFunction function, char unk1, char unk2, char unk3,
             char unk4);        // 0x4c8880

    char m_argumentCount;       // +0x0
    AIActionFunction m_function;    // +0x4
    char unk_0x8[4];            // +0x8
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(AIAction) == 0xc, "");
#endif
