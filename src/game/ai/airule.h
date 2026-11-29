// airule.h: a rule of an AI script as the expert keeps it: its facts and
// actions, each an item that names a symbol with its arguments.
//
// Original path: not known; game/ai/airule.h is provisional. The game's AI
// files are linked in the order of their names (aiaction, the items,
// aibldmd... aiexpert, aifact, aiinfmd, ailog, aimdmd, aimodule, the
// resource item, then this one at 0x4d77b0, aistrmd, aitacmd, aitrdmd,
// aiuaimod). The class has no virtual function: its name and its members'
// are ours.

#pragma once

// A fact or an action of a rule. 0x18 bytes; no constructor of its own (the
// rule's sets each one).
struct AIRuleItem {
    int m_kind;         // +0x0, 3 a fact (its index in m_symbol), else an operator (0 not, 1 and, 2 xor, 3 or, 4 nor, 5 xnor, 6 nand) or an action
    short m_symbol;     // +0x4, -1 for none
    // Its four arguments (separate members: the constructor's stores of
    // them are not merged).
    int m_argument1;    // +0x8
    int m_argument2;    // +0xc
    int m_argument3;    // +0x10
    int m_argument4;    // +0x14
};

// 0x310 bytes. The expert reads a rule into its own (+0x48), and keeps each
// player's rules in arrays of them (AIExpertEngine's +0x20).
class AIRule {
public:
    AIRule();       // 0x4d77b0
    void reset();   // 0x4d7820, the constructor's stores again
    // Empty and out of line: the linker kept one body for it and the other
    // empty functions (0x44a090).
    ~AIRule();

    int unk_0x0;                // +0x0
    int m_enabled;              // +0x4, the rule is run while it is not 0
    short m_index;              // +0x8, -1
    short m_nextRuleOfName;              // +0xa, -1
    // The rule's facts come first among its items (operators and facts, in
    // prefix order), then its actions. The constructor clears the two
    // counts as one short (written as its two bytes, lever ck).
    union {
        short m_counts;             // +0xc
        struct {
            unsigned char m_factCount;  // +0xc, the facts' items
            unsigned char m_itemCount;  // +0xd, all the items
        };
    };
    AIRuleItem m_items[32];     // +0x10
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(AIRuleItem) == 0x18, "");
static_assert(sizeof(AIRule) == 0x310, "");
#endif
