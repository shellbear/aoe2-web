// airule.cpp: a rule of an AI script (airule.h).
//
// Original path: not known (provisional). The file holds the constructor
// (0x4d77b0) and the reset (0x4d7820), between the resource item's file (0x4d7680) and the strategy
// AI's (0x4d7880). The destructor is the linker's one empty body.

#include "game/ai/airule.h"

// 0x4d77b0
// The counts cleared as their two bytes: the compiler joins them into the
// executable's word store (lever ck).
AIRule::AIRule()
{
    unk_0x0 = 0;
    m_enabled = 0;
    m_index = -1;
    m_nextRuleOfName = -1;
    m_factCount = 0;
    m_itemCount = 0;
    for (int i = 0; i < 32; i++) {
        m_items[i].m_kind = 0;
        m_items[i].m_symbol = -1;
        m_items[i].m_argument1 = 0;
        m_items[i].m_argument2 = 0;
        m_items[i].m_argument3 = 0;
        m_items[i].m_argument4 = 0;
    }
}

// 0x4d7820
// The same stores as the constructor's (the script reader's defrule empties
// its rule with it).
void AIRule::reset()
{
    unk_0x0 = 0;
    m_enabled = 0;
    m_index = -1;
    m_nextRuleOfName = -1;
    m_factCount = 0;
    m_itemCount = 0;
    for (int i = 0; i < 32; i++) {
        m_items[i].m_kind = 0;
        m_items[i].m_symbol = -1;
        m_items[i].m_argument1 = 0;
        m_items[i].m_argument2 = 0;
        m_items[i].m_argument3 = 0;
        m_items[i].m_argument4 = 0;
    }
}

// 0x44a090 (the one empty body the linker kept)
AIRule::~AIRule()
{
}
