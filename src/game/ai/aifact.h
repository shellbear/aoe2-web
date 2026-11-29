// aifact.h: a fact an AI script can test (`(food-amount > 100)`), as the
// expert keeps it: its kind, its value, and the function that works it out.
//
// Original path: not known; game/ai/aifact.h is provisional (its code,
// 0x4d6150 to 0x4d6210, lies between aiexpert.cpp's and the information
// AI's, in the order of the AI files' names). The class has no virtual
// function: its name and its members' are ours.

#pragma once

// The function of a fact, called with as many int arguments as the fact
// takes (__cdecl); it returns the fact's value.
typedef int (*AIFactFunction)();

// 0x18 bytes. AIExpertEngine keeps an array of them (+0x10).
class AIFact {
public:
    AIFact();                   // 0x4d6150
    ~AIFact();                  // 0x4d6180
    // A fact of kind 3 works its value out again; the others keep theirs.
    // The argument (the fact's index, from AIExpertEngine 0x4d24a0) is not
    // used.
    void update(int index);     // 0x4d6190
    int getArgumentCount();             // 0x4d61b0
    void set(int kind, char argumentCount, AIFactFunction function, char unk1, char unk2, char unk3,
             char unk4);        // 0x4d61c0
    // A fact of kind 2 is worked out again at its next test (each pass of
    // the rules begins with this).
    void reset();               // 0x4d6200
    // The fact's value for a rule's test: kind 1 works it out each time
    // with as many of the arguments as it takes (0 to 4); kind 2 once a
    // pass, with none; the others (3, which updateFacts works out) keep
    // theirs.
    int evaluate(int a, int b, int c, int d);   // 0x4d6210

    int m_kind;                 // +0x0
    int m_evaluated;            // +0x4, kind 2: worked out this pass
    int m_value;                // +0x8
    char m_argumentCount;       // +0xc
    AIFactFunction m_function;  // +0x10
    char unk_0x14[4];           // +0x14
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(AIFact) == 0x18, "");
#endif
